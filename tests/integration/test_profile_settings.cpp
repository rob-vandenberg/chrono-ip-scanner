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
#include "name_dialog.h"
#include "scan_profiles.h"
#include "settings/appearance.h"
#include "settings/section_profiles.h"
#include "settings/service_actions.h"
#include "settings/service_window.h"
#include "settings/settings_section_registry.h"
#include "settings/settings_window.h"
#include "settings/theme.h"

#include <QApplication>
#include <QComboBox>
#include <QFile>
#include <QHeaderView>
#include <QLineEdit>
#include <QMenu>
#include <QPushButton>
#include <QScrollBar>
#include <QSettings>
#include <QTemporaryDir>
#include <QTimer>
#include <QToolButton>
#include <QTreeWidget>
#include <QtTest>

#include <algorithm>
#include <cmath>
#include <memory>

// --- Version ------------------------------------------------------------
// test_profile_settings.cpp 1.5.142

// --- Version history ----------------------------------------------------
// v1.5.142: The boxes are CMessageBoxes (changelist CZ)
// v1.5.137: Comment names the new smallest size (changelist CU)
// v1.2.88: New, Rename and Delete are icon buttons after the dropdown
// v1.2.86: The section opens with the profile last shown there
// v1.2.83: The Conversation column; the four other columns share the rest of the list
// v1.2.82: New starts with nothing ticked
// v1.1.72: The Windows resources rows deleted, renamed, moved, restored and sorted like any row
// v1.1.70: A click on a group only chooses it; Space ticks all or none; Select and Deselect; the Windows resources
//          as any group; All services ticks the Windows resources
// v1.1.69: The profiles of the program's file; All services a profile like the others; Restore Defaults reads the file
// v1.1.67: The columns start at the owner's shares
// v1.1.66: Window sizes above the Settings window's smallest size
// v1.0.59: The columns keep their shares through a narrow window, and a drag is remembered
// v1.0.47: Profiles, Services: the profile's menu, the service window, Delete below the grid
// v1.0.46: Hide unused
// v1.0.43: Expand/Collapse, groups remembered, columns the list's width, double-click, whole rows
// v1.0.42: The list in columns, sorted by a click on a header; Expand all and Collapse all
// v1.0.41: All services last; a "–" box goes round three steps; Save profile and Load profile
// v1.0.37: Initial release

using namespace chrono_ip_scanner;

namespace {

void answerNext(const QString& button)
{
    auto* timer = new QTimer;
    QObject::connect(timer, &QTimer::timeout, timer, [timer, button] {
        for (QWidget* each : QApplication::topLevelWidgets()) {
            auto* box = qobject_cast<CMessageBox*>(each);
            if (box == nullptr || !box->isVisible()) {
                continue;
            }
            for (QAbstractButton* choice : box->buttons()) {
                if (choice->text().remove(QLatin1Char('&')) == button) {
                    timer->stop();
                    timer->deleteLater();
                    choice->click();
                    return;
                }
            }
        }
    });
    timer->start(10);
}

// Types the name into the next name window and presses its OK.
void nameNext(const QString& name)
{
    auto* timer = new QTimer;
    QObject::connect(timer, &QTimer::timeout, timer, [timer, name] {
        for (QWidget* each : QApplication::topLevelWidgets()) {
            if (auto* dialog = qobject_cast<NameDialog*>(each); dialog != nullptr && dialog->isVisible()) {
                timer->stop();
                timer->deleteLater();
                dialog->findChild<QLineEdit*>()->setText(name);
                dialog->accept();
                return;
            }
        }
    });
    timer->start(10);
}

// A row as "Name (ports)", the way the tests name a service; a row without ports by its name alone.
QString shown(const QTreeWidgetItem* item)
{
    return item->text(1).isEmpty() ? item->text(0) : QStringLiteral("%1 (%2)").arg(item->text(0), item->text(1));
}

QTreeWidgetItem* find(QTreeWidget* tree, const QString& text)
{
    for (QTreeWidgetItem* item : tree->findItems(QStringLiteral("*"), Qt::MatchWildcard | Qt::MatchRecursive)) {
        if (shown(item) == text) {
            return item;
        }
    }
    return nullptr;
}

QStringList ticked(QTreeWidget* tree)
{
    QStringList found;
    for (QTreeWidgetItem* item : tree->findItems(QStringLiteral("*"), Qt::MatchWildcard | Qt::MatchRecursive)) {
        if (item->childCount() == 0 && item->checkState(0) == Qt::Checked) {
            found.append(shown(item));
        }
    }
    return found;
}

QStringList topRows(QTreeWidget* tree)
{
    QStringList found;
    for (int at = 0; at < tree->topLevelItemCount(); ++at) {
        found.append(tree->topLevelItem(at)->text(0));
    }
    return found;
}

QStringList childRows(QTreeWidgetItem* group)
{
    QStringList found;
    for (int at = 0; at < group->childCount(); ++at) {
        found.append(shown(group->child(at)));
    }
    return found;
}

QStringList openGroups(QTreeWidget* tree)
{
    QStringList found;
    for (int at = 0; at < tree->topLevelItemCount(); ++at) {
        if (tree->topLevelItem(at)->childCount() > 0 && tree->topLevelItem(at)->isExpanded()) {
            found.append(tree->topLevelItem(at)->text(0));
        }
    }
    return found;
}

qsizetype groupCount(QTreeWidget* tree)
{
    qsizetype count = 0;
    for (int at = 0; at < tree->topLevelItemCount(); ++at) {
        count += tree->topLevelItem(at)->childCount() > 0 ? 1 : 0;
    }
    return count;
}

QToolButton* iconButton(QWidget* section, const QString& tip)
{
    for (QToolButton* button : section->findChildren<QToolButton*>()) {
        if (button->toolTip() == tip) {
            return button;
        }
    }
    return nullptr;
}

QStringList choices(QComboBox* box)
{
    QStringList found;
    for (int at = 0; at < box->count(); ++at) {
        found.append(box->itemText(at));
    }
    return found;
}

} // namespace

