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
#include "name_dialog.h"
#include "service_list.h"
#include "scan_profiles.h"
#include "settings/appearance.h"
#include "settings/info_pane.h"
#include "settings/pane_splitter.h"
#include "settings/program_scale.h"
#include "settings/theme.h"
#include "settings/round_button.h"
#include "settings/section_profiles.h"
#include "settings/service_actions.h"
#include "settings/service_drag.h"
#include "settings/service_window.h"
#include "settings/settings_section_registry.h"
#include "settings/settings_window.h"

#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QFile>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMenu>
#include <QPushButton>
#include <QSettings>
#include <QSplitter>
#include <QTemporaryDir>
#include <QTimer>
#include <QScrollArea>
#include <QScrollBar>
#include <QToolButton>
#include <QTreeWidget>
#include <QtTest>

#include <functional>
#include <memory>

// --- Version ------------------------------------------------------------
// test_service_settings.cpp 1.5.150

// --- Version history ----------------------------------------------------
// v1.5.150: The strip's tab: its width, gaps and colour (changelist DH)
// v1.5.148: The service window has minimize and maximize (changelist DF)
// v1.5.144: The key of View > Show the Details pane opens and closes the info pane, here only (changelist DB)
// v1.5.142: The boxes are CMessageBoxes (changelist CZ)
// v1.5.141: The strip stays while the pane is open, points left, is clicked only (changelist CY)
// v1.5.140: The Details pane opens outward: grows, moves, follows the section, divider, triangle (changelist CX)
// v1.5.131: Delete stored data is gone: the factory reset replaces it (test_settings_window, changelist CO)
// v1.3.122: A tick in the list turns Apply on, and off again when ticked back (changelist CI)
// v1.3.120: POST and SHOW stand in a step's command list; 58 services exported
// v1.3.113: Delete stored data is in Settings > General (changelist BX)
// v1.3.109: The Keyboard shortcuts section in the sidebar
// v1.2.88: The sidebar starts at the top of the profile's dropdown
// v1.2.87: The rightmost of OK, Apply and Cancel ends where Search ends, whichever the desktop puts there
// v1.2.85: The empty "Choose…" step; the conversation's message below the frame, a toggle
// v1.2.84: [+] in a window without spare room grows it one row
// v1.2.83: From 9 steps on the steps scroll and the window keeps its height
// v1.2.81: [+] and [×] make the open window a row taller or shorter, its spare room kept
// v1.2.80: The Fingerprint checkbox; [×] greyed on the last step
// v1.2.79: A wider window widens the fields, not the profiles
// v1.2.78: A taller window keeps the frame's height
// v1.2.77: A service with a conversation opens with it showing
// v1.2.76: The profiles beside the fields, the conversation below over the full width; only it grows
// v1.2.75: The service window in two columns; "Fingerprint >>>"
// v1.2.73: A fingerprint is a service whose conversation opens below its ports; no Fingerprints section (D-016)
// v1.1.72: The Windows resources' group is one of the list's groups
// v1.1.70: Space ticks all chosen services when one of them is not
// v1.1.69: The services of the program's file; Import adds only; Restore Defaults reads the file; no predefined
//          group, no Restore predefined services, no 1.0.32 file
// v1.1.66: The name window is NameDialog
// v1.1.61: Fingerprints in the sidebar
// v1.0.58: The Settings margins 12 pixels on all four sides
// v1.0.56: The round buttons 28 pixels, the dots centred
// v1.0.55: (i) and the three dots are round buttons
// v1.0.54: The three dots as large as (i)
// v1.0.53: The layout lines up; the closed pane's strip and tab; the three dots' menu inside the window
// v1.0.50: Search in port ranges; the info pane
// v1.0.49: Several rows, Move to group, Export of a choice, the dragged picture, keys
// v1.0.48: In profiles: in the service window; no red line for empty ports
// v1.0.47: The services in Profiles, Services: the service window, groups, Export, Import and the predefined list
// v1.0.41: The profiles a service is ticked in
// v1.0.35: The services list: tree, edit part, groups, Export and Import
// v1.0.32: Initial release

using namespace chrono_ip_scanner;

namespace {

// Clicks the button with this text in the next message box that shows.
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
                    timer->deleteLater();
                    timer->stop();
                    choice->click();
                    return;
                }
            }
        }
    });
    timer->start(10);
}

// Does this to the next window of the kind that shows.
template<typename Window>
void inNext(std::function<void(Window*)> act)
{
    auto* timer = new QTimer;
    QObject::connect(timer, &QTimer::timeout, timer, [timer, act] {
        for (QWidget* each : QApplication::topLevelWidgets()) {
            if (auto* window = qobject_cast<Window*>(each); window != nullptr && window->isVisible()) {
                timer->deleteLater();
                timer->stop();
                act(window);
                return;
            }
        }
    });
    timer->start(10);
}

// Types a name in the next name window and presses OK.
void nameNext(const QString& name)
{
    inNext<NameDialog>([name](NameDialog* window) {
        window->findChild<QLineEdit*>(QStringLiteral("name"))->setText(name);
        window->accept();
    });
}

QPushButton* okOf(ServiceWindow* window)
{
    return window->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Ok);
}

QLineEdit* fieldOf(QWidget* window, const QString& name)
{
    return window->findChild<QLineEdit*>(name);
}

// A row by its Name, a service or a group.
QTreeWidgetItem* find(QTreeWidget* tree, const QString& name)
{
    return tree->findItems(name, Qt::MatchExactly | Qt::MatchRecursive).value(0);
}

QStringList topLevel(QTreeWidget* tree)
{
    QStringList texts;
    for (int at = 0; at < tree->topLevelItemCount(); ++at) {
        texts.append(tree->topLevelItem(at)->text(0));
    }
    return texts;
}

} // namespace

class TestServiceSettings : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase() { setUpApplication(); }
    void init();
    void cleanup();
    void the_section_is_profiles_services_and_services_is_gone();
    void the_grid_shows_the_groups_then_the_services_outside_them();
    void edit_opens_the_service_window_and_ok_keeps_the_change();
    void cancel_in_the_service_window_changes_nothing();
    void ok_waits_until_the_service_is_right();
    void a_usual_port_proposes_its_type_until_one_is_chosen();
    void a_new_service_takes_the_group_of_what_is_chosen();
    void a_new_service_and_group_show_also_while_hide_unused_is_pushed_in();
    void a_service_is_deleted_after_asking();
    void in_profiles_shows_the_ticks_and_ok_keeps_them();
    void a_tick_in_the_list_turns_apply_on_and_off();
    void several_rows_grey_edit_and_delete_asks_once();
    void chosen_services_move_to_a_group_and_export_alone();
    void the_dragged_picture_is_30_percent_opaque();
    void keys_in_the_list();
    void search_finds_a_number_inside_a_port_range();
    void the_info_pane_shows_the_chosen_row_and_is_remembered();
    void the_details_key_opens_and_closes_the_info_pane_here_only();
    void the_layout_lines_up_and_the_closed_pane_opens_from_its_strip();
    void an_empty_ports_field_shows_no_red_line_a_wrong_port_does();
    void a_group_with_services_stays_and_an_empty_one_is_deleted_after_asking();
    void groups_are_added_and_renamed();
    void export_and_import_adds_only();
    void an_old_or_broken_file_changes_nothing();
    void ok_keeps_and_cancel_takes_back();
    void restore_defaults_overwrites_what_the_file_holds_and_keeps_the_rest();
    void every_row_the_windows_resources_too_is_deleted_renamed_moved_and_restored();
    void a_fingerprint_is_a_service_whose_conversation_opens_below_its_ports();
    void the_conversation_message_shows_while_no_step_is_accept_or_reject();

private:
    ProfilesSection* section(SettingsWindow& window) const;
    QTreeWidget* tree(SettingsWindow& window) const;

    std::unique_ptr<QTemporaryDir> m_folder;
    std::unique_ptr<QSettings> m_settings;
    std::unique_ptr<Appearance> m_appearance;
};

void TestServiceSettings::init()
{
    m_folder = std::make_unique<QTemporaryDir>();
    QVERIFY(m_folder->isValid());
    m_settings = std::make_unique<QSettings>(m_folder->filePath(QStringLiteral("test.conf")), QSettings::IniFormat);
    m_appearance = std::make_unique<Appearance>(*m_settings);
}

void TestServiceSettings::cleanup()
{
    m_appearance.reset();
    m_settings.reset();
    m_folder.reset();
}

ProfilesSection* TestServiceSettings::section(SettingsWindow& window) const
{
    return qobject_cast<ProfilesSection*>(window.section(settings_sections::profiles));
}

QTreeWidget* TestServiceSettings::tree(SettingsWindow& window) const
{
    return section(window)->findChild<QTreeWidget*>();
}

