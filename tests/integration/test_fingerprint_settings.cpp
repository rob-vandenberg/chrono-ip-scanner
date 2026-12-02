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

#include "about_box.h"
#include "app_setup.h"
#include "name_dialog.h"
#include "updater.h"
#include "scan_profiles.h"
#include "service_list.h"
#include "settings/appearance.h"
#include "settings/fingerprint_window.h"
#include "settings/scan_setup_draft.h"
#include "settings/service_window.h"
#include "settings/settings_section_registry.h"
#include "settings/settings_window.h"

#include <QApplication>
#include <QAction>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QLayout>
#include <QFile>
#include <QMenu>
#include <QLineEdit>
#include <QHeaderView>
#include <QLabel>
#include <QPlainTextEdit>
#include <QTreeWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QSettings>
#include <QTemporaryDir>
#include <QTimer>
#include <QToolButton>
#include <QtTest>

#include <functional>
#include <memory>

// --- Version ------------------------------------------------------------
// test_fingerprint_settings.cpp 1.1.69

// --- Version history ----------------------------------------------------
// v1.1.69: The services of the program's file; Import before Export
// v1.1.68: No built-in fingerprints: the tests bring their own; no Restore predefined fingerprints...
// v1.1.66: The grid and its pane; the fingerprint window's first size and remembered place; the licence text
// v1.1.65: A fingerprint fills its default ports, never over typed ones; the tab order; square buttons
// v1.1.64: The three dots' menu inside the window, with Export and Import
// v1.1.63: Next to the predefined fingerprints: its own names, rows chosen by name
// v1.1.61: Initial release

using namespace chrono_ip_scanner;

namespace {

using Command = FingerprintStep::Command;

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

// Clicks the button with this text in the next message box that shows.
void answerNext(const QString& button)
{
    inNext<QMessageBox>([button](QMessageBox* box) {
        for (QAbstractButton* choice : box->buttons()) {
            if (choice->text().remove(QLatin1Char('&')) == button) {
                choice->click();
                return;
            }
        }
    });
}

void chooseRow(QTreeWidget* list, const QString& text)
{
    const QList<QTreeWidgetItem*> found = list->findItems(text, Qt::MatchExactly, 0);
    QVERIFY(found.size() == 1);
    list->setCurrentItem(found.first());
}

void choose(QComboBox* box, const QString& text)
{
    const int at = box->findText(text);
    box->setCurrentIndex(at);
    emit box->activated(at);
}

Fingerprint cloud()
{
    return {.key = QStringLiteral("cloud"),
            .name = QStringLiteral("My cloud"),
            .steps = {{Command::Get, QStringLiteral("/status.php")}, {Command::Accept, QStringLiteral("Nextcloud")}}};
}

// The services with three fingerprints of the test's own, with default ports (the program comes with none).
ServiceList withFingerprints()
{
    const auto ported = [](const char* key, const char* name, const char* ports, const QList<FingerprintStep>& steps) {
        return Fingerprint{.key = QLatin1String(key), .name = QLatin1String(name), .steps = steps,
                           .ports = {{.ports = QLatin1String(ports), .protocol = ServiceProtocol::Tcp}}};
    };
    ServiceList list = defaultSetup().services;
    list.fingerprints = {ported("emby", "Emby", "8096, 8920", {{Command::Get, "/"}, {Command::Accept, "Emby"}}),
                         ported("directadmin", "DirectAdmin", "2222",
                                {{Command::Get, "/CMD_API_LOGIN_TEST"}, {Command::Accept, "error"}, {Command::Accept, "text"}}),
                         ported("plex", "Plex", "32400", {{Command::Get, "/identity"}, {Command::Accept, "MediaContainer"}})};
    return list;
}

} // namespace

class TestFingerprintSettings : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase() { setUpApplication(); }
    void init();
    void cleanup();
    void a_new_fingerprint_is_listed_and_is_a_service_type();
    void a_conversation_that_cannot_be_held_is_refused_with_its_reason();
    void a_fingerprint_a_service_uses_is_not_deleted();
    void ok_keeps_the_fingerprints_and_cancel_takes_them_back();
    void delete_stored_data_removes_the_own_fingerprints();
    void restore_defaults_reads_the_fingerprints_file_and_keeps_the_own();
    void the_fingerprint_window_has_a_service_type();
    void the_profiles_menu_has_import_before_export_and_no_restore();
    void the_three_dots_menu_opens_inside_the_window_with_export_and_import();
    void choosing_a_fingerprint_fills_its_default_ports_but_never_over_typed_ones();
    void tab_goes_group_name_type_ports_then_the_profiles();
    void the_line_buttons_are_square_and_framed();
    void the_grid_shows_ports_protocol_and_steps_and_the_pane_the_conversation();
    void the_fingerprint_window_opens_at_520_by_560_and_keeps_its_place();
    void the_about_box_licence_flows_in_paragraphs();
    void the_windows_keep_the_spacing_standard();

