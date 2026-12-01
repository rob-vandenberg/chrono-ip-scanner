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
#include "main_window.h"
#include "service_list.h"
#include "scan_profiles.h"
#include "settings/appearance.h"
#include "settings/section_services.h"
#include "settings/settings_section_registry.h"
#include "settings/settings_window.h"

#include <QApplication>
#include <QComboBox>
#include <QFile>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSettings>
#include <QTemporaryDir>
#include <QTimer>
#include <QListWidget>
#include <QTreeWidget>
#include <QtTest>

#include <memory>

// --- Version ------------------------------------------------------------
// test_service_settings.cpp 1.0.41

// --- Version history ----------------------------------------------------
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
            auto* box = qobject_cast<QMessageBox*>(each);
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

QTreeWidgetItem* find(QTreeWidget* tree, const QString& text)
{
    const QList<QTreeWidgetItem*> found = tree->findItems(text, Qt::MatchExactly | Qt::MatchRecursive);
    return found.value(0);
}

QStringList topLevel(QTreeWidget* tree)
{
    QStringList texts;
    for (int at = 0; at < tree->topLevelItemCount(); ++at) {
        texts.append(tree->topLevelItem(at)->text(0));
    }
    return texts;
}

QListWidgetItem* profileTick(QWidget* in, const QString& name)
{
    auto* list = in->findChild<QListWidget*>(QStringLiteral("profiles"));
    return list == nullptr ? nullptr : list->findItems(name, Qt::MatchExactly).value(0);
}

QPushButton* button(QWidget* in, const QString& text)
{
    for (QPushButton* each : in->findChildren<QPushButton*>()) {
        if (each->text() == text) {
            return each;
        }
    }
    return nullptr;
}

} // namespace

class TestServiceSettings : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase() { setUpApplication(); }
    void init();
    void cleanup();
    void the_tree_shows_the_groups_first_then_the_services_outside_them();
    void a_chosen_service_is_edited_and_saved();
    void a_usual_port_proposes_its_type_until_one_is_chosen();
    void new_takes_the_group_of_what_is_chosen();
    void an_unsaved_change_asks_discard_save_or_cancel();
    void save_waits_until_the_service_is_right();
    void a_service_and_a_group_are_deleted_after_asking();
    void adding_a_group_brings_back_what_it_misses_and_a_new_group_is_named_in_the_tree();
    void export_and_import_with_add_and_replace();
    void a_file_of_1_0_32_imports_and_a_broken_file_changes_nothing();
    void ok_keeps_cancel_takes_back_and_closing_asks_about_an_edit();
    void restore_defaults_asks_then_puts_back_the_predefined_list();
    void delete_stored_data_puts_back_the_predefined_services();
    void the_profiles_a_service_is_ticked_in_are_saved_with_it();

private:
    ServicesSection* section(SettingsWindow& window) const;
    QTreeWidget* tree(SettingsWindow& window) const;
    QLineEdit* field(SettingsWindow& window, const QString& name) const;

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

ServicesSection* TestServiceSettings::section(SettingsWindow& window) const
{
    return qobject_cast<ServicesSection*>(window.section(settings_sections::services));
}

QTreeWidget* TestServiceSettings::tree(SettingsWindow& window) const
{
    return section(window)->findChild<QTreeWidget*>();
}

QLineEdit* TestServiceSettings::field(SettingsWindow& window, const QString& name) const
{
    return section(window)->findChild<QLineEdit*>(name);
}

void TestServiceSettings::the_tree_shows_the_groups_first_then_the_services_outside_them()
{
    ServiceList list = predefinedServiceList();
    list.services.append({.key = newServiceKey(), .name = QStringLiteral("Alpha"), .group = {},
                          .lines = {{.ports = QStringLiteral("7"), .protocol = ServiceProtocol::Udp}}, .type = {}});
    writeServiceList(*m_settings, list);
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    QCOMPARE(topLevel(tree(window)),
             QStringList({"Databases", "Directory", "Email", "File transfer", "Name and time", "Network devices",
                          "Printing", "Remote access", "Web", "Alpha (7 UDP)"}));
    QVERIFY(find(tree(window), QStringLiteral("DNS (53 TCP+UDP)")) != nullptr);
    QVERIFY(!tree(window)->topLevelItem(0)->isExpanded());
}