void TestServiceSettings::the_section_is_profiles_services_and_services_is_gone()
{
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    auto* sidebar = window.findChild<QListWidget*>();
    QStringList names;
    for (int at = 0; at < sidebar->count(); ++at) {
        names.append(sidebar->item(at)->text());
    }
    QCOMPARE(names, QStringList({"General", "Performance", "Profiles, Services", "Keyboard shortcuts", "Apps"}));
}

void TestServiceSettings::the_grid_shows_the_groups_then_the_services_outside_them()
{
    ServiceList list = defaultSetup().services;
    list.services.append({.key = newServiceKey(), .name = QStringLiteral("Alpha"), .group = {},
                          .lines = {{.ports = QStringLiteral("7"), .protocol = ServiceProtocol::Udp}}, .type = {}});
    writeServiceList(*m_settings, list);
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    QCOMPARE(topLevel(tree(window)),
             QStringList({"Windows resources", "Control Panels", "Databases", "Directory", "Email", "File transfer",
                          "Home Servers", "Name and time", "Network devices", "Printing", "Remote access", "Web", "Alpha"}));
    QCOMPARE(find(tree(window), QStringLiteral("Alpha"))->text(2), QStringLiteral("UDP"));
}

void TestServiceSettings::edit_opens_the_service_window_and_ok_keeps_the_change()
{
    {
        SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
        tree(window)->setCurrentItem(find(tree(window), QStringLiteral("SMTP")));
        QString group;
        inNext<ServiceWindow>([&group](ServiceWindow* edit) {
            QCOMPARE(fieldOf(edit, QStringLiteral("name"))->text(), QStringLiteral("SMTP"));
            group = edit->findChild<QComboBox*>(QStringLiteral("group"))->currentText();
            QLineEdit* ports = fieldOf(edit, QStringLiteral("ports-0"));
            ports->selectAll();
            QTest::keyClicks(ports, QStringLiteral("2525"));
            okOf(edit)->click();
        });
        section(window)->editChosen();
        QCOMPARE(group, QStringLiteral("Email"));
        // The type stays: SMTP on another port is still asked as SMTP; the row stays chosen.
        QCOMPARE(tree(window)->currentItem()->text(0), QStringLiteral("SMTP"));
        QCOMPARE(tree(window)->currentItem()->text(1), QStringLiteral("2525"));
        window.accept();
    }
    const ServiceEntry* smtp = readServiceList(*m_settings).service(QStringLiteral("smtp"));
    QCOMPARE(smtp->lines.first().ports, QStringLiteral("2525"));
    QCOMPARE(smtp->type, QStringLiteral("smtp"));
}

void TestServiceSettings::cancel_in_the_service_window_changes_nothing()
{
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    tree(window)->setCurrentItem(find(tree(window), QStringLiteral("FTP")));
    inNext<ServiceWindow>([](ServiceWindow* edit) {
        QTest::keyClicks(fieldOf(edit, QStringLiteral("name")), QStringLiteral(" server"));
        edit->reject();
    });
    section(window)->editChosen();
    QVERIFY(find(tree(window), QStringLiteral("FTP")) != nullptr);
    QVERIFY(find(tree(window), QStringLiteral("FTP server")) == nullptr);
}

void TestServiceSettings::ok_waits_until_the_service_is_right()
{
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    QList<bool> okShown;
    inNext<ServiceWindow>([&okShown](ServiceWindow* edit) {
        okShown.append(okOf(edit)->isEnabled());
        QTest::keyClicks(fieldOf(edit, QStringLiteral("name")), QStringLiteral("NAS"));
        okShown.append(okOf(edit)->isEnabled());
        QTest::keyClicks(fieldOf(edit, QStringLiteral("ports-0")), QStringLiteral("50x"));
        okShown.append(okOf(edit)->isEnabled());
        QTest::keyClick(fieldOf(edit, QStringLiteral("ports-0")), Qt::Key_Backspace);
        okShown.append(okOf(edit)->isEnabled());
        okOf(edit)->click();
    });
    section(window)->serviceActions()->newService({});
    QCOMPARE(okShown, QList<bool>({false, false, false, true}));
    QCOMPARE(find(tree(window), QStringLiteral("NAS"))->text(1), QStringLiteral("50"));
}

void TestServiceSettings::a_usual_port_proposes_its_type_until_one_is_chosen()
{
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    QStringList seen;
    inNext<ServiceWindow>([&seen](ServiceWindow* edit) {
        auto* type = edit->findChild<QComboBox*>(QStringLiteral("type"));
        // The port lines are built again when the protocol changes: the field is looked up each time.
        const auto ports = [edit] { return fieldOf(edit, QStringLiteral("ports-0")); };
        QTest::keyClicks(fieldOf(edit, QStringLiteral("name")), QStringLiteral("Forwarded"));
        QTest::keyClicks(ports(), QStringLiteral("53"));
        seen << type->currentText() << edit->findChild<QComboBox*>(QStringLiteral("protocol-0"))->currentText();
        QTest::keyClick(ports(), Qt::Key_Backspace);
        QTest::keyClick(ports(), Qt::Key_Backspace);
        QTest::keyClicks(ports(), QStringLiteral("10025"));
        seen << type->currentText();
        // Picked by the person, the type stays whatever port is typed.
        type->setCurrentIndex(type->findData(QStringLiteral("smtp")));
        emit type->activated(type->currentIndex());
        ports()->selectAll();
        QTest::keyClicks(ports(), QStringLiteral("10026"));
        seen << type->currentText();
        okOf(edit)->click();
    });
    section(window)->serviceActions()->newService({});
    QCOMPARE(seen, QStringList({"DNS", "TCP+UDP", "Generic", "SMTP"}));
    window.accept();
    const ServiceEntry saved = readServiceList(*m_settings).services.last();
    QCOMPARE(saved.name, QStringLiteral("Forwarded"));
    QCOMPARE(saved.lines.first().ports, QStringLiteral("10026"));
    QCOMPARE(saved.type, QStringLiteral("smtp"));
}

void TestServiceSettings::a_new_service_takes_the_group_of_what_is_chosen()
{
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    const auto add = [](const QString& name, const QString& port, QString* group) {
        inNext<ServiceWindow>([name, port, group](ServiceWindow* edit) {
            *group = edit->findChild<QComboBox*>(QStringLiteral("group"))->currentText();
            QTest::keyClicks(fieldOf(edit, QStringLiteral("name")), name);
            QTest::keyClicks(fieldOf(edit, QStringLiteral("ports-0")), port);
            okOf(edit)->click();
        });
    };
    QString group;
    tree(window)->setCurrentItem(find(tree(window), QStringLiteral("IMAP")));
    add(QStringLiteral("Webmail"), QStringLiteral("8443"), &group);
    // As New > Service... does it.
    section(window)->serviceActions()->newService(QStringLiteral("email"));
    QCOMPARE(group, QStringLiteral("Email"));
    QCOMPARE(tree(window)->currentItem()->text(0), QStringLiteral("Webmail"));
    QCOMPARE(tree(window)->currentItem()->parent()->text(0), QStringLiteral("Email"));
    add(QStringLiteral("Root"), QStringLiteral("9"), &group);
    section(window)->serviceActions()->newService({});
    QCOMPARE(group, QStringLiteral("(No group)"));
    QVERIFY(tree(window)->currentItem()->parent() == nullptr);
}

void TestServiceSettings::a_new_service_and_group_show_also_while_hide_unused_is_pushed_in()
{
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    for (QToolButton* each : section(window)->findChildren<QToolButton*>()) {
        if (each->toolTip() == QStringLiteral("Hide unused")) {
            each->click();
        }
    }
    QVERIFY(find(tree(window), QStringLiteral("MongoDB"))->isHidden());
    inNext<ServiceWindow>([](ServiceWindow* edit) {
        QTest::keyClicks(fieldOf(edit, QStringLiteral("name")), QStringLiteral("NAS"));
        QTest::keyClicks(fieldOf(edit, QStringLiteral("ports-0")), QStringLiteral("5000"));
        okOf(edit)->click();
    });
    section(window)->serviceActions()->newService({});
    QVERIFY(!find(tree(window), QStringLiteral("NAS"))->isHidden());
    QCOMPARE(tree(window)->currentItem()->text(0), QStringLiteral("NAS"));
    nameNext(QStringLiteral("Lab"));
    section(window)->serviceActions()->newGroup();
    QVERIFY(!find(tree(window), QStringLiteral("Lab"))->isHidden());
    QCOMPARE(tree(window)->currentItem()->text(0), QStringLiteral("Lab"));
    // Shown again: hidden as the button says.
    section(window)->showProfile(defaultProfileKey);
    QVERIFY(find(tree(window), QStringLiteral("NAS"))->isHidden());
}

