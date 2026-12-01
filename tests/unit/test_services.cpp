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

#include "custom_services.h"
#include "port_list.h"
#include "service_catalog.h"
#include "service_probe.h"
#include "service_type.h"

#include <QHostAddress>
#include <QSettings>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTemporaryDir>
#include <QTest>
#include <QUdpSocket>

#include <atomic>
#include <thread>

// --- Version ------------------------------------------------------------
// test_services.cpp 1.0.34

// --- Version history ----------------------------------------------------
// v1.0.34: Service types: asked on any port; proposed by the port
// v1.0.32: Initial release

using namespace chrono_ip_scanner;

namespace {

const quint32 localHost = QHostAddress(QHostAddress::LocalHost).toIPv4Address();

CustomService own(const QString& name, const QString& ports, ServiceProtocol protocol = ServiceProtocol::Tcp,
                  bool on = true)
{
    return {.name = name, .group = {}, .on = on, .lines = {{.ports = ports, .protocol = protocol}}};
}

// Runs the probe on a thread of its own, so that the test servers, which need this thread's events, can answer.
void askOnTheSide(const QList<ServiceRequest>& requests, QList<DeviceService>& found)
{
    std::atomic<bool> done{false};
    const std::atomic<bool> stopped{false};
    std::thread asking([&] {
        found = askServices(localHost, requests, 2000, 8, stopped);
        done = true;
    });
    QTRY_VERIFY_WITH_TIMEOUT(done.load(), 10000);
    asking.join();
}

// A port on 127.0.0.1 that nobody listens on: taken, then let go.
quint16 freePort(QAbstractSocket::SocketType type)
{
    if (type == QAbstractSocket::TcpSocket) {
        QTcpServer server;
        server.listen(QHostAddress::LocalHost);
        return server.serverPort();
    }
    QUdpSocket socket;
    socket.bind(QHostAddress::LocalHost);
    return socket.localPort();
}

} // namespace

class TestServices : public QObject
{
    Q_OBJECT

private slots:
    void right_port_notations_are_read()
    {
        const PortList list = readPortList(QStringLiteral(" 22, 25 ,8876-8889"));
        QVERIFY(list.isValid());
        QCOMPARE(list.ranges.size(), 3);
        QCOMPARE(list.lowest(), quint16(22));
        QCOMPARE(list.ports().size(), 2 + 14);
        QCOMPARE(readPortList(QStringLiteral("65535")).ports(), QList<quint16>({65535}));
        QCOMPARE(readPortList(QStringLiteral("80, 80, 79-81")).ports(), QList<quint16>({79, 80, 81}));
    }

    void wrong_port_notations_say_why()
    {
        for (const char* wrong : {"", "  ", "0", "65536", "22,,25", "22,", ",22", "8889-8876", "ssh", "1-2-3", "-5",
                                  "22 25"}) {
            const PortList list = readPortList(QString::fromLatin1(wrong));
            QVERIFY2(!list.isValid(), wrong);
            QVERIFY2(!list.error.isEmpty(), wrong);
            QVERIFY(list.ranges.isEmpty());
            QCOMPARE(list.lowest(), quint16(0));
        }
        QVERIFY(readPortList(QStringLiteral("8889-8876")).error.contains(QStringLiteral("backwards")));
    }

    void the_catalogue_has_nine_groups_and_only_http_https_and_ftp_ticked()
    {
        QStringList groups;
        QStringList ticked;
        QStringList ids;
        for (const ServiceGroup& group : serviceCatalog()) {
            groups.append(group.name);
            for (const CatalogService& service : group.services) {
                QVERIFY(!ids.contains(service.id));
                ids.append(service.id);
                if (service.byDefault) {
                    ticked.append(catalogCaption(service));
                }
            }
        }
        QCOMPARE(groups, QStringList({"Web", "Email", "Remote access", "File transfer", "Name and time", "Printing",
                                      "Directory", "Databases", "Network devices"}));
        QCOMPARE(ticked, QStringList({"HTTP (80)", "HTTPS (443)", "FTP (21)"}));
        QCOMPARE(ids.size(), 37);
    }

    void the_captions_say_the_port_and_a_protocol_other_than_tcp()
    {
        QStringList captions;
        for (const ServiceGroup& group : serviceCatalog()) {
            if (group.name == QLatin1String("Name and time")) {
                for (const CatalogService& service : group.services) {
                    captions.append(catalogCaption(service));
                }
            }
        }
        QCOMPARE(captions, QStringList({"DNS (53, TCP and UDP)", "NTP (123, UDP)", "mDNS (5353, UDP)"}));
    }

