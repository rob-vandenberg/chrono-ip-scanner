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

#pragma once

#include "settings/settings_section.h"

#include <QList>

// --- Version ------------------------------------------------------------
// section_scanning.h 1.3.113

// --- Version history ----------------------------------------------------
// v1.3.113: Misc is gone: Apps holds the programs, Performance the charset, General the rest (changelist BX)
// v1.3.111: addProgram takes the untranslated label, so it follows a change of language
// v1.0.59: The key of the column shares of Profiles, Services
// v1.0.40: Comments point at the renumbered requirement sections
// v1.0.37: Resources is gone: the profiles tick the Windows resources
// v1.0.32: Delete stored data also removes the custom services
// v0.0.8: Initial release

class QCheckBox;
class QComboBox;
class QLineEdit;
class QSlider;

namespace chrono_ip_scanner {

// The settings keys and their standard values, shared by the sections and the scan.
namespace scan_settings {
inline const QString highAccuracy = QStringLiteral("performance/high-accuracy");
inline const QString speed = QStringLiteral("performance/speed"); // 1 to 10
inline constexpr int standardSpeed = 3;
// The addresses asked at the same time for each speed.
int parallelFor(int speed);
// The keys keep the name of the old Misc section, so every saved value stays (changelist BX).
inline const QString alternateRows = QStringLiteral("misc/alternate-rows");
inline const QString netbiosCharset = QStringLiteral("misc/netbios-charset");
inline const QString standardCharset = QStringLiteral("windows-1252");
inline const QString sshProgram = QStringLiteral("misc/ssh");
inline const QString telnetProgram = QStringLiteral("misc/telnet");
inline const QString ftpProgram = QStringLiteral("misc/ftp");
inline const QString httpProgram = QStringLiteral("misc/http");
// The share of each column of Profiles, Services in its list, set by a drag of a column edge.
inline const QString columnShares = QStringLiteral("profiles/column-shares");
} // namespace scan_settings

// Settings > Performance (REQUIREMENTS.md, B10.2).
class PerformanceSection : public SettingsSection
{
    Q_OBJECT

public:
    explicit PerformanceSection(const SettingsContext& context);
    void load() override;
    void apply() override;
    void showDefaults() override;

private:
    QSettings& m_settings;
    QCheckBox* m_highAccuracy;
    QSlider* m_speed;
    QComboBox* m_charset; // the NetBIOS names charset, last in the section (the owner, Q193)
};

// Settings > Apps (B10.5): the programs that open SSH, Telnet, FTP and HTTP (the owner, changelist BX).
class AppsSection : public SettingsSection
{
    Q_OBJECT

public:
    explicit AppsSection(const SettingsContext& context);
    void load() override;
    void apply() override;
    void showDefaults() override;

private:
    // label: marked with QT_TR_NOOP, shown in the language in use.
    QLineEdit* addProgram(const char* label);

    QSettings& m_settings;
    QLineEdit* m_ssh;
    QLineEdit* m_telnet;
    QLineEdit* m_ftp;
    QLineEdit* m_http;
};

} // namespace chrono_ip_scanner
