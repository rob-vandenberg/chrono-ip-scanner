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

#include "fixed_dialog.h"
#include "keyboard_shortcuts.h"
#include "settings/settings_section.h"

#include <QKeySequence>

// --- Version ------------------------------------------------------------
// section_shortcuts.h 1.5.148

// --- Version history ----------------------------------------------------
// v1.5.148: CatchKeyDialog is a FixedDialog (changelist DF)
// v1.2.108: Initial release: Settings > Keyboard shortcuts, as Chrono Viewer's page (changelist BS, D-018)

class QGridLayout;
class QScrollArea;
class QSettings;

namespace chrono_ip_scanner {

// The box that catches a key: a key is given by pressing it. It takes the next key pressed; Escape cancels it and is
// never caught, as in Chrono Viewer. Its Cancel button never takes the keyboard, so Space and Enter are caught too.
// A dialog box: a fixed size that scales, close only, centred, the spacing standard (application-requirements.md, 2.5).
class CatchKeyDialog : public FixedDialog
{
    Q_OBJECT

public:
    CatchKeyDialog(const QString& actionWords, QWidget* parent);
    // The key pressed, or nothing when the box was cancelled.
    QKeySequence key() const { return m_key; }

protected:
    void keyPressEvent(QKeyEvent* event) override;

private:
    QKeySequence m_key;
};

// Settings > Keyboard shortcuts (REQUIREMENTS.md, B10.7): every action under its heading, its keys each on a line of
// its own with a x to take it away, and a + to add one. Nothing is saved before OK or Apply.
class ShortcutsSection : public SettingsSection
{
    Q_OBJECT

public:
    explicit ShortcutsSection(const SettingsContext& context);
    void load() override;
    void apply() override;
    void showDefaults() override;
    bool hasChanges() const override;

    // The keys the section shows now.
    const KeysNow& keys() const { return m_keys; }
    // + of an action: catches a key and gives it to the action; a key another action has is asked first.
    void addKey(const QString& id);
    // x of one key of an action.
    void removeKey(const QString& id, const QKeySequence& key);

private:
    void showRows();
    // A key another action has: OK takes that one key from it, which keeps its other keys; Cancel changes nothing.
    bool mayTake(const QString& id, const QKeySequence& key);
    QString wordsOf(const QString& id) const;
    // Its heading, sub-heading and words, as the question about a key in use names it.
    QString placeOf(const QString& id) const;
    void setKeys(const QString& id, const QList<QKeySequence>& keys);

    QSettings& m_settings;
    KeysNow m_keys;
    KeysNow m_loaded;
    QScrollArea* m_scroll;
};

} // namespace chrono_ip_scanner
