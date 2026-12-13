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

#include "app_setup.h"
#include "c_message_box.h"
#include "keyboard_shortcuts.h"
#include "main_window.h"
#include "settings/appearance.h"
#include "settings/section_shortcuts.h"
#include "settings/settings_section_registry.h"
#include "settings/settings_window.h"
#include "settings/program_scale.h"

#include <QAbstractButton>
#include <QFrame>
#include <QApplication>
#include <QPushButton>
#include <QSettings>
#include <QTemporaryDir>
#include <QTimer>
#include <QToolButton>
#include <QLabel>
#include <QtTest>

#include <functional>
#include <memory>

// --- Version ------------------------------------------------------------
// test_keyboard_shortcuts.cpp 1.5.148

// --- Version history ----------------------------------------------------
// v1.5.148: The key box a fixed dialog box; every heading a group in a frame (changelist DF)
// v1.5.142: The boxes are CMessageBoxes (changelist CZ)
// v1.5.136: 24 pixels between a key and its × (changelist CT)
// v1.2.108: Initial release: the table of keys and Settings > Keyboard shortcuts (changelist BS)

using namespace chrono_ip_scanner;

namespace {

// Does this with the box that opens next, once it is open.
void whenOpen(const std::function<void(QWidget*)>& handle)
{
    QTimer::singleShot(0, qApp, [handle] {
        QWidget* box = QApplication::activeModalWidget();
        if (box == nullptr) {
            whenOpen(handle);
            return;
        }
        handle(box);
    });
}

void pressInTheNextBox(QKeyCombination key)
{
    whenOpen([key](QWidget* box) { QTest::keyClick(box, key.key(), key.keyboardModifiers()); });
}

void answerTheNextQuestion(CMessageBox::StandardButton answer)
{
    whenOpen([answer](QWidget* box) {
        auto* asking = qobject_cast<CMessageBox*>(box);
        QVERIFY(asking != nullptr);
        QCOMPARE(asking->objectName(), QStringLiteral("key-already-assigned"));
        // Each action named with its place: some words stand under two headings.
        QVERIFY2(asking->informativeText().contains(QStringLiteral("\"File > Save as...\"")),
                 qPrintable(asking->informativeText()));
        asking->button(answer)->click();
    });
}

} // namespace

class TestKeyboardShortcuts : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase() { setUpApplication(); }
    void init();
    void cleanup();
    void the_keys_are_written_and_read_back_unchanged();
    void the_defaults_are_the_keys_of_the_menus();
    void every_action_of_the_table_is_an_action_with_its_words();
    void a_key_in_use_is_found();
    void plus_adds_a_key_and_x_takes_it_away();
    void a_key_stands_24_pixels_before_its_x();
    void escape_cancels_the_key_box();
    void the_key_box_is_a_dialog_box_of_a_fixed_size();
    void every_heading_is_a_group_in_a_frame();
    void a_key_in_use_moves_after_ok_and_stays_after_cancel();
    void restore_defaults_puts_the_keys_back();
    void ok_puts_the_keys_on_the_actions_and_the_menu_shows_the_first();
    void help_keyboard_shortcuts_opens_the_page();

private:
    ShortcutsSection* section(SettingsWindow& window) const;

    std::unique_ptr<QTemporaryDir> m_folder;
    std::unique_ptr<QSettings> m_settings;
    std::unique_ptr<Appearance> m_appearance;
};

void TestKeyboardShortcuts::init()
{
    m_folder = std::make_unique<QTemporaryDir>();
    m_settings = std::make_unique<QSettings>(m_folder->filePath(QStringLiteral("test.conf")), QSettings::IniFormat);
    m_appearance = std::make_unique<Appearance>(*m_settings);
}

void TestKeyboardShortcuts::cleanup()
{
    m_appearance.reset();
    m_settings.reset();
    m_folder.reset();
}

ShortcutsSection* TestKeyboardShortcuts::section(SettingsWindow& window) const
{
    return qobject_cast<ShortcutsSection*>(window.section(settings_sections::shortcuts));
}

