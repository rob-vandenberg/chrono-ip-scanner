// SPDX-License-Identifier: AGPL-3.0-only
//
// Chrono IP Scanner, a program that finds the devices on a network.
// Copyright (C) 2026 Rob Vandenberg <RobVandenberg64@gmail.com>
//
// This program is free software: you can redistribute it and/or modify it
// under the terms of the GNU Affero General Public License version 3 as
// published by the Free Software Foundation.
//
// This program is distributed in the hope that it will be useful, but
// WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU Affero
// General Public License for more details.
//
// You should have received a copy of the GNU Affero General Public License
// along with this program. If not, see <https://www.gnu.org/licenses/>.

#include "settings/section_custom_services.h"

#include "settings/custom_service_rows.h"
#include "settings/settings_section_registry.h"

#include <QComboBox>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QSaveFile>
#include <QSettings>

#include <algorithm>

// --- Version ------------------------------------------------------------
// section_custom_services.cpp 1.0.32

// --- Version history ----------------------------------------------------
// v1.0.32: Initial release

namespace chrono_ip_scanner {

namespace {

const SettingsSectionRegistrar<CustomServicesSection> registrar(
    settings_sections::customServices, QT_TRANSLATE_NOOP("SettingsSections", "Custom services"), 320);

const QString sortKey = QStringLiteral("custom-services/sort");
const char* const sortNames[] = {"name", "port", "protocol", "group"};
const QString proposedName = QStringLiteral("chrono-ip-scanner-services.json");

// A service added and left empty is not kept.
bool isEmpty(const CustomService& service)
{
    return service.name.trimmed().isEmpty() && service.group.trimmed().isEmpty()
           && std::all_of(service.lines.cbegin(), service.lines.cend(),
                          [](const CustomPortLine& line) { return line.ports.trimmed().isEmpty(); });
}

QList<CustomService> withoutEmpty(QList<CustomService> services)
{
    services.removeIf(isEmpty);
    return services;
}

int byName(const CustomService& one, const CustomService& other)
{
    return one.name.trimmed().compare(other.name.trimmed(), Qt::CaseInsensitive);
}

} // namespace

CustomServicesSection::CustomServicesSection(const SettingsContext& context)
    : m_settings(context.settings)
    , m_sort(new QComboBox)
    , m_rows(new CustomServiceRows)
    , m_message(new QLabel)
{
    auto* top = new QHBoxLayout;
    top->addWidget(new QLabel(tr("Sort by:")));
    m_sort->addItems({tr("Name"), tr("Port (lowest)"), tr("Protocol"), tr("Group")});
    top->addWidget(m_sort);
    top->addStretch(1);
    rows()->addLayout(top);
    rows()->addWidget(m_rows);

    auto* buttons = new QHBoxLayout;
    auto* add = new QPushButton(tr("Add a service"));
    auto* exporting = new QPushButton(tr("Export..."));
    auto* importing = new QPushButton(tr("Import..."));
    buttons->addWidget(add);
    buttons->addStretch(1);
    buttons->addWidget(importing);
    buttons->addWidget(exporting);
    rows()->addLayout(buttons);
    m_message->setWordWrap(true);
    rows()->addWidget(m_message);

    connect(m_sort, &QComboBox::activated, this, [this](int index) { sortBy(static_cast<SortBy>(index)); });
    connect(add, &QPushButton::clicked, m_rows, &CustomServiceRows::addService);
    connect(exporting, &QPushButton::clicked, this, &CustomServicesSection::askExport);
    connect(importing, &QPushButton::clicked, this, &CustomServicesSection::askImport);
    connect(m_rows, &CustomServiceRows::changed, m_message, &QLabel::clear);
}

QList<CustomService> CustomServicesSection::services() const
{
    return m_rows->services();
}

void CustomServicesSection::load()
{
    const QString kept = m_settings.value(sortKey, QLatin1String(sortNames[0])).toString();
    int order = 0;
    for (int at = 0; at < 4; ++at) {
        if (kept == QLatin1String(sortNames[at])) {
            order = at;
        }
    }
    m_sort->setCurrentIndex(order);
    m_rows->setServices(readCustomServices(m_settings));
    sortBy(static_cast<SortBy>(order));
    m_message->clear();
}

void CustomServicesSection::apply()
{
    writeCustomServices(m_settings, withoutEmpty(m_rows->services()));
    m_settings.setValue(sortKey, QLatin1String(sortNames[std::clamp(m_sort->currentIndex(), 0, 3)]));
}

void CustomServicesSection::sortBy(SortBy order)
{
    m_sort->setCurrentIndex(static_cast<int>(order));
    QList<CustomService> services = m_rows->services();
    std::stable_sort(services.begin(), services.end(), [order](const CustomService& one, const CustomService& other) {
        switch (order) {
        case SortBy::Name:
            break;
        case SortBy::Port: {
            // A service without a right port comes last.
            const uint mine = one.lowestPort() == 0 ? 65536U : one.lowestPort();
            const uint theirs = other.lowestPort() == 0 ? 65536U : other.lowestPort();
            if (mine != theirs) {
                return mine < theirs;
            }
            break;
        }
        case SortBy::Protocol: {
            const int mine = one.lines.isEmpty() ? 3 : static_cast<int>(one.lines.first().protocol);
            const int theirs = other.lines.isEmpty() ? 3 : static_cast<int>(other.lines.first().protocol);
            if (mine != theirs) {
                return mine < theirs;
            }
            break;
        }
        case SortBy::Group: {
            // A service without a group comes last.
            const bool mineEmpty = one.group.trimmed().isEmpty();
            const bool theirsEmpty = other.group.trimmed().isEmpty();
            if (mineEmpty != theirsEmpty) {
                return theirsEmpty;
            }
            const int compared = one.group.trimmed().compare(other.group.trimmed(), Qt::CaseInsensitive);
            if (compared != 0) {
                return compared < 0;
            }
            break;
        }
        }
        return byName(one, other) < 0;
    });
    m_rows->setServices(services);
}

QString CustomServicesSection::exportTo(const QString& path)
{
    QList<CustomService> right;
    for (const CustomService& service : withoutEmpty(m_rows->services())) {
        if (service.problem().isEmpty()) {
            right.append(service);
        }
    }
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly) || file.write(customServicesToJson(right)) < 0 || !file.commit()) {
        return tr("The file %1 could not be written: %2").arg(QDir::toNativeSeparators(path), file.errorString());
    }
    const qsizetype left = withoutEmpty(m_rows->services()).size() - right.size();
    if (left > 0) {
        tell(tr("%n service(s) exported. %1 not right yet, so left out of the file.", nullptr, static_cast<int>(right.size()))
                 .arg(tr("%n service(s)", nullptr, static_cast<int>(left))));
    } else {
        tell(tr("%n service(s) exported.", nullptr, static_cast<int>(right.size())));
    }
    return {};
}