void TestServiceSettings::a_chosen_service_is_edited_and_saved()
{
    {
        SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
        tree(window)->setCurrentItem(find(tree(window), QStringLiteral("SMTP (25)")));
        QCOMPARE(field(window, QStringLiteral("name"))->text(), QStringLiteral("SMTP"));
        QCOMPARE(section(window)->findChild<QComboBox*>(QStringLiteral("type"))->currentText(), QStringLiteral("SMTP"));
        QCOMPARE(section(window)->findChild<QComboBox*>(QStringLiteral("group"))->currentText(), QStringLiteral("Email"));
        QVERIFY(!button(section(window), QStringLiteral("Save"))->isEnabled());
        QLineEdit* ports = field(window, QStringLiteral("ports-0"));
        ports->selectAll();
        QTest::keyClicks(ports, QStringLiteral("2525"));
        QVERIFY(button(section(window), QStringLiteral("Save"))->isEnabled());
        button(section(window), QStringLiteral("Save"))->click();
        // The type stays: SMTP on another port is still asked as SMTP.
        QVERIFY(find(tree(window), QStringLiteral("SMTP (2525)")) != nullptr);
        window.accept();
    }
    const ServiceEntry* smtp = readServiceList(*m_settings).service(QStringLiteral("smtp"));
    QCOMPARE(smtp->lines.first().ports, QStringLiteral("2525"));
    QCOMPARE(smtp->type, QStringLiteral("smtp"));
}

void TestServiceSettings::a_usual_port_proposes_its_type_until_one_is_chosen()
{
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    section(window)->newService();
    auto* type = section(window)->findChild<QComboBox*>(QStringLiteral("type"));
    QTest::keyClicks(field(window, QStringLiteral("name")), QStringLiteral("Forwarded"));
    QTest::keyClicks(field(window, QStringLiteral("ports-0")), QStringLiteral("53"));
    QCOMPARE(type->currentText(), QStringLiteral("DNS"));
    QCOMPARE(section(window)->findChild<QComboBox*>(QStringLiteral("protocol-0"))->currentText(), QStringLiteral("TCP+UDP"));
    QTest::keyClick(field(window, QStringLiteral("ports-0")), Qt::Key_Backspace);
    QTest::keyClick(field(window, QStringLiteral("ports-0")), Qt::Key_Backspace);
    QTest::keyClicks(field(window, QStringLiteral("ports-0")), QStringLiteral("10025"));
    QCOMPARE(type->currentText(), QStringLiteral("Generic"));
    // Picked by the person, the type stays whatever port is typed.
    type->setCurrentIndex(type->findData(QStringLiteral("smtp")));
    emit type->activated(type->currentIndex());
    field(window, QStringLiteral("ports-0"))->selectAll();
    QTest::keyClicks(field(window, QStringLiteral("ports-0")), QStringLiteral("10026"));
    QCOMPARE(type->currentText(), QStringLiteral("SMTP"));
    QVERIFY(section(window)->saveService());
    window.accept();
    const ServiceList list = readServiceList(*m_settings);
    const ServiceEntry& saved = list.services.last();
    QCOMPARE(saved.name, QStringLiteral("Forwarded"));
    QCOMPARE(saved.lines.first().ports, QStringLiteral("10026"));
    QCOMPARE(saved.type, QStringLiteral("smtp"));
}

void TestServiceSettings::new_takes_the_group_of_what_is_chosen()
{
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    tree(window)->setCurrentItem(find(tree(window), QStringLiteral("IMAP (143)")));
    section(window)->newService();
    QCOMPARE(section(window)->findChild<QComboBox*>(QStringLiteral("group"))->currentText(), QStringLiteral("Email"));
    QCOMPARE(tree(window)->currentItem()->parent()->text(0), QStringLiteral("Email"));
    QTest::keyClicks(field(window, QStringLiteral("name")), QStringLiteral("Webmail"));
    QTest::keyClicks(field(window, QStringLiteral("ports-0")), QStringLiteral("8443"));
    QVERIFY(section(window)->saveService());
    QCOMPARE(tree(window)->currentItem()->text(0), QStringLiteral("Webmail (8443)"));
    QCOMPARE(tree(window)->currentItem()->parent()->text(0), QStringLiteral("Email"));
    // With nothing chosen, outside any group.
    tree(window)->setCurrentItem(nullptr);
    section(window)->newService();
    QCOMPARE(section(window)->findChild<QComboBox*>(QStringLiteral("group"))->currentText(), QStringLiteral("(No group)"));
    QTest::keyClicks(field(window, QStringLiteral("name")), QStringLiteral("Root"));
    QTest::keyClicks(field(window, QStringLiteral("ports-0")), QStringLiteral("9"));
    QVERIFY(section(window)->saveService());
    QCOMPARE(topLevel(tree(window)).last(), QStringLiteral("Root (9)"));
}