class TestProfileSettings : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase() { setUpApplication(); }
    void init();
    void cleanup();
    void default_shows_the_reference_programs_ticks();
    void the_profiles_are_default_then_the_others_by_name_then_all_services();
    void a_tick_counts_after_ok_and_cancel_takes_it_back();
    void new_starts_with_nothing_ticked_and_names_are_checked();
    void only_default_cannot_be_renamed_or_deleted();
    void the_profile_buttons_create_rename_and_delete_and_grey_on_default();
    void all_services_starts_with_every_service_and_changes_like_any_profile();
    void a_profile_is_deleted_after_asking();
    void restore_defaults_puts_back_default();
    void a_new_service_shows_unticked_and_a_deleted_one_leaves_the_profiles();
    void the_search_shows_only_what_matches();
    void a_partly_ticked_group_goes_on_off_and_back_until_something_else_is_clicked();
    void a_saved_profile_loads_on_another_computer_with_its_services();
    void the_profiles_list_shows_name_ports_protocol_and_service_type_in_columns();
    void a_click_on_a_header_sorts_the_services_inside_each_group_and_keeps_the_groups_in_place();
    void the_search_finds_a_service_by_its_port();
    void the_expand_collapse_button_opens_all_groups_then_closes_them();
    void the_open_groups_are_remembered_and_all_open_the_first_time();
    void a_search_opens_groups_only_while_it_lasts();
    void the_columns_always_fill_the_list_and_a_wider_column_narrows_the_next();
    void the_columns_keep_their_shares_through_a_narrow_window_and_a_drag_is_remembered();
    void the_columns_start_at_the_owners_shares();
    void the_conversation_column_shows_an_active_conversation_and_sorts_them_first();
    void the_section_opens_with_the_profile_last_shown_there();
    void a_double_click_on_a_service_opens_its_window();
    void a_click_selects_the_whole_row();
    void the_grey_of_the_groups_follows_a_theme_switch();
    void hide_unused_hides_the_services_without_a_tick_and_the_groups_left_empty();
    void hide_unused_works_with_the_search_and_stays_for_other_profiles_and_the_next_time();
    void a_tick_taken_off_while_hidden_keeps_its_row_until_the_list_is_shown_again();
    void a_click_on_a_group_only_chooses_it();
    void space_ticks_all_chosen_rows_when_one_is_not_ticked_and_else_none();
    void select_and_deselect_tick_the_chosen_rows_and_the_rows_of_a_chosen_group();

private:
    ProfilesSection* section(SettingsWindow& window) const;
    QTreeWidget* tree(SettingsWindow& window) const;

    std::unique_ptr<QTemporaryDir> m_folder;
    std::unique_ptr<QSettings> m_settings;
    std::unique_ptr<Appearance> m_appearance;
};

void TestProfileSettings::init()
{
    m_folder = std::make_unique<QTemporaryDir>();
    QVERIFY(m_folder->isValid());
    m_settings = std::make_unique<QSettings>(m_folder->filePath(QStringLiteral("test.conf")), QSettings::IniFormat);
    m_appearance = std::make_unique<Appearance>(*m_settings);
}

void TestProfileSettings::cleanup()
{
    m_appearance.reset();
    m_settings.reset();
    m_folder.reset();
}

ProfilesSection* TestProfileSettings::section(SettingsWindow& window) const
{
    return qobject_cast<ProfilesSection*>(window.section(settings_sections::profiles));
}

QTreeWidget* TestProfileSettings::tree(SettingsWindow& window) const
{
    return section(window)->findChild<QTreeWidget*>();
}

void TestProfileSettings::default_shows_the_reference_programs_ticks()
{
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    QCOMPARE(section(window)->shownProfile(), defaultProfileKey);
    QCOMPARE(ticked(tree(window)),
             QStringList({"NetBIOS group", "Shared folders and printers", "FTP (21)", "HTTP (80)", "HTTPS (443)"}));
    QCOMPARE(tree(window)->topLevelItem(0)->text(0), QStringLiteral("Windows resources"));
    QCOMPARE(find(tree(window), QStringLiteral("Web"))->checkState(0), Qt::PartiallyChecked);
    QCOMPARE(find(tree(window), QStringLiteral("Email"))->checkState(0), Qt::Unchecked);
}

void TestProfileSettings::the_profiles_are_default_then_the_others_by_name_then_all_services()
{
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    QCOMPARE(choices(section(window)->findChild<QComboBox*>()),
             QStringList({"Default", "Email", "Network devices", "Printers", "Quick", "Remote access", "Web", "Windows",
                          "All services"}));
}

void TestProfileSettings::a_tick_counts_after_ok_and_cancel_takes_it_back()
{
    {
        SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
        section(window)->showProfile(QStringLiteral("email"));
        find(tree(window), QStringLiteral("SMTP (25)"))->setCheckState(0, Qt::Unchecked);
        find(tree(window), QStringLiteral("Active user name"))->setCheckState(0, Qt::Checked);
        window.reject();
    }
    QVERIFY(readScanSetup(*m_settings).profile(QStringLiteral("email"))->services.contains(QStringLiteral("smtp")));
    {
        SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
        section(window)->showProfile(QStringLiteral("email"));
        find(tree(window), QStringLiteral("SMTP (25)"))->setCheckState(0, Qt::Unchecked);
        find(tree(window), QStringLiteral("Active user name"))->setCheckState(0, Qt::Checked);
        window.accept();
    }
    const ScanProfile email = *readScanSetup(*m_settings).profile(QStringLiteral("email"));
    QVERIFY(!email.services.contains(QStringLiteral("smtp")));
    QVERIFY(email.services.contains(QStringLiteral("imap")));
    QVERIFY(email.user);
}

void TestProfileSettings::new_starts_with_nothing_ticked_and_names_are_checked()
{
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    section(window)->showProfile(QStringLiteral("web"));
    // The profile on show ticks services and a Windows resource; the new one ticks nothing (the owner, Q97).
    QTreeWidgetItem* shares = tree(window)->findItems(QStringLiteral("*"), Qt::MatchWildcard | Qt::MatchRecursive).first();
    for (QTreeWidgetItem* item : tree(window)->findItems(QStringLiteral("*"), Qt::MatchWildcard | Qt::MatchRecursive)) {
        if (item->childCount() == 0 && item->data(0, Qt::UserRole).toString() == QStringLiteral("#shares")) {
            shares = item;
        }
    }
    shares->setCheckState(0, Qt::Checked);
    QVERIFY(ticked(tree(window)).size() > 1);
    QVERIFY(!section(window)->addProfile(QString()).isEmpty());
    QVERIFY(!section(window)->addProfile(QStringLiteral("default")).isEmpty());
    QCOMPARE(section(window)->addProfile(QStringLiteral("Web and mail")), QString());
    QCOMPARE(section(window)->findChild<QComboBox*>()->currentText(), QStringLiteral("Web and mail"));
    QCOMPARE(ticked(tree(window)), QStringList());
    QVERIFY(!section(window)->renameProfile(QStringLiteral("Email")).isEmpty());
    QCOMPARE(section(window)->renameProfile(QStringLiteral("Websites")), QString());
    window.accept();
    QStringList names;
    for (const ScanProfile& profile : readScanSetup(*m_settings).profiles) {
        names.append(profile.name);
    }
    QVERIFY(names.contains(QStringLiteral("Websites")));
    QVERIFY(names.contains(QStringLiteral("Web")));
    for (const ScanProfile& profile : readScanSetup(*m_settings).profiles) {
        if (profile.name == QLatin1String("Websites")) {
            QVERIFY(profile.services.isEmpty());
            QVERIFY(!profile.shares && !profile.netbiosGroup && !profile.user && !profile.date);
        }
    }
}