QString CustomServicesSection::importFrom(const QString& path, Import how)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        return tr("The file %1 could not be read: %2").arg(QDir::toNativeSeparators(path), file.errorString());
    }
    QString why;
    const std::optional<QList<CustomService>> read = customServicesFromJson(file.readAll(), &why);
    if (!read) {
        return why;
    }
    const QList<CustomService> mine = withoutEmpty(m_rows->services());
    m_rows->setServices(how == Import::Replace ? *read : addCustomServices(mine, *read));
    sortBy(static_cast<SortBy>(m_sort->currentIndex()));
    tell(tr("%n service(s) read from the file. OK keeps them; Cancel takes them back.", nullptr,
            static_cast<int>(read->size())));
    return {};
}

void CustomServicesSection::askExport()
{
    const QString path = QFileDialog::getSaveFileName(this, tr("Export services"), QDir::home().filePath(proposedName),
                                                      tr("JSON files (*.json)"));
    if (path.isEmpty()) {
        return;
    }
    if (const QString why = exportTo(path); !why.isEmpty()) {
        QMessageBox::warning(this, tr("Export services"), why);
    }
}

void CustomServicesSection::askImport()
{
    const QString path = QFileDialog::getOpenFileName(this, tr("Import services"), QDir::homePath(),
                                                      tr("JSON files (*.json)"));
    if (path.isEmpty()) {
        return;
    }
    Import how = Import::Add;
    // With no services of one's own there is nothing to choose.
    if (!withoutEmpty(m_rows->services()).isEmpty()) {
        QMessageBox ask(QMessageBox::Question, tr("Import services"),
                        tr("Add to your list, or replace your list?"), QMessageBox::Cancel, this);
        ask.setInformativeText(tr("Add: a service with the same name as one of yours replaces it; the others are "
                                  "added. Replace: your list becomes the file's list."));
        QPushButton* add = ask.addButton(tr("Add"), QMessageBox::AcceptRole);
        QPushButton* replace = ask.addButton(tr("Replace"), QMessageBox::DestructiveRole);
        ask.setDefaultButton(add);
        ask.exec();
        if (ask.clickedButton() == add) {
            how = Import::Add;
        } else if (ask.clickedButton() == replace) {
            how = Import::Replace;
        } else {
            return;
        }
    }
    if (const QString why = importFrom(path, how); !why.isEmpty()) {
        QMessageBox::warning(this, tr("Import services"), tr("Nothing was imported. %1").arg(why));
    }
}

void CustomServicesSection::tell(const QString& text)
{
    m_message->setText(text);
}

} // namespace chrono_ip_scanner
