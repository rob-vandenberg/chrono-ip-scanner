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

#include <QKeySequence>
#include <QList>
#include <QString>

// --- Version ------------------------------------------------------------
// keyboard_shortcuts.h 1.3.109

// --- Version history ----------------------------------------------------
// v1.3.109: Every shown text translatable, in one sentence with %1 where it was joined, counts with %n (changelist BT)
// v1.2.108: Initial release: every action can have keys, several each (changelist BS, D-018)

class QSettings;

namespace chrono_ip_scanner {

// One action that can have keys (Settings > Keyboard shortcuts, B10.7): the name its keys are kept under in the
// settings, the heading it stands under on the page, its menu words, and the keys it has when nobody changed them.
struct ShortcutAction
{
    QString id;
    const char* heading;    // QT_TRANSLATE_NOOP("KeyboardShortcuts", ...)
    const char* subheading; // under the heading, or empty
    const char* words;      // QT_TRANSLATE_NOOP("chrono_ip_scanner::MainWindow", ...): its menu item's words, in the
                            // menus' own context, so one translation serves both
    QList<QKeySequence> defaults;
};

// Every action, in the order of the page: File, View, Settings, Help, Toolbar, Right-click menu (with Tools, Copy and
// Advanced). The one place that says which actions there are (the owner, 5 December 2026).
const QList<ShortcutAction>& shortcutActions();

// The action of that name, or nullptr.
const ShortcutAction* shortcutAction(const QString& id);

// Every action's keys, in the order of shortcutActions(). An action without keys has none, which is allowed.
struct ActionKeys
{
    QString id;
    QList<QKeySequence> keys;
};
using KeysNow = QList<ActionKeys>;

// The keys of every action when nobody changed them: what Restore Defaults puts back.
KeysNow defaultKeys();

// The keys as the settings hold them; an action the settings say nothing of has its default keys.
KeysNow storedKeys(const QSettings& settings);

// Writes the keys; an action whose keys are its defaults is left out, so a later version's defaults reach it.
void storeKeys(QSettings& settings, const KeysNow& keys);

// The keys of one action in such a list.
QList<QKeySequence> keysOf(const KeysNow& keys, const QString& id);

// The action that already has this key, other than exceptThisOne, or an empty string.
QString actionWithKey(const KeysNow& keys, const QKeySequence& key, const QString& exceptThisOne = {});

// The keys written as text that is the same on every machine, and read back; what is no key is left out.
QStringList keysWritten(const QList<QKeySequence>& keys);
QList<QKeySequence> keysFromWritten(const QStringList& written);

// The key just pressed, as the table holds it: Shift is left out where it is how the key is typed at all (a plus is
// a plus on every keyboard), and the Equal and Underscore keys are the Plus and Minus they give with Shift, so a key
// pressed is the same key as the one the table names, and a clash with it is seen.
QKeySequence pressedKey(Qt::KeyboardModifiers held, int key);

} // namespace chrono_ip_scanner