void TestProfileSettings::only_default_cannot_be_renamed_or_deleted()
{
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    // The profile's icon buttons after the dropdown, by their tooltips.
    const auto buttonNamed = [&window, this](const QString& text) {
        const QString tip = text == QLatin1String("Delete") ? QStringLiteral("Delete profile") : QStringLiteral("Rename profile...");
        for (QToolButton* each : section(window)->findChildren<QToolButton*>()) {
            if (each->toolTip() == tip) {
                return each;
            }
        }
        return static_cast<QToolButton*>(nullptr);
    };
    section(window)->showProfile(defaultProfileKey);
    QVERIFY(!buttonNamed(QStringLiteral("Rename..."))->isEnabled());
    QVERIFY(!buttonNamed(QStringLiteral("Delete"))->isEnabled());
    // Only Default stays: All services can be renamed and deleted (the owner).
    section(window)->showProfile(allServicesProfileKey);
    QVERIFY(buttonNamed(QStringLiteral("Rename..."))->isEnabled());
    QVERIFY(buttonNamed(QStringLiteral("Delete"))->isEnabled());
    section(window)->showProfile(QStringLiteral("quick"));
    QVERIFY(buttonNamed(QStringLiteral("Delete"))->isEnabled());
}

void TestProfileSettings::the_profile_buttons_create_rename_and_delete_and_grey_on_default()
{
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    window.showSection(settings_sections::profiles);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    auto* fresh = section(window)->findChild<QToolButton*>(QStringLiteral("new-profile"));
    auto* rename = section(window)->findChild<QToolButton*>(QStringLiteral("rename-profile"));
    auto* remove = section(window)->findChild<QToolButton*>(QStringLiteral("delete-profile"));
    QVERIFY(fresh != nullptr && rename != nullptr && remove != nullptr);
    QCOMPARE(fresh->toolTip(), QStringLiteral("New profile..."));
    QCOMPARE(rename->toolTip(), QStringLiteral("Rename profile..."));
    QCOMPARE(remove->toolTip(), QStringLiteral("Delete profile"));
    // Square, as high as the dropdown, after it; each with its icon.
    auto* choice = section(window)->findChild<QComboBox*>();
    for (QToolButton* each : {fresh, rename, remove}) {
        QCOMPARE(each->height(), choice->height());
        QCOMPARE(each->width(), each->height());
        QVERIFY(!each->icon().isNull());
    }
    QVERIFY(fresh->x() > choice->x() + choice->width());
    // Greyed on Default only.
    section(window)->showProfile(defaultProfileKey);
    QVERIFY(fresh->isEnabled() && !rename->isEnabled() && !remove->isEnabled());
    // New asks for a name and shows the new profile.
    nameNext(QStringLiteral("Lab"));
    fresh->click();
    QCOMPARE(choice->currentText(), QStringLiteral("Lab"));
    QVERIFY(rename->isEnabled() && remove->isEnabled());
    // Rename asks for the new name.
    nameNext(QStringLiteral("Lab two"));
    rename->click();
    QCOMPARE(choice->currentText(), QStringLiteral("Lab two"));
    // Delete asks first.
    answerNext(QStringLiteral("Yes"));
    remove->click();
    QVERIFY(!choices(choice).contains(QStringLiteral("Lab two")));
}

void TestProfileSettings::all_services_starts_with_every_service_and_changes_like_any_profile()
{
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    section(window)->showProfile(allServicesProfileKey);
    // Every service and the four Windows resources.
    QCOMPARE(ticked(tree(window)).size(), defaultSetup().services.services.size() + 4);
    QVERIFY(!find(tree(window), QStringLiteral("Email"))->isDisabled());
    find(tree(window), QStringLiteral("Email"))->setCheckState(0, Qt::Unchecked);
    find(tree(window), QStringLiteral("Date, time, time zone"))->setCheckState(0, Qt::Checked);
    window.accept();
    const ScanProfile all = *readScanSetup(*m_settings).profile(allServicesProfileKey);
    QVERIFY(all.date);
    // The program's file ticks the Windows resources too (the owner, 2 December 2026).
    QVERIFY(all.shares && all.netbiosGroup && all.user);
    QVERIFY(!all.services.contains(QStringLiteral("smtp")));
    QVERIFY(all.services.contains(QStringLiteral("http")));
}

void TestProfileSettings::a_profile_is_deleted_after_asking()
{
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    section(window)->showProfile(QStringLiteral("printers"));
    answerNext(QStringLiteral("No"));
    section(window)->deleteProfile();
    QVERIFY(choices(section(window)->findChild<QComboBox*>()).contains(QStringLiteral("Printers")));
    answerNext(QStringLiteral("Yes"));
    section(window)->deleteProfile();
    QVERIFY(!choices(section(window)->findChild<QComboBox*>()).contains(QStringLiteral("Printers")));
    QCOMPARE(section(window)->shownProfile(), defaultProfileKey);
}

void TestProfileSettings::restore_defaults_puts_back_default()
{
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    find(tree(window), QStringLiteral("Web"))->setCheckState(0, Qt::Unchecked);
    find(tree(window), QStringLiteral("Windows resources"))->setCheckState(0, Qt::Checked);
    section(window)->showDefaults();
    QCOMPARE(ticked(tree(window)),
             QStringList({"NetBIOS group", "Shared folders and printers", "FTP (21)", "HTTP (80)", "HTTPS (443)"}));
}

void TestProfileSettings::a_new_service_shows_unticked_and_a_deleted_one_leaves_the_profiles()
{
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    // A new service, outside any group.
    QTimer::singleShot(0, this, [] {
        for (QWidget* each : QApplication::topLevelWidgets()) {
            if (auto* edit = qobject_cast<ServiceWindow*>(each); edit != nullptr && edit->isVisible()) {
                QTest::keyClicks(edit->findChild<QLineEdit*>(QStringLiteral("name")), QStringLiteral("NAS"));
                QTest::keyClicks(edit->findChild<QLineEdit*>(QStringLiteral("ports-0")), QStringLiteral("5000"));
                edit->accept();
            }
        }
    });
    section(window)->serviceActions()->newService({});
    QTreeWidgetItem* nas = find(tree(window), QStringLiteral("NAS (5000)"));
    QVERIFY(nas != nullptr);
    QCOMPARE(nas->checkState(0), Qt::Unchecked);
    // HTTP is ticked in four profiles (Default, Web, Network devices, All services); deleting it says so.
    tree(window)->setCurrentItem(find(tree(window), QStringLiteral("HTTP (80)")));
    QString asked;
    QTimer::singleShot(0, this, [&asked] {
        for (QWidget* each : QApplication::topLevelWidgets()) {
            if (auto* box = qobject_cast<CMessageBox*>(each); box != nullptr && box->isVisible()) {
                asked = box->text();
                box->button(CMessageBox::Yes)->click();
            }
        }
    });
    section(window)->deleteChosen();
    QVERIFY(asked.contains(QStringLiteral("4 profile")));
    QVERIFY(find(tree(window), QStringLiteral("HTTP (80)")) == nullptr);
    window.accept();
    QVERIFY(!readScanSetup(*m_settings).profile(defaultProfileKey)->services.contains(QStringLiteral("http")));
}

