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
#include "language_switch.h"

#include "settings/settings_section_registry.h"


#include <QCheckBox>
#include <QComboBox>
#include <QCoreApplication>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSettings>
#include <QSlider>
#include <QVBoxLayout>

// --- Version ------------------------------------------------------------
// section_scanning.cpp 1.3.113

// --- Version history ----------------------------------------------------
// v1.3.113: Misc is gone: Apps holds the programs, Performance the charset; Delete stored data moved to General (changelist BX)
// v1.3.112: The charset dropdown measures its width again after a change of language (Q190)
// v1.3.111: Performance and Misc follow a change of language (changelist BW)
// v1.2.73: Delete stored data names no fingerprints: they are services (D-016)
// v1.1.69: Delete stored data: the services, profiles and fingerprints come back from the program's files
// v1.1.68: Delete stored data no longer promises fingerprints back
// v1.1.61: Delete stored data names the fingerprints
// v1.0.59: Delete stored data also removes the column shares of Profiles, Services
// v1.0.40: Comments point at the renumbered requirement sections
// v1.0.37: Resources is gone: the profiles tick the Windows resources
// v1.0.36: Delete stored data: the 1.0.32 own services by their group name
// v1.0.35: Delete stored data puts back the predefined services
// v1.0.32: HTTP, HTTPS, FTP and RDP moved to Settings > Services; Delete stored data removes the custom services
// v0.0.8: Initial release: Performance, Resources and Misc

namespace chrono_ip_scanner {

namespace {

const SettingsSectionRegistrar<PerformanceSection> performanceRegistrar(
    settings_sections::performance, QT_TRANSLATE_NOOP("SettingsSections", "Performance"), 200);
// Last in the sidebar, after Keyboard shortcuts (the owner, changelist BX).
const SettingsSectionRegistrar<AppsSection> appsRegistrar(settings_sections::apps,
                                                          QT_TRANSLATE_NOOP("SettingsSections", "Apps"), 600);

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

int scan_settings::parallelFor(int chosenSpeed)
{
    return parallelBySpeed[std::clamp(chosenSpeed, 1, 10) - 1];
}

PerformanceSection::PerformanceSection(const SettingsContext& context)
    : m_settings(context.settings)
    , m_highAccuracy(new QCheckBox)
    , m_speed(new QSlider(Qt::Horizontal))
    , m_charset(new QComboBox)
{
    rows()->addWidget(m_highAccuracy);
    auto* speed = new QLabel;
    rows()->addWidget(speed);
    m_speed->setRange(1, 10);
    m_speed->setPageStep(1);
    rows()->addWidget(m_speed);
    auto* ends = new QHBoxLayout;
    auto* fast = new QLabel;
    fast->setAlignment(Qt::AlignRight | Qt::AlignTop);
    auto* slow = new QLabel;
    ends->addWidget(slow);
    ends->addStretch(1);
    ends->addWidget(fast);
    rows()->addLayout(ends);
    // Last in the section (the owner, Q193).
    addSeparator();
    auto* charsetLabel = new QLabel;
    rows()->addWidget(charsetLabel);
    // Measured again when its words change: another language's are wider (the owner, Q190).
    m_charset->setSizeAdjustPolicy(QComboBox::AdjustToContents);
    for (const Charset& charset : charsets) {
        m_charset->addItem(QString(), QLatin1String(charset.name));
    }
    auto* charsetRow = new QHBoxLayout;
    charsetRow->addWidget(m_charset);
    charsetRow->addStretch(1);
    rows()->addLayout(charsetRow);
    showTranslated(this, [this, speed, fast, slow, charsetLabel] {
        m_highAccuracy->setText(tr("High-accuracy scanning (lower speed)"));
        speed->setText(tr("Scanning speed"));
        fast->setText(tr("Fast scanning,\nhigh CPU usage"));
        slow->setText(tr("Slow scanning,\nlow CPU usage"));
        charsetLabel->setText(tr("NetBIOS names charset:"));
        int index = 0;
        for (const Charset& charset : charsets) {
            m_charset->setItemText(index++, QCoreApplication::translate("Charsets", charset.caption));
        }
    });
}

void PerformanceSection::load()
{
    m_highAccuracy->setChecked(m_settings.value(scan_settings::highAccuracy, true).toBool());
    m_speed->setValue(m_settings.value(scan_settings::speed, scan_settings::standardSpeed).toInt());
    const int at = m_charset->findData(m_settings.value(scan_settings::netbiosCharset, scan_settings::standardCharset));
    m_charset->setCurrentIndex(std::max(at, 0));
}

void PerformanceSection::apply()
{
    m_settings.setValue(scan_settings::highAccuracy, m_highAccuracy->isChecked());
    m_settings.setValue(scan_settings::speed, m_speed->value());
    m_settings.setValue(scan_settings::netbiosCharset, m_charset->currentData());
}

void PerformanceSection::showDefaults()
{
    m_highAccuracy->setChecked(true);
    m_speed->setValue(scan_settings::standardSpeed);
    m_charset->setCurrentIndex(0);
}

AppsSection::AppsSection(const SettingsContext& context)
    : m_settings(context.settings)
{
    m_ssh = addProgram(QT_TR_NOOP("SSH:"));
    m_telnet = addProgram(QT_TR_NOOP("Telnet:"));
    m_ftp = addProgram(QT_TR_NOOP("FTP client:"));
    m_http = addProgram(QT_TR_NOOP("HTTP client:"));
}

QLineEdit* AppsSection::addProgram(const char* label)
{
    auto* row = new QHBoxLayout;
    auto* field = new QLineEdit;
    auto* choose = new QPushButton(QStringLiteral("..."));
    auto* name = new QLabel;
    showTranslated(this, [field, choose, name, label] {
        field->setPlaceholderText(tr("The desktop's own"));
        choose->setToolTip(tr("Choose the program"));
        name->setText(tr(label));
    });
    connect(choose, &QPushButton::clicked, this, [this, field] {
        const QString program = QFileDialog::getOpenFileName(this, tr("Choose the program"), QStringLiteral("/usr/bin"));
        if (!program.isEmpty()) {
            field->setText(program);
        }
    });
    row->addWidget(name);
    row->addWidget(field, 1);
    row->addWidget(choose);
    rows()->addLayout(row);
    return field;
}

void AppsSection::load()
{
    m_ssh->setText(m_settings.value(scan_settings::sshProgram).toString());
    m_telnet->setText(m_settings.value(scan_settings::telnetProgram).toString());
    m_ftp->setText(m_settings.value(scan_settings::ftpProgram).toString());
    m_http->setText(m_settings.value(scan_settings::httpProgram).toString());
}

void AppsSection::apply()
{
    m_settings.setValue(scan_settings::sshProgram, m_ssh->text().trimmed());
    m_settings.setValue(scan_settings::telnetProgram, m_telnet->text().trimmed());
    m_settings.setValue(scan_settings::ftpProgram, m_ftp->text().trimmed());
    m_settings.setValue(scan_settings::httpProgram, m_http->text().trimmed());
}

void AppsSection::showDefaults()
{
    for (QLineEdit* field : {m_ssh, m_telnet, m_ftp, m_http}) {
        field->clear();
    }
}

} // namespace chrono_ip_scanner