void TestServiceSettings::a_service_is_deleted_after_asking()
{
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    tree(window)->setCurrentItem(find(tree(window), QStringLiteral("Redis")));
    answerNext(QStringLiteral("No"));
    section(window)->deleteChosen();
    QVERIFY(find(tree(window), QStringLiteral("Redis")) != nullptr);
    tree(window)->setCurrentItem(find(tree(window), QStringLiteral("Redis")));
    answerNext(QStringLiteral("Yes"));
    section(window)->deleteChosen();
    QVERIFY(find(tree(window), QStringLiteral("Redis")) == nullptr);
}

void TestServiceSettings::a_group_with_services_stays_and_an_empty_one_is_deleted_after_asking()
{
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    tree(window)->setCurrentItem(find(tree(window), QStringLiteral("Databases")));
    QString said;
    inNext<CMessageBox>([&said](CMessageBox* box) {
        said = box->text();
        box->accept();
    });
    section(window)->deleteChosen();
    QVERIFY(said.contains(QStringLiteral("still holds 5 services")));
    QVERIFY(find(tree(window), QStringLiteral("Databases")) != nullptr);
    nameNext(QStringLiteral("Empty"));
    section(window)->serviceActions()->newGroup();
    QCOMPARE(tree(window)->currentItem()->text(0), QStringLiteral("Empty"));
    answerNext(QStringLiteral("Yes"));
    section(window)->deleteChosen();
    QVERIFY(find(tree(window), QStringLiteral("Empty")) == nullptr);
}

void TestServiceSettings::groups_are_added_and_renamed()
{
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    nameNext(QStringLiteral("Smart home"));
    section(window)->serviceActions()->newGroup();
    nameNext(QStringLiteral("Home"));
    section(window)->editChosen();
    QVERIFY(find(tree(window), QStringLiteral("Home")) != nullptr);
    QVERIFY(find(tree(window), QStringLiteral("Smart home")) == nullptr);
    // A name another group has is refused.
    answerNext(QStringLiteral("OK"));
    nameNext(QStringLiteral("web"));
    section(window)->serviceActions()->newGroup();
    QCOMPARE(tree(window)->findItems(QStringLiteral("web"), Qt::MatchFixedString).size(), 1);
    window.accept();
    QCOMPARE(readServiceList(*m_settings).groups.size(), 13);
}

void TestServiceSettings::export_and_import_adds_only()
{
    const QString exported = m_folder->filePath(QStringLiteral("chrono-ip-scanner-services.json"));
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    ServiceActions* actions = section(window)->serviceActions();
    QCOMPARE(actions->exportTo(exported), QString());
    QFile file(exported);
    QVERIFY(file.open(QIODevice::ReadOnly));
    const auto read = readScanSetupFile(file.readAll(), nullptr);
    QVERIFY(read.has_value());
    QCOMPARE(read->services.services.size(), 58);
    // Theirs: SMTP on another port, and a service of their own.
    ServiceList theirs = defaultSetup().services;
    theirs.services = {{.key = newServiceKey(), .name = QStringLiteral("smtp"), .group = QStringLiteral("email"),
                        .lines = {{.ports = QStringLiteral("2525"), .protocol = ServiceProtocol::Tcp}}, .type = QStringLiteral("smtp")},
                       {.key = newServiceKey(), .name = QStringLiteral("Robot"), .group = {},
                        .lines = {{.ports = QStringLiteral("8000"), .protocol = ServiceProtocol::Tcp}}, .type = {}}};
    const QString theirFile = m_folder->filePath(QStringLiteral("theirs.json"));
    QFile out(theirFile);
    QVERIFY(out.open(QIODevice::WriteOnly));
    out.write(scanSetupFile(theirs, {}));
    out.close();
    // Only what is not there yet comes in: my SMTP stays on 25 (the owner, 2 December 2026).
    QCOMPARE(actions->importFrom(theirFile), QString());
    QCOMPARE(find(tree(window), QStringLiteral("SMTP"))->text(1), QStringLiteral("25"));
    QVERIFY(find(tree(window), QStringLiteral("Robot")) != nullptr);
    QVERIFY(find(tree(window), QStringLiteral("IMAP")) != nullptr);
}

void TestServiceSettings::an_old_or_broken_file_changes_nothing()
{
    const QString former = m_folder->filePath(QStringLiteral("former.json"));
    QFile file(former);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write(R"({"program": "Chrono IP Scanner", "format": 1, "services": [{"name": "NAS", "group": "Smart home",
               "on": true, "ports": [{"ports": "5000", "protocol": "TCP"}]}]})");
    file.close();
    const QString broken = m_folder->filePath(QStringLiteral("broken.json"));
    QFile damaged(broken);
    QVERIFY(damaged.open(QIODevice::WriteOnly));
    damaged.write("{\"program\": \"Chrono IP Scanner\", \"format\": 3, \"services\": [");
    damaged.close();
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    ServiceActions* actions = section(window)->serviceActions();
    const int before = tree(window)->topLevelItemCount();
    QVERIFY(!actions->importFrom(former).isEmpty());
    QVERIFY(!actions->importFrom(broken).isEmpty());
    QVERIFY(!actions->importFrom(m_folder->filePath(QStringLiteral("missing.json"))).isEmpty());
    QCOMPARE(tree(window)->topLevelItemCount(), before);
}

void TestServiceSettings::ok_keeps_and_cancel_takes_back()
{
    {
        SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
        nameNext(QStringLiteral("Lab"));
        section(window)->serviceActions()->newGroup();
        window.reject();
    }
    QCOMPARE(readServiceList(*m_settings).groups.size(), 12);
    {
        SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
        nameNext(QStringLiteral("Lab"));
        section(window)->serviceActions()->newGroup();
        window.accept();
    }
    QCOMPARE(readServiceList(*m_settings).groups.size(), 13);
}

void TestServiceSettings::restore_defaults_overwrites_what_the_file_holds_and_keeps_the_rest()
{
    ServiceList list = defaultSetup().services;
    for (ServiceEntry& each : list.services) {
        if (each.key == QLatin1String("smtp")) {
            each.lines.first().ports = QStringLiteral("2525");
        }
    }
    list.services.removeIf([](const ServiceEntry& each) { return each.key == QLatin1String("pop3"); });
    list.services.append({.key = newServiceKey(), .name = QStringLiteral("Robot"), .group = {},
                          .lines = {{.ports = QStringLiteral("8000"), .protocol = ServiceProtocol::Tcp}}, .type = {}});
    writeServiceList(*m_settings, list);
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    QCOMPARE(find(tree(window), QStringLiteral("SMTP"))->text(1), QStringLiteral("2525"));
    // Restore Defaults reads the program's services file (the owner, 2 December 2026).
    section(window)->showDefaults();
    QCOMPARE(find(tree(window), QStringLiteral("SMTP"))->text(1), QStringLiteral("25"));
    QVERIFY(find(tree(window), QStringLiteral("POP3")) != nullptr);
    QVERIFY(find(tree(window), QStringLiteral("Robot")) != nullptr);
    window.reject();
    QCOMPARE(readServiceList(*m_settings).service(QStringLiteral("smtp"))->lines.first().ports, QStringLiteral("2525"));
}

void TestServiceSettings::in_profiles_shows_the_ticks_and_ok_keeps_them()
{
    {
        SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
        tree(window)->setCurrentItem(find(tree(window), QStringLiteral("SSH")));
        QList<Qt::CheckState> seen;
        bool allChangeable = true;
        inNext<ServiceWindow>([&seen, &allChangeable](ServiceWindow* edit) {
            auto* list = edit->findChild<QListWidget*>(QStringLiteral("profiles"));
            QListWidgetItem* standard = list->findItems(QStringLiteral("Default"), Qt::MatchExactly).value(0);
            QListWidgetItem* all = list->findItems(QStringLiteral("All services"), Qt::MatchExactly).value(0);
            seen << standard->checkState() << all->checkState();
            allChangeable = all->flags().testFlag(Qt::ItemIsEnabled);
            standard->setCheckState(Qt::Checked);
            okOf(edit)->click();
        });
        section(window)->editChosen();
        QCOMPARE(seen, QList<Qt::CheckState>({Qt::Unchecked, Qt::Checked}));
        // All services is a profile like the others: its tick can be changed (the owner).
        QVERIFY(allChangeable);
        // The list shows the tick at once.
        QCOMPARE(find(tree(window), QStringLiteral("SSH"))->checkState(0), Qt::Checked);
        // A new service starts in no profile.
        QList<Qt::CheckState> fresh;
        inNext<ServiceWindow>([&fresh](ServiceWindow* edit) {
            auto* list = edit->findChild<QListWidget*>(QStringLiteral("profiles"));
            fresh << list->findItems(QStringLiteral("Default"), Qt::MatchExactly).value(0)->checkState()
                  << list->findItems(QStringLiteral("Web"), Qt::MatchExactly).value(0)->checkState();
            edit->reject();
        });
        section(window)->serviceActions()->newService({});
        QCOMPARE(fresh, QList<Qt::CheckState>({Qt::Unchecked, Qt::Unchecked}));
        window.accept();
    }
    QVERIFY(readScanSetup(*m_settings).profile(defaultProfileKey)->services.contains(QStringLiteral("ssh")));
}