void TestKeyboardShortcuts::the_keys_are_written_and_read_back_unchanged()
{
    const QList<QKeySequence> keys = {QKeySequence(Qt::CTRL | Qt::Key_S),
                                      QKeySequence(QKeyCombination(Qt::ControlModifier | Qt::KeypadModifier, Qt::Key_Plus)),
                                      QKeySequence(Qt::Key_F1), QKeySequence(Qt::CTRL | Qt::Key_Comma),
                                      QKeySequence(Qt::Key_Plus)};
    QCOMPARE(keysFromWritten(keysWritten(keys)), keys);

    // Through the settings file: several keys, no key at all, and an action left at its defaults.
    KeysNow changed = defaultKeys();
    for (ActionKeys& one : changed) {
        if (one.id == QLatin1String("ping")) {
            one.keys = keys;
        } else if (one.id == QLatin1String("save_as")) {
            one.keys.clear();
        }
    }
    storeKeys(*m_settings, changed);
    m_settings->sync();
    QSettings again(m_settings->fileName(), QSettings::IniFormat);
    const KeysNow read = storedKeys(again);
    QCOMPARE(keysOf(read, QStringLiteral("ping")), keys);
    QVERIFY(keysOf(read, QStringLiteral("save_as")).isEmpty());
    QCOMPARE(keysOf(read, QStringLiteral("print")), QList<QKeySequence>({QKeySequence(Qt::CTRL | Qt::Key_P)}));
    // An action at its defaults is not written, so a later version's defaults reach it.
    QVERIFY(!again.contains(QStringLiteral("shortcuts/print")));
}

void TestKeyboardShortcuts::the_defaults_are_the_keys_of_the_menus()
{
    const KeysNow keys = defaultKeys();
    const auto one = [&keys](const char* id) { return keysOf(keys, QLatin1String(id)); };
    QCOMPARE(one("save_as"), QList<QKeySequence>({QKeySequence(Qt::CTRL | Qt::Key_S)}));
    QCOMPARE(one("print"), QList<QKeySequence>({QKeySequence(Qt::CTRL | Qt::Key_P)}));
    QCOMPARE(one("exit"), QList<QKeySequence>({QKeySequence(Qt::CTRL | Qt::Key_F4)}));
    QCOMPARE(one("expand_all"),
             QList<QKeySequence>({QKeySequence(QKeyCombination(Qt::ControlModifier | Qt::KeypadModifier, Qt::Key_Plus))}));
    QCOMPARE(one("show_unknown"), QList<QKeySequence>({QKeySequence(Qt::ALT | Qt::SHIFT | Qt::Key_U)}));
    QCOMPARE(one("about"), QList<QKeySequence>({QKeySequence(Qt::Key_F1)}));
    QVERIFY(one("ping").isEmpty());
}

void TestKeyboardShortcuts::every_action_of_the_table_is_an_action_with_its_words()
{
    MainWindow window(*m_settings, *m_appearance);
    for (const ShortcutAction& action : shortcutActions()) {
        QAction* found = window.actionNamed(action.id);
        QVERIFY2(found != nullptr, qPrintable(action.id));
        QCOMPARE(found->text(), QString::fromLatin1(action.words));
    }
}

void TestKeyboardShortcuts::a_key_in_use_is_found()
{
    const KeysNow keys = defaultKeys();
    QCOMPARE(actionWithKey(keys, QKeySequence(Qt::CTRL | Qt::Key_S)), QStringLiteral("save_as"));
    QVERIFY(actionWithKey(keys, QKeySequence(Qt::CTRL | Qt::Key_S), QStringLiteral("save_as")).isEmpty());
    QVERIFY(actionWithKey(keys, QKeySequence(Qt::CTRL | Qt::Key_K)).isEmpty());
    // Shift and the Equal key give a plus: the same key as the plus the table names.
    QCOMPARE(pressedKey(Qt::ShiftModifier | Qt::ControlModifier, Qt::Key_Plus), QKeySequence(Qt::CTRL | Qt::Key_Plus));
    QCOMPARE(pressedKey(Qt::ShiftModifier | Qt::ControlModifier, Qt::Key_Equal), QKeySequence(Qt::CTRL | Qt::Key_Plus));
}