private:
    QTreeWidget* list(SettingsWindow& window) const;
    QPushButton* button(SettingsWindow& window, const QString& name) const;

    std::unique_ptr<QTemporaryDir> m_folder;
    std::unique_ptr<QSettings> m_settings;
    std::unique_ptr<Appearance> m_appearance;
};

void TestFingerprintSettings::init()
{
    m_folder = std::make_unique<QTemporaryDir>();
    QVERIFY(m_folder->isValid());
    m_settings = std::make_unique<QSettings>(m_folder->filePath(QStringLiteral("test.conf")), QSettings::IniFormat);
    m_appearance = std::make_unique<Appearance>(*m_settings);
}

void TestFingerprintSettings::cleanup()
{
    m_appearance.reset();
    m_settings.reset();
    m_folder.reset();
}

QTreeWidget* TestFingerprintSettings::list(SettingsWindow& window) const
{
    return window.section(settings_sections::fingerprints)->findChild<QTreeWidget*>(QStringLiteral("fingerprints"));
}

QPushButton* TestFingerprintSettings::button(SettingsWindow& window, const QString& name) const
{
    return window.section(settings_sections::fingerprints)->findChild<QPushButton*>(name);
}

void TestFingerprintSettings::a_new_fingerprint_is_listed_and_is_a_service_type()
{
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    window.showSection(settings_sections::fingerprints);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    const int before = list(window)->topLevelItemCount();
    inNext<FingerprintWindow>([](FingerprintWindow* editor) {
        QTest::keyClicks(editor->findChild<QLineEdit*>(QStringLiteral("name")), QStringLiteral("My cloud"));
        choose(editor->findChild<QComboBox*>(QStringLiteral("command-0")), QStringLiteral("GET"));
        QTest::keyClicks(editor->findChild<QLineEdit*>(QStringLiteral("text-0")), QStringLiteral("/status.php"));
        editor->findChild<QToolButton*>(QStringLiteral("add-0"))->click();
        QTest::keyClicks(editor->findChild<QLineEdit*>(QStringLiteral("text-1")), QStringLiteral("Nextcloud"));
        editor->accept();
    });
    button(window, QStringLiteral("new"))->click();
    QCOMPARE(list(window)->topLevelItemCount(), before + 1);
    QCOMPARE(list(window)->currentItem()->text(0), QStringLiteral("My cloud"));
    const ServiceList services = ScanSetupDraft::shared(*m_settings)->services();
    QCOMPARE(services.fingerprints.last().steps,
             QList<FingerprintStep>({{Command::Get, "/status.php"}, {Command::Accept, "Nextcloud"}}));
    // The service window offers it as a Service type, after the types.
    ServiceWindow service({}, services, {});
    auto* type = service.findChild<QComboBox*>(QStringLiteral("type"));
    const int at = type->findText(QStringLiteral("My cloud"));
    QVERIFY(at > type->findText(QStringLiteral("UPnP")));
    QCOMPARE(type->itemData(at).toString(), fingerprintType(services.fingerprints.last().key));
    window.reject();
}

void TestFingerprintSettings::a_conversation_that_cannot_be_held_is_refused_with_its_reason()
{
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    window.showSection(settings_sections::fingerprints);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    const int before = list(window)->topLevelItemCount();
    bool stayed = false;
    inNext<FingerprintWindow>([&stayed](FingerprintWindow* editor) {
        QTest::keyClicks(editor->findChild<QLineEdit*>(QStringLiteral("name")), QStringLiteral("Greeter"));
        choose(editor->findChild<QComboBox*>(QStringLiteral("command-0")), QStringLiteral("SEND"));
        QTest::keyClicks(editor->findChild<QLineEdit*>(QStringLiteral("text-0")), QStringLiteral("HELO"));
        // Nothing checks the reply: OK says so and keeps the window open.
        answerNext(QStringLiteral("OK"));
        editor->accept();
        stayed = editor->isVisible();
        editor->reject();
    });
    button(window, QStringLiteral("new"))->click();
    QVERIFY(stayed);
    QCOMPARE(list(window)->topLevelItemCount(), before);
    window.reject();
}