void TestServiceSettings::a_tick_in_the_list_turns_apply_on_and_off()
{
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    QPushButton* apply = window.findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Apply);
    QVERIFY(!apply->isEnabled());
    QTreeWidgetItem* ssh = find(tree(window), QStringLiteral("SSH"));
    QVERIFY(ssh != nullptr);
    const Qt::CheckState before = ssh->checkState(0);
    ssh->setCheckState(0, before == Qt::Checked ? Qt::Unchecked : Qt::Checked);
    QVERIFY(apply->isEnabled());
    // Ticked back to what is saved: nothing to apply.
    find(tree(window), QStringLiteral("SSH"))->setCheckState(0, before);
    QVERIFY(!apply->isEnabled());
    window.reject();
}

void TestServiceSettings::an_empty_ports_field_shows_no_red_line_a_wrong_port_does()
{
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    QList<bool> shown;
    inNext<ServiceWindow>([&shown](ServiceWindow* edit) {
        auto* problem = edit->findChild<QLabel*>(QStringLiteral("problem"));
        QTest::keyClicks(fieldOf(edit, QStringLiteral("name")), QStringLiteral("NAS"));
        shown << problem->isVisible() << okOf(edit)->isEnabled();
        QTest::keyClicks(fieldOf(edit, QStringLiteral("ports-0")), QStringLiteral("x"));
        shown << problem->isVisible();
        // A wrong port on the second line still says so while the first line is empty.
        for (QToolButton* each : edit->findChildren<QToolButton*>()) {
            if (each->toolTip() == QStringLiteral("Add a line of ports")) {
                each->click();
                break;
            }
        }
        QTRY_VERIFY(fieldOf(edit, QStringLiteral("ports-1")) != nullptr);
        fieldOf(edit, QStringLiteral("ports-0"))->clear();
        QTest::keyClicks(fieldOf(edit, QStringLiteral("ports-1")), QStringLiteral("y"));
        shown << problem->isVisible();
        edit->reject();
    });
    section(window)->serviceActions()->newService({});
    QCOMPARE(shown, QList<bool>({false, false, true, true}));
}

void TestServiceSettings::several_rows_grey_edit_and_delete_asks_once()
{
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    QTreeWidget* view = tree(window);
    view->setCurrentItem(find(view, QStringLiteral("MySQL")));
    find(view, QStringLiteral("Redis"))->setSelected(true);
    find(view, QStringLiteral("Redis"))->setCheckState(0, Qt::Checked);
    QPushButton* edit = nullptr;
    for (QPushButton* each : section(window)->findChildren<QPushButton*>()) {
        if (each->text() == QStringLiteral("Edit...")) {
            edit = each;
        }
    }
    QVERIFY(!edit->isEnabled());
    QString asked;
    inNext<CMessageBox>([&asked](CMessageBox* box) {
        asked = box->text();
        box->button(CMessageBox::Yes)->click();
    });
    section(window)->deleteChosen();
    QVERIFY(asked.contains(QStringLiteral("2 chosen services")));
    // Both are ticked in All services, which starts with every service ticked.
    QVERIFY(asked.contains(QStringLiteral("2 of them are ticked")));
    // A chosen row hidden by Search is no longer chosen.
    view->setCurrentItem(find(view, QStringLiteral("IMAP")));
    find(view, QStringLiteral("POP3"))->setSelected(true);
    section(window)->findChild<QLineEdit*>()->setText(QStringLiteral("imap"));
    QVERIFY(!find(view, QStringLiteral("POP3"))->isSelected());
    // So is a chosen row in a group that is closed.
    section(window)->findChild<QLineEdit*>()->clear();
    view->setCurrentItem(find(view, QStringLiteral("LDAP")));
    find(view, QStringLiteral("Directory"))->setExpanded(false);
    QVERIFY(!find(view, QStringLiteral("LDAP"))->isSelected());
    QVERIFY(find(view, QStringLiteral("MySQL")) == nullptr);
    QVERIFY(find(view, QStringLiteral("Redis")) == nullptr);
}

void TestServiceSettings::chosen_services_move_to_a_group_and_export_alone()
{
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    ServiceActions* actions = section(window)->serviceActions();
    actions->moveServices({QStringLiteral("mysql"), QStringLiteral("redis")}, QStringLiteral("web"));
    QCOMPARE(find(tree(window), QStringLiteral("MySQL"))->parent()->text(0), QStringLiteral("Web"));
    QCOMPARE(find(tree(window), QStringLiteral("Redis"))->parent()->text(0), QStringLiteral("Web"));
    // Both stay chosen.
    QCOMPARE(tree(window)->selectedItems().size(), 2);
    const QString path = m_folder->filePath(QStringLiteral("two.json"));
    QCOMPARE(actions->exportTo(path, {QStringLiteral("mysql"), QStringLiteral("ssh")}), QString());
    QFile file(path);
    QVERIFY(file.open(QIODevice::ReadOnly));
    const auto read = readScanSetupFile(file.readAll(), nullptr);
    QVERIFY(read.has_value());
    QCOMPARE(read->services.services.size(), 2);
    QCOMPARE(read->services.groups.size(), 2);
    QVERIFY(read->profiles.isEmpty());
}

void TestServiceSettings::the_dragged_picture_is_30_percent_opaque()
{
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    window.showSection(settings_sections::profiles);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    QTreeWidgetItem* mysql = find(tree(window), QStringLiteral("MySQL"));
    const QImage picture = service_drag::picture(tree(window), {mysql}).toImage();
    QVERIFY(!picture.isNull());
    // The list's background drawn at 30%: no point more opaque than that.
    int most = 0;
    for (int y = 0; y < picture.height(); ++y) {
        for (int x = 0; x < picture.width(); ++x) {
            most = std::max(most, qAlpha(picture.pixel(x, y)));
        }
    }
    QVERIFY(most > 60 && most < 95);
}

void TestServiceSettings::keys_in_the_list()
{
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    window.showSection(settings_sections::profiles);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    window.activateWindow();
    QVERIFY(QTest::qWaitForWindowActive(&window));
    QTreeWidget* view = tree(window);
    view->setFocus();
    // Space: both chosen services ticked, as one of them is not.
    view->setCurrentItem(find(view, QStringLiteral("MySQL")));
    find(view, QStringLiteral("Redis"))->setSelected(true);
    QTest::keyClick(view, Qt::Key_Space);
    QCOMPARE(find(view, QStringLiteral("MySQL"))->checkState(0), Qt::Checked);
    QCOMPARE(find(view, QStringLiteral("Redis"))->checkState(0), Qt::Checked);
    // Enter: the service's window; the Settings window stays.
    view->setCurrentItem(find(view, QStringLiteral("SSH")));
    QString opened;
    inNext<ServiceWindow>([&opened](ServiceWindow* edit) {
        opened = fieldOf(edit, QStringLiteral("name"))->text();
        edit->reject();
    });
    QTest::keyClick(view, Qt::Key_Return);
    QCOMPARE(opened, QStringLiteral("SSH"));
    QVERIFY(window.isVisible());
    // Delete: asks first.
    answerNext(QStringLiteral("No"));
    QTest::keyClick(view, Qt::Key_Delete);
    QVERIFY(find(view, QStringLiteral("SSH")) != nullptr);
    // Ctrl+N: a new service; Ctrl+G: a new group.
    bool newService = false;
    inNext<ServiceWindow>([&newService](ServiceWindow* edit) {
        newService = edit->windowTitle() == QStringLiteral("New service");
        edit->reject();
    });
    // The test platform gives the window no focus back after a window over it closed, as a desktop does: given here.
    window.activateWindow();
    QVERIFY(QTest::qWaitForWindowActive(&window));
    view->setFocus();
    // Through the window, as a real key press, so the section's shortcut hears it.
    QTest::keyClick(window.windowHandle(), Qt::Key_N, Qt::ControlModifier);
    QVERIFY(newService);
    window.activateWindow();
    QVERIFY(QTest::qWaitForWindowActive(&window));
    view->setFocus();
    nameNext(QStringLiteral("Lab"));
    QTest::keyClick(window.windowHandle(), Qt::Key_G, Qt::ControlModifier);
    QVERIFY(find(view, QStringLiteral("Lab")) != nullptr);
}

