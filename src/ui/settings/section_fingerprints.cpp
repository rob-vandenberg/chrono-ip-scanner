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

#include "settings/section_fingerprints.h"

#include "service_list.h"
#include "settings/fingerprint_window.h"
#include "settings/program_scale.h"
#include "settings/round_button.h"
#include "settings/scan_setup_draft.h"
#include "settings/settings_section_registry.h"

#include <QDir>
#include <QEvent>
#include <QFile>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QSaveFile>
#include <QLabel>
#include <QListWidget>
#include <QMenu>
#include <QMessageBox>
#include <QPushButton>

// --- Version ------------------------------------------------------------
// section_fingerprints.cpp 1.1.64

// --- Version history ----------------------------------------------------
// v1.1.64: Export and Import fingerprints; the three dots' menu inside the window
// v1.1.61: Initial release

namespace chrono_ip_scanner {

namespace {

const SettingsSectionRegistrar<FingerprintsSection> registrar(settings_sections::fingerprints,
                                                              QT_TRANSLATE_NOOP("SettingsSections", "Fingerprints"),
                                                              350);

} // namespace

FingerprintsSection::FingerprintsSection(const SettingsContext& context)
    : m_draft(ScanSetupDraft::shared(context.settings))
    , m_list(new QListWidget)
    , m_new(new QPushButton(tr("New...")))
    , m_edit(new QPushButton(tr("Edit...")))
    , m_remove(new QPushButton(tr("Delete")))
    , m_more(new RoundButton)
    , m_moreMenu(new QMenu(m_more))
{
    m_list->setObjectName(QStringLiteral("fingerprints"));
    m_new->setObjectName(QStringLiteral("new"));
    m_edit->setObjectName(QStringLiteral("edit"));
    m_remove->setObjectName(QStringLiteral("delete"));
    QAction* exporting = m_moreMenu->addAction(tr("Export fingerprints..."), this, &FingerprintsSection::askExport);
    exporting->setObjectName(QStringLiteral("export"));
    QAction* importing = m_moreMenu->addAction(tr("Import fingerprints..."), this, &FingerprintsSection::askImport);
    importing->setObjectName(QStringLiteral("import"));
    m_moreMenu->addSeparator();
    QAction* restore = m_moreMenu->addAction(tr("Restore predefined fingerprints..."));
    restore->setObjectName(QStringLiteral("restore"));
    m_more->setMenu(m_moreMenu);
    // The menu moves itself as it appears, its right edge on the button's right edge, so it stays inside the window
    // (the owner; as in Profiles, Services).
    m_moreMenu->installEventFilter(this);
    m_more->setPopupMode(QToolButton::InstantPopup);
    m_more->setAutoRaise(true);
    m_more->setText(QString(QChar(0x22EE))); // ⋮
    m_more->setToolTip(tr("More"));
    QFont large = font();
    large.setPointSizeF(large.pointSizeF() * 1.6);
    large.setBold(true);
    m_more->setFont(large);
    m_more->setFixedSize(scaledSize(28), scaledSize(28));
    auto* top = new QHBoxLayout;
    auto* about = new QLabel(tr("A fingerprint recognizes a program by a conversation with its port. Choose it as "
                                "a service's Service type in Profiles, Services."));
    about->setWordWrap(true);
    top->addWidget(about, 1);
    top->addWidget(m_more, 0, Qt::AlignTop);
    rows()->addLayout(top);
    rows()->addWidget(m_list, 1);
    auto* buttons = new QHBoxLayout;
    buttons->addWidget(m_new);
    buttons->addWidget(m_edit);
    buttons->addWidget(m_remove);
    buttons->addStretch(1);
    rows()->addLayout(buttons);
    fillHeight();
    connect(m_new, &QPushButton::clicked, this, &FingerprintsSection::askNew);
    connect(m_edit, &QPushButton::clicked, this, &FingerprintsSection::askEdit);
    connect(m_remove, &QPushButton::clicked, this, &FingerprintsSection::askDelete);
    connect(restore, &QAction::triggered, this, &FingerprintsSection::askRestore);
    connect(m_list, &QListWidget::currentRowChanged, this, &FingerprintsSection::showButtons);
    connect(m_list, &QListWidget::itemDoubleClicked, this, &FingerprintsSection::askEdit);
    connect(m_draft.get(), &ScanSetupDraft::servicesChanged, this, [this] {
        const QListWidgetItem* chosen = m_list->currentItem();
        showList(chosen != nullptr ? chosen->data(Qt::UserRole).toString() : QString());
    });
    showList();
}

void FingerprintsSection::load()
{
    m_draft->load();
    showList();
}

void FingerprintsSection::apply()
{
    m_draft->save();
}

void FingerprintsSection::showDefaults()
{
    // The predefined fingerprints back, the person's own kept.
    ServiceList list = m_draft->services();
    list.removedFingerprints.clear();
    for (const Fingerprint& predefined : predefinedFingerprints()) {
        addPredefinedFingerprint(list, predefined);
    }
    m_draft->setServices(list);
}

void FingerprintsSection::showList(const QString& chosenKey)
{
    m_list->clear();
    for (const Fingerprint& fingerprint : m_draft->services().fingerprints) {
        auto* item = new QListWidgetItem(fingerprint.name, m_list);
        item->setData(Qt::UserRole, fingerprint.key);
    }
    m_list->sortItems();
    for (int at = 0; at < m_list->count(); ++at) {
        if (m_list->item(at)->data(Qt::UserRole).toString() == chosenKey) {
            m_list->setCurrentRow(at);
        }
    }
    showButtons();
}

void FingerprintsSection::showButtons()
{
    const bool chosen = m_list->currentItem() != nullptr;
    m_edit->setEnabled(chosen);
    m_remove->setEnabled(chosen);
}

QStringList FingerprintsSection::namesBut(const QString& key) const
{
    QStringList names;
    for (const Fingerprint& fingerprint : m_draft->services().fingerprints) {
        if (fingerprint.key != key) {
            names.append(fingerprint.name);
        }
    }
    return names;
}

void FingerprintsSection::askNew()
{
    FingerprintWindow window({}, namesBut({}), this);
    if (window.exec() != QDialog::Accepted) {
        return;
    }
    Fingerprint fingerprint = window.fingerprint();
    fingerprint.key = newServiceKey();
    ServiceList list = m_draft->services();
    list.fingerprints.append(fingerprint);
    m_draft->setServices(list);
    showList(fingerprint.key);
}

void FingerprintsSection::askEdit()
{
    const QListWidgetItem* chosen = m_list->currentItem();
    const Fingerprint* fingerprint = chosen != nullptr ? m_draft->services().fingerprint(chosen->data(Qt::UserRole).toString())
                                                       : nullptr;
    if (fingerprint == nullptr) {
        return;
    }
    FingerprintWindow window(*fingerprint, namesBut(fingerprint->key), this);
    if (window.exec() != QDialog::Accepted) {
        return;
    }
    const Fingerprint changed = window.fingerprint();
    ServiceList list = m_draft->services();
    for (Fingerprint& each : list.fingerprints) {
        if (each.key == changed.key) {
            each = changed;
        }
    }
    m_draft->setServices(list);
    showList(changed.key);
}

void FingerprintsSection::askDelete()
{
    const QListWidgetItem* chosen = m_list->currentItem();
    if (chosen == nullptr) {
        return;
    }
    const QString key = chosen->data(Qt::UserRole).toString();
    ServiceList list = m_draft->services();
    // A fingerprint a service still uses stays: the service would no longer be found (B10.6).
    if (const QStringList users = servicesUsing(list, key); !users.isEmpty()) {
        QMessageBox::information(this, tr("Delete fingerprint"),
                                 tr("\"%1\" is the Service type of %2. Give those services another Service type "
                                    "first, in Profiles, Services.")
                                     .arg(chosen->text(), users.join(QStringLiteral(", "))));
        return;
    }
    const auto answer = QMessageBox::question(this, tr("Delete fingerprint"), tr("Delete \"%1\"?").arg(chosen->text()),
                                              QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (answer != QMessageBox::Yes) {
        return;
    }
    list.fingerprints.removeIf([&key](const Fingerprint& each) { return each.key == key; });
    const QList<Fingerprint> predefined = predefinedFingerprints();
    if (std::any_of(predefined.cbegin(), predefined.cend(), [&key](const Fingerprint& each) { return each.key == key; })) {
        list.removedFingerprints.append(key);
    }
    m_draft->setServices(list);
    showList();
}

bool FingerprintsSection::eventFilter(QObject* watched, QEvent* event)
{
    if (watched == m_moreMenu && event->type() == QEvent::Show) {
        const QPoint corner = m_more->mapToGlobal(QPoint(m_more->width(), 0));
        m_moreMenu->move(corner.x() - m_moreMenu->width(), m_moreMenu->y());
    }
    return SettingsSection::eventFilter(watched, event);
}

void FingerprintsSection::askExport()
{
    const QString path = QFileDialog::getSaveFileName(
        this, tr("Export fingerprints"), QDir::home().filePath(QStringLiteral("chrono-ip-scanner-fingerprints.json")),
        tr("JSON files (*.json)"));
    if (path.isEmpty()) {
        return;
    }
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly) || file.write(fingerprintFile(m_draft->services().fingerprints)) < 0
        || !file.commit()) {
        QMessageBox::warning(this, tr("Export fingerprints"),
                             tr("The file %1 could not be written: %2").arg(QDir::toNativeSeparators(path), file.errorString()));
    }
}

