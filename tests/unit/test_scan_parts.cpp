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

#include "arp_table.h"
#include "ip_ranges.h"
#include "manufacturers.h"

#include <QHostAddress>
#include <QTemporaryDir>
#include <QTest>

// --- Version ------------------------------------------------------------
// test_scan_parts.cpp 0.0.6

// --- Version history ----------------------------------------------------
// v0.0.6: Initial release

using namespace chrono_ip_scanner;

namespace {

quint32 ip(const char* text)
{
    return QHostAddress(QLatin1String(text)).toIPv4Address();
}

} // namespace

class TestScanParts : public QObject
{
    Q_OBJECT

private slots:
    void a_single_address_is_scanned_alone()
    {
        const ParsedRanges parsed = parseRanges(QStringLiteral("192.0.2.7"));
        QVERIFY(parsed.error.isEmpty());
        QCOMPARE(parsed.addresses, QList<quint32>({ip("192.0.2.7")}));
    }

    void the_reference_example_gives_101_addresses()
    {
        const ParsedRanges parsed = parseRanges(QStringLiteral("192.0.2.1-100, 192.0.2.200"));
        QVERIFY(parsed.error.isEmpty());
        QCOMPARE(parsed.addresses.size(), 101);
        QCOMPARE(parsed.addresses.first(), ip("192.0.2.1"));
        QCOMPARE(parsed.addresses.at(99), ip("192.0.2.100"));
        QCOMPARE(parsed.addresses.last(), ip("192.0.2.200"));
    }

    void a_range_may_end_in_a_whole_address_and_be_typed_backwards()
    {
        const ParsedRanges parsed = parseRanges(QStringLiteral("192.0.2.20-192.0.2.10"));
        QVERIFY(parsed.error.isEmpty());
        QCOMPARE(parsed.addresses.size(), 11);
        QCOMPARE(parsed.addresses.first(), ip("192.0.2.10"));
    }

    void a_network_gives_its_hosts()
    {
        const ParsedRanges parsed = parseRanges(QStringLiteral("192.0.2.0/24"));
        QVERIFY(parsed.error.isEmpty());
        QCOMPARE(parsed.addresses.size(), 254);
        QCOMPARE(parsed.addresses.first(), ip("192.0.2.1"));
        QCOMPARE(parsed.addresses.last(), ip("192.0.2.254"));
        QCOMPARE(networkRange(ip("192.0.2.77"), 24), QStringLiteral("192.0.2.1-192.0.2.254"));
    }

    void an_address_typed_twice_is_scanned_once()
    {
        const ParsedRanges parsed = parseRanges(QStringLiteral("192.0.2.1-3; 192.0.2.2 192.0.2.3"));
        QCOMPARE(parsed.addresses.size(), 3);
    }

    void a_typing_error_is_said_and_nothing_is_scanned()
    {
        for (const char* wrong : {"192.0.2", "192.0.2.300", "printer", "192.0.2.1-abc", "192.0.2.0/40", ""}) {
            const ParsedRanges parsed = parseRanges(QLatin1String(wrong));
            QVERIFY2(!parsed.error.isEmpty(), wrong);
        }
    }

    void a_range_of_millions_is_refused()
    {
        QVERIFY(!parseRanges(QStringLiteral("192.0.0.0/8")).error.isEmpty());
        QVERIFY(parseRanges(QStringLiteral("172.16.0.0/16")).error.isEmpty());
    }

    void the_longest_known_prefix_names_the_manufacturer()
    {
        const Manufacturers list(QByteArrayLiteral("# test\n001122\tBig Maker\n0011223\tMiddle Maker\n001122334\tSmall Maker\n"));
        QCOMPARE(list.of(QStringLiteral("00:11:22:33:44:55")), QStringLiteral("Small Maker"));
        QCOMPARE(list.of(QStringLiteral("00-11-22-3A-44-55")), QStringLiteral("Middle Maker"));
        QCOMPARE(list.of(QStringLiteral("00:11:22:FF:44:55")), QStringLiteral("Big Maker"));
        QCOMPARE(list.of(QStringLiteral("AA:BB:CC:DD:EE:FF")), QString());
        QCOMPARE(list.of(QStringLiteral("not a mac")), QString());
    }

    void the_carried_list_knows_the_registry()
    {
        QVERIFY(Manufacturers::carried().size() > 30000);
        QCOMPARE(Manufacturers::carried().of(QStringLiteral("00:00:00:12:34:56")), QStringLiteral("XEROX CORPORATION"));
    }

    void the_arp_table_gives_complete_entries_only()
    {
        QTemporaryDir folder;
        const QString path = folder.filePath(QStringLiteral("arp"));
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("IP address       HW type     Flags       HW address            Mask     Device\n"
                   "192.0.2.5        0x1         0x2         d4:f5:47:02:74:08     *        eth0\n"
                   "192.0.2.6        0x1         0x0         00:00:00:00:00:00     *        eth0\n");
        file.close();
        const QHash<quint32, QString> table = readArpTable(path);
        QCOMPARE(table.size(), 1);
        QCOMPARE(table.value(ip("192.0.2.5")), QStringLiteral("D4:F5:47:02:74:08"));
        QVERIFY(readArpTable(folder.filePath(QStringLiteral("missing"))).isEmpty());
    }
};

QTEST_GUILESS_MAIN(TestScanParts)
#include "test_scan_parts.moc"
