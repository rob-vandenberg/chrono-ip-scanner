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

#include <memory>

// --- Version ------------------------------------------------------------
// section_profiles.h 1.0.37

// --- Version history ----------------------------------------------------
// v1.0.37: Initial release

class QComboBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QSettings;
class QTreeWidget;
class QTreeWidgetItem;

namespace chrono_ip_scanner {

class ScanSetupDraft;

// Settings > Profiles (REQUIREMENTS.md, B10.3): a profile is a set of ticks, the Windows resources and the services
// of Settings > Services, under a name. The main window picks one for every scan.
class ProfilesSection : public SettingsSection
{
    Q_OBJECT

public:
    explicit ProfilesSection(const SettingsContext& context);
    void load() override;
    void apply() override;
    // Default gets the reference program's ticks again.
    void showDefaults() override;

    // The profile shown; for the tests too.
    void showProfile(const QString& key);
    QString shownProfile() const;
    // A copy of the shown profile's ticks under the name; returns why not (an empty or taken name), or nothing.
    QString addProfile(const QString& name);
    QString renameProfile(const QString& name);
    void deleteProfile();

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    void fillChoice(const QString& select);
    void buildTree();
    void ticked();
    void search(const QString& text);
    void showButtons();
    QString nameProblem(const QString& name, const QString& except) const;

    std::shared_ptr<ScanSetupDraft> m_draft;
    QSettings& m_settings;
    QComboBox* m_choice;
    QPushButton* m_new;
    QPushButton* m_rename;
    QPushButton* m_delete;
    QLineEdit* m_search;
    QTreeWidget* m_tree;
    QLabel* m_note;
    bool m_building = false;
    bool m_tickChanged = false; // the click that is ending changed a tick
};

} // namespace chrono_ip_scanner