    void the_ticks_of_resources_are_carried_over()
    {
        QTemporaryDir folder;
        QSettings settings(folder.filePath(QStringLiteral("test.conf")), QSettings::IniFormat);
        settings.setValue(QStringLiteral("resources/http"), false);
        settings.setValue(QStringLiteral("resources/rdp"), true);
        QStringList ticked;
        for (const ServiceGroup& group : serviceCatalog()) {
            for (const CatalogService& service : group.services) {
                if (isTicked(settings, service)) {
                    ticked.append(service.id);
                }
            }
        }
        QCOMPARE(ticked, QStringList({"https", "rdp", "ftp"}));
        // Its own tick wins over the old one.
        settings.setValue(QStringLiteral("services/rdp"), false);
        QCOMPARE(chosenServices(settings).size(), 2);
    }

    void the_scan_asks_the_ticked_services_and_the_custom_ones_that_are_on_and_right()
    {
        QTemporaryDir folder;
        QSettings settings(folder.filePath(QStringLiteral("test.conf")), QSettings::IniFormat);
        writeCustomServices(settings, {own(QStringLiteral("Home Assistant"), QStringLiteral("8123, 8200-8201")),
                                       own(QStringLiteral("Off"), QStringLiteral("9000"), ServiceProtocol::Tcp, false),
                                       own(QStringLiteral("Wrong"), QStringLiteral("9000-8000")),
                                       own(QStringLiteral("Game"), QStringLiteral("27015"), ServiceProtocol::Udp)});
        const QList<ServiceRequest> requests = chosenServices(settings);
        QStringList asked;
        for (const ServiceRequest& request : requests) {
            asked.append(request.name + QLatin1Char(' ') + QString::number(request.port));
        }
        QCOMPARE(asked, QStringList({"HTTP 80", "HTTPS 443", "FTP 21", "Home Assistant 8123", "Home Assistant 8200",
                                     "Home Assistant 8201", "Game 27015"}));
        QCOMPARE(requests.last().ask, ServiceAsk::Empty);
        QCOMPARE(requests.at(3).kind, DeviceService::Kind::Other);
    }

    void the_custom_services_are_kept_as_typed_wrong_ports_and_off_included()
    {
        QTemporaryDir folder;
        QSettings settings(folder.filePath(QStringLiteral("test.conf")), QSettings::IniFormat);
        CustomService two = own(QStringLiteral("Two lines"), QStringLiteral("22"));
        two.group = QStringLiteral("Mine");
        two.lines.append({.ports = QStringLiteral("53"), .protocol = ServiceProtocol::TcpAndUdp});
        const QList<CustomService> kept = {two, own(QStringLiteral("Wrong"), QStringLiteral("70000"), ServiceProtocol::Udp, false)};
        writeCustomServices(settings, kept);
        const QList<CustomService> read = readCustomServices(settings);
        QCOMPARE(read.size(), 2);
        QCOMPARE(read.first().group, QStringLiteral("Mine"));
        QCOMPARE(read.first().lines.last().protocol, ServiceProtocol::TcpAndUdp);
        QCOMPARE(read.last().lines.first().ports, QStringLiteral("70000"));
        QVERIFY(!read.last().on);
        QVERIFY(!read.last().problem().isEmpty());
    }

    void an_exported_list_is_read_back()
    {
        CustomService service = own(QStringLiteral("Printer panel"), QStringLiteral("8080, 9000-9001"));
        service.group = QStringLiteral("Printing");
        const QList<CustomService> list = {service, own(QStringLiteral("Off one"), QStringLiteral("161"),
                                                         ServiceProtocol::Udp, false)};
        const QByteArray json = customServicesToJson(list);
        QVERIFY(json.contains("\"program\": \"Chrono IP Scanner\""));
        QVERIFY(json.contains("\"format\": 1"));
        QString why;
        const auto read = customServicesFromJson(json, &why);
        QVERIFY2(read.has_value(), qPrintable(why));
        QCOMPARE(read->size(), 2);
        QCOMPARE(read->first().name, QStringLiteral("Printer panel"));
        QCOMPARE(read->first().group, QStringLiteral("Printing"));
        QCOMPARE(read->first().lines.first().ports, QStringLiteral("8080, 9000-9001"));
        QVERIFY(!read->last().on);
        QCOMPARE(read->last().lines.first().protocol, ServiceProtocol::Udp);
    }

    void a_broken_file_is_refused_and_says_why()
    {
        const QByteArray broken[] = {
            "not json at all",
            R"({"program": "Something else", "format": 1, "services": []})",
            R"({"program": "Chrono IP Scanner", "format": 2, "services": []})",
            R"({"program": "Chrono IP Scanner", "format": 1, "services": [{"name": "", "ports": [{"ports": "22", "protocol": "TCP"}]}]})",
            R"({"program": "Chrono IP Scanner", "format": 1, "services": [{"name": "X", "ports": [{"ports": "22", "protocol": "SCTP"}]}]})",
            R"({"program": "Chrono IP Scanner", "format": 1, "services": [{"name": "X", "ports": [{"ports": "99999", "protocol": "TCP"}]}]})",
            R"({"program": "Chrono IP Scanner", "format": 1, "services": [{"name": "X", "ports": []}]})",
        };
        for (const QByteArray& file : broken) {
            QString why;
            QVERIFY2(!customServicesFromJson(file, &why).has_value(), file.constData());
            QVERIFY2(!why.isEmpty(), file.constData());
        }
    }

