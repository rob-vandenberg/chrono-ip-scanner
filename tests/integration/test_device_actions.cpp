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
#include "details_pane.h"
#include "device_list_model.h"
#include "device_view.h"
#include "keyboard_shortcuts.h"
#include "main_window.h"
#include "settings/appearance.h"
#include "share_properties.h"
#include "wake_on_lan.h"

#include <QClipboard>
#include <QMenu>
#include <QSettings>
#include <QSortFilterProxyModel>
#include <QTabWidget>
#include <QTemporaryDir>
#include <QtTest>

#include <memory>

// --- Version ------------------------------------------------------------
// test_device_actions.cpp 1.3.114

// --- Version history ----------------------------------------------------
// v1.3.114: A service row offers its app links, the default first (changelist BZ)
// v1.2.108: A key of a Copy item copies the chosen device
// v1.0.32: A service row: the service and Copy address
// v0.0.9: Initial release

using namespace chrono_ip_scanner;

namespace {

QStringList texts(const QMenu* menu)
{
    QStringList found;
    for (const QAction* action : menu->actions()) {
        found.append(action->isSeparator() ? QStringLiteral("-") : action->text());
    }
    return found;
}

Device server()
{
    Device made;
    made.address = QHostAddress(QStringLiteral("192.0.2.11"));
    made.status = DeviceStatus::Alive;
    made.name = QStringLiteral("storage-box");
    made.mac = QStringLiteral("00:11:22:33:44:55");
    made.services = {{.kind = DeviceService::Kind::Http, .port = 80, .banner = QStringLiteral("Apache/2")}};
    made.shares = {{.name = QStringLiteral("Pictures"), .isPrinter = false, .remark = QStringLiteral("Photos")}};
    return made;
}

} // namespace

class TestDeviceActions : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase() { setUpApplication(); }
    void init();
    void cleanup();
    void the_wake_up_packet_holds_the_mac_sixteen_times();
    void a_devices_menu_is_the_reference_programs();
    void on_the_favorites_tab_add_to_favorites_is_delete();
    void a_shares_menu_and_a_services_menu();
    void every_service_row_copies_its_address_and_only_known_ones_open();
    void add_to_favorites_copies_the_device();
    void a_given_name_and_comment_come_back_after_a_scan();
    void copy_puts_the_ip_on_the_clipboard();
    void a_key_of_a_copy_item_copies_the_chosen_device();
    void the_details_pane_and_the_action_toolbar_follow_the_choice();
    void properties_is_a_dialog_box_that_scales();

private:
    QModelIndex firstRow() const;

    std::unique_ptr<QTemporaryDir> m_folder;
    std::unique_ptr<QSettings> m_settings;
    std::unique_ptr<Appearance> m_appearance;
    std::unique_ptr<MainWindow> m_window;
};

void TestDeviceActions::init()
{
    m_folder = std::make_unique<QTemporaryDir>();
    m_settings = std::make_unique<QSettings>(m_folder->filePath(QStringLiteral("test.conf")), QSettings::IniFormat);
    m_appearance = std::make_unique<Appearance>(*m_settings);
    m_window = std::make_unique<MainWindow>(*m_settings, *m_appearance);
    m_window->results().putDevice(server());
}

void TestDeviceActions::cleanup()
{
    m_window.reset();
    m_appearance->setScale(100);
    m_appearance.reset();
    m_settings.reset();
    m_folder.reset();
}

QModelIndex TestDeviceActions::firstRow() const
{
    return m_window->currentView()->model()->index(0, 0);
}

void TestDeviceActions::the_wake_up_packet_holds_the_mac_sixteen_times()
{
    const QByteArray packet = wakeUpPacket(QStringLiteral("00:11:22:33:44:55"));
    QCOMPARE(packet.size(), 6 + 16 * 6);
    QCOMPARE(packet.left(6), QByteArray(6, char(0xFF)));
    QCOMPARE(packet.mid(6, 6), QByteArray::fromHex("001122334455"));
    QCOMPARE(packet.right(6), QByteArray::fromHex("001122334455"));
    QVERIFY(wakeUpPacket(QStringLiteral("not a mac")).isEmpty());
    QVERIFY(wakeUpPacket(QStringLiteral("00:11:22:33:44")).isEmpty());
}

