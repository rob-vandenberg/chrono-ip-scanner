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
// test_device_export.cpp 1.2.104

// --- Version history ----------------------------------------------------
// v1.2.104: A row that was not recognized no longer names the fingerprint
// v1.2.74: A conversation that did not match is kept, read back and written
// v1.2.97: Whether the ports were asked is kept; a file without it: asked when the device has rows
// v1.0.32: Services with a name, a port and a protocol; CSV carries them; an earlier favorites file still loads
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

    void a_service_of_any_kind_keeps_its_name_port_and_protocol()
    {
        Device device = sample();
        device.services = {{.name = QStringLiteral("Home Assistant"), .kind = DeviceService::Kind::Other, .port = 8123,
                            .protocol = DeviceService::Protocol::Tcp, .banner = {}},
                           {.name = QStringLiteral("SNMP"), .kind = DeviceService::Kind::Other, .port = 161,
                            .protocol = DeviceService::Protocol::Udp, .banner = QStringLiteral("Linux nas1")},
                           {.name = QStringLiteral("HTTP"), .kind = DeviceService::Kind::Http, .port = 8080,
                            .protocol = DeviceService::Protocol::Tcp, .banner = {}}};
        const auto read = fromXml(toXml({device}));
        QVERIFY(read.has_value());
        const QList<DeviceService>& services = read->first().services;
        QCOMPARE(services.size(), 3);
        QCOMPARE(serviceText(services.at(0)), QStringLiteral("Home Assistant (8123)"));
        QCOMPARE(services.at(0).kind, DeviceService::Kind::Other);
        QCOMPARE(services.at(1).protocol, DeviceService::Protocol::Udp);
        QCOMPARE(serviceText(services.at(1)), QStringLiteral("SNMP (161), Linux nas1"));
        QCOMPARE(services.at(2).kind, DeviceService::Kind::Http);
        QCOMPARE(services.at(2).port, quint16(8080));
    }

    void a_conversation_that_did_not_match_is_kept_and_written()
    {
        // The owner, 5 December 2026: one row per port, "HTTPS (8096), not recognized"; the name is still kept.
        Device device = sample();
        device.services = {{.name = QStringLiteral("HTTPS"), .kind = DeviceService::Kind::Https, .port = 8096,
                            .protocol = DeviceService::Protocol::Tcp, .banner = {}, .recognized = {},
                            .unrecognized = QStringLiteral("Emby")}};
        const auto read = fromXml(toXml({device}));
        QVERIFY(read.has_value());
        QCOMPARE(read->first().services.first().unrecognized, QStringLiteral("Emby"));
        QCOMPARE(serviceText(read->first().services.first()), QStringLiteral("HTTPS (8096), not recognized"));
        QVERIFY(toCsv({device}, exportColumns(), false).contains("HTTPS (8096), not recognized"));
    }

    void a_favorites_file_of_an_earlier_version_still_loads()
    {
        // Before 1.0.32 a service had only its kind.
        const QByteArray earlier = R"(<?xml version="1.0" encoding="UTF-8"?>
<devices>
    <device ip="192.0.2.11" status="alive" name="storage-box">
        <service kind="HTTP" port="80" banner="Apache/2"/>
        <service kind="RDP" port="3389" banner=""/>
    </device>
</devices>
)";
        const auto read = fromXml(earlier);
        QVERIFY(read.has_value());
        const QList<DeviceService>& services = read->first().services;
        QCOMPARE(services.size(), 2);
        QCOMPARE(serviceText(services.at(0)), QStringLiteral("HTTP (80), Apache/2"));
        QCOMPARE(services.at(0).kind, DeviceService::Kind::Http);
        QCOMPARE(services.at(1).kind, DeviceService::Kind::Rdp);
        QCOMPARE(serviceName(services.at(1)), QStringLiteral("RDP"));
    }

    void whether_the_ports_were_asked_is_kept()
    {
        Device silent;
        silent.address = QHostAddress(QStringLiteral("192.0.2.12"));
        silent.status = DeviceStatus::Alive;
        silent.portsAsked = true;
        Device quick = silent;
        quick.address = QHostAddress(QStringLiteral("192.0.2.13"));
        quick.portsAsked = false;
        const auto read = fromXml(toXml({silent, quick}));
        QVERIFY(read.has_value());
        QVERIFY(read->at(0).portsAsked);
        QVERIFY(!read->at(1).portsAsked);
        // A file of an earlier version: a device with rows had its ports asked, one without counts as not asked.
        const QByteArray earlier = R"(<?xml version="1.0" encoding="UTF-8"?>
<devices>
    <device ip="192.0.2.14" status="alive"><service kind="HTTP" port="80" banner=""/></device>
    <device ip="192.0.2.15" status="alive"/>
</devices>
)";
        const auto old = fromXml(earlier);
        QVERIFY(old.has_value());
        QVERIFY(old->at(0).portsAsked);
        QVERIFY(!old->at(1).portsAsked);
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
        QCOMPARE(semicolons, QByteArray("Name;IP;Manufacturer;Services\r\n\"Upstairs; \"\"NAS\"\"\";192.0.2.11;Maker, Inc.;"
                                        "HTTPS (443), nginx\r\n"));
        const QByteArray commas = toCsv({sample()}, columns, true);
        // A field with a quote is quoted whatever the separator, its quotes doubled (RFC 4180).
        QCOMPARE(commas, QByteArray("Name,IP,Manufacturer,Services\r\n\"Upstairs; \"\"NAS\"\"\",192.0.2.11,\"Maker, Inc.\","
                                    "\"HTTPS (443), nginx\"\r\n"));
    }

    void html_is_a_table_with_the_services_and_shares_under_the_device()
    {
        const QString html = toHtml({sample()}, exportColumns(), QStringLiteral("192.0.2.1-254"));
        QVERIFY(html.contains(QStringLiteral("<th>MAC address</th>")));
        QVERIFY(html.contains(QStringLiteral("<td>00:11:22:33:44:55</td>")));
        QVERIFY(html.contains(QStringLiteral("HTTPS (443):<br>&nbsp;&nbsp;&nbsp;&nbsp;nginx")));
        QVERIFY(html.contains(QStringLiteral("Shared folder:<br>&nbsp;&nbsp;&nbsp;&nbsp;Pictures")));
        QVERIFY(html.contains(QStringLiteral("Upstairs; &quot;NAS&quot;")));
    }
};

QTEST_GUILESS_MAIN(TestDeviceExport)
#include "test_device_export.moc"