    void add_replaces_a_service_of_the_same_name_and_adds_the_rest()
    {
        const QList<CustomService> mine = {own(QStringLiteral("NAS"), QStringLiteral("5000")),
                                           own(QStringLiteral("Camera"), QStringLiteral("554"))};
        const QList<CustomService> added = {own(QStringLiteral("nas"), QStringLiteral("5001")),
                                            own(QStringLiteral("Robot"), QStringLiteral("8000"))};
        const QList<CustomService> result = addCustomServices(mine, added);
        QCOMPARE(result.size(), 3);
        QCOMPARE(result.at(0).lines.first().ports, QStringLiteral("5001"));
        QCOMPARE(result.at(1).name, QStringLiteral("Camera"));
        QCOMPARE(result.at(2).name, QStringLiteral("Robot"));
    }

    void the_greetings_lose_their_numbers()
    {
        QCOMPARE(greetingText("SSH-2.0-OpenSSH_9.6\r\n"), QStringLiteral("SSH-2.0-OpenSSH_9.6"));
        QCOMPARE(greetingText("220 mail.example.com ESMTP Postfix\r\n"), QStringLiteral("mail.example.com ESMTP Postfix"));
        QCOMPARE(greetingText("220-files.example.com FTP\r\n220 more\r\n"), QStringLiteral("files.example.com FTP"));
        QCOMPARE(greetingText("+OK Dovecot ready.\r\n"), QStringLiteral("Dovecot ready."));
        QCOMPARE(greetingText("* OK [CAPABILITY IMAP4rev1 IDLE] Dovecot ready.\r\n"), QStringLiteral("Dovecot ready."));
        QCOMPARE(greetingText(""), QString());
    }

    void the_snmp_answer_gives_the_system_description()
    {
        // The answer to our question: the same object, now with an OCTET STRING.
        QByteArray answer = QByteArray::fromHex("3030020100040670756231696ca2230201010201000201003018301606082b06010201010100");
        answer.append(char(0x04)).append(char(0x0a)).append("Linux nas1");
        QCOMPARE(snmpDescription(answer), QStringLiteral("Linux nas1"));
        QCOMPARE(snmpDescription(QByteArray("nothing")), QString());
        QCOMPARE(udpQuestion(ServiceAsk::Snmp).size(), 40);
        QCOMPARE(udpQuestion(ServiceAsk::Ntp).size(), 48);
    }

    void a_tcp_service_is_found_with_its_greeting_and_a_closed_port_is_not()
    {
        QTcpServer server;
        QVERIFY(server.listen(QHostAddress::LocalHost));
        connect(&server, &QTcpServer::newConnection, &server, [&server] {
            while (QTcpSocket* client = server.nextPendingConnection()) {
                client->write("220 test.example ESMTP ready\r\n");
                client->flush();
            }
        });
        const quint16 closed = freePort(QAbstractSocket::TcpSocket);
        QList<DeviceService> found;
        askOnTheSide(
            {{.name = QStringLiteral("SMTP"), .kind = DeviceService::Kind::Other, .port = server.serverPort(),
              .protocol = ServiceProtocol::Tcp, .ask = ServiceAsk::Greeting},
             {.name = QStringLiteral("Nobody"), .kind = DeviceService::Kind::Other, .port = closed,
              .protocol = ServiceProtocol::Tcp, .ask = ServiceAsk::Connect}}, found);
        QCOMPARE(found.size(), 1);
        QCOMPARE(found.first().name, QStringLiteral("SMTP"));
        QCOMPARE(found.first().port, server.serverPort());
        QCOMPARE(found.first().banner, QStringLiteral("test.example ESMTP ready"));
        QCOMPARE(serviceText(found.first()), QStringLiteral("SMTP (%1), test.example ESMTP ready").arg(server.serverPort()));
    }

