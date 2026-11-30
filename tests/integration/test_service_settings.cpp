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
#include "custom_services.h"
#include "main_window.h"
#include "settings/appearance.h"
#include "settings/custom_service_rows.h"
#include "settings/section_custom_services.h"
#include "settings/section_services.h"
#include "settings/settings_section_registry.h"
#include "settings/settings_window.h"

#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QFile>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSettings>
#include <QTemporaryDir>
#include <QTimer>
#include <QToolButton>
#include <QTreeWidget>
#include <QtTest>

#include <memory>

// --- Version ------------------------------------------------------------
// test_service_settings.cpp 1.0.32

// --- Version history ----------------------------------------------------
// v1.0.32: Initial release

using namespace chrono_ip_scanner;

namespace {

CustomService own(const QString& name, const QString& ports, ServiceProtocol protocol = ServiceProtocol::Tcp,
                  const QString& group = {})
{
    return {.name = name, .group = group, .on = true, .lines = {{.ports = ports, .protocol = protocol}}};
}

QStringList names(const QList<CustomService>& services)
{
    QStringList found;
    for (const CustomService& service : services) {
        found.append(service.name);
    }
    return found;
}

QTreeWidgetItem* group(QTreeWidget* tree, const QString& name)
{
    for (int at = 0; at < tree->topLevelItemCount(); ++at) {
        if (tree->topLevelItem(at)->text(0) == name) {
            return tree->topLevelItem(at);
        }
    }
    return nullptr;
}

QStringList ticked(QTreeWidget* tree)
{
    QStringList found;
    for (int at = 0; at < tree->topLevelItemCount(); ++at) {
        for (int child = 0; child < tree->topLevelItem(at)->childCount(); ++child) {
            if (tree->topLevelItem(at)->child(child)->checkState(0) == Qt::Checked) {
                found.append(tree->topLevelItem(at)->child(child)->text(0));
            }
        }
    }
    return found;
}

QToolButton* button(QWidget* in, const QString& text, int which = 0)
{
    QList<QToolButton*> found;
    for (QToolButton* each : in->findChildren<QToolButton*>()) {
        if (each->text() == text && each->isVisibleTo(in)) {
            found.append(each);
        }
    }
    return found.value(which);
}

// The fields of the rows that stand now (the rows are built again after a click).
QList<QLineEdit*> fields(QWidget* in, const QString& placeholder)
{
    QList<QLineEdit*> found;
    for (QLineEdit* each : in->findChildren<QLineEdit*>()) {
        if (each->placeholderText() == placeholder && each->isVisibleTo(in)) {
            found.append(each);
        }
    }
    return found;
}

QStringList problems(QWidget* in)
{
    QStringList found;
    for (QLabel* each : in->findChildren<QLabel*>()) {
        if (each->isVisibleTo(in) && each->wordWrap() && !each->text().isEmpty()
            && each->palette().color(QPalette::WindowText) == QColor(0xd3, 0x2f, 0x2f)) {
            found.append(each->text());
        }
    }
    return found;
}

} // namespace

class TestServiceSettings : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase() { setUpApplication(); }
    void init();
    void cleanup();
    void the_groups_start_closed_with_http_https_and_ftp_ticked();
    void a_group_tick_ticks_all_its_services_and_shows_some();
    void a_click_on_a_group_name_only_opens_or_closes_it();
    void the_search_opens_the_groups_with_a_match_and_hides_the_rest();
    void the_old_ticks_are_carried_over_and_ok_keeps_the_new();
    void restore_defaults_ticks_http_https_and_ftp();
    void add_a_service_gives_an_empty_row_with_the_cursor_in_its_name();
    void plus_adds_a_line_of_ports_and_cross_removes_it_then_the_service();
    void wrong_ports_show_the_reason_in_red_until_right();
    void the_sort_orders_and_the_sort_is_remembered();
    void on_off_and_cancel_count_only_after_ok();
    void export_then_import_with_add_and_with_replace();
    void a_broken_file_changes_nothing_and_says_why();
    void restore_defaults_leaves_own_services_alone();
    void delete_stored_data_removes_the_custom_services();

private:
    ServicesSection* services(SettingsWindow& window) const;
    CustomServicesSection* custom(SettingsWindow& window) const;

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

ServicesSection* TestServiceSettings::services(SettingsWindow& window) const
{
    return qobject_cast<ServicesSection*>(window.section(settings_sections::services));
}

CustomServicesSection* TestServiceSettings::custom(SettingsWindow& window) const
{
    return qobject_cast<CustomServicesSection*>(window.section(settings_sections::customServices));
}

