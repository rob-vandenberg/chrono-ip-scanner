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

#include <QCoreApplication>
#include <QList>

// --- Version ------------------------------------------------------------
// settings_section_registry.h 1.3.113

// --- Version history ----------------------------------------------------
// v1.3.113: Apps in place of Misc (changelist BX)
// v1.2.108: The id of the Keyboard shortcuts section
// v1.2.73: No Fingerprints section (D-016)
// v1.1.61: Fingerprints
// v1.0.47: Services is part of Profiles, Services
// v1.0.37: Profiles replaces Resources
// v1.0.35: Custom services is part of Services
// v1.0.32: Services and Custom services
// v0.0.3: Initial release, adapted from Chrono Rename

namespace chrono_ip_scanner {

// The ids of the sections that are opened directly.
namespace settings_sections {
inline const QString general = QStringLiteral("general");
inline const QString performance = QStringLiteral("performance");
inline const QString profiles = QStringLiteral("profiles");
inline const QString shortcuts = QStringLiteral("shortcuts");
inline const QString apps = QStringLiteral("apps");
} // namespace settings_sections

struct SettingsSectionEntry
{
    QString id{};
    const char* caption = ""; // QT_TRANSLATE_NOOP("SettingsSections", ...)
    int position = 0;         // in the sidebar
    std::function<SettingsSection*(const SettingsContext& context)> create{};
};

// The sections of the settings window, each put here from its own file.
class SettingsSectionRegistry
{
public:
    static SettingsSectionRegistry& instance();

    void add(SettingsSectionEntry entry);
    // In the order of the sidebar.
    QList<SettingsSectionEntry> entries() const;

private:
    QList<SettingsSectionEntry> m_entries;
};

// In the file of a section:
//   static const SettingsSectionRegistrar<PerformanceSection> registrar(QStringLiteral("performance"),
//       QT_TRANSLATE_NOOP("SettingsSections", "Performance"), 200);
// The section's constructor takes (const SettingsContext&).
template <typename Section>
class SettingsSectionRegistrar
{
public:
    SettingsSectionRegistrar(const QString& id, const char* caption, int position)
    {
        SettingsSectionRegistry::instance().add(
            {.id = id, .caption = caption, .position = position, .create = [](const SettingsContext& context) {
                 return static_cast<SettingsSection*>(new Section(context));
             }});
    }
};

} // namespace chrono_ip_scanner