    void a_udp_service_that_answers_is_found_and_a_silent_one_is_not()
    {
        QUdpSocket echo;
        QVERIFY(echo.bind(QHostAddress::LocalHost));
        connect(&echo, &QUdpSocket::readyRead, &echo, [&echo] {
            while (echo.hasPendingDatagrams()) {
                QHostAddress from;
                quint16 port = 0;
                QByteArray datagram(static_cast<int>(echo.pendingDatagramSize()), Qt::Uninitialized);
                echo.readDatagram(datagram.data(), datagram.size(), &from, &port);
                echo.writeDatagram("here", from, port);
            }
        });
        const quint16 silent = freePort(QAbstractSocket::UdpSocket);
        QList<DeviceService> found;
        askOnTheSide(
            {{.name = QStringLiteral("Game"), .kind = DeviceService::Kind::Other, .port = echo.localPort(),
              .protocol = ServiceProtocol::Udp, .ask = ServiceAsk::Empty},
             {.name = QStringLiteral("Silent"), .kind = DeviceService::Kind::Other, .port = silent,
              .protocol = ServiceProtocol::Udp, .ask = ServiceAsk::Empty}}, found);
        QCOMPARE(found.size(), 1);
        QCOMPARE(found.first().name, QStringLiteral("Game"));
        QCOMPARE(found.first().protocol, DeviceService::Protocol::Udp);
    }

    void a_port_asked_on_tcp_and_udp_gives_one_service()
    {
        QTcpServer server;
        QVERIFY(server.listen(QHostAddress::LocalHost));
        QUdpSocket echo;
        // The same number on UDP, where it is free; else this test has nothing to show.
        if (!echo.bind(QHostAddress::LocalHost, server.serverPort())) {
            QSKIP("The UDP port of the same number is taken on this computer.");
        }
        connect(&echo, &QUdpSocket::readyRead, &echo, [&echo] {
            while (echo.hasPendingDatagrams()) {
                QHostAddress from;
                quint16 port = 0;
                QByteArray datagram(static_cast<int>(echo.pendingDatagramSize()), Qt::Uninitialized);
                echo.readDatagram(datagram.data(), datagram.size(), &from, &port);
                echo.writeDatagram("here", from, port);
            }
        });
        QList<DeviceService> found;
        askOnTheSide(
            {{.name = QStringLiteral("Both"), .kind = DeviceService::Kind::Other, .port = server.serverPort(),
              .protocol = ServiceProtocol::TcpAndUdp, .ask = ServiceAsk::Connect}}, found);
        QCOMPARE(found.size(), 1);
        QCOMPARE(found.first().protocol, DeviceService::Protocol::Tcp);
    }

    void the_service_types_start_with_generic_and_a_usual_port_proposes_its_type()
    {
        QCOMPARE(serviceTypes().size(), 21);
        QCOMPARE(serviceTypes().first().key, QStringLiteral("generic"));
        QCOMPARE(typeForPort(25).key, QStringLiteral("smtp"));
        QCOMPARE(typeForPort(53).protocol, ServiceProtocol::TcpAndUdp);
        QCOMPARE(typeForPort(12345).key, QStringLiteral("generic"));
        QCOMPARE(serviceType(QStringLiteral("nonsense")).key, QStringLiteral("generic"));
        QCOMPARE(serviceType(QStringLiteral("ssh")).kind, DeviceService::Kind::Ssh);
    }

    void a_service_is_asked_as_its_type_on_any_port()
    {
        QTcpServer server;
        QVERIFY(server.listen(QHostAddress::LocalHost));
        connect(&server, &QTcpServer::newConnection, &server, [&server] {
            while (QTcpSocket* client = server.nextPendingConnection()) {
                client->write("220 forwarded.example ESMTP\r\n");
                client->flush();
            }
        });
        const ServiceEntry forwarded{.key = QStringLiteral("own-1"), .name = QStringLiteral("Mail via forward"), .group = {},
                                     .lines = {{.ports = QString::number(server.serverPort()), .protocol = ServiceProtocol::Tcp}},
                                     .type = QStringLiteral("smtp")};
        const QList<ServiceRequest> requests = requestsOf(forwarded);
        QCOMPARE(requests.size(), 1);
        QCOMPARE(requests.first().ask, ServiceAsk::Greeting);
        QList<DeviceService> found;
        askOnTheSide(requests, found);
        QCOMPARE(found.size(), 1);
        QCOMPARE(found.first().banner, QStringLiteral("forwarded.example ESMTP"));
        // A Generic service on the same port only says that it answers.
        ServiceEntry generic = forwarded;
        generic.type = QStringLiteral("generic");
        found.clear();
        askOnTheSide(requestsOf(generic), found);
        QCOMPARE(found.size(), 1);
        QCOMPARE(found.first().banner, QString());
        // A service that is not right is not asked.
        generic.lines.first().ports = QStringLiteral("0");
        QVERIFY(requestsOf(generic).isEmpty());
    }

    void ports_at_once_stay_within_what_the_program_may_open()
    {
        QVERIFY(portsAtOnce(1) >= 1);
        QVERIFY(portsAtOnce(1) <= 512);
        QVERIFY(portsAtOnce(100000) >= 1);
    }
};

QTEST_GUILESS_MAIN(TestServices)
#include "test_services.moc"
