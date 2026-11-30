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

#include "device_export.h"

#include <QTest>

// --- Version ------------------------------------------------------------
// test_device_export.cpp 0.0.11

// --- Version history ----------------------------------------------------
// v0.0.11: Initial release

using namespace chrono_ip_scanner;

namespace {

Device sample()
{
    Device device;
    device.address = QHostAddress(QStringLiteral("192.0.2.11"));
    device.status = DeviceStatus::Alive;
    device.name = QStringLiteral("storage-box");
    device.givenName = QStringLiteral("Upstairs; \"NAS\"");
    device.mac = QStringLiteral("00:11:22:33:44:55");
    device.manufacturer = QStringLiteral("Maker, Inc.");
    device.netbiosGroup = QStringLiteral("WORKGROUP");
    device.comment = QStringLiteral("backups");
    device.services = {{.kind = DeviceService::Kind::Https, .port = 443, .banner = QStringLiteral("nginx")}};
    device.shares = {{.name = QStringLiteral("Pictures"), .isPrinter = false, .remark = QStringLiteral("Photos")},
                     {.name = QStringLiteral("Office"), .isPrinter = true, .remark = {}}};
    return device;
}

} // namespace

class TestDeviceExport : public QObject
{
    Q_OBJECT

private slots:
    void xml_gives_back_every_field()
    {
        const std::optional<QList<Device>> read = fromXml(toXml({sample()}));
        QVERIFY(read.has_value());
        QCOMPARE(read->size(), 1);
        const Device& device = read->first();
        QCOMPARE(device.address, sample().address);
        QCOMPARE(device.status, DeviceStatus::Alive);
        QCOMPARE(device.givenName, sample().givenName);
        QCOMPARE(device.manufacturer, sample().manufacturer);
        QCOMPARE(device.comment, sample().comment);
        QCOMPARE(device.services.size(), 1);
        QCOMPARE(device.services.first().kind, DeviceService::Kind::Https);
        QCOMPARE(device.services.first().banner, QStringLiteral("nginx"));
        QCOMPARE(device.shares.size(), 2);
        QVERIFY(device.shares.at(1).isPrinter);
    }

    void a_file_that_is_no_device_list_is_refused()
    {
        QVERIFY(!fromXml(QByteArrayLiteral("<html><body>not this</body></html>")).has_value());
        QVERIFY(!fromXml(QByteArrayLiteral("plain text")).has_value());
        QVERIFY(fromXml(QByteArrayLiteral("<devices/>")).has_value());
    }

    void csv_uses_a_semicolon_or_a_comma_and_quotes_where_needed()
    {
        const QList<ExportColumn> columns = exportColumns({QStringLiteral("Name"), QStringLiteral("IP"),
                                                           QStringLiteral("Manufacturer")});
        const QByteArray semicolons = toCsv({sample()}, columns, false);
        QCOMPARE(semicolons, QByteArray("Name;IP;Manufacturer\r\n\"Upstairs; \"\"NAS\"\"\";192.0.2.11;Maker, Inc.\r\n"));
        const QByteArray commas = toCsv({sample()}, columns, true);
        // A field with a quote is quoted whatever the separator, its quotes doubled (RFC 4180).
        QCOMPARE(commas, QByteArray("Name,IP,Manufacturer\r\n\"Upstairs; \"\"NAS\"\"\",192.0.2.11,\"Maker, Inc.\"\r\n"));
    }

    void html_is_a_table_with_the_services_and_shares_under_the_device()
    {
        const QString html = toHtml({sample()}, exportColumns(), QStringLiteral("192.0.2.1-254"));
        QVERIFY(html.contains(QStringLiteral("<th>MAC address</th>")));
        QVERIFY(html.contains(QStringLiteral("<td>00:11:22:33:44:55</td>")));
        QVERIFY(html.contains(QStringLiteral("HTTPS:<br>")));
        QVERIFY(html.contains(QStringLiteral("Shared folder:<br>&nbsp;&nbsp;&nbsp;&nbsp;Pictures")));
        QVERIFY(html.contains(QStringLiteral("Upstairs; &quot;NAS&quot;")));
    }
};

QTEST_GUILESS_MAIN(TestDeviceExport)
#include "test_device_export.moc"