void TestKeyboardShortcuts::plus_adds_a_key_and_x_takes_it_away()
{
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    ShortcutsSection* page = section(window);
    QVERIFY(page != nullptr);
    QVERIFY(page->findChild<QWidget*>(QStringLiteral("no-key-ping")) != nullptr);

    pressInTheNextBox(Qt::CTRL | Qt::Key_K);
    page->findChild<QToolButton*>(QStringLiteral("add-ping"))->click();
    pressInTheNextBox(Qt::CTRL | Qt::Key_J);
    page->findChild<QToolButton*>(QStringLiteral("add-ping"))->click();
    QCOMPARE(keysOf(page->keys(), QStringLiteral("ping")),
             QList<QKeySequence>({QKeySequence(Qt::CTRL | Qt::Key_K), QKeySequence(Qt::CTRL | Qt::Key_J)}));
    QVERIFY(page->hasChanges());

    page->findChild<QToolButton*>(QStringLiteral("remove-ping-0"))->click();
    QCOMPARE(keysOf(page->keys(), QStringLiteral("ping")), QList<QKeySequence>({QKeySequence(Qt::CTRL | Qt::Key_J)}));
    // Nothing is saved before OK.
    QVERIFY(!m_settings->contains(QStringLiteral("shortcuts/ping")));
}

void TestKeyboardShortcuts::a_key_stands_24_pixels_before_its_x()
{
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    window.showSection(settings_sections::shortcuts);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    ShortcutsSection* page = section(window);
    const auto* key = page->findChild<QLabel*>(QStringLiteral("key-save_as-0"));
    const auto* remove = page->findChild<QToolButton*>(QStringLiteral("remove-save_as-0"));
    const auto* add = page->findChild<QToolButton*>(QStringLiteral("add-save_as"));
    QVERIFY(key != nullptr && remove != nullptr && add != nullptr);
    // The key's column ends 24 pixels at 100% before the ×; then × and + in that order, 6 pixels apart.
    QTRY_COMPARE(remove->x() - (key->x() + key->width()), scaledSize(24));
    QVERIFY(remove->x() < add->x());
    QCOMPARE(add->x() - (remove->x() + remove->width()), scaledSize(6));
}

void TestKeyboardShortcuts::the_key_box_is_a_dialog_box_of_a_fixed_size()
{
    // A dialog box (application-requirements.md, sections 2.5 and 2.6): a fixed size, close only, 12 pixels from the
    // edge and 24 above its button.
    CatchKeyDialog box(QStringLiteral("Ping"), nullptr);
    box.show();
    QVERIFY(QTest::qWaitForWindowExposed(&box));
    QCOMPARE(box.minimumSize(), box.maximumSize());
    QVERIFY(!(box.windowFlags() & Qt::WindowMaximizeButtonHint));
    QVERIFY(!(box.windowFlags() & Qt::WindowMinimizeButtonHint));
    const auto* says = box.findChild<QLabel*>();
    const auto* cancel = box.findChild<QPushButton*>(QStringLiteral("cancel-catching-a-key"));
    QVERIFY(says != nullptr && cancel != nullptr);
    QCOMPARE(says->x(), scaledSize(12));
    QCOMPARE(says->y(), scaledSize(12));
    QCOMPARE(cancel->y() - (says->y() + says->height()), scaledSize(24));
    QCOMPARE(box.height() - (cancel->y() + cancel->height()), scaledSize(12));
    box.reject();
}

void TestKeyboardShortcuts::every_heading_is_a_group_in_a_frame()
{
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    window.showSection(settings_sections::shortcuts);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    ShortcutsSection* page = section(window);
    // The actions of two headings, each inside a frame of its own (application-requirements.md, section 4).
    const auto* save = page->findChild<QLabel*>(QStringLiteral("words-save_as"));
    const auto* ping = page->findChild<QLabel*>(QStringLiteral("words-ping"));
    QVERIFY(save != nullptr && ping != nullptr);
    const auto* saveFrame = qobject_cast<const QFrame*>(save->parentWidget());
    const auto* pingFrame = qobject_cast<const QFrame*>(ping->parentWidget());
    QVERIFY(saveFrame != nullptr && pingFrame != nullptr);
    QVERIFY(saveFrame != pingFrame);
    // The frames as wide as each other, the keys in one column.
    QCOMPARE(saveFrame->width(), pingFrame->width());
    const auto* saveKey = page->findChild<QLabel*>(QStringLiteral("key-save_as-0"));
    const auto* pingAdd = page->findChild<QToolButton*>(QStringLiteral("add-ping"));
    const auto* saveAdd = page->findChild<QToolButton*>(QStringLiteral("add-save_as"));
    QVERIFY(saveKey != nullptr && pingAdd != nullptr && saveAdd != nullptr);
    QCOMPARE(pingAdd->x(), saveAdd->x());
}