void TestProfileSettings::the_search_shows_only_what_matches()
{
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    section(window)->findChild<QLineEdit*>()->setText(QStringLiteral("imap"));
    QStringList shown;
    for (int at = 0; at < tree(window)->topLevelItemCount(); ++at) {
        if (!tree(window)->topLevelItem(at)->isHidden()) {
            shown.append(tree(window)->topLevelItem(at)->text(0));
        }
    }
    QCOMPARE(shown, QStringList({"Email"}));
    section(window)->findChild<QLineEdit*>()->clear();
    QVERIFY(!find(tree(window), QStringLiteral("Windows resources"))->isHidden());
}


void TestProfileSettings::a_partly_ticked_group_goes_on_off_and_back_until_something_else_is_clicked()
{
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    window.showSection(settings_sections::profiles);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    QTreeWidget* view = tree(window);
    QTreeWidgetItem* web = find(view, QStringLiteral("Web"));
    const QStringList before = ticked(view);
    QCOMPARE(web->checkState(0), Qt::PartiallyChecked);
    view->setCurrentItem(web);
    view->setFocus();
    // Space on the group's box, as a click on it: On, Off, its own ticks again, and round.
    QTest::keyClick(view, Qt::Key_Space);
    QCOMPARE(web->checkState(0), Qt::Checked);
    QTest::keyClick(view, Qt::Key_Space);
    QCOMPARE(web->checkState(0), Qt::Unchecked);
    QTest::keyClick(view, Qt::Key_Space);
    QCOMPARE(web->checkState(0), Qt::PartiallyChecked);
    QCOMPARE(ticked(view), before);
    QTest::keyClick(view, Qt::Key_Space);
    QCOMPARE(web->checkState(0), Qt::Checked);
    // A click on something else forgets the group's own ticks: from then on only On and Off.
    QTest::mouseClick(section(window)->findChild<QLineEdit*>(), Qt::LeftButton);
    view->setFocus();
    QTest::keyClick(view, Qt::Key_Space);
    QCOMPARE(web->checkState(0), Qt::Unchecked);
    QTest::keyClick(view, Qt::Key_Space);
    QCOMPARE(web->checkState(0), Qt::Checked);
    // What the tree shows is what the profile keeps.
    window.accept();
    const ScanProfile standard = *readScanSetup(*m_settings).profile(defaultProfileKey);
    QVERIFY(standard.services.contains(QStringLiteral("http")));
    QVERIFY(standard.services.size() > 4);
}

void TestProfileSettings::a_saved_profile_loads_on_another_computer_with_its_services()
{
    // This computer: an own service, ticked in an own profile.
    ScanSetup setup = readScanSetup(*m_settings);
    setup.services.services.append({.key = QStringLiteral("own-plex"), .name = QStringLiteral("Jukebox"), .group = {},
                                    .lines = {{.ports = QStringLiteral("32400"), .protocol = ServiceProtocol::Tcp}},
                                    .type = QStringLiteral("generic")});
    setup.profiles.append({.key = QStringLiteral("own-media"), .name = QStringLiteral("Media"), .shares = false,
                           .netbiosGroup = false, .user = false, .date = false,
                           .services = {QStringLiteral("own-plex"), QStringLiteral("http")}});
    writeScanSetup(*m_settings, setup);
    const QString path = m_folder->filePath(QStringLiteral("Media.json"));
    {
        SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
        section(window)->showProfile(QStringLiteral("own-media"));
        QCOMPARE(section(window)->saveProfileTo(path), QString());
        window.reject();
    }
    // Another computer, which has no Jukebox.
    QTemporaryDir otherFolder;
    QSettings other(otherFolder.filePath(QStringLiteral("other.conf")), QSettings::IniFormat);
    Appearance otherLook(other);
    {
        SettingsWindow window({.settings = other, .appearance = otherLook});
        ProfilesSection* profiles = qobject_cast<ProfilesSection*>(window.section(settings_sections::profiles));
        QCOMPARE(profiles->loadProfileFrom(path), QString());
        QCOMPARE(profiles->findChild<QComboBox*>()->currentText(), QStringLiteral("Media"));
        QCOMPARE(ticked(profiles->findChild<QTreeWidget*>()), QStringList({"HTTP (80)", "Jukebox (32400)"}));
        // Loaded again: it asks before it replaces Media; Cancel changes nothing, Replace keeps one Media.
        const int count = profiles->findChild<QComboBox*>()->count();
        answerNext(QStringLiteral("Cancel"));
        QCOMPARE(profiles->loadProfileFrom(path), QString());
        answerNext(QStringLiteral("Replace"));
        QCOMPARE(profiles->loadProfileFrom(path), QString());
        QCOMPARE(profiles->findChild<QComboBox*>()->count(), count);
        window.accept();
    }
    const ScanSetup loaded = readScanSetup(other);
    const auto plex = std::find_if(loaded.services.services.cbegin(), loaded.services.services.cend(),
                                   [](const ServiceEntry& each) { return each.name == QLatin1String("Jukebox"); });
    QVERIFY(plex != loaded.services.services.cend());
    const auto media = std::find_if(loaded.profiles.cbegin(), loaded.profiles.cend(),
                                    [](const ScanProfile& each) { return each.name == QLatin1String("Media"); });
    QVERIFY(media != loaded.profiles.cend());
    QVERIFY(media->services.contains(plex->key));
    // A broken file loads nothing and says why.
    QFile broken(m_folder->filePath(QStringLiteral("broken.json")));
    QVERIFY(broken.open(QIODevice::WriteOnly));
    broken.write("not json");
    broken.close();
    SettingsWindow window({.settings = other, .appearance = otherLook});
    QVERIFY(!qobject_cast<ProfilesSection*>(window.section(settings_sections::profiles))
                 ->loadProfileFrom(broken.fileName())
                 .isEmpty());
    window.reject();
}