void TestDeviceActions::a_devices_menu_is_the_reference_programs()
{
    m_window->currentView()->setCurrentIndex(firstRow());
    QMenu* menu = m_window->menuFor(firstRow());
    QCOMPARE(texts(menu), QStringList({"Explore", "Tools", "-", "Copy", "Rescan", "Save as...", "-", "Add to favorites",
                                       "Rename", "Edit comment", "Advanced"}));
    QCOMPARE(menu->defaultAction()->text(), QStringLiteral("Explore"));
    const QList<QAction*> items = menu->actions();
    QCOMPARE(texts(items.at(1)->menu()),
             QStringList({"Ping", "Tracert", "Telnet", "SSH", "HTTP", "HTTPS", "FTP", "RDP", "Wake-On-LAN"}));
    QCOMPARE(texts(items.at(3)->menu()), QStringList({"All", "-", "Shared folders", "-", "Name", "IP", "NetBIOS group",
                                                      "Manufacturer", "MAC address"}));
    QCOMPARE(texts(items.last()->menu()), QStringList({"Shut down...", "Abort shut down"}));
    delete menu;
}

void TestDeviceActions::on_the_favorites_tab_add_to_favorites_is_delete()
{
    m_window->addToFavorites({server()});
    m_window->tabs()->setCurrentIndex(1);
    QMenu* menu = m_window->menuFor(firstRow());
    QVERIFY(texts(menu).contains(QStringLiteral("Delete")));
    QVERIFY(!texts(menu).contains(QStringLiteral("Add to favorites")));
    delete menu;
}

void TestDeviceActions::a_shares_menu_and_a_services_menu()
{
    const QModelIndex device = firstRow();
    QAbstractItemModel* shown = m_window->currentView()->model();
    QMenu* service = m_window->menuFor(shown->index(0, 0, device));
    // The app links that open it, the default first (topic Q195): the ready-made Web browser.
    QCOMPARE(texts(service), QStringList({"Web browser", "Copy address"}));
    QCOMPARE(service->defaultAction()->text(), QStringLiteral("Web browser"));
    delete service;
    QMenu* share = m_window->menuFor(shown->index(1, 0, device));
    QCOMPARE(texts(share), QStringList({"Explore", "Copy path", "Properties"}));
    delete share;
}

void TestDeviceActions::every_service_row_copies_its_address_and_only_known_ones_open()
{
    Device device = server();
    // A service of the person's own that no app link opens.
    device.services = {{.name = QStringLiteral("Own service"), .kind = DeviceService::Kind::Other, .port = 8123,
                        .protocol = DeviceService::Protocol::Tcp, .banner = {}},
                       {.name = QStringLiteral("SSH"), .kind = DeviceService::Kind::Ssh, .port = 22,
                        .protocol = DeviceService::Protocol::Tcp, .banner = QStringLiteral("SSH-2.0-OpenSSH_9.6")}};
    m_window->results().putDevice(device);
    const QModelIndex row = firstRow();
    QAbstractItemModel* shown = m_window->currentView()->model();
    QCOMPARE(shown->index(0, 0, row).data().toString(), QStringLiteral("Own service (8123)"));
    QCOMPARE(shown->index(1, 0, row).data().toString(), QStringLiteral("SSH (22), SSH-2.0-OpenSSH_9.6"));
    QMenu* custom = m_window->menuFor(shown->index(0, 0, row));
    QCOMPARE(texts(custom), QStringList({"Copy address"}));
    custom->actions().first()->trigger();
    QCOMPARE(QGuiApplication::clipboard()->text(), QStringLiteral("192.0.2.11:8123"));
    delete custom;
    QMenu* ssh = m_window->menuFor(shown->index(1, 0, row));
    QCOMPARE(texts(ssh), QStringList({"SSH", "Copy address"}));
    QCOMPARE(ssh->defaultAction()->text(), QStringLiteral("SSH"));
    delete ssh;
}

void TestDeviceActions::add_to_favorites_copies_the_device()
{
    m_window->currentView()->setCurrentIndex(firstRow());
    m_window->actions().addToFavorites->trigger();
    QCOMPARE(m_window->favorites().devices().size(), 1);
    QCOMPARE(m_window->favorites().devices().first().address, QHostAddress(QStringLiteral("192.0.2.11")));
}