void TestKeyboardShortcuts::escape_cancels_the_key_box()
{
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    ShortcutsSection* page = section(window);
    pressInTheNextBox(QKeyCombination(Qt::Key_Escape));
    page->addKey(QStringLiteral("ping"));
    QVERIFY(keysOf(page->keys(), QStringLiteral("ping")).isEmpty());
    QVERIFY(!page->hasChanges());
}

void TestKeyboardShortcuts::a_key_in_use_moves_after_ok_and_stays_after_cancel()
{
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    ShortcutsSection* page = section(window);

    pressInTheNextBox(Qt::CTRL | Qt::Key_S);
    answerTheNextQuestion(CMessageBox::Cancel);
    page->addKey(QStringLiteral("ping"));
    QVERIFY(keysOf(page->keys(), QStringLiteral("ping")).isEmpty());
    QCOMPARE(keysOf(page->keys(), QStringLiteral("save_as")), QList<QKeySequence>({QKeySequence(Qt::CTRL | Qt::Key_S)}));

    pressInTheNextBox(Qt::CTRL | Qt::Key_S);
    answerTheNextQuestion(CMessageBox::Ok);
    page->addKey(QStringLiteral("ping"));
    QCOMPARE(keysOf(page->keys(), QStringLiteral("ping")), QList<QKeySequence>({QKeySequence(Qt::CTRL | Qt::Key_S)}));
    QVERIFY(keysOf(page->keys(), QStringLiteral("save_as")).isEmpty());
}

void TestKeyboardShortcuts::restore_defaults_puts_the_keys_back()
{
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    ShortcutsSection* page = section(window);
    page->removeKey(QStringLiteral("about"), QKeySequence(Qt::Key_F1));
    QVERIFY(page->hasChanges());
    page->showDefaults();
    QCOMPARE(keysOf(page->keys(), QStringLiteral("about")), QList<QKeySequence>({QKeySequence(Qt::Key_F1)}));
    QVERIFY(!page->hasChanges());
}

void TestKeyboardShortcuts::ok_puts_the_keys_on_the_actions_and_the_menu_shows_the_first()
{
    MainWindow window(*m_settings, *m_appearance);
    SettingsWindow* settings = window.showSettings();
    ShortcutsSection* page = section(*settings);
    page->removeKey(QStringLiteral("save_as"), QKeySequence(Qt::CTRL | Qt::Key_S));
    pressInTheNextBox(Qt::CTRL | Qt::Key_K);
    page->addKey(QStringLiteral("print"));
    settings->accept();

    const MainActions& a = window.actions();
    QVERIFY(a.saveAs->shortcuts().isEmpty());
    QCOMPARE(a.print->shortcuts(),
             QList<QKeySequence>({QKeySequence(Qt::CTRL | Qt::Key_P), QKeySequence(Qt::CTRL | Qt::Key_K)}));
    // A menu item shows its action's first key.
    QCOMPARE(a.print->shortcut(), QKeySequence(Qt::CTRL | Qt::Key_P));
    QVERIFY(m_settings->contains(QStringLiteral("shortcuts/print")));
}

void TestKeyboardShortcuts::help_keyboard_shortcuts_opens_the_page()
{
    MainWindow window(*m_settings, *m_appearance);
    window.actions().keyboardShortcuts->trigger();
    SettingsWindow* settings = window.findChild<SettingsWindow*>();
    QVERIFY(settings != nullptr);
    QCOMPARE(settings->currentSection(), settings_sections::shortcuts);
    settings->reject();
}

QTEST_MAIN(TestKeyboardShortcuts)
#include "test_keyboard_shortcuts.moc"
