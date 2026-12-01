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

#include "settings/section_scanning.h"

#include "settings/settings_section_registry.h"


#include <QCheckBox>
#include <QComboBox>
#include <QCoreApplication>
#include <QFileDialog>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSettings>
#include <QSlider>
#include <QVBoxLayout>

// --- Version ------------------------------------------------------------
// section_scanning.cpp 1.0.36

// --- Version history ----------------------------------------------------
// v1.0.36: Delete stored data: the 1.0.32 own services by their group name
// v1.0.35: Delete stored data puts back the predefined services
// v1.0.32: HTTP, HTTPS, FTP and RDP moved to Settings > Services; Delete stored data removes the custom services
// v0.0.8: Initial release: Performance, Resources and Misc

namespace chrono_ip_scanner {

namespace {

const SettingsSectionRegistrar<PerformanceSection> performanceRegistrar(
    settings_sections::performance, QT_TRANSLATE_NOOP("SettingsSections", "Performance"), 200);
const SettingsSectionRegistrar<ResourcesSection> resourcesRegistrar(
    settings_sections::resources, QT_TRANSLATE_NOOP("SettingsSections", "Resources"), 300);
const SettingsSectionRegistrar<MiscSection> miscRegistrar(settings_sections::misc,
                                                          QT_TRANSLATE_NOOP("SettingsSections", "Misc"), 400);

constexpr int parallelBySpeed[] = {4, 8, 16, 24, 32, 48, 64, 96, 128, 192};

// What the devices' NetBIOS names are written in: the code pages of the Windows languages, and Unicode.
struct Charset
{
    const char* caption;
    const char* name;
};
constexpr Charset charsets[] = {
    {QT_TRANSLATE_NOOP("Charsets", "English (United States)"), "windows-1252"},
    {QT_TRANSLATE_NOOP("Charsets", "Central European"), "windows-1250"},
    {QT_TRANSLATE_NOOP("Charsets", "Cyrillic"), "windows-1251"},
    {QT_TRANSLATE_NOOP("Charsets", "Greek"), "windows-1253"},
    {QT_TRANSLATE_NOOP("Charsets", "Turkish"), "windows-1254"},
    {QT_TRANSLATE_NOOP("Charsets", "Hebrew"), "windows-1255"},
    {QT_TRANSLATE_NOOP("Charsets", "Arabic"), "windows-1256"},
    {QT_TRANSLATE_NOOP("Charsets", "Baltic"), "windows-1257"},
    {QT_TRANSLATE_NOOP("Charsets", "Vietnamese"), "windows-1258"},
    {QT_TRANSLATE_NOOP("Charsets", "Thai"), "windows-874"},
    {QT_TRANSLATE_NOOP("Charsets", "Japanese"), "Shift_JIS"},
    {QT_TRANSLATE_NOOP("Charsets", "Chinese (Simplified)"), "GBK"},
    {QT_TRANSLATE_NOOP("Charsets", "Korean"), "EUC-KR"},
    {QT_TRANSLATE_NOOP("Charsets", "Chinese (Traditional)"), "Big5"},
    {QT_TRANSLATE_NOOP("Charsets", "Unicode (UTF-8)"), "UTF-8"},
};

} // namespace

int scan_settings::parallelFor(int speed)
{
    return parallelBySpeed[std::clamp(speed, 1, 10) - 1];
}

PerformanceSection::PerformanceSection(const SettingsContext& context)
    : m_settings(context.settings)
    , m_highAccuracy(new QCheckBox(tr("High-accuracy scanning (lower speed)")))
    , m_speed(new QSlider(Qt::Horizontal))
{
    rows()->addWidget(m_highAccuracy);
    rows()->addWidget(new QLabel(tr("Scanning speed")));
    m_speed->setRange(1, 10);
    m_speed->setPageStep(1);
    rows()->addWidget(m_speed);
    auto* ends = new QHBoxLayout;
    auto* fast = new QLabel(tr("Fast scanning,\nhigh CPU usage"));
    fast->setAlignment(Qt::AlignRight | Qt::AlignTop);
    ends->addWidget(new QLabel(tr("Slow scanning,\nlow CPU usage")));
    ends->addStretch(1);
    ends->addWidget(fast);
    rows()->addLayout(ends);
}

void PerformanceSection::load()
{
    m_highAccuracy->setChecked(m_settings.value(scan_settings::highAccuracy, true).toBool());
    m_speed->setValue(m_settings.value(scan_settings::speed, scan_settings::standardSpeed).toInt());
}

void PerformanceSection::apply()
{
    m_settings.setValue(scan_settings::highAccuracy, m_highAccuracy->isChecked());
    m_settings.setValue(scan_settings::speed, m_speed->value());
}

void PerformanceSection::showDefaults()
{
    m_highAccuracy->setChecked(true);
    m_speed->setValue(scan_settings::standardSpeed);
}

ResourcesSection::ResourcesSection(const SettingsContext& context)
    : m_settings(context.settings)
{
    auto* group = new QGroupBox(tr("Scan resources:"));
    auto* list = new QVBoxLayout(group);
    const struct
    {
        const char* key;
        QString text;
        bool byDefault;
    } all[] = {
        {"resources/shares", tr("Shared folders and printers"), true},
        {"resources/netbios-group", tr("NetBIOS group"), true},
        {"resources/user", tr("Active user name"), false},
        {"resources/date", tr("Date, time, time zone"), false},
    };
    for (const auto& resource : all) {
        auto* box = new QCheckBox(resource.text);
        list->addWidget(box);
        m_resources.append({.key = QLatin1String(resource.key), .byDefault = resource.byDefault, .box = box});
    }
    rows()->addWidget(group);
}

void ResourcesSection::load()
{
    for (const Resource& resource : std::as_const(m_resources)) {
        resource.box->setChecked(m_settings.value(resource.key, resource.byDefault).toBool());
    }
}

void ResourcesSection::apply()
{
    for (const Resource& resource : std::as_const(m_resources)) {
        m_settings.setValue(resource.key, resource.box->isChecked());
    }
}

void ResourcesSection::showDefaults()
{
    for (const Resource& resource : std::as_const(m_resources)) {
        resource.box->setChecked(resource.byDefault);
    }
}

MiscSection::MiscSection(const SettingsContext& context)
    : m_settings(context.settings)
    , m_alternateRows(new QCheckBox(tr("Alternate background color in tables")))
    , m_charset(new QComboBox)
{
    m_ssh = addProgram(tr("SSH:"));
    m_telnet = addProgram(tr("Telnet:"));
    m_ftp = addProgram(tr("FTP client:"));
    m_http = addProgram(tr("HTTP client:"));
    addSeparator();
    rows()->addWidget(m_alternateRows);
    addSeparator();
    rows()->addWidget(new QLabel(tr("NetBIOS names charset:")));
    for (const Charset& charset : charsets) {
        m_charset->addItem(QCoreApplication::translate("Charsets", charset.caption), QLatin1String(charset.name));
    }
    rows()->addWidget(m_charset);
    addSeparator();
    auto* erase = new QPushButton(tr("Delete stored data"));
    connect(erase, &QPushButton::clicked, this, &MiscSection::deleteStoredData);
    rows()->addWidget(erase);
}

QLineEdit* MiscSection::addProgram(const QString& label)
{
    auto* row = new QHBoxLayout;
    auto* field = new QLineEdit;
    field->setPlaceholderText(tr("The desktop's own"));
    auto* choose = new QPushButton(QStringLiteral("..."));
    choose->setToolTip(tr("Choose the program"));
    connect(choose, &QPushButton::clicked, this, [this, field] {
        const QString program = QFileDialog::getOpenFileName(this, tr("Choose the program"), QStringLiteral("/usr/bin"));
        if (!program.isEmpty()) {
            field->setText(program);
        }
    });
    row->addWidget(new QLabel(label));
    row->addWidget(field, 1);
    row->addWidget(choose);
    rows()->addLayout(row);
    return field;
}

void MiscSection::deleteStoredData()
{
    // A dialog box asks first: what goes cannot be brought back (B10.6).
    const auto answer = QMessageBox::question(
        this, tr("Delete stored data"),
        tr("Delete the favorites, the names and comments you gave devices, the ranges scanned, and your services "
           "and profiles? The predefined services and profiles come back. This cannot be undone."),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (answer != QMessageBox::Yes) {
        return;
    }
    for (const char* group : {"favorites", "devices", "scan"}) {
        m_settings.remove(QLatin1String(group));
    }
    m_settings.remove(QStringLiteral("custom-services"));
    m_settings.remove(QStringLiteral("scan-setup"));
    emit storedDataDeleted();
}

void MiscSection::load()
{
    m_ssh->setText(m_settings.value(scan_settings::sshProgram).toString());
    m_telnet->setText(m_settings.value(scan_settings::telnetProgram).toString());
    m_ftp->setText(m_settings.value(scan_settings::ftpProgram).toString());
    m_http->setText(m_settings.value(scan_settings::httpProgram).toString());
    m_alternateRows->setChecked(m_settings.value(scan_settings::alternateRows, false).toBool());
    const int at = m_charset->findData(m_settings.value(scan_settings::netbiosCharset, scan_settings::standardCharset));
    m_charset->setCurrentIndex(std::max(at, 0));
}

void MiscSection::apply()
{
    m_settings.setValue(scan_settings::sshProgram, m_ssh->text().trimmed());
    m_settings.setValue(scan_settings::telnetProgram, m_telnet->text().trimmed());
    m_settings.setValue(scan_settings::ftpProgram, m_ftp->text().trimmed());
    m_settings.setValue(scan_settings::httpProgram, m_http->text().trimmed());
    m_settings.setValue(scan_settings::alternateRows, m_alternateRows->isChecked());
    m_settings.setValue(scan_settings::netbiosCharset, m_charset->currentData());
}

void MiscSection::showDefaults()
{
    for (QLineEdit* field : {m_ssh, m_telnet, m_ftp, m_http}) {
        field->clear();
    }
    m_alternateRows->setChecked(false);
    m_charset->setCurrentIndex(0);
}

} // namespace chrono_ip_scanner
