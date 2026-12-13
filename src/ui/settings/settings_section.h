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

#include <QHash>
#include <QVariant>
#include <QWidget>

#include <functional>

// --- Version ------------------------------------------------------------
// settings_section.h 1.5.148

// --- Version history ----------------------------------------------------
// v1.5.148: addGroup (changelist DF)
// v1.5.131: addHeading starts a framed group, addSeparator ends it (changelist CO)
// v1.2.96: changed() and watchFields(), so Apply follows every change
// v1.0.51: hasChanges, for Esc
// v1.0.35: finishEditing and keepsOnCancel, for an edit not saved yet
// v0.0.3: Initial release, adapted from Chrono Rename

class QLabel;
class QSettings;
class QVBoxLayout;

namespace chrono_ip_scanner {

class Appearance;
class Updater;

// What the sections of the settings window work on.
struct SettingsContext
{
    QSettings& settings;
    Appearance& appearance;
    // Check Now on General asks it; none in tests that need no check.
    Updater* updater = nullptr;
};

// The content of one section of the settings window. Its constructor builds
// the fields; nothing is kept before apply().
class SettingsSection : public QWidget
{
    Q_OBJECT

public:
    explicit SettingsSection(QWidget* parent = nullptr);

    // Shows the settings as they are.
    virtual void load() = 0;
    // OK was pressed.
    virtual void apply() = 0;
    // Shows the standard settings; apply() keeps them.
    virtual void showDefaults() = 0;
    // Cancel: takes back what was already shown outside the window.
    virtual void revert() {}
    // OK, Cancel or closing while something is edited and not saved yet (Settings > Services): the section asks
    // what to do with it. False: the person chose to stay in the window.
    virtual bool finishEditing() { return true; }
    // After finishEditing saved the edit on Cancel or closing, the window keeps every change, as OK does.
    virtual bool keepsOnCancel() const { return false; }
    // Whether the person changed something since load(): every field compared with how it was then. A section
    // whose fields are no settings says it itself.
    virtual bool hasChanges() const;
    // The fields as load() left them, for hasChanges().
    void rememberFields();
    // Emits changed() whenever one of the section's fields changes.
    void watchFields();

signals:
    // Something shown in the section changed; hasChanges() says whether it differs from what is saved.
    void changed();

protected:
    // The rows stand under each other in it, with the room below them: inside the frame of the group addHeading
    // started, until addSeparator ends that group.
    QVBoxLayout* rows() const { return m_rows; }
    // Starts a group: its heading, and a frame that holds the rows added after it.
    QLabel* addHeading(const QString& text);
    // Ends the group of the last heading; without one, a line between the rows.
    void addSeparator();
    // The rows take all of the height; one of them must be able to grow.
    void fillHeight();
    // Indented under the row before it.
    void addIndented(QWidget* widget);

private:
    QHash<const QWidget*, QVariant> fieldValues() const;

    QVBoxLayout* m_page;  // the groups, under each other
    QVBoxLayout* m_rows;  // where the rows go now: the frame of the last group, or the page
    int m_groups = 0;
    QHash<const QWidget*, QVariant> m_loaded;
};

// A group of a page in a column of its own (application-requirements.md, section 4): `heading` in the normal font, 6
// pixels, then a frame as wide as the column; 18 pixels above it unless it is the first. Gives the frame's layout, in
// which the group's rows stand.
QVBoxLayout* addGroup(QVBoxLayout* column, QLabel* heading, bool first);

} // namespace chrono_ip_scanner
