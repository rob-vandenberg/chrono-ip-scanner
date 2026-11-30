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
#include "device_list_model.h"
#include "main_window.h"
#include "range_box.h"
#include "scanner.h"
#include "settings/appearance.h"

#include <QHostAddress>
#include <QSettings>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QtTest>

#include <memory>

// --- Version ------------------------------------------------------------
// test_scan.cpp 0.0.6

// --- Version history ----------------------------------------------------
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
        QTRY_VERIFY_WITH_TIMEOUT(!window.isScanning(), 5000);
        QCOMPARE(window.actions().scan->text(), QStringLiteral("Scan"));
        QCOMPARE(window.results().devices().size(), 1);
        QCOMPARE(window.results().devices().first().status, DeviceStatus::Alive);
        QCOMPARE(window.statusText(), QStringLiteral("1 alive, 0 dead, 0 unknown"));
        // The ranges are kept for the next start.
        QCOMPARE(settings.value(QStringLiteral("scan/ranges")).toString(), QStringLiteral("127.0.0.1"));
    }
};

QTEST_MAIN(TestScan)
#include "test_scan.moc"