void TestServiceSettings::search_finds_a_number_inside_a_port_range()
{
    ServiceList list = defaultSetup().services;
    list.services.append({.key = newServiceKey(), .name = QStringLiteral("Media"), .group = {},
                          .lines = {{.ports = QStringLiteral("8876-8889"), .protocol = ServiceProtocol::Tcp}}, .type = {}});
    writeServiceList(*m_settings, list);
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    auto* field = section(window)->findChild<QLineEdit*>();
    field->setText(QStringLiteral("8880"));
    QVERIFY(!find(tree(window), QStringLiteral("Media"))->isHidden());
    field->setText(QStringLiteral("8890"));
    QVERIFY(find(tree(window), QStringLiteral("Media"))->isHidden());
}

void TestServiceSettings::the_details_key_opens_and_closes_the_info_pane_here_only()
{
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    window.showSection(settings_sections::profiles);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    window.activateWindow();
    QVERIFY(QTest::qWaitForWindowActive(&window));
    QToolButton* info = nullptr;
    for (QToolButton* each : section(window)->findChildren<QToolButton*>()) {
        if (each->toolTip() == QStringLiteral("Details")) {
            info = each;
        }
    }
    QVERIFY(info != nullptr);
    auto* split = section(window)->findChild<QSplitter*>();
    tree(window)->setFocus();
    // Ctrl+B, the key of View > Show the Details pane, opens the pane and closes it again.
    QVERIFY(!info->isChecked());
    QTest::keyClick(tree(window), Qt::Key_B, Qt::ControlModifier);
    QVERIFY(info->isChecked());
    QTRY_VERIFY(split->sizes().value(1) > 0);
    QTest::keyClick(tree(window), Qt::Key_B, Qt::ControlModifier);
    QVERIFY(!info->isChecked());
    // On another page it does nothing to the pane.
    window.showSection(settings_sections::general);
    QApplication::processEvents();
    QTest::keyClick(window.focusWidget() != nullptr ? window.focusWidget() : &window, Qt::Key_B, Qt::ControlModifier);
    QVERIFY(!info->isChecked());
    // A key changed in Settings > Keyboard shortcuts holds as the page shows again; Ctrl+B no more.
    KeysNow keys = storedKeys(*m_settings);
    for (ActionKeys& one : keys) {
        if (one.id == QStringLiteral("show_details")) {
            one.keys = {QKeySequence(Qt::CTRL | Qt::Key_J)};
        }
    }
    storeKeys(*m_settings, keys);
    window.showSection(settings_sections::profiles);
    QApplication::processEvents();
    tree(window)->setFocus();
    QTest::keyClick(tree(window), Qt::Key_B, Qt::ControlModifier);
    QVERIFY(!info->isChecked());
    QTest::keyClick(tree(window), Qt::Key_J, Qt::ControlModifier);
    QVERIFY(info->isChecked());
    window.reject();
}

void TestServiceSettings::the_info_pane_shows_the_chosen_row_and_is_remembered()
{
    {
        SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
        window.showSection(settings_sections::profiles);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        auto* split = section(window)->findChild<QSplitter*>();
        QToolButton* info = nullptr;
        for (QToolButton* each : section(window)->findChildren<QToolButton*>()) {
            if (each->toolTip() == QStringLiteral("Details")) {
                info = each;
            }
        }
        // Closed the first time.
        QCOMPARE(split->sizes().value(1), 0);
        info->click();
        QVERIFY(split->sizes().value(1) > 0);
        auto* details = section(window)->findChild<QLabel*>(QStringLiteral("details"));
        QVERIFY(details->text().contains(QStringLiteral("Choose a service")));
        // Only this row, whatever keys an earlier test left pressed on the test platform.
        tree(window)->setCurrentItem(find(tree(window), QStringLiteral("HTTP")), 0, QItemSelectionModel::ClearAndSelect);
        QVERIFY(details->text().contains(QStringLiteral("<b>HTTP</b>")));
        QVERIFY(details->text().contains(QStringLiteral("href=\"profile:web\"")));
        // A tick in the shown profile shows in the pane at once.
        QVERIFY(!details->text().contains(QStringLiteral("href=\"profile:quick\"")));
        section(window)->showProfile(QStringLiteral("quick"));
        find(tree(window), QStringLiteral("HTTP"))->setCheckState(0, Qt::Checked);
        QVERIFY(details->text().contains(QStringLiteral("href=\"profile:quick\"")));
        // A profile in the pane shows that profile, HTTP still chosen.
        emit details->linkActivated(QStringLiteral("profile:web"));
        QCOMPARE(section(window)->shownProfile(), QStringLiteral("web"));
        QCOMPARE(tree(window)->currentItem()->text(0), QStringLiteral("HTTP"));
        tree(window)->setCurrentItem(find(tree(window), QStringLiteral("Web")), 0, QItemSelectionModel::ClearAndSelect);
        QVERIFY(details->text().contains(QStringLiteral("services,")));
        window.accept();
    }
    {
        // Open again next time; dragged shut, the button goes out.
        SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
        window.showSection(settings_sections::profiles);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        auto* split = section(window)->findChild<QSplitter*>();
        QTRY_VERIFY(split->sizes().value(1) > 0);
        split->setSizes({split->width(), 0});
        emit split->splitterMoved(split->width(), 1);
        QVERIFY(!m_settings->value(QStringLiteral("profiles/details-open")).toBool());
        // Let go: the strip comes back.
        QTest::mouseRelease(split->handle(1), Qt::LeftButton);
        QTRY_VERIFY(window.findChild<ClosedPaneStrip*>()->isVisible());
    }
}