void TestDeviceActions::a_given_name_and_comment_come_back_after_a_scan()
{
    const QModelIndex row = firstRow();
    QAbstractItemModel* shown = m_window->currentView()->model();
    QVERIFY(shown->setData(row.siblingAtColumn(DeviceListModel::Name), QStringLiteral("Upstairs NAS")));
    QVERIFY(shown->setData(row.siblingAtColumn(DeviceListModel::Comments), QStringLiteral("backups")));
    QCOMPARE(m_settings->value(QStringLiteral("devices/00:11:22:33:44:55/name")).toString(), QStringLiteral("Upstairs NAS"));
    // A new run of the program finds them again for the same device.
    MainWindow again(*m_settings, *m_appearance);
    Device scanned = server();
    again.results().putDevice(scanned);
    QCOMPARE(again.results().devices().first().givenName, QString());
    QSettings& settings = *m_settings;
    Device kept = server();
    kept.givenName = settings.value(QStringLiteral("devices/00:11:22:33:44:55/name")).toString();
    QCOMPARE(shownName(kept), QStringLiteral("Upstairs NAS"));
}

void TestDeviceActions::a_key_of_a_copy_item_copies_the_chosen_device()
{
    // Copy > IP given Ctrl+Shift+I in Settings > Keyboard shortcuts: the key copies the chosen device (B10.7).
    KeysNow keys = defaultKeys();
    for (ActionKeys& one : keys) {
        if (one.id == QLatin1String("copy_ip")) {
            one.keys = {QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_I)};
        }
    }
    storeKeys(*m_settings, keys);
    m_window = std::make_unique<MainWindow>(*m_settings, *m_appearance);
    m_window->results().putDevice(server());
    m_window->show();
    m_window->activateWindow();
    QVERIFY(QTest::qWaitForWindowActive(m_window.get()));
    QGuiApplication::clipboard()->setText(QStringLiteral("before"));
    m_window->currentView()->setFocus();
    QTest::keyClick(m_window->currentView(), Qt::Key_I, Qt::ControlModifier | Qt::ShiftModifier);
    QCOMPARE(QGuiApplication::clipboard()->text(), QStringLiteral("before"));
    m_window->currentView()->setCurrentIndex(firstRow());
    QTest::keyClick(m_window->currentView(), Qt::Key_I, Qt::ControlModifier | Qt::ShiftModifier);
    QCOMPARE(QGuiApplication::clipboard()->text(), QStringLiteral("192.0.2.11"));
}

void TestDeviceActions::copy_puts_the_ip_on_the_clipboard()
{
    m_window->currentView()->setCurrentIndex(firstRow());
    QMenu* menu = m_window->menuFor(firstRow());
    QMenu* copying = menu->actions().at(3)->menu();
    for (QAction* action : copying->actions()) {
        if (action->text() == QStringLiteral("IP")) {
            action->trigger();
        }
    }
    QCOMPARE(QGuiApplication::clipboard()->text(), QStringLiteral("192.0.2.11"));
    delete menu;
}

void TestDeviceActions::the_details_pane_and_the_action_toolbar_follow_the_choice()
{
    QVERIFY(!m_window->actions().explore->isEnabled());
    QVERIFY(!m_window->detailsPane()->device().has_value());
    m_window->currentView()->setCurrentIndex(firstRow());
    QVERIFY(m_window->actions().explore->isEnabled());
    QVERIFY(m_window->actions().wakeOnLan->isEnabled());
    QVERIFY(m_window->detailsPane()->device().has_value());
    QVERIFY(m_window->detailsPane()->asText().contains(QStringLiteral("192.0.2.11")));
    QVERIFY(m_window->detailsPane()->isHidden());
    m_window->actions().showDetails->setChecked(true);
    QVERIFY(!m_window->detailsPane()->isHidden());
    QCOMPARE(m_settings->value(QStringLiteral("view/show-details")).toBool(), true);
}

void TestDeviceActions::properties_is_a_dialog_box_that_scales()
{
    m_window->show();
    QVERIFY(QTest::qWaitForWindowExposed(m_window.get()));
    ShareProperties properties(server(), server().shares.first(), m_window.get());
    properties.show();
    QVERIFY(QTest::qWaitForWindowExposed(&properties));
    QVERIFY(!(properties.windowFlags() & Qt::WindowMaximizeButtonHint));
    QVERIFY(!(properties.windowFlags() & Qt::WindowMinimizeButtonHint));
    QCOMPARE(properties.minimumSize(), properties.maximumSize());
    const QSize atFullSize = properties.size();
    m_appearance->setScale(150);
    QTRY_VERIFY(properties.width() > atFullSize.width());
    m_appearance->setScale(75);
    QTRY_VERIFY(properties.width() < atFullSize.width());
    properties.reject();
}

QTEST_MAIN(TestDeviceActions)
#include "test_device_actions.moc"