void TestServiceSettings::the_groups_start_closed_with_http_https_and_ftp_ticked()
{
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    auto* tree = services(window)->findChild<QTreeWidget*>();
    QCOMPARE(tree->topLevelItemCount(), 9);
    QCOMPARE(ticked(tree), QStringList({"HTTP (80)", "HTTPS (443)", "FTP (21)"}));
    QCOMPARE(group(tree, QStringLiteral("Web"))->checkState(0), Qt::PartiallyChecked);
    QCOMPARE(group(tree, QStringLiteral("Email"))->checkState(0), Qt::Unchecked);
    for (int at = 0; at < tree->topLevelItemCount(); ++at) {
        QVERIFY(!tree->topLevelItem(at)->isExpanded());
    }
}

void TestServiceSettings::a_group_tick_ticks_all_its_services_and_shows_some()
{
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    auto* tree = services(window)->findChild<QTreeWidget*>();
    QTreeWidgetItem* email = group(tree, QStringLiteral("Email"));
    email->setCheckState(0, Qt::Checked);
    for (int child = 0; child < email->childCount(); ++child) {
        QCOMPARE(email->child(child)->checkState(0), Qt::Checked);
    }
    email->child(0)->setCheckState(0, Qt::Unchecked);
    QCOMPARE(email->checkState(0), Qt::PartiallyChecked);
}

void TestServiceSettings::a_click_on_a_group_name_only_opens_or_closes_it()
{
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    window.showSection(settings_sections::services);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    auto* tree = services(window)->findChild<QTreeWidget*>();
    QTreeWidgetItem* email = group(tree, QStringLiteral("Email"));
    const QRect row = tree->visualItemRect(email);
    // On the group's name, right of its tick.
    const QPoint name(row.left() + row.width() / 2, row.center().y());
    QTest::mouseClick(tree->viewport(), Qt::LeftButton, {}, name);
    QVERIFY(email->isExpanded());
    QCOMPARE(email->checkState(0), Qt::Unchecked);
    QTest::mouseClick(tree->viewport(), Qt::LeftButton, {}, name);
    QVERIFY(!email->isExpanded());
    // A click that changes the group's tick does not open it.
    QTest::mousePress(tree->viewport(), Qt::LeftButton, {}, name);
    email->setCheckState(0, Qt::Checked);
    emit tree->itemClicked(email, 0);
    QVERIFY(!email->isExpanded());
    QTest::mouseRelease(tree->viewport(), Qt::LeftButton, {}, name);
}

void TestServiceSettings::the_search_opens_the_groups_with_a_match_and_hides_the_rest()
{
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    auto* tree = services(window)->findChild<QTreeWidget*>();
    auto* search = services(window)->findChild<QLineEdit*>();
    search->setText(QStringLiteral("smtp"));
    QStringList shownGroups;
    QStringList shownServices;
    for (int at = 0; at < tree->topLevelItemCount(); ++at) {
        QTreeWidgetItem* each = tree->topLevelItem(at);
        if (each->isHidden()) {
            continue;
        }
        shownGroups.append(each->text(0));
        QVERIFY(each->isExpanded());
        for (int child = 0; child < each->childCount(); ++child) {
            if (!each->child(child)->isHidden()) {
                shownServices.append(each->child(child)->text(0));
            }
        }
    }
    QCOMPARE(shownGroups, QStringList({"Email"}));
    QCOMPARE(shownServices, QStringList({"SMTP (25)", "SMTPS (465)"}));
    // A port finds its service too.
    search->setText(QStringLiteral("5432"));
    QVERIFY(!group(tree, QStringLiteral("Databases"))->isHidden());
    QVERIFY(group(tree, QStringLiteral("Email"))->isHidden());
    search->clear();
    for (int at = 0; at < tree->topLevelItemCount(); ++at) {
        QVERIFY(!tree->topLevelItem(at)->isHidden());
        QVERIFY(!tree->topLevelItem(at)->isExpanded());
    }
}

void TestServiceSettings::the_old_ticks_are_carried_over_and_ok_keeps_the_new()
{
    m_settings->setValue(QStringLiteral("resources/http"), false);
    m_settings->setValue(QStringLiteral("resources/rdp"), true);
    {
        SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
        auto* tree = services(window)->findChild<QTreeWidget*>();
        QCOMPARE(ticked(tree), QStringList({"HTTPS (443)", "RDP (3389)", "FTP (21)"}));
        group(tree, QStringLiteral("Databases"))->child(1)->setCheckState(0, Qt::Checked);
        window.accept();
    }
    QCOMPARE(m_settings->value(QStringLiteral("services/http")).toBool(), false);
    QCOMPARE(m_settings->value(QStringLiteral("services/rdp")).toBool(), true);
    QCOMPARE(m_settings->value(QStringLiteral("services/postgresql")).toBool(), true);
    QVERIFY(!m_settings->contains(QStringLiteral("resources/rdp")));
    QVERIFY(!m_settings->contains(QStringLiteral("resources/http")));
}

