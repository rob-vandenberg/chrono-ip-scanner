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
#include "settings/theme.h"

// --- Version ------------------------------------------------------------
// section_general.h 1.3.113

// --- Version history ----------------------------------------------------
// v1.3.113: Alternate background color and Delete stored data, from the old Misc (changelist BX)
// v1.3.111: The language shown before, put back by Cancel
// v0.0.29: Check for updates: Daily, Weekly, Monthly, Never
// v0.0.3: Initial release, adapted from Chrono Rename

class QCheckBox;
class QComboBox;
class QRadioButton;
class QSettings;
class QSlider;

namespace chrono_ip_scanner {

// Settings > General (REQUIREMENTS.md, Part A 5.1).
class GeneralSection : public SettingsSection
{
    Q_OBJECT

public:
    explicit GeneralSection(const SettingsContext& context);

    void load() override;
    void apply() override;
    void showDefaults() override;
    void revert() override;

signals:
    // The favorites, the names and comments, the ranges and the custom services were deleted (Delete stored data).
    void storedDataDeleted();

private:
    void deleteStoredData();
    // The Language list, the language in use first.
    void showLanguages();
    void showTheme(Theme theme);
    void showScale();

    QSettings& m_settings;
    Appearance& m_appearance;
    QComboBox* m_language;
    QRadioButton* m_light;
    QRadioButton* m_dark;
    QRadioButton* m_system;
    QSlider* m_scale;
    QLabel* m_scaleText;
    QComboBox* m_updates;
    QCheckBox* m_alternateRows;
    Theme m_themeBefore = Theme::System;
    int m_scaleBefore = 100;
    QString m_languageBefore;
};

} // namespace chrono_ip_scanner