void TestServiceSettings::the_layout_lines_up_and_the_closed_pane_opens_from_its_strip()
{
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    window.showSection(settings_sections::profiles);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    ProfilesSection* profiles = section(window);
    const auto place = [&window](const QWidget* widget) {
        return QRect(widget->mapTo(&window, QPoint(0, 0)), widget->size());
    };
    const auto button = [&window](const QString& text) {
        for (QPushButton* each : window.findChildren<QPushButton*>()) {
            if (each->text() == text && each->isVisible()) {
                return each;
            }
        }
        return static_cast<QPushButton*>(nullptr);
    };
    const QRect sidebar = place(window.findChild<QListWidget*>());
    const QRect search = place(profiles->findChild<QLineEdit*>());
    // The rightmost of OK, Apply and Cancel, in whatever order the desktop puts them.
    QRect cancel;
    for (const QPushButton* each : window.findChild<QDialogButtonBox*>()->findChildren<QPushButton*>()) {
        cancel = place(each).right() > cancel.right() ? place(each) : cancel;
    }
    // The sidebar from the profile row's top (its dropdown) to the New button's bottom (the owner, 2 December 2026).
    QVERIFY(std::abs(sidebar.top() - place(profiles->findChild<QComboBox*>()).top()) <= 1);
    QVERIFY(std::abs(sidebar.bottom() - place(button(QStringLiteral("New"))).bottom()) <= 1);
    // The last button and the list end where Search ends; a margin of 12 pixels at 100% on all four sides (Part A, section 5,
    // item 3).
    QCOMPARE(cancel.right(), search.right());
    QCOMPARE(sidebar.left(), scaledSize(12));
    QCOMPARE(sidebar.top(), scaledSize(12));
    QCOMPARE(window.width() - 1 - cancel.right(), scaledSize(12));
    QCOMPARE(window.height() - 1 - cancel.bottom(), scaledSize(12));
    QVERIFY(std::abs(place(tree(window)).right() - search.right()) <= 1);
    // Closed: the strip right of the list; a click on its tab opens the pane.
    auto* strip = window.findChild<ClosedPaneStrip*>();
    auto* split = profiles->findChild<QSplitter*>();
    QVERIFY(strip->isVisible());
    // In the window's margin, right of the list; gone while another section is shown.
    QCOMPARE(place(strip).left(), place(split).right() + 1);
    window.showSection(settings_sections::general);
    QVERIFY(!strip->isVisible());
    window.showSection(settings_sections::profiles);
    QVERIFY(strip->isVisible());
    // Its tab's triangle points right while the pane is closed, left while it is open (the owner, changelists CX and
    // CY): more ink on the side the triangle comes from.
    // The tab: 10 pixels wide at 100% in the 12-pixel right margin, 1 pixel free on each side, filled with the palette's
    // scrollbar_handle (the owner, changelist DH).
    const int gap = scaledSize(1);
    QCOMPARE(strip->width(), scaledSize(12));
    {
        const QImage tab = strip->grab().toImage();
        int wide = 0;
        int row = 0;
        // A row of the tab above its triangle: the first one in the colour, from the top.
        while (row < tab.height() && tab.pixelColor(gap, row) != themeColour(ThemeColour::ScrollbarHandle)) {
            ++row;
        }
        QVERIFY(row < tab.height());
        while (gap + wide < tab.width() && tab.pixelColor(gap + wide, row) == themeColour(ThemeColour::ScrollbarHandle)) {
            ++wide;
        }
        QCOMPARE(wide, strip->width() - 2 * gap);
        QVERIFY(tab.pixelColor(0, row) != themeColour(ThemeColour::ScrollbarHandle));
    }
    // Its tab's triangle points right while the pane is closed, left while it is open (the owner, changelists CX and
    // CY): more ink on the side the triangle comes from.
    const auto pointsRight = [strip, gap] {
        // Inside the tab only: its rows and columns are the ones in the band's colour, the triangle is the rest.
        const QImage tab = strip->grab().toImage();
        const QColor outside = tab.pixelColor(gap, 0);
        int top = 0;
        while (top < tab.height() && tab.pixelColor(gap, top) == outside) {
            ++top;
        }
        const QColor band = tab.pixelColor(gap, top);
        int wide = 0;
        while (gap + wide < tab.width() && tab.pixelColor(gap + wide, top) == band) {
            ++wide;
        }
        int left = 0;
        int right = 0;
        for (int y = top; y < tab.height() && tab.pixelColor(gap, y) != outside; ++y) {
            for (int x = 0; x < wide; ++x) {
                const QColor ink = tab.pixelColor(gap + x, y);
                const int away = std::abs(ink.red() - band.red()) + std::abs(ink.green() - band.green());
                if (2 * x + 1 < wide) {
                    left += away;
                } else if (2 * x + 1 > wide) {
                    right += away;
                }
            }
        }
        return left > right;
    };
    QVERIFY(pointsRight());
    // A click on its tab opens the pane outward: the window grows and the list keeps its width; only what the screen
    // has no room for is taken from the list (the owner, changelist CX).
    const auto details = [profiles] {
        for (QToolButton* each : profiles->findChildren<QToolButton*>()) {
            if (each->toolTip() == QStringLiteral("Details")) {
                each->click();
            }
        }
    };
    const int listBefore = split->width();
    const int windowBefore = window.width();
    const QRect room = window.screen()->availableGeometry();
    QTest::mouseClick(strip, Qt::LeftButton, {}, QPoint(1, strip->height() / 2));
    QTRY_VERIFY(split->sizes().value(1) > 0);
    // The strip stays, right of the pane in the same margin, pointing left (the owner, changelist CY).
    QTRY_VERIFY(strip->isVisible());
    QCOMPARE(place(strip).left(), place(split).right() + 1);
    QVERIFY(!pointsRight());
    const int added = split->sizes().value(1) + split->handleWidth();
    const int grown = window.width() - windowBefore;
    QVERIFY(grown > 0);
    QVERIFY(window.frameGeometry().right() <= room.right());
    QVERIFY(window.frameGeometry().left() >= room.left());
    QCOMPARE(split->sizes().value(0), listBefore - (added - grown));
    QCOMPARE(InfoPane::extraWidth(&window), grown);
    // Leaving the section narrows the window again; coming back with the pane open widens it.
    window.showSection(settings_sections::general);
    QTRY_COMPARE(window.width(), windowBefore);
    window.showSection(settings_sections::profiles);
    QTRY_COMPARE(window.width(), windowBefore + grown);
    QTRY_COMPARE(split->sizes().value(0), listBefore - (added - grown));
    // The divider keeps the window's width: the list and the pane share it.
    const QList<int> shared{split->sizes().value(0) + 10, split->sizes().value(1) - 10};
    split->setSizes(shared);
    emit split->splitterMoved(shared.value(0), 1);
    QCOMPARE(window.width(), windowBefore + grown);
    QCOMPARE(split->sizes(), shared);
    // A narrower window takes from the pane; the list keeps its width (the owner, changelist CX).
    window.resize(window.width() - 20, window.height());
    QTRY_COMPARE(split->sizes().value(1), shared.value(1) - 20);
    QCOMPARE(split->sizes().value(0), shared.value(0));
    // Its own size is the size without the pane (the owner, Q267).
    QTRY_COMPARE(InfoPane::extraWidth(&window), shared.value(1) - 20 + split->handleWidth() - (added - grown));
    window.resize(window.width() + 20, window.height());
    QTRY_COMPARE(split->sizes().value(1), shared.value(1));
    // Closed with (i): narrower by what the pane added, the list keeping the width it has.
    details();
    QTRY_VERIFY(strip->isVisible());
    QTRY_COMPARE(window.width(), windowBefore + 10);
    QCOMPARE(split->width(), listBefore + 10);
    QCOMPARE(InfoPane::extraWidth(&window), 0);
    // Dragged, the strip does nothing: it is clicked only (the owner, changelist CY).
    const QPoint onTab(1, strip->height() / 2);
    QTest::mousePress(strip, Qt::LeftButton, {}, onTab);
    QTest::mouseMove(strip, onTab + QPoint(150, 0));
    QTest::mouseRelease(strip, Qt::LeftButton, {}, onTab + QPoint(150, 0));
    QVERIFY(!m_settings->value(QStringLiteral("profiles/details-open")).toBool());
    QCOMPARE(InfoPane::extraWidth(&window), 0);
    // A click on its tab opens the pane, and the next one closes it again.
    QTest::mouseClick(strip, Qt::LeftButton, {}, onTab);
    QTRY_VERIFY(split->sizes().value(1) > 0);
    QTest::mouseClick(strip, Qt::LeftButton, {}, onTab);
    QTRY_VERIFY(!m_settings->value(QStringLiteral("profiles/details-open")).toBool());
    QTRY_VERIFY(pointsRight());
    QTest::mouseClick(strip, Qt::LeftButton, {}, onTab);
    QTRY_VERIFY(split->sizes().value(1) > 0);
    QVERIFY(m_settings->value(QStringLiteral("profiles/details-open")).toBool());
    // The three dots' menu stays inside the window.
    QRect menu;
    QTimer::singleShot(50, [&menu] {
        for (QWidget* each : QApplication::topLevelWidgets()) {
            if (auto* open = qobject_cast<QMenu*>(each); open != nullptr && open->isVisible()) {
                menu = open->geometry();
                open->close();
            }
        }
    });
    for (QToolButton* each : profiles->findChildren<QToolButton*>()) {
        if (each->toolTip() == QStringLiteral("More")) {
            each->click();
        }
    }
    QVERIFY(!menu.isNull());
    QVERIFY(menu.right() <= window.geometry().right());
    // The three dots as large as (i), square; not shown hovered once the menu is closed.
    QToolButton* info = nullptr;
    QToolButton* more = nullptr;
    for (QToolButton* each : profiles->findChildren<QToolButton*>()) {
        info = each->toolTip() == QStringLiteral("Details") ? each : info;
        more = each->toolTip() == QStringLiteral("More") ? each : more;
    }
    QCOMPARE(more->size(), info->size());
    QCOMPARE(more->width(), more->height());
    QVERIFY(!more->underMouse());
    // Both round buttons; (i) is on while the pane is open (drawn as an outline).
    QVERIFY(qobject_cast<RoundButton*>(info) != nullptr);
    QVERIFY(qobject_cast<RoundButton*>(more) != nullptr);
    QCOMPARE(info->isChecked(), split->sizes().value(1) > 0);
    // 28 pixels at 100%, no taller than the dropdown; the dots' visible middle on the circle's middle.
    QCOMPARE(more->height(), std::min(28, profiles->findChild<QComboBox*>()->sizeHint().height()));
    const QImage dots = more->grab().toImage();
    QRect ink;
    for (int y = 0; y < dots.height(); ++y) {
        for (int x = 0; x < dots.width(); ++x) {
            if (qGray(dots.pixel(x, y)) < 100) {
                ink = ink.united(QRect(x, y, 1, 1));
            }
        }
    }
    QVERIFY(!ink.isEmpty());
    QVERIFY(std::abs(ink.center().x() - dots.rect().center().x()) <= 1);
    QVERIFY(std::abs(ink.center().y() - dots.rect().center().y()) <= 1);
}