void TestFingerprintSettings::a_fingerprint_a_service_uses_is_not_deleted()
{
    std::shared_ptr<ScanSetupDraft> draft = ScanSetupDraft::shared(*m_settings);
    ServiceList services = draft->services();
    services.fingerprints.append(cloud());
    services.services.append({.key = QStringLiteral("my-cloud"),
                              .name = QStringLiteral("My cloud"),
                              .group = {},
                              .lines = {{.ports = QStringLiteral("443")}},
                              .type = fingerprintType(QStringLiteral("cloud"))});
    draft->setServices(services);
    writeScanSetup(*m_settings, draft->setup());
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    window.showSection(settings_sections::fingerprints);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    const int before = list(window)->topLevelItemCount();
    chooseRow(list(window), QStringLiteral("My cloud"));
    answerNext(QStringLiteral("OK"));
    button(window, QStringLiteral("delete"))->click();
    QCOMPARE(list(window)->topLevelItemCount(), before);
    // Once no service uses it, it goes after asking.
    services = draft->services();
    services.services.removeIf([](const ServiceEntry& each) { return each.key == QLatin1String("my-cloud"); });
    draft->setServices(services);
    chooseRow(list(window), QStringLiteral("My cloud"));
    answerNext(QStringLiteral("Yes"));
    button(window, QStringLiteral("delete"))->click();
    QCOMPARE(list(window)->topLevelItemCount(), before - 1);
    window.reject();
}

void TestFingerprintSettings::ok_keeps_the_fingerprints_and_cancel_takes_them_back()
{
    {
        SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        std::shared_ptr<ScanSetupDraft> draft = ScanSetupDraft::shared(*m_settings);
        ServiceList services = draft->services();
        services.fingerprints.append(cloud());
        draft->setServices(services);
        window.reject();
    }
    QVERIFY(readScanSetup(*m_settings).services.fingerprint(QStringLiteral("cloud")) == nullptr);
    {
        SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        std::shared_ptr<ScanSetupDraft> draft = ScanSetupDraft::shared(*m_settings);
        ServiceList services = draft->services();
        services.fingerprints.append(cloud());
        draft->setServices(services);
        window.accept();
    }
    QVERIFY(readScanSetup(*m_settings).services.fingerprint(QStringLiteral("cloud")) != nullptr);
}

void TestFingerprintSettings::restore_defaults_reads_the_fingerprints_file_and_keeps_the_own()
{
    ScanSetup setup = readScanSetup(*m_settings);
    for (Fingerprint& each : setup.services.fingerprints) {
        if (each.key == QLatin1String("exim")) {
            each.ports.clear();
        }
    }
    setup.services.fingerprints.append(cloud());
    writeScanSetup(*m_settings, setup);
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    window.section(settings_sections::fingerprints)->showDefaults();
    const ServiceList services = ScanSetupDraft::shared(*m_settings)->services();
    QCOMPARE(services.fingerprint(QStringLiteral("exim"))->ports.first().ports, QStringLiteral("25, 465, 587"));
    QVERIFY(services.fingerprint(QStringLiteral("cloud")) != nullptr);
    window.reject();
}

void TestFingerprintSettings::the_fingerprint_window_has_a_service_type()
{
    Fingerprint mail = cloud();
    mail.type = QStringLiteral("smtp");
    FingerprintWindow window(mail, {});
    auto* type = window.findChild<QComboBox*>(QStringLiteral("type"));
    QCOMPARE(type->currentText(), QStringLiteral("SMTP"));
    choose(type, QStringLiteral("HTTPS"));
    QCOMPARE(window.fingerprint().type, QStringLiteral("https"));
}

void TestFingerprintSettings::the_profiles_menu_has_import_before_export_and_no_restore()
{
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    QStringList items;
    for (QMenu* menu : window.section(settings_sections::profiles)->findChildren<QMenu*>()) {
        for (QAction* each : menu->actions()) {
            if (!each->isSeparator()) {
                items.append(each->text());
            }
        }
    }
    QVERIFY(items.indexOf(QStringLiteral("Import services...")) >= 0);
    QVERIFY(items.indexOf(QStringLiteral("Import services...")) < items.indexOf(QStringLiteral("Export services...")));
    QVERIFY(!items.contains(QStringLiteral("Restore predefined services...")));
    QVERIFY(!items.contains(QStringLiteral("Predefined group")));
}

void TestFingerprintSettings::delete_stored_data_removes_the_own_fingerprints()
{
    ScanSetup setup = readScanSetup(*m_settings);
    setup.services.fingerprints.append(cloud());
    writeScanSetup(*m_settings, setup);
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    window.showSection(settings_sections::misc);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    QPushButton* erase = nullptr;
    for (QPushButton* each : window.section(settings_sections::misc)->findChildren<QPushButton*>()) {
        if (each->text() == QLatin1String("Delete stored data")) {
            erase = each;
        }
    }
    QVERIFY(erase != nullptr);
    answerNext(QStringLiteral("Yes"));
    erase->click();
    QVERIFY(readScanSetup(*m_settings).services.fingerprint(QStringLiteral("cloud")) == nullptr);
    window.reject();
}