void TestServiceSettings::restore_defaults_ticks_http_https_and_ftp()
{
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    auto* tree = services(window)->findChild<QTreeWidget*>();
    for (int at = 0; at < tree->topLevelItemCount(); ++at) {
        tree->topLevelItem(at)->setCheckState(0, Qt::Checked);
    }
    services(window)->showDefaults();
    QCOMPARE(ticked(tree), QStringList({"HTTP (80)", "HTTPS (443)", "FTP (21)"}));
}

void TestServiceSettings::add_a_service_gives_an_empty_row_with_the_cursor_in_its_name()
{
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    window.showSection(settings_sections::customServices);
    window.show();
    QVERIFY(QTest::qWaitForWindowActive(&window));
    CustomServicesSection* section = custom(window);
    for (QPushButton* each : section->findChildren<QPushButton*>()) {
        if (each->text() == QStringLiteral("Add a service")) {
            each->click();
        }
    }
    QCOMPARE(section->services().size(), 1);
    QCOMPARE(fields(section, QStringLiteral("Name")).size(), 1);
    QTRY_COMPARE(QApplication::focusWidget(), fields(section, QStringLiteral("Name")).first());
    // An empty row shows no problem, and OK leaves it out.
    QVERIFY(problems(section).isEmpty());
    window.accept();
    QVERIFY(readCustomServices(*m_settings).isEmpty());
}

void TestServiceSettings::plus_adds_a_line_of_ports_and_cross_removes_it_then_the_service()
{
    writeCustomServices(*m_settings, {own(QStringLiteral("NAS"), QStringLiteral("5000"))});
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    CustomServicesSection* section = custom(window);
    button(section, QStringLiteral("+"))->click();
    QTRY_COMPARE(fields(section, QStringLiteral("22, 25, 8876-8889")).size(), 2);
    QCOMPARE(section->services().first().lines.size(), 2);
    button(section, QStringLiteral("×"), 1)->click();
    QTRY_COMPARE(fields(section, QStringLiteral("22, 25, 8876-8889")).size(), 1);
    QCOMPARE(section->services().first().lines.first().ports, QStringLiteral("5000"));
    button(section, QStringLiteral("×"))->click();
    QTRY_VERIFY(fields(section, QStringLiteral("Name")).isEmpty());
    QVERIFY(section->services().isEmpty());
}

void TestServiceSettings::wrong_ports_show_the_reason_in_red_until_right()
{
    writeCustomServices(*m_settings, {own(QStringLiteral("NAS"), QStringLiteral("5000"))});
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    CustomServicesSection* section = custom(window);
    QLineEdit* ports = fields(section, QStringLiteral("22, 25, 8876-8889")).first();
    ports->selectAll();
    QTest::keyClicks(ports, QStringLiteral("9000-8000"));
    QCOMPARE(problems(section).size(), 1);
    QVERIFY(problems(section).first().contains(QStringLiteral("backwards")));
    ports->selectAll();
    QTest::keyClicks(ports, QStringLiteral("8000-9000"));
    QVERIFY(problems(section).isEmpty());
    // A service kept with wrong ports is kept as typed, and not asked for until right.
    ports->selectAll();
    QTest::keyClicks(ports, QStringLiteral("22,,25"));
    window.accept();
    QCOMPARE(readCustomServices(*m_settings).first().lines.first().ports, QStringLiteral("22,,25"));
}

void TestServiceSettings::the_sort_orders_and_the_sort_is_remembered()
{
    writeCustomServices(*m_settings, {own(QStringLiteral("b"), QStringLiteral("500"), ServiceProtocol::Udp, QStringLiteral("Z")),
                                      own(QStringLiteral("a"), QStringLiteral("900")),
                                      own(QStringLiteral("c"), QStringLiteral("100"), ServiceProtocol::TcpAndUdp,
                                          QStringLiteral("A"))});
    {
        SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
        CustomServicesSection* section = custom(window);
        QCOMPARE(names(section->services()), QStringList({"a", "b", "c"}));
        section->sortBy(CustomServicesSection::SortBy::Port);
        QCOMPARE(names(section->services()), QStringList({"c", "b", "a"}));
        section->sortBy(CustomServicesSection::SortBy::Protocol);
        QCOMPARE(names(section->services()), QStringList({"a", "b", "c"}));
        section->sortBy(CustomServicesSection::SortBy::Group);
        QCOMPARE(names(section->services()), QStringList({"c", "b", "a"}));
        window.accept();
    }
    SettingsWindow again({.settings = *m_settings, .appearance = *m_appearance});
    QCOMPARE(custom(again)->findChild<QComboBox*>()->currentText(), QStringLiteral("Group"));
    QCOMPARE(names(custom(again)->services()), QStringList({"c", "b", "a"}));
}