void TestServiceSettings::every_row_the_windows_resources_too_is_deleted_renamed_moved_and_restored()
{
    // The owner, 2 December 2026: Ctrl+A and Delete take every row away, the Windows resources too.
    {
        SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
        window.showSection(settings_sections::profiles);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        QTreeWidget* view = tree(window);
        view->setFocus();
        QTest::keyClick(view, Qt::Key_A, Qt::ControlModifier);
        answerNext(QStringLiteral("Yes"));
        QTest::keyClick(view, Qt::Key_Delete);
        QCOMPARE(view->topLevelItemCount(), 0);
        window.accept();
    }
    ServiceList kept = readServiceList(*m_settings);
    QVERIFY(kept.services.isEmpty() && kept.resources.isEmpty() && kept.groups.isEmpty());
    QVERIFY(!chosenProfile(*m_settings).shares);
    // Restore Defaults brings them back, ticked as the program's file ticks them.
    {
        SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
        section(window)->showDefaults();
        window.accept();
    }
    QCOMPARE(readServiceList(*m_settings).resources.size(), 4);
    QVERIFY(chosenProfile(*m_settings).shares && chosenProfile(*m_settings).netbiosGroup);
    // Renamed and moved like any row.
    {
        SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
        nameNext(QStringLiteral("Shares"));
        section(window)->serviceActions()->renameResource(QStringLiteral("#shares"));
        section(window)->serviceActions()->moveServices({QStringLiteral("#shares")}, QStringLiteral("web"));
        window.accept();
    }
    kept = readServiceList(*m_settings);
    QCOMPARE(kept.resource(QStringLiteral("shares"))->name, QStringLiteral("Shares"));
    QCOMPARE(kept.resource(QStringLiteral("shares"))->group, QStringLiteral("web"));
}

void TestServiceSettings::the_conversation_message_shows_while_no_step_is_accept_or_reject()
{
    // The owner, 3 December 2026 (Q101 and his mockup): a plain service ticked shows one empty step, "Choose…" in its
    // command box; the message below the frame shows exactly while no step is ACCEPT or REJECT, and moves nothing.
    const ScanSetup setup = defaultSetup();
    ServiceWindow window(*setup.services.service(QStringLiteral("ftp")), setup.services, setup.profiles);
    // A window, its content of variable length: minimize, maximize and close (application-requirements.md, 2.1).
    QVERIFY(window.windowFlags() & Qt::WindowMinimizeButtonHint);
    QVERIFY(window.windowFlags() & Qt::WindowMaximizeButtonHint);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    auto* fold = window.findChild<QCheckBox*>(QStringLiteral("fingerprint"));
    auto* message = window.findChild<QLabel*>(QStringLiteral("conversation-problem"));
    auto* frame = window.findChild<QWidget*>(QStringLiteral("conversation"));
    QVERIFY(fold != nullptr && message != nullptr && frame != nullptr);
    QVERIFY(!fold->isChecked());
    QVERIFY(!message->isVisible());
    QVERIFY(okOf(&window)->isEnabled());
    fold->click();
    QApplication::processEvents();
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    auto* command = window.findChild<QComboBox*>(QStringLiteral("command-0"));
    QCOMPARE(command->currentIndex(), -1);
    QCOMPARE(command->placeholderText(), QStringLiteral("Choose…"));
    QCOMPARE(command->count(), 9);
    // POST after GET, SHOW after REJECT (Q227).
    QCOMPARE(command->findText(QStringLiteral("POST")), command->findText(QStringLiteral("GET")) + 1);
    QCOMPARE(command->findText(QStringLiteral("SHOW")), command->findText(QStringLiteral("REJECT")) + 1);
    QVERIFY(!fieldOf(&window, QStringLiteral("text-0"))->isEnabled());
    QVERIFY(!window.findChild<QToolButton*>(QStringLiteral("add-0"))->isEnabled());
    QVERIFY(!window.findChild<QToolButton*>(QStringLiteral("remove-0"))->isEnabled());
    QTRY_VERIFY(message->isVisible());
    QCOMPARE(message->text(), QStringLiteral("The conversation needs at least one ACCEPT or REJECT."));
    QVERIFY(!okOf(&window)->isEnabled());
    // Below the frame, above OK: it takes no room of its own.
    const int frameBottom = frame->mapTo(&window, QPoint(0, frame->height())).y();
    QVERIFY(message->geometry().top() >= frameBottom);
    QVERIFY(message->geometry().bottom() < okOf(&window)->mapTo(&window, QPoint(0, 0)).y());
    const int height = window.height();
    // ACCEPT chosen: the message goes, OK can be pressed, the window keeps its height.
    command->setCurrentIndex(command->findText(QStringLiteral("ACCEPT")));
    emit command->activated(command->currentIndex());
    QApplication::processEvents();
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    QVERIFY(!message->isVisible());
    QVERIFY(okOf(&window)->isEnabled());
    QCOMPARE(window.height(), height);
    QCOMPARE(window.service().steps.size(), qsizetype(1));
    // A SEND step only: the message again. [×] on the last step gives the empty step back.
    command = window.findChild<QComboBox*>(QStringLiteral("command-0"));
    command->setCurrentIndex(command->findText(QStringLiteral("SEND")));
    emit command->activated(command->currentIndex());
    QApplication::processEvents();
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    QVERIFY(message->isVisible());
    QVERIFY(window.findChild<QToolButton*>(QStringLiteral("remove-0"))->isEnabled());
    window.findChild<QToolButton*>(QStringLiteral("remove-0"))->click();
    QApplication::processEvents();
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    QCOMPARE(window.findChild<QComboBox*>(QStringLiteral("command-0"))->currentIndex(), -1);
    QVERIFY(window.service().steps.isEmpty());
    QVERIFY(message->isVisible());
    // On UDP only the conversation does not run: no message, and OK is not greyed for it (a reviewer).
    auto* protocol = window.findChild<QComboBox*>(QStringLiteral("protocol-0"));
    QVERIFY(protocol != nullptr);
    protocol->setCurrentIndex(protocol->findText(QStringLiteral("UDP")));
    emit protocol->activated(protocol->currentIndex());
    QApplication::processEvents();
    QVERIFY(!message->isVisible());
    QVERIFY(okOf(&window)->isEnabled());
    protocol->setCurrentIndex(protocol->findText(QStringLiteral("TCP")));
    emit protocol->activated(protocol->currentIndex());
    QApplication::processEvents();
    QVERIFY(message->isVisible());
    // Not ticked: no message, OK as the rest of the service says.
    fold->click();
    QApplication::processEvents();
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    QVERIFY(!message->isVisible());
    QVERIFY(okOf(&window)->isEnabled());
    window.reject();
}