QTEST_MAIN(TestProfileSettings)
void TestProfileSettings::the_profiles_list_shows_name_ports_protocol_and_service_type_in_columns()
{
    // A service of one's own outside any group, with two lines on different protocols.
    ScanSetup setup = readScanSetup(*m_settings);
    setup.services.services.append({.key = QStringLiteral("own-1"), .name = QStringLiteral("Home Assistant"), .group = {},
                                    .lines = {{.ports = QStringLiteral("8123"), .protocol = ServiceProtocol::Tcp},
                                              {.ports = QStringLiteral("8200-8210"), .protocol = ServiceProtocol::TcpAndUdp}},
                                    .type = QStringLiteral("http")});
    writeScanSetup(*m_settings, setup);
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    QTreeWidget* view = tree(window);
    QTreeWidgetItem* header = view->headerItem();
    QCOMPARE(QStringList({header->text(0), header->text(1), header->text(2), header->text(3)}),
             QStringList({"Name", "Ports", "Protocol", "Service type"}));
    QTreeWidgetItem* mysql = find(view, QStringLiteral("MySQL (3306)"));
    QVERIFY(mysql != nullptr);
    QCOMPARE(QStringList({mysql->text(0), mysql->text(1), mysql->text(2), mysql->text(3)}),
             QStringList({"MySQL", "3306", "TCP", "Generic"}));
    QTreeWidgetItem* own = find(view, QStringLiteral("Home Assistant (8123, 8200-8210)"));
    QVERIFY(own != nullptr);
    QCOMPARE(own->text(2), QStringLiteral("TCP, TCP+UDP"));
    QCOMPARE(own->text(3), QStringLiteral("HTTP"));
    // The Windows resources have no ports, protocol or type; a group is one row across the list.
    QTreeWidgetItem* shares = find(view, QStringLiteral("Shared folders and printers"));
    QVERIFY(shares->text(1).isEmpty() && shares->text(2).isEmpty() && shares->text(3).isEmpty());
    QVERIFY(find(view, QStringLiteral("Databases"))->isFirstColumnSpanned());
    QVERIFY(!own->isFirstColumnSpanned());
}

void TestProfileSettings::a_click_on_a_header_sorts_the_services_inside_each_group_and_keeps_the_groups_in_place()
{
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    window.showSection(settings_sections::profiles);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    QTreeWidget* view = tree(window);
    const QStringList groups = topRows(view);
    QCOMPARE(groups.first(), QStringLiteral("Windows resources"));
    QTreeWidgetItem* web = find(view, QStringLiteral("Web"));
    // By name at first.
    QCOMPARE(childRows(web), QStringList({"HTTP (80)", "HTTP (8080)", "HTTPS (443)", "HTTPS (8443)"}));
    QHeaderView* header = view->header();
    const QPoint ports(header->sectionViewportPosition(1) + header->sectionSize(1) / 2, header->height() / 2);
    QTest::mouseClick(header->viewport(), Qt::LeftButton, {}, ports);
    QCOMPARE(childRows(web), QStringList({"HTTP (80)", "HTTPS (443)", "HTTP (8080)", "HTTPS (8443)"}));
    QCOMPARE(topRows(view), groups);
    QTest::mouseClick(header->viewport(), Qt::LeftButton, {}, ports);
    QCOMPARE(childRows(web), QStringList({"HTTPS (8443)", "HTTP (8080)", "HTTPS (443)", "HTTP (80)"}));
    QCOMPARE(topRows(view), groups);
    // The Windows resources sort like any row (the owner, 2 December 2026); equal values stay A to Z either way.
    QCOMPARE(childRows(find(view, QStringLiteral("Windows resources"))),
             QStringList({"Active user name", "Date, time, time zone", "NetBIOS group", "Shared folders and printers"}));
    QCOMPARE(childRows(find(view, QStringLiteral("Databases"))).first(), QStringLiteral("MongoDB (27017)"));
    const QPoint type(header->sectionViewportPosition(3) + header->sectionSize(3) / 2, header->height() / 2);
    QTest::mouseClick(header->viewport(), Qt::LeftButton, {}, type);
    QTest::mouseClick(header->viewport(), Qt::LeftButton, {}, type);
    QCOMPARE(header->sortIndicatorOrder(), Qt::DescendingOrder);
    QCOMPARE(childRows(find(view, QStringLiteral("Databases"))),
             QStringList({"MongoDB (27017)", "MySQL (3306)", "PostgreSQL (5432)", "Redis (6379)", "SQL Server (1433)"}));
    // Equal values (no service type) A to Z, as in Databases.
    QCOMPARE(childRows(find(view, QStringLiteral("Windows resources"))).first(), QStringLiteral("Active user name"));
    QTest::mouseClick(header->viewport(), Qt::LeftButton, {}, ports);
    QTest::mouseClick(header->viewport(), Qt::LeftButton, {}, ports);
    // Built again while sorted (another profile shown): still sorted, the groups still in place.
    section(window)->showProfile(defaultProfileKey);
    QCOMPARE(topRows(view), groups);
    QCOMPARE(childRows(find(view, QStringLiteral("Web"))),
             QStringList({"HTTPS (8443)", "HTTP (8080)", "HTTPS (443)", "HTTP (80)"}));
}

void TestProfileSettings::the_search_finds_a_service_by_its_port()
{
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    section(window)->findChild<QLineEdit*>()->setText(QStringLiteral("3306"));
    QTreeWidget* view = tree(window);
    QStringList rows;
    for (QTreeWidgetItem* item : view->findItems(QStringLiteral("*"), Qt::MatchWildcard | Qt::MatchRecursive)) {
        if (!item->isHidden()) {
            rows.append(shown(item));
        }
    }
    QCOMPARE(rows, QStringList({"Databases", "MySQL (3306)"}));
}

void TestProfileSettings::the_expand_collapse_button_opens_all_groups_then_closes_them()
{
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    QTreeWidget* view = tree(window);
    QToolButton* toggle = iconButton(section(window), QStringLiteral("Expand/Collapse"));
    QVERIFY(toggle != nullptr);
    QCOMPARE(openGroups(view).size(), groupCount(view));
    toggle->click();
    QVERIFY(openGroups(view).isEmpty());
    // One closed: all open.
    find(view, QStringLiteral("Email"))->setExpanded(true);
    toggle->click();
    QCOMPARE(openGroups(view).size(), groupCount(view));
    // While a search is typed in, only the groups shown.
    section(window)->findChild<QLineEdit*>()->setText(QStringLiteral("imap"));
    toggle->click();
    QVERIFY(!find(view, QStringLiteral("Email"))->isExpanded());
    // The search over: the others as they were, Email closed by the person.
    section(window)->findChild<QLineEdit*>()->clear();
    QVERIFY(find(view, QStringLiteral("Databases"))->isExpanded());
    QVERIFY(!find(view, QStringLiteral("Email"))->isExpanded());
}

