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
#include "scan_profiles.h"
#include "settings/appearance.h"
#include "settings/section_profiles.h"
#include "settings/section_services.h"
#include "settings/settings_section_registry.h"
#include "settings/settings_window.h"
#include "settings/theme.h"

#include <QApplication>
#include <QComboBox>
#include <QFile>
#include <QHeaderView>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSettings>
#include <QTemporaryDir>
#include <QTimer>
#include <QToolButton>
#include <QTreeWidget>
#include <QtTest>

#include <algorithm>
#include <memory>

// --- Version ------------------------------------------------------------
// test_profile_settings.cpp 1.0.42

// --- Version history ----------------------------------------------------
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
            auto* box = qobject_cast<QMessageBox*>(each);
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
    void new_copies_the_shown_profile_and_names_are_checked();
    void default_and_all_services_cannot_be_renamed_or_deleted();
    void all_services_ticks_every_service_and_only_its_resources_change();
    void a_profile_is_deleted_after_asking();
    void restore_defaults_puts_back_default();
    void a_new_service_shows_unticked_and_a_deleted_one_leaves_the_profiles();
    void the_search_shows_only_what_matches();
    void a_partly_ticked_group_goes_on_off_and_back_until_something_else_is_clicked();
    void a_saved_profile_loads_on_another_computer_with_its_services();
    void the_profiles_list_shows_name_ports_protocol_and_service_type_in_columns();
    void a_click_on_a_header_sorts_the_services_inside_each_group_and_keeps_the_groups_in_place();
    void the_search_finds_a_service_by_its_port();
    void expand_all_and_collapse_all_open_and_close_every_group();
    void the_grey_of_the_groups_follows_a_theme_switch();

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
             QStringList({"Shared folders and printers", "NetBIOS group", "FTP (21)", "HTTP (80)", "HTTPS (443)"}));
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

void TestProfileSettings::new_copies_the_shown_profile_and_names_are_checked()
{
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    section(window)->showProfile(QStringLiteral("web"));
    QVERIFY(!section(window)->addProfile(QString()).isEmpty());
    QVERIFY(!section(window)->addProfile(QStringLiteral("default")).isEmpty());
    QCOMPARE(section(window)->addProfile(QStringLiteral("Web and mail")), QString());
    QCOMPARE(section(window)->findChild<QComboBox*>()->currentText(), QStringLiteral("Web and mail"));
    QCOMPARE(ticked(tree(window)), QStringList({"HTTP (80)", "HTTP (8080)", "HTTPS (443)", "HTTPS (8443)"}));
    QVERIFY(!section(window)->renameProfile(QStringLiteral("Email")).isEmpty());
    QCOMPARE(section(window)->renameProfile(QStringLiteral("Websites")), QString());
    window.accept();
    QStringList names;
    for (const ScanProfile& profile : readScanSetup(*m_settings).profiles) {
        names.append(profile.name);
    }
    QVERIFY(names.contains(QStringLiteral("Websites")));
    QVERIFY(names.contains(QStringLiteral("Web")));
}

void TestProfileSettings::default_and_all_services_cannot_be_renamed_or_deleted()
{
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    const auto buttonNamed = [&window, this](const QString& text) {
        for (QPushButton* each : section(window)->findChildren<QPushButton*>()) {
            if (each->text() == text) {
                return each;
            }
        }
        return static_cast<QPushButton*>(nullptr);
    };
    for (const QString& key : {defaultProfileKey, allServicesProfileKey}) {
        section(window)->showProfile(key);
        QVERIFY(!buttonNamed(QStringLiteral("Rename..."))->isEnabled());
        QVERIFY(!buttonNamed(QStringLiteral("Delete"))->isEnabled());
    }
    section(window)->showProfile(QStringLiteral("quick"));
    QVERIFY(buttonNamed(QStringLiteral("Delete"))->isEnabled());
}

void TestProfileSettings::all_services_ticks_every_service_and_only_its_resources_change()
{
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    section(window)->showProfile(allServicesProfileKey);
    QCOMPARE(ticked(tree(window)).size(), 37);
    QVERIFY(find(tree(window), QStringLiteral("Email"))->isDisabled());
    QVERIFY(!find(tree(window), QStringLiteral("Windows resources"))->isDisabled());
    find(tree(window), QStringLiteral("Date, time, time zone"))->setCheckState(0, Qt::Checked);
    window.accept();
    const ScanProfile all = *readScanSetup(*m_settings).profile(allServicesProfileKey);
    QVERIFY(all.date);
    QVERIFY(all.services.isEmpty());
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
             QStringList({"Shared folders and printers", "NetBIOS group", "FTP (21)", "HTTP (80)", "HTTPS (443)"}));
}