void TestServiceSettings::a_fingerprint_is_a_service_whose_conversation_opens_below_its_ports()
{
    // The owner, 3 December 2026 (D-016, Q87-Q92): "Fingerprint >>" below the ports, "3 steps" beside it, the
    // conversation in a frame right below the button, which stays where it is.
    const ScanSetup setup = defaultSetup();
    const ServiceEntry exim = *setup.services.service(QStringLiteral("exim"));
    ServiceWindow window(exim, setup.services, setup.profiles);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    auto* fold = window.findChild<QCheckBox*>(QStringLiteral("fingerprint"));
    auto* steps = window.findChild<QLabel*>(QStringLiteral("steps"));
    auto* frame = window.findChild<QWidget*>(QStringLiteral("conversation"));
    QVERIFY(fold != nullptr && steps != nullptr && frame != nullptr);
    // A service with a conversation opens with it showing (the owner, 3 December 2026).
    QTRY_VERIFY(frame->isVisible());
    QVERIFY(fold->isChecked());
    QCOMPARE(steps->text(), exim.steps.size() == 1 ? QStringLiteral("1 step") : QStringLiteral("%1 steps").arg(exim.steps.size()));
    const int top = fold->mapTo(&window, QPoint(0, 0)).y();
    // Closed, the window has its closed height; opening again and closing gives it back.
    // Not ticked: folded away and switched off, the steps kept (the owner, Q96).
    fold->click();
    QVERIFY(!fold->isChecked());
    QVERIFY(!window.service().fingerprintOn);
    QCOMPARE(window.service().steps, exim.steps);
    // Switched off, a conversation that could not be held does not keep OK greyed (a reviewer).
    QVERIFY(okOf(&window)->isEnabled());
    QVERIFY(frame->isHidden());
    const int closedHeight = window.height();
    fold->click();
    QVERIFY(frame->isVisible());
    QVERIFY(window.service().fingerprintOn);
    QCOMPARE(fold->mapTo(&window, QPoint(0, 0)).y(), top);
    QVERIFY(frame->mapTo(&window, QPoint(0, 0)).y() > top);
    // The owner's layout: the profiles right of the fields and above the button, under "Used in these profiles:";
    // the conversation below the button over the full width.
    auto* profiles = window.findChild<QListWidget*>(QStringLiteral("profiles"));
    QVERIFY(profiles->mapTo(&window, QPoint(0, 0)).x() > fieldOf(&window, QStringLiteral("name"))->mapTo(&window, QPoint(0, 0)).x());
    QVERIFY(profiles->mapTo(&window, QPoint(0, profiles->height())).y() <= top);
    QVERIFY(frame->width() > profiles->width() * 2);
    // As it opens, without spare room: [+] makes it exactly one row taller, the room above OK the same (the owner's
    // screenshots of 1.2.83); [×] gives the height back.
    {
        const int opened = window.height();
        const auto roomAboveOk = [&window, frame] {
            return okOf(&window)->mapTo(&window, QPoint(0, 0)).y() - frame->mapTo(&window, QPoint(0, frame->height())).y();
        };
        const int room = roomAboveOk();
        const int frameBefore = frame->height();
        window.findChild<QToolButton*>(QStringLiteral("add-0"))->click();
        QApplication::processEvents();
        QCOMPARE(window.height(), opened + frame->height() - frameBefore);
        QCOMPARE(roomAboveOk(), room);
        window.findChild<QToolButton*>(QStringLiteral("remove-1"))->click();
        QApplication::processEvents();
        QCOMPARE(window.height(), opened);
    }
    // Opened, a taller window gives the room below the conversation.
    const int fieldsHeight = profiles->height();
    const int frameHeight = frame->height();
    window.resize(window.width(), window.height() + 100);
    QApplication::processEvents();
    QCOMPARE(profiles->height(), fieldsHeight);
    // The frame keeps its content's height; the room goes below it (the owner).
    QCOMPARE(frame->height(), frameHeight);
    // [+] makes the window a row taller and [×] a row shorter; the spare room below the frame stays (the owner).
    const int roomy = window.height();
    const int roomBelow = okOf(&window)->mapTo(&window, QPoint(0, 0)).y() - frame->mapTo(&window, QPoint(0, frame->height())).y();
    window.findChild<QToolButton*>(QStringLiteral("add-0"))->click();
    QApplication::processEvents();
    const int row = frame->height() - frameHeight;
    QVERIFY(row > 0);
    QCOMPARE(window.height(), roomy + row);
    QCOMPARE(okOf(&window)->mapTo(&window, QPoint(0, 0)).y() - frame->mapTo(&window, QPoint(0, frame->height())).y(), roomBelow);
    window.findChild<QToolButton*>(QStringLiteral("remove-1"))->click();
    QApplication::processEvents();
    QCOMPARE(frame->height(), frameHeight);
    QCOMPARE(window.height(), roomy);
    QCOMPARE(window.service().steps, exim.steps);
    // Up to 8 steps no scroll bar; from 9 on the area keeps 8 steps' height and scrolls, the window its height, and
    // the new step is in view (the owner, 3 December 2026).
    auto* area = window.findChild<QScrollArea*>(QStringLiteral("steps-area"));
    QVERIFY(area != nullptr);
    while (window.service().steps.size() < 8) {
        window.findChild<QToolButton*>(QStringLiteral("add-%1").arg(window.service().steps.size() - 1))->click();
        QApplication::processEvents();
    }
    QVERIFY(!area->verticalScrollBar()->isVisible());
    const int eight = window.height();
    const int eightArea = area->height();
    window.findChild<QToolButton*>(QStringLiteral("add-7"))->click();
    QApplication::processEvents();
    QApplication::processEvents();
    QCOMPARE(window.service().steps.size(), qsizetype(9));
    QTRY_VERIFY(area->verticalScrollBar()->isVisible());
    QCOMPARE(area->height(), eightArea);
    QCOMPARE(window.height(), eight);
    QWidget* ninth = window.findChild<QWidget*>(QStringLiteral("command-8"));
    QTRY_VERIFY(ninth->mapTo(area->viewport(), QPoint(0, ninth->height())).y() <= area->viewport()->height());
    while (window.service().steps.size() > exim.steps.size()) {
        window.findChild<QToolButton*>(QStringLiteral("remove-%1").arg(window.service().steps.size() - 1))->click();
        QApplication::processEvents();
    }
    QCOMPARE(window.service().steps, exim.steps);
    // A wider window: the fields take the room, the profiles keep their width (the owner).
    const int profilesWidth = profiles->width();
    const int nameWidth = fieldOf(&window, QStringLiteral("name"))->width();
    window.resize(window.width() + 100, window.height());
    QApplication::processEvents();
    QCOMPARE(profiles->width(), profilesWidth);
    QVERIFY(fieldOf(&window, QStringLiteral("name"))->width() > nameWidth);
    bool label = false;
    for (const QLabel* each : window.findChildren<QLabel*>()) {
        label = label || each->text() == QLatin1String("Used in these profiles:");
    }
    QVERIFY(label);
    // Closed with the conversation open, the window keeps the height of a closed one (a reviewer).
    window.done(QDialog::Rejected);
    QCOMPARE(window.height(), closedHeight);
    // Closed, the window is as high as its content: it does not grow in height.
    QCOMPARE(window.maximumHeight(), closedHeight);
    // A line of ports added or removed: the closed window follows its content (a reviewer).
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    const int oneLine = window.height();
    window.findChild<QToolButton*>(QStringLiteral("add-line"))->click();
    QApplication::processEvents();
    QVERIFY(window.height() > oneLine);
    QCOMPARE(window.maximumHeight(), window.height());
    window.findChild<QToolButton*>(QStringLiteral("remove-line-1"))->click();
    QTRY_COMPARE(window.height(), oneLine);
    // A long wrong port list in a narrow window: the hint wraps and OK stays inside the window (a reviewer).
    auto* ports = window.findChild<QLineEdit*>(QStringLiteral("ports-0"));
    ports->setText(QStringLiteral("99999, abc, 1-, 70000, 80000, 90000, 99998, 99997"));
    emit ports->textEdited(ports->text());
    window.resize(window.minimumWidth() > 0 ? window.minimumWidth() : 420, window.height());
    QApplication::processEvents();
    QApplication::processEvents();
    QVERIFY(okOf(&window)->mapTo(&window, QPoint(0, okOf(&window)->height())).y() <= window.height());
    ports->setText(exim.lines.first().ports);
    emit ports->textEdited(ports->text());
    window.reject();
    // Service type lists the types only, no fingerprints.
    QCOMPARE(fieldOf(&window, QStringLiteral("name"))->text(), QStringLiteral("Exim"));
    QCOMPARE(window.findChild<QComboBox*>(QStringLiteral("type"))->count(), serviceTypes().size());
    // A step changed is the service's: OK keeps it.
    auto* first = window.findChild<QLineEdit*>(QStringLiteral("text-0"));
    QVERIFY(first != nullptr);
    first->setText(QStringLiteral("EHLO test"));
    emit first->textEdited(first->text());
    QCOMPARE(window.service().steps.first().text, QStringLiteral("EHLO test"));
    QVERIFY(okOf(&window)->isEnabled());
    // A plain service: nothing beside the button.
    ServiceWindow plain(*setup.services.service(QStringLiteral("mysql")), setup.services, setup.profiles);
    QVERIFY(plain.findChild<QLabel*>(QStringLiteral("steps"))->text().isEmpty());
    plain.show();
    QVERIFY(QTest::qWaitForWindowExposed(&plain));
    QApplication::processEvents();
    QVERIFY(plain.findChild<QWidget*>(QStringLiteral("conversation"))->isHidden());
    QVERIFY(plain.service().steps.isEmpty());
    // Only UDP lines: the button greyed without ">>", why beside it; the steps kept (the owner, 3 December 2026).
    ServiceEntry udp = exim;
    udp.lines = {{.ports = QStringLiteral("161"), .protocol = ServiceProtocol::Udp}};
    ServiceWindow onUdp(udp, setup.services, setup.profiles);
    auto* greyed = onUdp.findChild<QCheckBox*>(QStringLiteral("fingerprint"));
    QVERIFY(!greyed->isEnabled());
    // Greyed with its state kept (the owner).
    QVERIFY(greyed->isChecked());
    QCOMPARE(onUdp.findChild<QLabel*>(QStringLiteral("steps"))->text(), QStringLiteral("A conversation requires TCP"));
    QCOMPARE(onUdp.service().steps, exim.steps);
    // One step left: its [×] is greyed (the owner).
    ServiceEntry one = exim;
    one.steps = {exim.steps.first()};
    ServiceWindow single(one, setup.services, setup.profiles);
    QVERIFY(!single.findChild<QToolButton*>(QStringLiteral("remove-0"))->isEnabled());
    // A type that brings UDP greys it too, and TCP frees it again.
    auto* type = onUdp.findChild<QComboBox*>(QStringLiteral("type"));
    type->setCurrentIndex(type->findData(QStringLiteral("smtp")));
    emit type->activated(type->currentIndex());
    QCOMPARE(greyed->isEnabled(), onUdp.service().lines.first().protocol != ServiceProtocol::Udp);
}

QTEST_MAIN(TestServiceSettings)
#include "test_service_settings.moc"