void FingerprintsSection::askImport()
{
    const QString path = QFileDialog::getOpenFileName(this, tr("Import fingerprints"), QDir::homePath(),
                                                      tr("JSON files (*.json)"));
    if (path.isEmpty()) {
        return;
    }
    QFile file(path);
    QString why;
    std::optional<QList<Fingerprint>> read;
    if (!file.open(QIODevice::ReadOnly)) {
        why = tr("The file %1 could not be read: %2").arg(QDir::toNativeSeparators(path), file.errorString());
    } else {
        read = readFingerprintFile(file.readAll(), &why);
    }
    if (!read) {
        QMessageBox::warning(this, tr("Import fingerprints"), tr("Nothing was imported. %1").arg(why));
        return;
    }
    // One of the same name is replaced by the file's, as Import services does (the owner, 2 December 2026).
    ServiceList list = m_draft->services();
    const int added = addFingerprints(list, *read);
    m_draft->setServices(list);
    QString text = added == 1 ? tr("1 fingerprint imported.") : tr("%1 fingerprints imported.").arg(added);
    // One whose conversation cannot be held (a hand-edited file) is left out, and said so.
    if (const qsizetype left = read->size() - added; left > 0) {
        text += QLatin1Char(' ') + (left == 1 ? tr("1 was left out: its conversation cannot be held.")
                                              : tr("%1 were left out: their conversation cannot be held.").arg(left));
    }
    QMessageBox::information(this, tr("Import fingerprints"), text);
}

void FingerprintsSection::askRestore()
{
    const auto answer = QMessageBox::question(
        this, tr("Restore predefined fingerprints"),
        tr("Put back the predefined fingerprints? Your changes to them are lost; your own fingerprints stay. OK keeps "
           "this; Cancel takes it back."),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (answer == QMessageBox::Yes) {
        showDefaults();
    }
}

} // namespace chrono_ip_scanner
