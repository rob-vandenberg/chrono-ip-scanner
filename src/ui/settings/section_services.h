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
// section_services.h 1.0.43

// --- Version history ----------------------------------------------------
// v1.0.43: selectService, for a double-click in Settings > Profiles
// v1.0.41: Two columns; the profiles the service is ticked in
// v1.0.35: The services list: a tree of groups and services, an edit part, groups edited in the tree, Export and
//          Import (replaces the ticks of 1.0.32, which go to the profiles)
// v1.0.32: Initial release

class QLabel;
class QListWidget;
class QPushButton;
class QSettings;
class QTreeWidget;
class QTreeWidgetItem;

namespace chrono_ip_scanner {

class ScanSetupDraft;
class ServiceEditor;

// Settings > Services (REQUIREMENTS.md, B10.4): every service the profiles can tick, in groups like folders, and
// services outside any group. The tree on the left; on the right the service chosen in it, with the profiles it is
// ticked in.
class ServicesSection : public SettingsSection
{
    Q_OBJECT

public:
    enum class Import { Add, Replace };

    explicit ServicesSection(const SettingsContext& context);
    void load() override;
    void apply() override;
    // Asks first, then puts back the predefined list.
    void showDefaults() override;
    bool finishEditing() override;
    bool keepsOnCancel() const override { return m_keepOnCancel; }

    // Chooses the service of that key, as a click on it in the tree: an edit not saved yet is asked about first.
    void selectService(const QString& key);
    // What the buttons do; for the tests too.
    void newService();
    bool saveService();
    void deleteService();
    // A predefined group (its key), or a new one (an empty key).
    void addGroup(const QString& key);
    void deleteGroup();
    QString exportTo(const QString& path);
    QString importFrom(const QString& path, Import how);

private:
    enum class Answer { Discard, Save, Stay };
    void buildTree(const QString& selectKey = {});
    void chosen(QTreeWidgetItem* current, QTreeWidgetItem* previous);
    void showChosen();
    // The profiles, ticked as the chosen service is; keepTicks keeps the ticks shown.
    void fillProfiles(bool keepTicks);
    void groupRenamed(QTreeWidgetItem* item);
    void showButtons();
    Answer askAboutEdit();
    void askAddGroup();
    void askExport();
    void askImport();
    QString keyOf(const QTreeWidgetItem* item) const;
    bool isGroup(const QTreeWidgetItem* item) const;

    std::shared_ptr<ScanSetupDraft> m_draft;
    QTreeWidget* m_tree;
    ServiceEditor* m_editor;
    QPushButton* m_addGroup;
    QPushButton* m_deleteGroup;
    QPushButton* m_new;
    QPushButton* m_save;
    QPushButton* m_delete;
    QLabel* m_message;
    QListWidget* m_profiles;
    QTreeWidgetItem* m_newItem = nullptr; // the row of a new service not saved yet
    bool m_dirty = false;                 // the edit part holds changes not saved
    bool m_keepOnCancel = false;
    bool m_building = false;
};

} // namespace chrono_ip_scanner