void TestServiceSettings::an_unsaved_change_asks_discard_save_or_cancel()
{
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    QTreeWidget* services = tree(window);
    services->setCurrentItem(find(services, QStringLiteral("SSH (22)")));
    QTest::keyClicks(field(window, QStringLiteral("name")), QStringLiteral(" box"));
    // Cancel: back to SSH, the edit still there.
    answerNext(QStringLiteral("Cancel"));
    services->setCurrentItem(find(services, QStringLiteral("VNC (5900)")));
    QCOMPARE(services->currentItem()->text(0), QStringLiteral("SSH (22)"));
    QCOMPARE(field(window, QStringLiteral("name"))->text(), QStringLiteral("SSH box"));
    // Discard: on to VNC, SSH as it was.
    answerNext(QStringLiteral("Discard"));
    services->setCurrentItem(find(services, QStringLiteral("VNC (5900)")));
    QCOMPARE(field(window, QStringLiteral("name"))->text(), QStringLiteral("VNC"));
    QVERIFY(find(services, QStringLiteral("SSH (22)")) != nullptr);
    // Save: on to Telnet, VNC saved.
    QTest::keyClicks(field(window, QStringLiteral("name")), QStringLiteral(" viewer"));
    answerNext(QStringLiteral("Save"));
    services->setCurrentItem(find(services, QStringLiteral("Telnet (23)")));
    QCOMPARE(field(window, QStringLiteral("name"))->text(), QStringLiteral("Telnet"));
    QVERIFY(find(services, QStringLiteral("VNC viewer (5900)")) != nullptr);
}

void TestServiceSettings::save_waits_until_the_service_is_right()
{
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    section(window)->newService();
    QPushButton* save = button(section(window), QStringLiteral("Save"));
    QTest::keyClicks(field(window, QStringLiteral("name")), QStringLiteral("Wrong"));
    QTest::keyClicks(field(window, QStringLiteral("ports-0")), QStringLiteral("9000-8000"));
    QVERIFY(!save->isEnabled());
    QVERIFY(section(window)->findChild<QLabel*>(QStringLiteral("problem"))->text().contains(QStringLiteral("backwards")));
    field(window, QStringLiteral("ports-0"))->selectAll();
    QTest::keyClicks(field(window, QStringLiteral("ports-0")), QStringLiteral("8000-9000"));
    QVERIFY(save->isEnabled());
}

void TestServiceSettings::a_service_and_a_group_are_deleted_after_asking()
{
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    QTreeWidget* services = tree(window);
    services->setCurrentItem(find(services, QStringLiteral("Redis (6379)")));
    answerNext(QStringLiteral("No"));
    section(window)->deleteService();
    QVERIFY(find(services, QStringLiteral("Redis (6379)")) != nullptr);
    services->setCurrentItem(find(services, QStringLiteral("Redis (6379)")));
    answerNext(QStringLiteral("Yes"));
    section(window)->deleteService();
    QVERIFY(find(services, QStringLiteral("Redis (6379)")) == nullptr);
    services->setCurrentItem(find(services, QStringLiteral("Databases")));
    answerNext(QStringLiteral("Yes"));
    section(window)->deleteGroup();
    QVERIFY(find(services, QStringLiteral("Databases")) == nullptr);
    QVERIFY(find(services, QStringLiteral("MySQL (3306)")) == nullptr);
}

void TestServiceSettings::adding_a_group_brings_back_what_it_misses_and_a_new_group_is_named_in_the_tree()
{
    ServiceList list = predefinedServiceList();
    list.services.removeIf([](const ServiceEntry& each) { return each.key == QLatin1String("pop3"); });
    list.groups.removeIf([](const ServiceGroupEntry& each) { return each.key == QLatin1String("web"); });
    list.services.removeIf([](const ServiceEntry& each) { return each.group == QLatin1String("web"); });
    writeServiceList(*m_settings, list);
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    QTreeWidget* services = tree(window);
    section(window)->addGroup(QStringLiteral("email"));
    QVERIFY(find(services, QStringLiteral("POP3 (110)")) != nullptr);
    section(window)->addGroup(QStringLiteral("web"));
    QCOMPARE(find(services, QStringLiteral("Web"))->childCount(), 4);
    section(window)->addGroup({});
    QTreeWidgetItem* added = services->currentItem();
    QCOMPARE(added->text(0), QStringLiteral("New group"));
    added->setText(0, QStringLiteral("Smart home"));
    QVERIFY(find(services, QStringLiteral("Smart home")) != nullptr);
    window.accept();
    const ServiceList kept = readServiceList(*m_settings);
    QCOMPARE(kept.groups.size(), 10);
    QVERIFY(std::any_of(kept.groups.cbegin(), kept.groups.cend(),
                        [](const ServiceGroupEntry& each) { return each.name == QLatin1String("Smart home"); }));
}