void TestProfileSettings::the_open_groups_are_remembered_and_all_open_the_first_time()
{
    {
        SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
        QCOMPARE(openGroups(tree(window)).size(), groupCount(tree(window)));
        find(tree(window), QStringLiteral("Databases"))->setExpanded(false);
        find(tree(window), QStringLiteral("Web"))->setExpanded(false);
        find(tree(window), QStringLiteral("Web"))->setExpanded(true);
    }
    SettingsWindow again({.settings = *m_settings, .appearance = *m_appearance});
    QVERIFY(!find(tree(again), QStringLiteral("Databases"))->isExpanded());
    QVERIFY(find(tree(again), QStringLiteral("Web"))->isExpanded());
    QCOMPARE(openGroups(tree(again)).size(), groupCount(tree(again)) - 1);
}

void TestProfileSettings::a_search_opens_groups_only_while_it_lasts()
{
    {
        SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
        QTreeWidget* view = tree(window);
        QTreeWidgetItem* email = find(view, QStringLiteral("Email"));
        email->setExpanded(false);
        auto* field = section(window)->findChild<QLineEdit*>();
        field->setText(QStringLiteral("imap"));
        QVERIFY(email->isExpanded());
        field->clear();
        QVERIFY(!email->isExpanded());
        QCOMPARE(openGroups(view).size(), groupCount(view) - 1);
    }
    SettingsWindow again({.settings = *m_settings, .appearance = *m_appearance});
    QVERIFY(!find(tree(again), QStringLiteral("Email"))->isExpanded());
}

void TestProfileSettings::the_columns_always_fill_the_list_and_a_wider_column_narrows_the_next()
{
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    window.showSection(settings_sections::profiles);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    QTreeWidget* view = tree(window);
    const auto total = [view] {
        int sum = 0;
        for (int column = 0; column < view->columnCount(); ++column) {
            sum += view->columnWidth(column);
        }
        return sum;
    };
    QTRY_COMPARE(total(), view->viewport()->width());
    // Room to drag in: a wider window, every column keeping its share.
    window.resize(window.width() + 400, window.height());
    QTRY_COMPARE(total(), view->viewport()->width());
    QTRY_VERIFY(view->columnWidth(1) > view->header()->sectionSizeHint(1) + 30);
    const int name = view->columnWidth(0);
    const int ports = view->columnWidth(1);
    const int protocol = view->columnWidth(2);
    const int type = view->columnWidth(3);
    // Each as a drag of a column's right edge. Ports 30 narrower: Protocol gets the room.
    view->header()->resizeSection(1, ports - 30);
    QCOMPARE(view->columnWidth(2), protocol + 30);
    QCOMPARE(total(), view->viewport()->width());
    // Ports 20 wider: Protocol, the next one, gives the room; Name and Service type stay.
    view->header()->resizeSection(1, ports - 10);
    QCOMPARE(view->columnWidth(0), name);
    QCOMPARE(view->columnWidth(1), ports - 10);
    QCOMPARE(view->columnWidth(2), protocol + 10);
    QCOMPARE(view->columnWidth(3), type);
    QCOMPARE(total(), view->viewport()->width());
    QVERIFY(!view->horizontalScrollBar()->isVisible());
    // A narrower window: still exactly the list's width.
    window.resize(window.width() - 120, window.height());
    QTRY_COMPARE(total(), view->viewport()->width());
}

void TestProfileSettings::the_columns_keep_their_shares_through_a_narrow_window_and_a_drag_is_remembered()
{
    const QSize size(1000, 700); // above the Settings window's smallest size, 760 by 632
    const auto widths = [](QTreeWidget* view) {
        QList<int> each;
        for (int column = 0; column < view->columnCount(); ++column) {
            each.append(view->columnWidth(column));
        }
        return each;
    };
    QList<int> dragged;
    {
        SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
        window.showSection(settings_sections::profiles);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        // After it shows: the window takes its first size as it shows.
        window.resize(size);
        QTest::qWait(50);
        QTreeWidget* view = tree(window);
        // The four columns share the list; Conversation, last, keeps its own width.
        QTRY_COMPARE(view->columnWidth(0) + view->columnWidth(1) + view->columnWidth(2) + view->columnWidth(3),
                     view->viewport()->width() - view->columnWidth(4));
        const QList<int> before = widths(view);
        // Narrower than the columns' least widths, then back (the owner's screenshot of 1.0.58): nothing lost.
        window.resize(window.minimumWidth(), size.height());
        QTest::qWait(50);
        window.resize(size);
        QTRY_COMPARE(widths(view), before);
        QVERIFY(!m_settings->contains(QStringLiteral("profiles/column-shares")));
        // A drag of Ports' edge sets the shares and stores them.
        view->header()->resizeSection(1, before.at(1) + 20);
        dragged = widths(view);
        QCOMPARE(m_settings->value(QStringLiteral("profiles/column-shares")).toList().size(), 4);
        // A larger window and back: the dragged widths again.
        window.resize(size.width() + 600, size.height() + 200);
        QTest::qWait(50);
        window.resize(size);
        QTRY_COMPARE(widths(view), dragged);
        window.reject();
    }
    SettingsWindow again({.settings = *m_settings, .appearance = *m_appearance});
    again.showSection(settings_sections::profiles);
    again.resize(size);
    again.show();
    QVERIFY(QTest::qWaitForWindowExposed(&again));
    QTRY_COMPARE(widths(tree(again)), dragged);
}

void TestProfileSettings::the_columns_start_at_the_owners_shares()
{
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    window.showSection(settings_sections::profiles);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    QTreeWidget* view = tree(window);
    const int room = view->viewport()->width() - view->columnWidth(4);
    const double shares[] = {376.0 / 735, 116.0 / 735, 94.0 / 735};
    for (int column = 0; column < 3; ++column) {
        QVERIFY(std::abs(view->columnWidth(column) - shares[column] * room) <= 1.0);
    }
}

void TestProfileSettings::the_section_opens_with_the_profile_last_shown_there()
{
    // The owner, 3 December 2026: the profile last shown here, also after Cancel; when it is gone, the main window's.
    {
        SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
        section(window)->showProfile(QStringLiteral("web"));
        window.reject();
    }
    {
        SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
        QCOMPARE(section(window)->findChild<QComboBox*>()->currentData().toString(), QStringLiteral("web"));
        window.reject();
    }
    m_settings->setValue(QStringLiteral("profiles/shown"), QStringLiteral("gone"));
    setChosenProfileKey(*m_settings, allServicesProfileKey);
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    QCOMPARE(section(window)->findChild<QComboBox*>()->currentData().toString(), allServicesProfileKey);
}