void TestProfileSettings::a_new_service_shows_unticked_and_a_deleted_one_leaves_the_profiles()
{
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    auto* services = qobject_cast<ServicesSection*>(window.section(settings_sections::services));
    auto* serviceTree = services->findChild<QTreeWidget*>();
    // A new service, outside any group.
    serviceTree->setCurrentItem(nullptr);
    services->newService();
    QTest::keyClicks(services->findChild<QLineEdit*>(QStringLiteral("name")), QStringLiteral("NAS"));
    QTest::keyClicks(services->findChild<QLineEdit*>(QStringLiteral("ports-0")), QStringLiteral("5000"));
    QVERIFY(services->saveService());
    QTreeWidgetItem* nas = find(tree(window), QStringLiteral("NAS (5000)"));
    QVERIFY(nas != nullptr);
    QCOMPARE(nas->checkState(0), Qt::Unchecked);
    // HTTP is ticked in three profiles; deleting it says so.
    serviceTree->setCurrentItem(find(serviceTree, QStringLiteral("HTTP (80)")));
    QString asked;
    QTimer::singleShot(0, this, [&asked] {
        for (QWidget* each : QApplication::topLevelWidgets()) {
            if (auto* box = qobject_cast<QMessageBox*>(each); box != nullptr && box->isVisible()) {
                asked = box->text();
                box->button(QMessageBox::Yes)->click();
            }
        }
    });
    services->deleteService();
    QVERIFY(asked.contains(QStringLiteral("3 profile")));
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
    setup.services.services.append({.key = QStringLiteral("own-plex"), .name = QStringLiteral("Plex"), .group = {},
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
    // Another computer, which has no Plex.
    QTemporaryDir otherFolder;
    QSettings other(otherFolder.filePath(QStringLiteral("other.conf")), QSettings::IniFormat);
    Appearance otherLook(other);
    {
        SettingsWindow window({.settings = other, .appearance = otherLook});
        ProfilesSection* profiles = qobject_cast<ProfilesSection*>(window.section(settings_sections::profiles));
        QCOMPARE(profiles->loadProfileFrom(path), QString());
        QCOMPARE(profiles->findChild<QComboBox*>()->currentText(), QStringLiteral("Media"));
        QCOMPARE(ticked(profiles->findChild<QTreeWidget*>()), QStringList({"HTTP (80)", "Plex (32400)"}));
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
                                   [](const ServiceEntry& each) { return each.name == QLatin1String("Plex"); });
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
    // The Windows resources keep their order; equal values stay A to Z either way.
    QCOMPARE(childRows(find(view, QStringLiteral("Windows resources"))),
             QStringList({"Shared folders and printers", "NetBIOS group", "Active user name", "Date, time, time zone"}));
    QCOMPARE(childRows(find(view, QStringLiteral("Databases"))).first(), QStringLiteral("MongoDB (27017)"));
    const QPoint type(header->sectionViewportPosition(3) + header->sectionSize(3) / 2, header->height() / 2);
    QTest::mouseClick(header->viewport(), Qt::LeftButton, {}, type);
    QTest::mouseClick(header->viewport(), Qt::LeftButton, {}, type);
    QCOMPARE(header->sortIndicatorOrder(), Qt::DescendingOrder);
    QCOMPARE(childRows(find(view, QStringLiteral("Databases"))),
             QStringList({"MongoDB (27017)", "MySQL (3306)", "PostgreSQL (5432)", "Redis (6379)", "SQL Server (1433)"}));
    QCOMPARE(childRows(find(view, QStringLiteral("Windows resources"))).first(),
             QStringLiteral("Shared folders and printers"));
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

void TestProfileSettings::expand_all_and_collapse_all_open_and_close_every_group()
{
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    QTreeWidget* view = tree(window);
    QToolButton* expand = iconButton(section(window), QStringLiteral("Expand all"));
    QToolButton* collapse = iconButton(section(window), QStringLiteral("Collapse all"));
    QVERIFY(expand != nullptr && collapse != nullptr);
    const auto open = [view] {
        QStringList found;
        for (int at = 0; at < view->topLevelItemCount(); ++at) {
            if (view->topLevelItem(at)->isExpanded()) {
                found.append(view->topLevelItem(at)->text(0));
            }
        }
        return found;
    };
    expand->click();
    QCOMPARE(open().size(), view->topLevelItemCount());
    collapse->click();
    QVERIFY(open().isEmpty());
    // While a search is typed in, only the groups shown.
    section(window)->findChild<QLineEdit*>()->setText(QStringLiteral("imap"));
    collapse->click();
    QVERIFY(open().isEmpty());
    expand->click();
    QCOMPARE(open(), QStringList({"Email"}));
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

#include "test_profile_settings.moc"
