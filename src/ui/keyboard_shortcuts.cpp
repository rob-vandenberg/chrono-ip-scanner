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

#include "keyboard_shortcuts.h"

#include <QCoreApplication>
#include <QSettings>

// --- Version ------------------------------------------------------------
// keyboard_shortcuts.cpp 1.5.141

// --- Version history ----------------------------------------------------
// v1.5.141: Ctrl+B shows and hides the Details pane (changelist CY)
// v1.3.109: Every shown text translatable, in one sentence with %1 where it was joined, counts with %n (changelist BT)
// v1.2.108: Initial release: every action can have keys, several each (changelist BS, D-018)

namespace chrono_ip_scanner {

namespace {

const QString group = QStringLiteral("shortcuts");

QList<QKeySequence> listOf(std::initializer_list<QKeyCombination> combinations)
{
    QList<QKeySequence> result;
    for (const QKeyCombination combination : combinations) {
        result.append(QKeySequence(combination));
    }
    return result;
}

} // namespace

const QList<ShortcutAction>& shortcutActions()
{
    static const char* const file = QT_TRANSLATE_NOOP("KeyboardShortcuts", "File");
    static const char* const view = QT_TRANSLATE_NOOP("KeyboardShortcuts", "View");
    static const char* const settings = QT_TRANSLATE_NOOP("KeyboardShortcuts", "Settings");
    static const char* const help = QT_TRANSLATE_NOOP("KeyboardShortcuts", "Help");
    static const char* const toolbar = QT_TRANSLATE_NOOP("KeyboardShortcuts", "Toolbar");
    static const char* const rightClick = QT_TRANSLATE_NOOP("KeyboardShortcuts", "Right-click menu");
    static const char* const tools = QT_TRANSLATE_NOOP("KeyboardShortcuts", "Tools");
    static const char* const copy = QT_TRANSLATE_NOOP("KeyboardShortcuts", "Copy");
    static const char* const advanced = QT_TRANSLATE_NOOP("KeyboardShortcuts", "Advanced");
    // The defaults are the keys of REQUIREMENTS.md B3; Num + and Num - are the keys of the number pad.
    static const QList<ShortcutAction> actions = {
        {QStringLiteral("scan_from_file"), file, "",
         QT_TRANSLATE_NOOP("chrono_ip_scanner::MainWindow", "Scan from file..."), {}},
        {QStringLiteral("load_favorites"), file, "",
         QT_TRANSLATE_NOOP("chrono_ip_scanner::MainWindow", "Load favorites..."), {}},
        {QStringLiteral("save_as"), file, "",
         QT_TRANSLATE_NOOP("chrono_ip_scanner::MainWindow", "Save as..."), listOf({Qt::CTRL | Qt::Key_S})},
        {QStringLiteral("print_preview"), file, "",
         QT_TRANSLATE_NOOP("chrono_ip_scanner::MainWindow", "Print preview..."), {}},
        {QStringLiteral("print"), file, "",
         QT_TRANSLATE_NOOP("chrono_ip_scanner::MainWindow", "Print..."), listOf({Qt::CTRL | Qt::Key_P})},
        {QStringLiteral("exit"), file, "",
         QT_TRANSLATE_NOOP("chrono_ip_scanner::MainWindow", "Exit"), listOf({Qt::CTRL | Qt::Key_F4})},
        {QStringLiteral("expand_all"), view, "", QT_TRANSLATE_NOOP("chrono_ip_scanner::MainWindow", "Expand all"),
         listOf({Qt::ControlModifier | Qt::KeypadModifier | Qt::Key_Plus})},
        {QStringLiteral("collapse_all"), view, "", QT_TRANSLATE_NOOP("chrono_ip_scanner::MainWindow", "Collapse all"),
         listOf({Qt::ControlModifier | Qt::KeypadModifier | Qt::Key_Minus})},
        {QStringLiteral("show_alive"), view, "", QT_TRANSLATE_NOOP("chrono_ip_scanner::MainWindow", "Show alive"),
         listOf({Qt::CTRL | Qt::SHIFT | Qt::Key_A})},
        {QStringLiteral("only_listening"), view, "",
         QT_TRANSLATE_NOOP("chrono_ip_scanner::MainWindow", "Only listening"),
         listOf({Qt::CTRL | Qt::SHIFT | Qt::Key_L})},
        {QStringLiteral("only_recognized"), view, "",
         QT_TRANSLATE_NOOP("chrono_ip_scanner::MainWindow", "Only recognized"),
         listOf({Qt::CTRL | Qt::SHIFT | Qt::Key_R})},
        {QStringLiteral("only_unrecognized"), view, "",
         QT_TRANSLATE_NOOP("chrono_ip_scanner::MainWindow", "Only unrecognized"),
         listOf({Qt::CTRL | Qt::SHIFT | Qt::Key_U})},
        {QStringLiteral("only_silent"), view, "", QT_TRANSLATE_NOOP("chrono_ip_scanner::MainWindow", "Only silent"),
         listOf({Qt::CTRL | Qt::SHIFT | Qt::Key_S})},
        {QStringLiteral("show_dead"), view, "", QT_TRANSLATE_NOOP("chrono_ip_scanner::MainWindow", "Show dead"),
         listOf({Qt::CTRL | Qt::SHIFT | Qt::Key_D})},
        {QStringLiteral("show_unknown"), view, "", QT_TRANSLATE_NOOP("chrono_ip_scanner::MainWindow", "Show unknown"),
         listOf({Qt::ALT | Qt::SHIFT | Qt::Key_U})},
        {QStringLiteral("show_misc_toolbar"), view, "",
         QT_TRANSLATE_NOOP("chrono_ip_scanner::MainWindow", "Show miscellaneous toolbar"), {}},
        {QStringLiteral("show_action_toolbar"), view, "",
         QT_TRANSLATE_NOOP("chrono_ip_scanner::MainWindow", "Show action toolbar"), {}},
        {QStringLiteral("lock_toolbars"), view, "",
         QT_TRANSLATE_NOOP("chrono_ip_scanner::MainWindow", "Lock toolbars"), {}},
        {QStringLiteral("fit_columns"), view, "",
         QT_TRANSLATE_NOOP("chrono_ip_scanner::MainWindow", "Fit columns"), {}},
        {QStringLiteral("show_details"), view, "",
         QT_TRANSLATE_NOOP("chrono_ip_scanner::MainWindow", "Show the Details pane"),
         listOf({Qt::CTRL | Qt::Key_B})}, // the owner, changelist CY
        {QStringLiteral("options"), settings, "", QT_TRANSLATE_NOOP("chrono_ip_scanner::MainWindow", "Options..."), {}},
        {QStringLiteral("support_page"), help, "",
         QT_TRANSLATE_NOOP("chrono_ip_scanner::MainWindow", "Open the support page"), {}},
        {QStringLiteral("keyboard_shortcuts"), help, "",
         QT_TRANSLATE_NOOP("chrono_ip_scanner::MainWindow", "Keyboard shortcuts..."), {}},
        {QStringLiteral("about"), help, "",
         QT_TRANSLATE_NOOP("chrono_ip_scanner::MainWindow", "About..."), listOf({QKeyCombination(Qt::Key_F1)})},
        {QStringLiteral("scan"), toolbar, "", QT_TRANSLATE_NOOP("chrono_ip_scanner::MainWindow", "Scan"), {}},
        {QStringLiteral("pause"), toolbar, "", QT_TRANSLATE_NOOP("chrono_ip_scanner::MainWindow", "Pause"), {}},
        {QStringLiteral("subnet_this"), toolbar, "", QT_TRANSLATE_NOOP("chrono_ip_scanner::MainWindow", "IP"), {}},
        {QStringLiteral("subnet_class_c"), toolbar, "", QT_TRANSLATE_NOOP("chrono_ip_scanner::MainWindow", "C"), {}},
        {QStringLiteral("explore"), rightClick, "", QT_TRANSLATE_NOOP("chrono_ip_scanner::MainWindow", "Explore"), {}},
        {QStringLiteral("ping"), rightClick, tools, QT_TRANSLATE_NOOP("chrono_ip_scanner::MainWindow", "Ping"), {}},
        {QStringLiteral("tracert"), rightClick, tools,
         QT_TRANSLATE_NOOP("chrono_ip_scanner::MainWindow", "Tracert"), {}},
        {QStringLiteral("telnet"), rightClick, tools, QT_TRANSLATE_NOOP("chrono_ip_scanner::MainWindow", "Telnet"), {}},
        {QStringLiteral("ssh"), rightClick, tools, QT_TRANSLATE_NOOP("chrono_ip_scanner::MainWindow", "SSH"), {}},
        {QStringLiteral("http"), rightClick, tools, QT_TRANSLATE_NOOP("chrono_ip_scanner::MainWindow", "HTTP"), {}},
        {QStringLiteral("https"), rightClick, tools, QT_TRANSLATE_NOOP("chrono_ip_scanner::MainWindow", "HTTPS"), {}},
        {QStringLiteral("ftp"), rightClick, tools, QT_TRANSLATE_NOOP("chrono_ip_scanner::MainWindow", "FTP"), {}},
        {QStringLiteral("rdp"), rightClick, tools, QT_TRANSLATE_NOOP("chrono_ip_scanner::MainWindow", "RDP"), {}},
        {QStringLiteral("wake_on_lan"), rightClick, tools,
         QT_TRANSLATE_NOOP("chrono_ip_scanner::MainWindow", "Wake-On-LAN"), {}},
        {QStringLiteral("copy_all"), rightClick, copy, QT_TRANSLATE_NOOP("chrono_ip_scanner::MainWindow", "All"), {}},
        {QStringLiteral("copy_shares"), rightClick, copy,
         QT_TRANSLATE_NOOP("chrono_ip_scanner::MainWindow", "Shared folders"), {}},
        {QStringLiteral("copy_name"), rightClick, copy, QT_TRANSLATE_NOOP("chrono_ip_scanner::MainWindow", "Name"), {}},
        {QStringLiteral("copy_ip"), rightClick, copy, QT_TRANSLATE_NOOP("chrono_ip_scanner::MainWindow", "IP"), {}},
        {QStringLiteral("copy_group"), rightClick, copy,
         QT_TRANSLATE_NOOP("chrono_ip_scanner::MainWindow", "NetBIOS group"), {}},
        {QStringLiteral("copy_manufacturer"), rightClick, copy,
         QT_TRANSLATE_NOOP("chrono_ip_scanner::MainWindow", "Manufacturer"), {}},
        {QStringLiteral("copy_mac"), rightClick, copy,
         QT_TRANSLATE_NOOP("chrono_ip_scanner::MainWindow", "MAC address"), {}},
        {QStringLiteral("rescan"), rightClick, "", QT_TRANSLATE_NOOP("chrono_ip_scanner::MainWindow", "Rescan"), {}},
        {QStringLiteral("save_selected"), rightClick, "",
         QT_TRANSLATE_NOOP("chrono_ip_scanner::MainWindow", "Save as..."), {}},
        {QStringLiteral("add_to_favorites"), rightClick, "",
         QT_TRANSLATE_NOOP("chrono_ip_scanner::MainWindow", "Add to favorites"), {}},
        {QStringLiteral("delete_favorite"), rightClick, "",
         QT_TRANSLATE_NOOP("chrono_ip_scanner::MainWindow", "Delete"), {}},
        {QStringLiteral("rename"), rightClick, "", QT_TRANSLATE_NOOP("chrono_ip_scanner::MainWindow", "Rename"), {}},
        {QStringLiteral("edit_comment"), rightClick, "",
         QT_TRANSLATE_NOOP("chrono_ip_scanner::MainWindow", "Edit comment"), {}},
        {QStringLiteral("shut_down"), rightClick, advanced,
         QT_TRANSLATE_NOOP("chrono_ip_scanner::MainWindow", "Shut down..."), {}},
        {QStringLiteral("abort_shut_down"), rightClick, advanced,
         QT_TRANSLATE_NOOP("chrono_ip_scanner::MainWindow", "Abort shut down"), {}},
    };
    return actions;
}

const ShortcutAction* shortcutAction(const QString& id)
{
    for (const ShortcutAction& action : shortcutActions()) {
        if (action.id == id) {
            return &action;
        }
    }
    return nullptr;
}

KeysNow defaultKeys()
{
    KeysNow result;
    for (const ShortcutAction& action : shortcutActions()) {
        result.append({action.id, action.defaults});
    }
    return result;
}

KeysNow storedKeys(const QSettings& settings)
{
    KeysNow result;
    for (const ShortcutAction& action : shortcutActions()) {
        const QString key = group + QLatin1Char('/') + action.id;
        result.append({action.id, settings.contains(key) ? keysFromWritten(settings.value(key).toStringList())
                                                         : action.defaults});
    }
    return result;
}

void storeKeys(QSettings& settings, const KeysNow& keys)
{
    for (const ActionKeys& one : keys) {
        const ShortcutAction* action = shortcutAction(one.id);
        if (action == nullptr) {
            continue;
        }
        const QString key = group + QLatin1Char('/') + one.id;
        if (one.keys == action->defaults) {
            settings.remove(key);
        } else {
            // No keys at all is written as an empty text: an empty list would be read back as no setting.
            const QStringList written = keysWritten(one.keys);
            settings.setValue(key, written.isEmpty() ? QVariant(QString()) : QVariant(written));
        }
    }
}

QList<QKeySequence> keysOf(const KeysNow& keys, const QString& id)
{
    for (const ActionKeys& one : keys) {
        if (one.id == id) {
            return one.keys;
        }
    }
    return {};
}

QString actionWithKey(const KeysNow& keys, const QKeySequence& key, const QString& exceptThisOne)
{
    if (key.isEmpty()) {
        return {};
    }
    for (const ActionKeys& one : keys) {
        if (one.id != exceptThisOne && one.keys.contains(key)) {
            return one.id;
        }
    }
    return {};
}

QStringList keysWritten(const QList<QKeySequence>& keys)
{
    QStringList written;
    for (const QKeySequence& key : keys) {
        const QString one = key.toString(QKeySequence::PortableText);
        if (!one.isEmpty()) {
            written.append(one);
        }
    }
    return written;
}

QList<QKeySequence> keysFromWritten(const QStringList& written)
{
    QList<QKeySequence> result;
    for (const QString& one : written) {
        const QKeySequence key(one.trimmed(), QKeySequence::PortableText);
        if (!key.isEmpty() && !result.contains(key)) {
            result.append(key);
        }
    }
    return result;
}

QKeySequence pressedKey(Qt::KeyboardModifiers held, int key)
{
    Qt::KeyboardModifiers modifiers =
        held & (Qt::ShiftModifier | Qt::ControlModifier | Qt::AltModifier | Qt::MetaModifier | Qt::KeypadModifier);
    int which = key;
    if (which == Qt::Key_Equal && (modifiers & Qt::ShiftModifier)) {
        which = Qt::Key_Plus;
    } else if (which == Qt::Key_Underscore) {
        which = Qt::Key_Minus;
    }
    if (which == Qt::Key_Plus || which == Qt::Key_Minus) {
        modifiers &= ~Qt::ShiftModifier;
    }
    return QKeySequence(QKeyCombination(modifiers, Qt::Key(which)));
}

} // namespace chrono_ip_scanner
