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
// test_services.cpp 1.0.36

// --- Version history ----------------------------------------------------
// v1.0.36: The tests of the 1.0.32 own services and ticks moved to test_scan_profiles and test_service_list
// v1.0.34: Service types: asked on any port; proposed by the port
// v1.0.32: Initial release

using namespace chrono_ip_scanner;

namespace {

const quint32 localHost = QHostAddress(QHostAddress::LocalHost).toIPv4Address();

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