void TestProfileSettings::the_conversation_column_shows_an_active_conversation_and_sorts_them_first()
{
    // A row by its name alone.
    const auto named = [](QTreeWidget* view, const QString& name) {
        const QList<QTreeWidgetItem*> found = view->findItems(name, Qt::MatchExactly | Qt::MatchRecursive);
        return found.isEmpty() ? nullptr : found.first();
    };
    // The owner's mockup and Q98 (3 December 2026): the chat icon on a service whose conversation the scan holds.
    {
        SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
        window.showSection(settings_sections::profiles);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        QTreeWidget* view = tree(window);
        QCOMPARE(view->columnCount(), 5);
        QCOMPARE(view->headerItem()->toolTip(4), QStringLiteral("Conversation"));
        QVERIFY(!view->headerItem()->icon(4).isNull());
        QVERIFY(view->columnWidth(4) <= view->indentation());
        QVERIFY(!named(view, QStringLiteral("DirectAdmin"))->icon(4).isNull());
        QVERIFY(named(view, QStringLiteral("FTP"))->icon(4).isNull());
        QVERIFY(named(view, QStringLiteral("File transfer"))->icon(4).isNull());
        // Sorted by it: in a group, the services with a conversation first.
        QTreeWidgetItem* homeServers = named(view, QStringLiteral("Home Servers"));
        view->sortByColumn(4, Qt::AscendingOrder);
        bool before = true;
        for (int at = 0; at < homeServers->childCount(); ++at) {
            const bool active = !homeServers->child(at)->icon(4).isNull();
            QVERIFY(before || !active);
            before = active;
        }
        QVERIFY(!homeServers->child(0)->icon(4).isNull());
        window.reject();
    }
    // Switched off: no icon (the owner, Q98).
    ScanSetup setup = readScanSetup(*m_settings);
    for (ServiceEntry& service : setup.services.services) {
        if (service.key == QLatin1String("directadmin")) {
            service.fingerprintOn = false;
        }
    }
    writeScanSetup(*m_settings, setup);
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    QVERIFY(named(tree(window), QStringLiteral("DirectAdmin"))->icon(4).isNull());
    QVERIFY(!named(tree(window), QStringLiteral("cPanel"))->icon(4).isNull());
}

void TestProfileSettings::a_double_click_on_a_service_opens_its_window()
{
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    window.showSection(settings_sections::profiles);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    QTreeWidget* view = tree(window);
    QHeaderView* header = view->header();
    const auto at = [view, header](QTreeWidgetItem* item, int column, int x) {
        view->scrollToItem(item);
        return QPoint(header->sectionViewportPosition(column) + x, view->visualItemRect(item).center().y());
    };
    QTreeWidgetItem* mysql = find(view, QStringLiteral("MySQL (3306)"));
    // A Windows resource opens like any row (the owner, 2 December 2026): its name.
    QString named;
    auto* renaming = new QTimer(this);
    connect(renaming, &QTimer::timeout, this, [renaming, &named] {
        for (QWidget* each : QApplication::topLevelWidgets()) {
            if (auto* name = qobject_cast<NameDialog*>(each); name != nullptr && name->isVisible()) {
                named = name->findChild<QLineEdit*>(QStringLiteral("name"))->text();
                renaming->stop();
                name->reject();
            }
        }
    });
    renaming->start(10);
    QTest::mouseDClick(view->viewport(), Qt::LeftButton, {},
                       at(find(view, QStringLiteral("NetBIOS group")), 0, view->columnWidth(0) - 10));
    QTRY_COMPARE(named, QStringLiteral("NetBIOS group"));
    // On the tick box and on a group: nothing.
    const Qt::CheckState ticked = mysql->checkState(0);
    QTest::mouseDClick(view->viewport(), Qt::LeftButton, {}, at(mysql, 0, 2 * view->indentation() + 4));
    QTest::mouseDClick(view->viewport(), Qt::LeftButton, {}, at(find(view, QStringLiteral("Email")), 0, 120));
    QTest::qWait(50);
    QCOMPARE(window.currentSection(), settings_sections::profiles);
    mysql->setCheckState(0, ticked);
    // On its Ports cell: the service's window, with MySQL in it.
    QString shown;
    auto* timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, [timer, &shown] {
        for (QWidget* each : QApplication::topLevelWidgets()) {
            if (auto* edit = qobject_cast<ServiceWindow*>(each); edit != nullptr && edit->isVisible()) {
                shown = edit->findChild<QLineEdit*>(QStringLiteral("name"))->text();
                timer->stop();
                edit->reject();
            }
        }
    });
    timer->start(10);
    QTest::mouseDClick(view->viewport(), Qt::LeftButton, {}, at(mysql, 1, 5));
    QTRY_COMPARE(shown, QStringLiteral("MySQL"));
}

void TestProfileSettings::a_click_selects_the_whole_row()
{
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    window.showSection(settings_sections::profiles);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    QTreeWidget* view = tree(window);
    QTreeWidgetItem* mysql = find(view, QStringLiteral("MySQL (3306)"));
    view->scrollToItem(mysql);
    const QPoint ports(view->header()->sectionViewportPosition(1) + 5, view->visualItemRect(mysql).center().y());
    QTest::mouseClick(view->viewport(), Qt::LeftButton, {}, ports);
    const QModelIndexList chosen = view->selectionModel()->selectedIndexes();
    QCOMPARE(chosen.size(), view->columnCount());
    QCOMPARE(view->selectedItems(), QList<QTreeWidgetItem*>({mysql}));
}

void TestProfileSettings::the_grey_of_the_groups_follows_a_theme_switch()
{
    m_appearance->setTheme(Theme::Light);
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    QTreeWidgetItem* group = find(tree(window), QStringLiteral("Databases"));
    const auto band = [group] { return group->background(0).color().lightness(); };
    // Light grey on white; a grey lighter than the dark list, but still dark.
    QVERIFY(band() > 200 && band() < 255);
    // The list hears of the theme through the event loop, as in the program.
    m_appearance->setTheme(Theme::Dark);
    QTRY_VERIFY(band() < 100);
    QVERIFY(band() > tree(window)->palette().color(QPalette::Base).lightness());
    m_appearance->setTheme(Theme::Light);
    QTRY_VERIFY(band() > 200 && band() < 255);
}