void TestServiceSettings::on_off_and_cancel_count_only_after_ok()
{
    writeCustomServices(*m_settings, {own(QStringLiteral("NAS"), QStringLiteral("5000"))});
    {
        SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
        custom(window)->findChild<CustomServiceRows*>()->findChild<QCheckBox*>()->setChecked(false);
        window.reject();
    }
    QVERIFY(readCustomServices(*m_settings).first().on);
    {
        SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
        custom(window)->findChild<CustomServiceRows*>()->findChild<QCheckBox*>()->setChecked(false);
        window.accept();
    }
    QVERIFY(!readCustomServices(*m_settings).first().on);
}

void TestServiceSettings::export_then_import_with_add_and_with_replace()
{
    writeCustomServices(*m_settings, {own(QStringLiteral("NAS"), QStringLiteral("5000")),
                                      own(QStringLiteral("Camera"), QStringLiteral("554"))});
    const QString exported = m_folder->filePath(QStringLiteral("chrono-ip-scanner-services.json"));
    const QString theirs = m_folder->filePath(QStringLiteral("theirs.json"));
    {
        QFile file(theirs);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write(customServicesToJson({own(QStringLiteral("nas"), QStringLiteral("5001")),
                                         own(QStringLiteral("Robot"), QStringLiteral("8000"))}));
    }
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    CustomServicesSection* section = custom(window);
    QCOMPARE(section->exportTo(exported), QString());
    QString why;
    QFile file(exported);
    QVERIFY(file.open(QIODevice::ReadOnly));
    QCOMPARE(names(*customServicesFromJson(file.readAll(), &why)), QStringList({"Camera", "NAS"}));

    QCOMPARE(section->importFrom(theirs, CustomServicesSection::Import::Add), QString());
    QCOMPARE(names(section->services()), QStringList({"Camera", "nas", "Robot"}));
    QCOMPARE(section->services().at(1).lines.first().ports, QStringLiteral("5001"));
    QCOMPARE(section->importFrom(theirs, CustomServicesSection::Import::Replace), QString());
    QCOMPARE(names(section->services()), QStringList({"nas", "Robot"}));
    // Nothing is kept before OK.
    QCOMPARE(names(readCustomServices(*m_settings)), QStringList({"NAS", "Camera"}));
    QCOMPARE(section->importFrom(exported, CustomServicesSection::Import::Replace), QString());
    window.accept();
    QCOMPARE(names(readCustomServices(*m_settings)), QStringList({"Camera", "NAS"}));
}

void TestServiceSettings::a_broken_file_changes_nothing_and_says_why()
{
    writeCustomServices(*m_settings, {own(QStringLiteral("NAS"), QStringLiteral("5000"))});
    const QString broken = m_folder->filePath(QStringLiteral("broken.json"));
    {
        QFile file(broken);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("{\"program\": \"Chrono IP Scanner\", \"format\": 1, \"services\": [{\"name\": \"X\"");
    }
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    CustomServicesSection* section = custom(window);
    QVERIFY(!section->importFrom(broken, CustomServicesSection::Import::Replace).isEmpty());
    QVERIFY(!section->importFrom(m_folder->filePath(QStringLiteral("missing.json")), CustomServicesSection::Import::Add)
                 .isEmpty());
    QCOMPARE(names(section->services()), QStringList({"NAS"}));
}

void TestServiceSettings::restore_defaults_leaves_own_services_alone()
{
    writeCustomServices(*m_settings, {own(QStringLiteral("NAS"), QStringLiteral("5000"))});
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    custom(window)->showDefaults();
    QCOMPARE(names(custom(window)->services()), QStringList({"NAS"}));
}

void TestServiceSettings::delete_stored_data_removes_the_custom_services()
{
    writeCustomServices(*m_settings, {own(QStringLiteral("NAS"), QStringLiteral("5000"))});
    MainWindow main(*m_settings, *m_appearance);
    SettingsWindow* window = main.showSettings();
    QCOMPARE(names(custom(*window)->services()), QStringList({"NAS"}));
    // The confirmation is answered Yes.
    QTimer::singleShot(0, this, [] {
        for (QWidget* each : QApplication::topLevelWidgets()) {
            if (auto* box = qobject_cast<QMessageBox*>(each); box != nullptr && box->isVisible()) {
                box->button(QMessageBox::Yes)->click();
            }
        }
    });
    for (QPushButton* each : window->section(settings_sections::misc)->findChildren<QPushButton*>()) {
        if (each->text() == QStringLiteral("Delete stored data")) {
            each->click();
        }
    }
    QVERIFY(readCustomServices(*m_settings).isEmpty());
    QVERIFY(custom(*window)->services().isEmpty());
    window->reject();
}

QTEST_MAIN(TestServiceSettings)
#include "test_service_settings.moc"