void TestFingerprintSettings::the_three_dots_menu_opens_inside_the_window_with_export_and_import()
{
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    window.showSection(settings_sections::fingerprints);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    QToolButton* dots = nullptr;
    for (QToolButton* each : window.section(settings_sections::fingerprints)->findChildren<QToolButton*>()) {
        dots = each->menu() != nullptr ? each : dots;
    }
    QVERIFY(dots != nullptr);
    QStringList items;
    for (const QAction* action : dots->menu()->actions()) {
        if (!action->isSeparator()) {
            items.append(action->text());
        }
    }
    QCOMPARE(items, QStringList({"Import fingerprints...", "Export fingerprints..."}));
    int right = 0;
    int windowRight = 0;
    QTimer::singleShot(100, dots->menu(), [&] {
        right = dots->menu()->geometry().right();
        windowRight = window.geometry().right();
        dots->menu()->close();
    });
    dots->showMenu();
    QVERIFY(right > 0);
    QVERIFY(right <= windowRight);
    window.reject();
}

void TestFingerprintSettings::choosing_a_fingerprint_fills_its_default_ports_but_never_over_typed_ones()
{
    const ServiceList services = withFingerprints();
    ServiceWindow window({}, services, {});
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    auto* type = window.findChild<QComboBox*>(QStringLiteral("type"));
    choose(type, QStringLiteral("Emby"));
    QCOMPARE(window.findChild<QLineEdit*>(QStringLiteral("ports-0"))->text(), QStringLiteral("8096, 8920"));
    // Another fingerprint replaces what the program filled in.
    choose(type, QStringLiteral("DirectAdmin"));
    QCOMPARE(window.findChild<QLineEdit*>(QStringLiteral("ports-0"))->text(), QStringLiteral("2222"));
    // A type without default ports takes back what the program filled in.
    choose(type, QStringLiteral("Generic"));
    QVERIFY(window.findChild<QLineEdit*>(QStringLiteral("ports-0"))->text().isEmpty());
    choose(type, QStringLiteral("DirectAdmin"));
    // What the person typed stays.
    auto* ports = window.findChild<QLineEdit*>(QStringLiteral("ports-0"));
    ports->clear();
    QTest::keyClicks(ports, QStringLiteral("8443"));
    choose(type, QStringLiteral("Plex"));
    QCOMPARE(window.findChild<QLineEdit*>(QStringLiteral("ports-0"))->text(), QStringLiteral("8443"));
    QCOMPARE(window.service().type, fingerprintType(QStringLiteral("plex")));
}

void TestFingerprintSettings::tab_goes_group_name_type_ports_then_the_profiles()
{
    ServiceWindow window({}, defaultSetup().services, {});
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    // Two lines of ports, made after the window opened.
    window.findChild<QToolButton*>(QStringLiteral("add-line"))->click();
    QTest::qWait(20);
    QStringList order;
    QWidget* at = window.findChild<QComboBox*>(QStringLiteral("group"));
    for (int step = 0; step < 9 && at != nullptr; ++step) {
        order.append(at->objectName());
        at = at->nextInFocusChain();
        while (at != nullptr && !(at->focusPolicy() & Qt::TabFocus)) {
            at = at->nextInFocusChain();
        }
    }
    QCOMPARE(order, QStringList({"group", "name", "type", "ports-0", "protocol-0", "add-line", "ports-1", "protocol-1",
                                 "remove-line-1"}));
    QCOMPARE(at->objectName(), QStringLiteral("profiles"));
}

void TestFingerprintSettings::the_line_buttons_are_square_and_framed()
{
    ServiceWindow window({}, defaultSetup().services, {});
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    auto* add = window.findChild<QToolButton*>(QStringLiteral("add-line"));
    QCOMPARE(add->width(), add->height());
    QVERIFY(!add->autoRaise());
}

