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
#include "device_list_model.h"
#include "main_window.h"
#include "range_box.h"
#include "scan_profiles.h"
#include "scanner.h"
#include "settings/appearance.h"

#include <QHostAddress>
#include <QPushButton>
#include <QSettings>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QAbstractButton>
#include <QComboBox>
#include <QLabel>
#include <QTimer>
#include <QElapsedTimer>
#include <QtTest>

#include <memory>

// --- Version ------------------------------------------------------------
// test_scan.cpp 1.5.142

// --- Version history ----------------------------------------------------
// v1.5.142: The boxes are CMessageBoxes (changelist CZ)
// v1.2.94: Scan right after Stop starts at once
// v1.2.97: A favorite that does not answer a Results scan is dead, another address unknown
// v1.2.89: Scan empties the Results list; a wrong range and the favorites keep theirs
// v1.1.69: Default of the program's file
// v1.0.41: The label Profile: and All services last in the dropdown
// v1.0.38: The Profile dropdown; a long scan asks first; the estimate
// v0.0.6: Initial release

using namespace chrono_ip_scanner;

class TestScan : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase() { setUpApplication(); }

    void this_computer_answers_its_own_ping()
    {
        Scanner scanner;
        QSignalSpy probed(&scanner, &Scanner::probed);
        QSignalSpy finished(&scanner, &Scanner::finished);
        scanner.start({QHostAddress(QHostAddress::LocalHost).toIPv4Address()}, ScanOptions{.highAccuracy = false});
        QVERIFY(finished.wait(5000));
        QCOMPARE(probed.count(), 1);
        QVERIFY(probed.first().first().value<ProbeResult>().alive);
    }

    void stop_ends_the_scan_at_once()
    {
        Scanner scanner;
        QSignalSpy finished(&scanner, &Scanner::finished);
        QList<quint32> many;
        // Documentation addresses: nothing answers them, so every one waits for its time.
        for (quint32 last = 1; last < 200; ++last) {
            many.append(QHostAddress(QStringLiteral("192.0.2.0")).toIPv4Address() + last);
        }
        scanner.start(many, ScanOptions{.highAccuracy = false, .parallel = 4});
        QVERIFY(scanner.isRunning());
        scanner.stop();
        QCOMPARE(finished.count(), 1);
        QVERIFY(!scanner.isRunning());
    }

    void scan_right_after_stop_starts_at_once()
    {
        // Documentation addresses: nothing answers them, so every check is busy waiting when the scan stops.
        Scanner scanner;
        QList<quint32> many;
        for (quint32 last = 1; last < 40; ++last) {
            many.append(QHostAddress(QStringLiteral("192.0.2.0")).toIPv4Address() + last);
        }
        const ScanOptions options{.highAccuracy = true, .parallel = 16};
        scanner.start(many, options);
        QTest::qWait(300);
        scanner.stop();
        QElapsedTimer clock;
        clock.start();
        scanner.start({QHostAddress(QHostAddress::LocalHost).toIPv4Address()}, ScanOptions{.highAccuracy = false});
        QVERIFY2(clock.elapsed() < 200, qPrintable(QString::number(clock.elapsed())));
        // The new scan runs and ends as always; the stopped one's late answers never reach it.
        QSignalSpy probed(&scanner, &Scanner::probed);
        QSignalSpy finished(&scanner, &Scanner::finished);
        // It first waits for the stopped scan's checks to end their step.
        QVERIFY(finished.wait(15000));
        QCOMPARE(probed.count(), 1);
        QCOMPARE(probed.first().first().value<ProbeResult>().address, QHostAddress(QHostAddress::LocalHost).toIPv4Address());
    }

    void scan_fills_the_results_and_the_status_bar()
    {
        QTemporaryDir folder;
        QSettings settings(folder.filePath(QStringLiteral("test.conf")), QSettings::IniFormat);
        settings.setValue(QStringLiteral("performance/high-accuracy"), false);
        Appearance appearance(settings);
        MainWindow window(settings, appearance);
        window.rangeBox()->setText(QStringLiteral("127.0.0.1"));
        window.startScan();
        QVERIFY(window.isScanning());
        QCOMPARE(window.actions().scan->text(), QStringLiteral("Stop"));
        QVERIFY(!window.actions().subnetThis->isEnabled());
        QVERIFY(!window.profileBox()->isEnabled());
        QTRY_VERIFY_WITH_TIMEOUT(!window.isScanning(), 5000);
        QCOMPARE(window.actions().scan->text(), QStringLiteral("Scan"));
        QCOMPARE(window.results().devices().size(), 1);
        QCOMPARE(window.results().devices().first().status, DeviceStatus::Alive);
        QCOMPARE(window.statusText(), QStringLiteral("1 alive, 0 dead, 0 unknown"));
        // The ranges are kept for the next start.
        QCOMPARE(settings.value(QStringLiteral("scan/ranges")).toString(), QStringLiteral("127.0.0.1"));
        QVERIFY(window.profileBox()->isEnabled());
    }

    void a_favorite_that_does_not_answer_a_results_scan_is_dead()
    {
        QTemporaryDir folder;
        QSettings settings(folder.filePath(QStringLiteral("test.conf")), QSettings::IniFormat);
        settings.setValue(QStringLiteral("performance/high-accuracy"), false);
        Appearance appearance(settings);
        MainWindow window(settings, appearance);
        // Two addresses nobody answers on (TEST-NET-1); one of them is a favorite.
        Device receiver;
        receiver.address = QHostAddress(QStringLiteral("192.0.2.201"));
        receiver.status = DeviceStatus::Alive;
        window.addToFavorites({receiver});
        window.rangeBox()->setText(QStringLiteral("192.0.2.201-202"));
        window.startScan();
        QTRY_VERIFY_WITH_TIMEOUT(!window.isScanning(), 15000);
        const QList<Device>& found = window.results().devices();
        QCOMPARE(found.size(), 2);
        QCOMPARE(found.at(window.results().rowOf(receiver.address)).status, DeviceStatus::Dead);
        QCOMPARE(found.at(window.results().rowOf(QHostAddress(QStringLiteral("192.0.2.202")))).status,
                 DeviceStatus::Unknown);
    }

    void scan_empties_the_results_list_but_a_wrong_range_does_not()
    {
        QTemporaryDir folder;
        QSettings settings(folder.filePath(QStringLiteral("test.conf")), QSettings::IniFormat);
        settings.setValue(QStringLiteral("performance/high-accuracy"), false);
        Appearance appearance(settings);
        MainWindow window(settings, appearance);
        Device earlier;
        earlier.address = QHostAddress(QStringLiteral("192.0.2.7"));
        earlier.status = DeviceStatus::Alive;
        window.results().putDevice(earlier);
        // A wrong range warns and leaves the list as it was.
        window.rangeBox()->setText(QStringLiteral("not a range"));
        QTimer::singleShot(0, &window, [] {
            for (QWidget* each : QApplication::topLevelWidgets()) {
                if (auto* box = qobject_cast<CMessageBox*>(each); box != nullptr && box->isVisible()) {
                    box->close();
                }
            }
        });
        window.startScan();
        QVERIFY(!window.isScanning());
        QCOMPARE(window.results().devices().size(), 1);
        // A Scan that starts empties the list: the earlier device is gone at once.
        window.rangeBox()->setText(QStringLiteral("127.0.0.1"));
        window.startScan();
        QVERIFY(window.isScanning());
        QCOMPARE(window.results().rowOf(earlier.address), -1);
        QTRY_VERIFY_WITH_TIMEOUT(!window.isScanning(), 5000);
        QCOMPARE(window.results().devices().size(), 1);
        QCOMPARE(window.statusText(), QStringLiteral("1 alive, 0 dead, 0 unknown"));
        // Scan on the Favorites tab rescans the favorites in their list and keeps the Results list.
        window.addToFavorites({earlier});
        window.tabs()->setCurrentIndex(1);
        window.startScan();
        QTRY_VERIFY_WITH_TIMEOUT(!window.isScanning(), 15000);
        QCOMPARE(window.favorites().devices().size(), 1);
        QCOMPARE(window.favorites().devices().first().address, earlier.address);
        QCOMPARE(window.results().devices().size(), 1);
    }

    void the_profile_box_stands_between_the_range_box_and_search_and_is_remembered()
    {
        QTemporaryDir folder;
        QSettings settings(folder.filePath(QStringLiteral("test.conf")), QSettings::IniFormat);
        Appearance appearance(settings);
        {
            MainWindow window(settings, appearance);
            window.resize(1092, 697);
            window.show();
            QVERIFY(QTest::qWaitForWindowExposed(&window));
            QComboBox* box = window.profileBox();
            // The label Profile: stands between the range box and the dropdown, as the owner drew it.
            QLabel* label = nullptr;
            for (QLabel* each : window.findChildren<QLabel*>()) {
                if (each->buddy() == box) {
                    label = each;
                }
            }
            QVERIFY(label != nullptr);
            QCOMPARE(label->text(), QStringLiteral("Profile:"));
            QVERIFY(window.rangeBox()->geometry().right() < label->geometry().left());
            QVERIFY(label->geometry().right() < box->geometry().left());
            QVERIFY(box->fontMetrics().horizontalAdvance(QStringLiteral("Network devices")) < box->width());
            QCOMPARE(box->currentText(), QStringLiteral("Default"));
            QCOMPARE(box->itemText(1), QStringLiteral("Email"));
            QCOMPARE(box->itemText(box->count() - 3), QStringLiteral("All services"));
            QCOMPARE(box->itemText(box->count() - 1), QStringLiteral("Edit profiles..."));
            box->setCurrentIndex(box->findText(QStringLiteral("Email")));
            emit box->activated(box->currentIndex());
            QCOMPARE(chosenProfileKey(settings), QStringLiteral("email"));
        }
        MainWindow again(settings, appearance);
        QCOMPARE(again.profileBox()->currentText(), QStringLiteral("Email"));
    }

    void the_estimate_grows_with_the_ports_and_the_addresses()
    {
        ScanOptions options{.highAccuracy = false, .parallel = 16};
        const ScanSetup defaults = defaultSetup();
    options.services = requestsFor(*defaults.profile(defaultProfileKey), defaults.services);
        QVERIFY(estimatedSeconds(1, options) < 60);
        QVERIFY(estimatedSeconds(254, options) < 5 * 60);
        ServiceList wide;
        wide.services = {{.key = QStringLiteral("own-1"), .name = QStringLiteral("Everything"), .group = {},
                          .lines = {{.ports = QStringLiteral("1-65535"), .protocol = ServiceProtocol::Tcp}}, .type = {}}};
        options.services = requestsFor({.key = QStringLiteral("p"), .name = QStringLiteral("p"), .services = {"own-1"}}, wide);
        QVERIFY(estimatedSeconds(254, options) > 5 * 60);
    }

    void a_scan_that_can_take_long_asks_first()
    {
        QTemporaryDir folder;
        QSettings settings(folder.filePath(QStringLiteral("test.conf")), QSettings::IniFormat);
        ScanSetup setup = readScanSetup(settings);
        setup.services.services.append({.key = QStringLiteral("own-1"), .name = QStringLiteral("Everything"), .group = {},
                                        .lines = {{.ports = QStringLiteral("1-65535"), .protocol = ServiceProtocol::Tcp}},
                                        .type = {}});
        setup.profiles.append({.key = QStringLiteral("own-p"), .name = QStringLiteral("Every port"), .services = {"own-1"}});
        writeScanSetup(settings, setup);
        setChosenProfileKey(settings, QStringLiteral("own-p"));
        Appearance appearance(settings);
        MainWindow window(settings, appearance);
        window.rangeBox()->setText(QStringLiteral("127.0.0.1-254"));
        QString asked;
        QTimer::singleShot(0, &window, [&asked] {
            for (QWidget* each : QApplication::topLevelWidgets()) {
                if (auto* box = qobject_cast<CMessageBox*>(each); box != nullptr && box->isVisible()) {
                    asked = box->text();
                    box->button(CMessageBox::Cancel)->click();
                }
            }
        });
        window.startScan();
        QVERIFY2(asked.contains(QStringLiteral("65535 port")), qPrintable(asked));
        QVERIFY(!window.isScanning());
    }
};

QTEST_MAIN(TestScan)
#include "test_scan.moc"
