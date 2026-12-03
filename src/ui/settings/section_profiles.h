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

#include <QHash>
#include <QPoint>
#include <QSet>
#include <QTimer>

#include <memory>

// --- Version ------------------------------------------------------------
// section_profiles.h 1.2.88

// --- Version history ----------------------------------------------------
// v1.2.88: "Profile:" as text, with New, Rename and Delete as icon buttons after the dropdown
// v1.2.83: showConversationIcon: the Conversation column
// v1.1.72: chosenGroups; chosenServices holds the Windows resources' rows too
// v1.1.70: tickChosen and tickableChosen; no m_tickChanged
// v1.0.59: Each column keeps its share of the list, remembered once dragged
// v1.0.58: The strip in the window's margin: show and hide place it, the page it scrolls in
// v1.0.53: The closed pane's strip
// v1.0.51: hasChanges
// v1.0.50: The info pane
// v1.0.49: Several rows, the right-click menu, keys, drag and drop
// v1.0.47: Profiles, Services: the services' New, Edit and Delete; serviceOpened gone
// v1.0.46: Hide unused in the header
// v1.0.43: Expand/Collapse in the header, groups remembered, columns the list's width, serviceOpened
// v1.0.42: Columns, sorting, Expand all and Collapse all
// v1.0.41: A "–" box goes On, Off and back to its own ticks; Load profile and Save profile
// v1.0.37: Initial release

class QAction;
class QComboBox;
class QKeyEvent;
class QLabel;
class QMenu;
class QLineEdit;
class QPushButton;
class QScrollArea;
class QSettings;
class QSplitter;
class QToolButton;
class QTreeWidget;
class QTreeWidgetItem;

namespace chrono_ip_scanner {

class ScanSetupDraft;
class ClosedPaneStrip;
class ServiceActions;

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
    // The services and profiles differ from those stored; the search, the chosen rows and the pane are no settings.
    bool hasChanges() const override;

    // The profile shown; for the tests too.
    void showProfile(const QString& key);
    QString shownProfile() const;
    // A copy of the shown profile's ticks under the name; returns why not (an empty or taken name), or nothing.
    QString addProfile(const QString& name);
    QString renameProfile(const QString& name);
    void deleteProfile();
    // A click on a group's tick box: On, Off, and back to the ticks it had if it had some.
    void tickGroup(QTreeWidgetItem* group);
    // Select and Deselect: every chosen row ticked or not, a chosen group's rows too.
    void tickChosen(bool on);
    // Save profile... and Load profile...; they return why not, or nothing. Load asks before it replaces a profile
    // of the same name.
    QString saveProfileTo(const QString& path);
    QString loadProfileFrom(const QString& path);

    // Edit... and Delete below the grid: the chosen service or group; for the tests too.
    void editChosen();
    void deleteChosen();
    ServiceActions* serviceActions() const { return m_actions; }

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;
    void changeEvent(QEvent* event) override;
    void showEvent(QShowEvent* event) override;
    void hideEvent(QHideEvent* event) override;

private:
    void connectList();
    void showMoreLarge();
    void askNewProfile();
    void askRenameProfile();
    void askSaveProfile();
    void askLoadProfile();
    QString chosenKey() const;
    bool chosenIsGroup() const;
    QString chosenGroup() const;
    void chooseRow(const QString& key, bool reveal);
    // The chosen rows that are no group: services, and Windows resources ("#" and their key).
    QStringList chosenServices() const;
    QStringList chosenGroups() const;
    // The chosen rows that have a tick, the rows of a chosen group in its place, the Windows resources too.
    QList<QTreeWidgetItem*> tickableChosen() const;
    void showRowMenu(const QPoint& at);
    QString groupAt(const QPoint& at) const;
    bool keyPressed(QKeyEvent* key);
    bool dragged(QObject* watched, QEvent* event);
    // The info pane: what is chosen, shown, never changed.
    void showDetails();
    void showPane(bool open);
    int paneWidth() const;
    void placeStrip();
    void fillChoice(const QString& select);
    void buildTree();
    void ticked();
    // Shows what matches the search and, while Hide unused is pushed in, only what has a tick.
    void search(const QString& text);
    void showButtons();
    QString nameProblem(const QString& name, const QString& except) const;
    void forgetCycle();
    // Expand/Collapse: every group shown open, or all closed when they are all open already.
    void toggleGroups();
    void rememberGroup(QTreeWidgetItem* item, bool open);
    void showRememberedGroups();
    void openServiceAt(const QPoint& at);
    void shadeGroups();
    void showIcons();
    // The chat icon in a row's Conversation cell when its conversation is active; none otherwise.
    void showConversationIcon(QTreeWidgetItem* item) const;
    // The columns by their shares of the list: the stored ones, else as wide as their values with Name the rest.
    // Only a drag of a column edge changes the shares (and stores them); a new width or scale only follows them.
    void fitColumns();
    void setColumns(const int (&widths)[4]);
    void spreadColumns(int column, int oldWidth, int newWidth);
    void showShares();
    void takeShares(const int (&widths)[4]);
    void readShares();

    std::shared_ptr<ScanSetupDraft> m_draft;
    QSettings& m_settings;
    QComboBox* m_choice;
    QToolButton* m_newProfile;
    QToolButton* m_renameProfile;
    QToolButton* m_deleteProfile;
    QToolButton* m_more;
    QLineEdit* m_search;
    QPushButton* m_newButton;
    QPushButton* m_edit;
    QPushButton* m_remove;
    QTreeWidget* m_tree;
    QToolButton* m_toggle = nullptr;
    QScrollArea* m_area = nullptr; // the page the section scrolls in, once it is in the window
    QToolButton* m_hideUnused = nullptr; // pushed in: the services without a tick are hidden
    QLabel* m_note;
    QLabel* m_message; // after an export or an import
    ServiceActions* m_actions;
    QPoint m_dragFrom{-1, -1}; // where a drag of chosen services may start
    int m_dragScroll = 0;      // -1 up, 1 down, 0 still: a drag near an edge of the list
    QTimer m_dragScrollTimer;
    QToolButton* m_info = nullptr;
    QLabel* m_details = nullptr;
    QSplitter* m_split = nullptr;
    QWidget* m_pane = nullptr;
    ClosedPaneStrip* m_strip = nullptr;
    QMenu* m_moreMenu = nullptr;
    bool m_paneShown = false; // opened or closed as it was left, once the list had its width
    bool m_building = false;
    bool m_columnsFitted = false;
    bool m_fitting = false;
    int m_room = 0;               // the list's width the columns fill
    double m_shares[4] = {};      // each column's part of the list, together 1; all 0 before the first fit
    bool m_searching = false;     // groups opened or closed by the program, not the person
    QSet<QString> m_closedGroups; // remembered in the settings file
    QString m_cycleGroup;       // the group whose own ticks are kept while it is clicked round
    QHash<QString, Qt::CheckState> m_cycleTicks;
};

} // namespace chrono_ip_scanner