void TestFingerprintSettings::the_grid_shows_ports_protocol_and_steps_and_the_pane_the_conversation()
{
    ScanSetup setup = readScanSetup(*m_settings);
    setup.services = withFingerprints();
    writeScanSetup(*m_settings, setup);
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    window.showSection(settings_sections::fingerprints);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    QTreeWidget* grid = list(window);
    QCOMPARE(grid->headerItem()->text(1), QStringLiteral("Ports"));
    const QList<QTreeWidgetItem*> found = grid->findItems(QStringLiteral("DirectAdmin"), Qt::MatchExactly, 0);
    QCOMPARE(found.size(), 1);
    QCOMPARE(found.first()->text(1), QStringLiteral("2222"));
    QCOMPARE(found.first()->text(2), QStringLiteral("TCP"));
    QCOMPARE(found.first()->text(3), QStringLiteral("3"));
    // The pane is open the first time and shows the chosen fingerprint's conversation.
    auto* info = window.section(settings_sections::fingerprints)->findChild<QToolButton*>(QStringLiteral("info"));
    QVERIFY(info->isChecked());
    grid->setCurrentItem(found.first());
    const QString details = window.section(settings_sections::fingerprints)->findChild<QLabel*>(QStringLiteral("details"))->text();
    QVERIFY(details.contains(QStringLiteral("/CMD_API_LOGIN_TEST")));
    // Closed, it stays closed the next time.
    info->click();
    window.reject();
    SettingsWindow again({.settings = *m_settings, .appearance = *m_appearance});
    QVERIFY(!again.section(settings_sections::fingerprints)->findChild<QToolButton*>(QStringLiteral("info"))->isChecked());
}

void TestFingerprintSettings::the_fingerprint_window_opens_at_520_by_560_and_keeps_its_place()
{
    ScanSetup setup = readScanSetup(*m_settings);
    setup.services.fingerprints.append(cloud());
    writeScanSetup(*m_settings, setup);
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    window.showSection(settings_sections::fingerprints);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    chooseRow(list(window), QStringLiteral("My cloud"));
    QSize first;
    QSize smallest;
    inNext<FingerprintWindow>([&](FingerprintWindow* editor) {
        first = editor->frameGeometry().size();
        smallest = editor->minimumSize() + (editor->frameGeometry().size() - editor->size());
        editor->resize(editor->width() + 40, editor->height() + 30);
        editor->reject();
    });
    window.findChild<QPushButton*>(QStringLiteral("edit"))->click();
    QCOMPARE(first, QSize(520, 560));
    QCOMPARE(smallest, QSize(520, 560));
    QSize again;
    inNext<FingerprintWindow>([&](FingerprintWindow* editor) {
        again = editor->frameGeometry().size();
        editor->reject();
    });
    window.findChild<QPushButton*>(QStringLiteral("edit"))->click();
    QCOMPARE(again, QSize(560, 590));
    window.reject();
}

void TestFingerprintSettings::the_about_box_licence_flows_in_paragraphs()
{
    // The licence file breaks every line; in the About box each paragraph is one line, which wraps with the window.
    QFile file(QStringLiteral(":/LICENSE"));
    QVERIFY(file.open(QIODevice::ReadOnly));
    const QString original = QString::fromUtf8(file.readAll());
    QVERIFY(original.contains(QStringLiteral("\n")));
    Updater updater(*m_settings);
    AboutBox about(*m_settings, updater);
    const QString shown = about.findChild<QPlainTextEdit*>()->toPlainText();
    for (const QString& paragraph : shown.split(QStringLiteral("\n\n"))) {
        QVERIFY2(!paragraph.contains(QLatin1Char('\n')), qPrintable(paragraph.left(60)));
    }
}

void TestFingerprintSettings::the_windows_keep_the_spacing_standard()
{
    // APPLICATION-REQUIREMENTS.md, section 2.5, at 100%: 12 pixels around, 24 above the buttons.
    const auto check = [](QWidget* window) {
        window->show();
        QVERIFY(QTest::qWaitForWindowExposed(window));
        QCOMPARE(window->layout()->contentsMargins(), QMargins(12, 12, 12, 12));
        auto* buttons = window->findChild<QDialogButtonBox*>();
        int lowest = -1;
        for (QWidget* each : window->findChildren<QWidget*>(Qt::FindDirectChildrenOnly)) {
            if (each != buttons && each->isVisible() && each->geometry().bottom() < buttons->geometry().top()) {
                lowest = std::max(lowest, each->geometry().bottom());
            }
        }
        QCOMPARE(buttons->geometry().top() - lowest - 1, 24);
        window->hide();
    };
    NameDialog name(QStringLiteral("New group"), QStringLiteral("Name of the new group:"), {});
    check(&name);
    ServiceWindow service({}, defaultSetup().services, {});
    check(&service);
    FingerprintWindow fingerprint(cloud(), {});
    check(&fingerprint);
}

QTEST_MAIN(TestFingerprintSettings)
#include "test_fingerprint_settings.moc"