void TestServiceSettings::export_and_import_with_add_and_replace()
{
    const QString exported = m_folder->filePath(QStringLiteral("chrono-ip-scanner-services.json"));
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    QCOMPARE(section(window)->exportTo(exported), QString());
    QFile file(exported);
    QVERIFY(file.open(QIODevice::ReadOnly));
    const auto read = readScanSetupFile(file.readAll(), nullptr);
    QVERIFY(read.has_value());
    QCOMPARE(read->services.services.size(), 37);
    // Theirs: SMTP on another port, and a service of their own.
    ServiceList theirs = predefinedServiceList();
    theirs.services = {{.key = newServiceKey(), .name = QStringLiteral("smtp"), .group = QStringLiteral("email"),
                        .lines = {{.ports = QStringLiteral("2525"), .protocol = ServiceProtocol::Tcp}}, .type = QStringLiteral("smtp")},
                       {.key = newServiceKey(), .name = QStringLiteral("Robot"), .group = {},
                        .lines = {{.ports = QStringLiteral("8000"), .protocol = ServiceProtocol::Tcp}}, .type = {}}};
    const QString theirFile = m_folder->filePath(QStringLiteral("theirs.json"));
    QFile out(theirFile);
    QVERIFY(out.open(QIODevice::WriteOnly));
    out.write(scanSetupFile(theirs, {}));
    out.close();
    QCOMPARE(section(window)->importFrom(theirFile, ServicesSection::Import::Add), QString());
    QVERIFY(find(tree(window), QStringLiteral("smtp (2525)")) != nullptr);
    QVERIFY(find(tree(window), QStringLiteral("SMTP (25)")) == nullptr);
    QVERIFY(find(tree(window), QStringLiteral("Robot (8000)")) != nullptr);
    QVERIFY(find(tree(window), QStringLiteral("IMAP (143)")) != nullptr);
    QCOMPARE(section(window)->importFrom(theirFile, ServicesSection::Import::Replace), QString());
    QVERIFY(find(tree(window), QStringLiteral("IMAP (143)")) == nullptr);
    QVERIFY(find(tree(window), QStringLiteral("Robot (8000)")) != nullptr);
}

void TestServiceSettings::a_file_of_1_0_32_imports_and_a_broken_file_changes_nothing()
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
    damaged.write("{\"program\": \"Chrono IP Scanner\", \"format\": 2, \"services\": [");
    damaged.close();
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    QCOMPARE(section(window)->importFrom(former, ServicesSection::Import::Add), QString());
    QCOMPARE(find(tree(window), QStringLiteral("Smart home"))->child(0)->text(0), QStringLiteral("NAS (5000)"));
    const int before = tree(window)->topLevelItemCount();
    QVERIFY(!section(window)->importFrom(broken, ServicesSection::Import::Replace).isEmpty());
    QVERIFY(!section(window)->importFrom(m_folder->filePath(QStringLiteral("missing.json")), ServicesSection::Import::Add).isEmpty());
    QCOMPARE(tree(window)->topLevelItemCount(), before);
}

void TestServiceSettings::ok_keeps_cancel_takes_back_and_closing_asks_about_an_edit()
{
    {
        SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
        section(window)->addGroup({});
        window.reject();
    }
    QCOMPARE(readServiceList(*m_settings).groups.size(), 9);
    {
        // An edit not saved, then Cancel, and Save in the question: kept as OK would.
        SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
        tree(window)->setCurrentItem(find(tree(window), QStringLiteral("FTP (21)")));
        QTest::keyClicks(field(window, QStringLiteral("name")), QStringLiteral(" server"));
        answerNext(QStringLiteral("Save"));
        window.reject();
        QCOMPARE(window.result(), int(QDialog::Accepted));
    }
    QCOMPARE(readServiceList(*m_settings).service(QStringLiteral("ftp"))->name, QStringLiteral("FTP server"));
    {
        // Cancel in the question: the window stays.
        SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
        window.show();
        tree(window)->setCurrentItem(find(tree(window), QStringLiteral("NFS (2049)")));
        QTest::keyClicks(field(window, QStringLiteral("name")), QStringLiteral("4"));
        answerNext(QStringLiteral("Cancel"));
        window.accept();
        QVERIFY(window.isVisible());
        answerNext(QStringLiteral("Discard"));
        window.accept();
        QVERIFY(!window.isVisible());
    }
    QCOMPARE(readServiceList(*m_settings).service(QStringLiteral("nfs"))->name, QStringLiteral("NFS"));
}