void TestProfileSettings::hide_unused_hides_the_services_without_a_tick_and_the_groups_left_empty()
{
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    QTreeWidget* view = tree(window);
    QToolButton* eye = iconButton(section(window), QStringLiteral("Hide unused"));
    QVERIFY(eye != nullptr);
    QVERIFY(eye->isCheckable());
    QVERIFY(!eye->isChecked());
    QVERIFY(!find(view, QStringLiteral("MongoDB (27017)"))->isHidden());
    eye->click();
    QVERIFY(eye->isChecked());
    // Default ticks the shares, the NetBIOS group and FTP among others; nothing of Databases.
    QVERIFY(!find(view, QStringLiteral("Shared folders and printers"))->isHidden());
    QVERIFY(find(view, QStringLiteral("Active user name"))->isHidden());
    QVERIFY(!find(view, QStringLiteral("FTP (21)"))->isHidden());
    QVERIFY(find(view, QStringLiteral("NFS (2049)"))->isHidden());
    QVERIFY(!find(view, QStringLiteral("File transfer"))->isHidden());
    QVERIFY(find(view, QStringLiteral("MongoDB (27017)"))->isHidden());
    QVERIFY(find(view, QStringLiteral("Databases"))->isHidden());
    // Released: everything again.
    eye->click();
    QVERIFY(!eye->isChecked());
    QVERIFY(!find(view, QStringLiteral("Databases"))->isHidden());
    QVERIFY(!find(view, QStringLiteral("MongoDB (27017)"))->isHidden());
    QVERIFY(!find(view, QStringLiteral("Active user name"))->isHidden());
}

void TestProfileSettings::hide_unused_works_with_the_search_and_stays_for_other_profiles_and_the_next_time()
{
    {
        SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
        QTreeWidget* view = tree(window);
        iconButton(section(window), QStringLiteral("Hide unused"))->click();
        auto* field = section(window)->findChild<QLineEdit*>();
        field->setText(QStringLiteral("ftp"));
        QVERIFY(!find(view, QStringLiteral("FTP (21)"))->isHidden());
        QVERIFY(find(view, QStringLiteral("FTPS (990)"))->isHidden());
        field->clear();
        QVERIFY(find(view, QStringLiteral("MongoDB (27017)"))->isHidden());
        // Another profile: still hidden.
        QCOMPARE(section(window)->addProfile(QStringLiteral("Second")), QString());
        section(window)->showProfile(defaultProfileKey);
        QVERIFY(find(view, QStringLiteral("MongoDB (27017)"))->isHidden());
    }
    SettingsWindow again({.settings = *m_settings, .appearance = *m_appearance});
    QVERIFY(iconButton(section(again), QStringLiteral("Hide unused"))->isChecked());
    QVERIFY(find(tree(again), QStringLiteral("MongoDB (27017)"))->isHidden());
}

void TestProfileSettings::a_tick_taken_off_while_hidden_keeps_its_row_until_the_list_is_shown_again()
{
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    QTreeWidget* view = tree(window);
    QToolButton* eye = iconButton(section(window), QStringLiteral("Hide unused"));
    eye->click();
    QTreeWidgetItem* ftp = find(view, QStringLiteral("FTP (21)"));
    ftp->setCheckState(0, Qt::Unchecked);
    QVERIFY(!ftp->isHidden());
    // A slip: ticked again on the spot.
    ftp->setCheckState(0, Qt::Checked);
    ftp->setCheckState(0, Qt::Unchecked);
    eye->click();
    eye->click();
    QVERIFY(find(view, QStringLiteral("FTP (21)"))->isHidden());
}

void TestProfileSettings::a_click_on_a_group_only_chooses_it()
{
    // The arrow before it and the Left and Right keys open and close it (the owner, 2 December 2026).
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    window.showSection(settings_sections::profiles);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    QTreeWidget* view = tree(window);
    QTreeWidgetItem* web = find(view, QStringLiteral("Web"));
    QVERIFY(web->isExpanded());
    view->scrollToItem(web);
    const QPoint name(view->header()->sectionViewportPosition(0) + view->header()->sectionSize(0) / 2,
                      view->visualItemRect(web).center().y());
    QTest::mouseClick(view->viewport(), Qt::LeftButton, {}, name);
    QVERIFY(web->isExpanded());
    QCOMPARE(view->selectedItems(), QList<QTreeWidgetItem*>({web}));
    view->setFocus();
    QTest::keyClick(view, Qt::Key_Left);
    QVERIFY(!web->isExpanded());
    QTest::keyClick(view, Qt::Key_Right);
    QVERIFY(web->isExpanded());
}

void TestProfileSettings::space_ticks_all_chosen_rows_when_one_is_not_ticked_and_else_none()
{
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    window.showSection(settings_sections::profiles);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    QTreeWidget* view = tree(window);
    view->setFocus();
    // The owner's case: every row chosen, the current one a ticked Windows resource.
    QTreeWidgetItem* shares = find(view, QStringLiteral("Shared folders and printers"));
    QCOMPARE(shares->checkState(0), Qt::Checked);
    view->setCurrentItem(shares);
    view->selectAll();
    int rows = 0;
    for (QTreeWidgetItem* item : view->findItems(QStringLiteral("*"), Qt::MatchWildcard | Qt::MatchRecursive)) {
        rows += item->childCount() == 0 ? 1 : 0;
    }
    QTest::keyClick(view, Qt::Key_Space);
    QCOMPARE(ticked(view).size(), rows);
    QTest::keyClick(view, Qt::Key_Space);
    QVERIFY(ticked(view).isEmpty());
    window.accept();
    const ScanProfile kept = *readScanSetup(*m_settings).profile(defaultProfileKey);
    QVERIFY(kept.services.isEmpty() && !kept.shares && !kept.netbiosGroup && !kept.user && !kept.date);
}

void TestProfileSettings::select_and_deselect_tick_the_chosen_rows_and_the_rows_of_a_chosen_group()
{
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    ProfilesSection* profiles = section(window);
    QTreeWidget* view = tree(window);
    // The Windows resources group stands for its four rows, as any group does.
    find(view, QStringLiteral("Windows resources"))->setSelected(true);
    find(view, QStringLiteral("MySQL (3306)"))->setSelected(true);
    profiles->tickChosen(true);
    for (const QString& row : {QStringLiteral("Shared folders and printers"), QStringLiteral("NetBIOS group"),
                               QStringLiteral("Active user name"), QStringLiteral("Date, time, time zone"),
                               QStringLiteral("MySQL (3306)")}) {
        QCOMPARE(find(view, row)->checkState(0), Qt::Checked);
    }
    QCOMPARE(find(view, QStringLiteral("Windows resources"))->checkState(0), Qt::Checked);
    QCOMPARE(find(view, QStringLiteral("Redis (6379)"))->checkState(0), Qt::Unchecked);
    profiles->tickChosen(false);
    QCOMPARE(find(view, QStringLiteral("Windows resources"))->checkState(0), Qt::Unchecked);
    QCOMPARE(find(view, QStringLiteral("MySQL (3306)"))->checkState(0), Qt::Unchecked);
    window.accept();
    const ScanProfile kept = *readScanSetup(*m_settings).profile(defaultProfileKey);
    QVERIFY(!kept.shares && !kept.netbiosGroup && !kept.services.contains(QStringLiteral("mysql")));
}

#include "test_profile_settings.moc"