void TestServiceSettings::restore_defaults_asks_then_puts_back_the_predefined_list()
{
    ServiceList list = predefinedServiceList();
    list.groups.clear();
    list.services.clear();
    writeServiceList(*m_settings, list);
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    QCOMPARE(tree(window)->topLevelItemCount(), 0);
    answerNext(QStringLiteral("No"));
    section(window)->showDefaults();
    QCOMPARE(tree(window)->topLevelItemCount(), 0);
    answerNext(QStringLiteral("Yes"));
    section(window)->showDefaults();
    QCOMPARE(tree(window)->topLevelItemCount(), 9);
}

void TestServiceSettings::delete_stored_data_puts_back_the_predefined_services()
{
    ServiceList list = predefinedServiceList();
    list.groups.removeFirst();
    writeServiceList(*m_settings, list);
    MainWindow main(*m_settings, *m_appearance);
    SettingsWindow* window = main.showSettings();
    // The four Web services stay, outside any group.
    QCOMPARE(tree(*window)->topLevelItemCount(), 8 + 4);
    answerNext(QStringLiteral("Yes"));
    for (QPushButton* each : window->section(settings_sections::misc)->findChildren<QPushButton*>()) {
        if (each->text() == QStringLiteral("Delete stored data")) {
            each->click();
        }
    }
    QCOMPARE(tree(*window)->topLevelItemCount(), 9);
    window->reject();
}


void TestServiceSettings::the_profiles_a_service_is_ticked_in_are_saved_with_it()
{
    {
        SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
        QTreeWidget* services = tree(window);
        services->setCurrentItem(find(services, QStringLiteral("SSH (22)")));
        QListWidgetItem* standard = profileTick(section(window), QStringLiteral("Default"));
        QCOMPARE(standard->checkState(), Qt::Unchecked);
        // All services asks every service: ticked, and nothing to change.
        QListWidgetItem* all = profileTick(section(window), QStringLiteral("All services"));
        QCOMPARE(all->checkState(), Qt::Checked);
        QVERIFY(!(all->flags() & Qt::ItemIsEnabled));
        // A tick is a change of the service: Discard forgets it.
        standard->setCheckState(Qt::Checked);
        QVERIFY(button(section(window), QStringLiteral("Save"))->isEnabled());
        answerNext(QStringLiteral("Discard"));
        services->setCurrentItem(find(services, QStringLiteral("VNC (5900)")));
        services->setCurrentItem(find(services, QStringLiteral("SSH (22)")));
        QCOMPARE(profileTick(section(window), QStringLiteral("Default"))->checkState(), Qt::Unchecked);
        // Save keeps it, and Settings > Profiles shows it.
        profileTick(section(window), QStringLiteral("Default"))->setCheckState(Qt::Checked);
        button(section(window), QStringLiteral("Save"))->click();
        QCOMPARE(profileTick(section(window), QStringLiteral("Default"))->checkState(), Qt::Checked);
        // A new service starts in no profile.
        section(window)->newService();
        QCOMPARE(profileTick(section(window), QStringLiteral("Default"))->checkState(), Qt::Unchecked);
        QCOMPARE(profileTick(section(window), QStringLiteral("Web"))->checkState(), Qt::Unchecked);
        window.accept();
    }
    QVERIFY(readScanSetup(*m_settings).profile(defaultProfileKey)->services.contains(QStringLiteral("ssh")));
    // Cancel takes a saved tick back.
    {
        SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
        tree(window)->setCurrentItem(find(tree(window), QStringLiteral("SSH (22)")));
        profileTick(section(window), QStringLiteral("Default"))->setCheckState(Qt::Unchecked);
        button(section(window), QStringLiteral("Save"))->click();
        window.reject();
    }
    QVERIFY(readScanSetup(*m_settings).profile(defaultProfileKey)->services.contains(QStringLiteral("ssh")));
}

QTEST_MAIN(TestServiceSettings)
#include "test_service_settings.moc"
