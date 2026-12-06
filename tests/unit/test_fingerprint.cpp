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

#include "conversation.h"
#include "fingerprint.h"
#include "service_list.h"
#include "service_probe.h"

#include <QHostAddress>
#include <QJsonArray>
#include <QProcess>
#include <QSslSocket>
#include <QTcpServer>
#include <QTemporaryDir>
#include <QTest>
#include <QThread>

#include <atomic>
#include <functional>
#include <memory>

// --- Version ------------------------------------------------------------
// test_fingerprint.cpp 1.3.120

// --- Version history ----------------------------------------------------
// v1.3.120: POST sends its body, SHOW shows a value of the reply; their words and step checks
// v1.2.104: One row per port for the fingerprints: the match, or one "not recognized" row
// v1.2.80: A conversation switched off is not held
// v1.2.74: "..., not recognized" when the conversation does not match; no conversation on UDP
// v1.2.73: A fingerprint is a service with a conversation (D-016): the conversation's JSON, a service that keeps it,
//          the service's name when recognized; no fingerprint lists or files
// v1.1.69: The service type; the row of a fingerprint's port, recognized or not; Import keeps what is there
// v1.1.68: No built-in fingerprints; the ones 1.1.60 to 1.1.67 came with leave a stored list once
// v1.1.65: Default ports in JSON and on every predefined fingerprint
// v1.1.64: 19 fingerprints, Nextcloud and ownCloud apart, the fingerprints file
// v1.1.63: The predefined fingerprints
// v1.1.62: Files carry the fingerprints their services use
// v1.1.61: A predefined fingerprint never takes a name already there
// v1.1.60: Initial release

using namespace chrono_ip_scanner;

namespace {

using Command = FingerprintStep::Command;
constexpr int wait = 2000;
const quint32 localhost = QHostAddress(QHostAddress::LocalHost).toIPv4Address();

Fingerprint fingerprint(const QList<FingerprintStep>& steps)
{
    return {.key = QStringLiteral("test"), .name = QStringLiteral("Test"), .steps = steps};
}

// What the test server answers: when what it received holds `heard`, it sends `answer` after `delay`, and closes
// the connection when `close` is set.
struct Rule
{
    QByteArray heard;
    QByteArray answer;
    bool close = false;
    int delay = 0;
};

// Keeps the descriptor of each new connection, for a socket made on the server's own thread.
class HandleServer : public QTcpServer
{
public:
    QList<qintptr> handles;

protected:
    void incomingConnection(qintptr handle) override { handles.append(handle); }
};

// A plain server on a thread of its own that talks by rules, one connection after the other.
class ScriptServer
{
public:
    ScriptServer(QByteArray greeting, QList<Rule> rules)
        : m_greeting(std::move(greeting))
        , m_rules(std::move(rules))
    {
        std::atomic<bool> listening = false;
        m_thread.reset(QThread::create([this, &listening] {
            HandleServer server;
            server.listen(QHostAddress::LocalHost, 0);
            m_port = server.serverPort();
            listening = true;
            while (!m_done.load()) {
                if (!server.waitForNewConnection(100) || server.handles.isEmpty()) {
                    continue;
                }
                QTcpSocket socket;
                socket.setSocketDescriptor(server.handles.takeFirst());
                talk(socket);
            }
        }));
        m_thread->start();
        while (!listening.load()) {
            QThread::msleep(5);
        }
    }

    ~ScriptServer()
    {
        m_done = true;
        m_thread->wait();
    }

    quint16 port() const { return m_port; }

private:
    void talk(QTcpSocket& socket)
    {
        socket.write(m_greeting);
        socket.flush();
        QByteArray heard;
        QList<Rule> waiting = m_rules;
        while (!m_done.load() && socket.state() == QAbstractSocket::ConnectedState) {
            if (!socket.waitForReadyRead(100)) {
                continue;
            }
            heard.append(socket.readAll());
            bool known = false;
            for (qsizetype at = 0; at < waiting.size(); ++at) {
                if (!heard.contains(waiting.at(at).heard)) {
                    continue;
                }
                const Rule rule = waiting.takeAt(at);
                known = true;
                QThread::msleep(static_cast<unsigned long>(rule.delay));
                socket.write(rule.answer);
                socket.flush();
                socket.waitForBytesWritten(wait);
                if (rule.close) {
                    socket.disconnectFromHost();
                    return;
                }
                break;
            }
            // What it does not understand (an encrypted start on a plain port) ends the connection, as servers do.
            if (!known && heard.startsWith('\x16')) {
                socket.write("HTTP/1.0 400 Bad Request\r\n\r\n");
                socket.waitForBytesWritten(wait);
                socket.disconnectFromHost();
                return;
            }
        }
    }

    QByteArray m_greeting;
    QList<Rule> m_rules;
    std::atomic<bool> m_done = false;
    std::atomic<quint16> m_port = 0;
    std::unique_ptr<QThread> m_thread;
};

const QList<Rule> webRules = {
    {.heard = "GET /status.php", .answer = "HTTP/1.1 200 OK\r\nServer: testweb\r\nConnection: close\r\n\r\n"
                                           "{\"installed\":true,\"productname\":\"Nextcloud\"}",
     .close = true},
    {.heard = "GET /", .answer = "HTTP/1.1 404 Not Found\r\nServer: testweb\r\n\r\n", .close = true},
    {.heard = "HEAD /", .answer = "HTTP/1.0 200 OK\r\nServer: testweb\r\n\r\n", .close = true},
};

const QList<Rule> mailRules = {
    {.heard = "EHLO", .answer = "250-test.example\r\n250 SIZE 1000\r\n"},
};

} // namespace

class TestFingerprint : public QObject
{
    Q_OBJECT

private slots:
    void the_checks_of_a_reply_are_and_by_default_and_or_after_an_or_line()
    {
        const QString reply = QStringLiteral("220 Good day, how are you");
        // AND: both in the reply; upper and lower case do not count.
        QVERIFY(inspectionPasses({{Command::Accept, "GOOD DAY"}, {Command::Accept, "how are"}}, reply));
        QVERIFY(!inspectionPasses({{Command::Accept, "good day"}, {Command::Accept, "goodbye"}}, reply));
        // OR: one is enough.
        QVERIFY(inspectionPasses({{Command::Or, {}}, {Command::Accept, "goodbye"}, {Command::Accept, "good day"}}, reply));
        QVERIFY(!inspectionPasses({{Command::Or, {}}, {Command::Accept, "goodbye"}, {Command::Accept, "hello"}}, reply));
        // (good day or hello) and not goodbye; then not "how".
        const QList<FingerprintStep> mixed = {{Command::Or, {}},      {Command::Accept, "hello"},
                                              {Command::Accept, "good day"}, {Command::And, {}},
                                              {Command::Reject, "goodbye"}};
        QVERIFY(inspectionPasses(mixed, reply));
        QVERIFY(!inspectionPasses(mixed + QList<FingerprintStep>{{Command::Reject, "HOW"}}, reply));
        // An empty ACCEPT asks that the server said something.
        QVERIFY(inspectionPasses({{Command::Accept, {}}}, reply));
        QVERIFY(!inspectionPasses({{Command::Accept, {}}}, QString()));
    }

    void a_conversation_that_cannot_be_held_says_why()
    {
        QVERIFY(fingerprint({{Command::Get, "/"}, {Command::Accept, "x"}}).problem().isEmpty());
        QVERIFY(!fingerprint({{Command::Send, "HELO"}}).problem().isEmpty()); // no check
        QVERIFY(!fingerprint({{Command::Get, "status.php"}, {Command::Accept, "x"}}).problem().isEmpty());
        QVERIFY(!fingerprint({{Command::Wait, "61"}, {Command::Accept, "x"}}).problem().isEmpty());
        QVERIFY(!fingerprint({{Command::Wait, "soon"}, {Command::Accept, "x"}}).problem().isEmpty());
        QVERIFY(fingerprint({{Command::Wait, "60"}, {Command::Accept, "x"}}).problem().isEmpty());
        QVERIFY(!fingerprint({{Command::Reject, {}}}).problem().isEmpty());
        // POST needs a page and a body; SHOW needs its text and is no check.
        QVERIFY(fingerprint({{Command::Post, "/sdk <x/>"}, {Command::Accept, "x"}}).problem().isEmpty());
        QVERIFY(!fingerprint({{Command::Post, "/sdk"}, {Command::Accept, "x"}}).problem().isEmpty());
        QVERIFY(!fingerprint({{Command::Post, "sdk <x/>"}, {Command::Accept, "x"}}).problem().isEmpty());
        QVERIFY(!fingerprint({{Command::Show, {}}, {Command::Accept, "x"}}).problem().isEmpty());
        QVERIFY(!fingerprint({{Command::Get, "/"}, {Command::Show, "a"}}).problem().isEmpty());
        Fingerprint nameless = fingerprint({{Command::Accept, "x"}});
        nameless.name = QStringLiteral(" ");
        QVERIFY(!nameless.problem().isEmpty());
    }

    void a_conversation_goes_into_json_and_comes_back()
    {
        const QList<FingerprintStep> steps{{Command::Send, "HELO"}, {Command::Or, {}}, {Command::Accept, "a"},
                                           {Command::Reject, "b"}, {Command::Wait, "5"}, {Command::Get, "/x"},
                                           {Command::Post, "/sdk <x/>"}, {Command::Show, "<v>VMware ESXi "}};
        bool known = true;
        QCOMPARE(stepsFromJson(stepsToJson(steps), &known), steps);
        QVERIFY(known);
        // A command this version does not know is left out, and said so.
        QVERIFY(stepsFromJson(QJsonArray{QJsonObject{{"command", "PATCH"}, {"text", "/"}}}, &known).isEmpty());
        QVERIFY(!known);
    }

    void a_service_keeps_its_conversation()
    {
        // A fingerprint is a service with a conversation (the owner, D-016).
        ServiceList list;
        list.services.append({.key = "exim", .name = "Exim", .group = {}, .lines = {{.ports = "25"}}, .type = "smtp",
                              .steps = {{Command::Send, "EHLO scanner"}, {Command::Accept, "Exim"}}});
        const std::optional<ServiceList> back = serviceListFromJson(serviceListToJson(list), nullptr);
        QVERIFY(back.has_value());
        QCOMPARE(back->services.first().steps, list.services.first().steps);
        QCOMPARE(back->services.first().conversation().name, QStringLiteral("Exim"));
        // Export and Import carry it.
        const std::optional<ScanSetupFile> read = readScanSetupFile(exportFile(list, {}), nullptr);
        QVERIFY(read.has_value());
        QCOMPARE(read->services.services.first().steps, list.services.first().steps);
        // A conversation that cannot be held makes the service not right.
        ServiceEntry wrong = list.services.first();
        wrong.steps = {{Command::Send, "HELO"}};
        QVERIFY(!wrong.problem().isEmpty());
    }

    void nextcloud_and_owncloud_are_told_apart()
    {
        // The checks after the GET of the two in scratchpad/fingerprints-all.json.
        const auto steps = [](const QString& key) {
            if (key == QLatin1String("owncloud")) {
                return QList<FingerprintStep>({{Command::Accept, R"("product":"ownCloud")"}});
            }
            return QList<FingerprintStep>({{Command::Accept, R"("versionstring")"},
                                           {Command::Accept, R"("productname")"},
                                           {Command::Reject, R"("productname":"ownCloud")"}});
        };
        // A real ownCloud's /status.php (10.15), and a Nextcloud's as nextcloud/server's status.php writes it.
        const QString owncloud = QStringLiteral(
            R"({"installed":true,"maintenance":false,"needsDbUpgrade":false,"version":"10.15.3","versionstring":"10.15.3",)"
            R"("edition":"Community","productname":"ownCloud","product":"ownCloud"})");
        const QString nextcloud = QStringLiteral(
            R"({"installed":true,"maintenance":false,"needsDbUpgrade":false,"version":"30.0.1","versionstring":"30.0.1",)"
            R"("edition":"","productname":"Nextcloud","extendedSupport":false})");
        QVERIFY(inspectionPasses(steps(QStringLiteral("owncloud")), owncloud));
        QVERIFY(!inspectionPasses(steps(QStringLiteral("nextcloud")), owncloud));
        QVERIFY(inspectionPasses(steps(QStringLiteral("nextcloud")), nextcloud));
        QVERIFY(!inspectionPasses(steps(QStringLiteral("owncloud")), nextcloud));
    }
    void a_conversation_with_greeting_send_and_reply_matches_its_server()
    {
        const ScriptServer server("220 mail.test ESMTP Testmail\r\n", mailRules);
        const std::atomic<bool> stopped = false;
        const auto talk = [&](const QList<FingerprintStep>& steps) {
            return converse(localhost, server.port(), fingerprint(steps), wait, stopped);
        };
        const std::optional<Recognition> mail =
            talk({{Command::Accept, "220"}, {Command::Send, "EHLO scanner"}, {Command::Accept, "250"}});
        QVERIFY(mail.has_value());
        QVERIFY(!mail->secure);
        QVERIFY(!mail->web);
        // A step that fails ends it: the greeting holds "ESMTP".
        QVERIFY(!talk({{Command::Reject, "esmtp"}, {Command::Send, "EHLO scanner"}, {Command::Accept, "250"}}));
        QVERIFY(!talk({{Command::Accept, "220"}, {Command::Send, "EHLO scanner"}, {Command::Accept, "554"}}));
        QVERIFY(talk({{Command::Or, {}}, {Command::Accept, "proftpd"}, {Command::Accept, "testmail"}}));
        // A first SEND's reply is its answer, not the greeting before it.
        QVERIFY(talk({{Command::Send, "EHLO scanner"}, {Command::Accept, "250"}, {Command::Reject, "testmail"}}));
    }

    void get_asks_for_a_page_and_the_reply_is_its_answer()
    {
        const ScriptServer server({}, webRules);
        const std::atomic<bool> stopped = false;
        const std::optional<Recognition> cloud = converse(
            localhost, server.port(), fingerprint({{Command::Get, "/status.php"}, {Command::Accept, "nextcloud"}}),
            wait, stopped);
        QVERIFY(cloud.has_value());
        QVERIFY(!cloud->secure);
        QVERIFY(cloud->web);
        QCOMPARE(cloud->banner, QStringLiteral("testweb"));
        QVERIFY(!converse(localhost, server.port(),
                          fingerprint({{Command::Get, "/other.php"}, {Command::Accept, "nextcloud"}}), wait, stopped));
    }

    void show_takes_the_value_after_its_text_up_to_the_next_tag()
    {
        const QString reply = QStringLiteral("<fullName>VMware ESXi 6.7.0 build-15160138</fullName>\r\nnext");
        QCOMPARE(shownValue(reply, QStringLiteral("<fullName>VMware ESXi ")), QStringLiteral("6.7.0 build-15160138"));
        QCOMPARE(shownValue(reply, QStringLiteral("<FULLNAME>")), QStringLiteral("VMware ESXi 6.7.0 build-15160138"));
        QCOMPARE(shownValue(QStringLiteral("Version: 2.1 \r\nmore"), QStringLiteral("Version:")), QStringLiteral("2.1"));
        QVERIFY(shownValue(reply, QStringLiteral("<version>")).isEmpty());
        // On one line of JSON it ends at the double quote or the comma (the owner, 6 December 2026).
        const QString json = QStringLiteral("{\"installed\":true,\"version\":\"28.0.1\",\"edition\":\"\"}");
        QCOMPARE(shownValue(json, QStringLiteral("\"version\":\"")), QStringLiteral("28.0.1"));
        QCOMPARE(shownValue(QStringLiteral("{\"major\":28,\"minor\":0}"), QStringLiteral("\"major\":")), QStringLiteral("28"));
        QCOMPARE(postRequest(QStringLiteral(" /sdk <a> b ")).page, QStringLiteral("/sdk"));
        QCOMPARE(postRequest(QStringLiteral(" /sdk <a> b ")).body, QStringLiteral("<a> b"));
    }

    void post_sends_its_body_and_show_adds_the_value()
    {
        // The server answers only a POST to /sdk that carries the body and says how long it is.
        const QByteArray body = "<?xml version=\"1.0\"?><RetrieveServiceContent/>";
        const QList<Rule> rules = {
            {.heard = "Content-Length: " + QByteArray::number(body.size()) + "\r\nConnection: close\r\n\r\n" + body,
             .answer = "HTTP/1.1 200 OK\r\nConnection: close\r\n\r\n<name>VMware ESXi</name>"
                       "<fullName>VMware ESXi 6.7.0 build-15160138</fullName>",
             .close = true},
        };
        const ScriptServer server({}, rules);
        const std::atomic<bool> stopped = false;
        const std::optional<Recognition> esxi =
            converse(localhost, server.port(),
                     fingerprint({{Command::Post, "/sdk " + QString::fromUtf8(body)},
                                  {Command::Accept, "<name>VMware ESXi</name>"},
                                  {Command::Show, "<fullName>VMware ESXi "}}),
                     wait, stopped);
        QVERIFY(esxi.has_value());
        QVERIFY(esxi->web);
        QCOMPARE(esxi->shown, QStringLiteral("6.7.0 build-15160138"));
        // A SHOW whose text is not in the reply shows nothing, and the conversation still matches (the owner, Q227).
        const ScriptServer other({}, rules);
        const std::optional<Recognition> plain =
            converse(localhost, other.port(),
                     fingerprint({{Command::Post, "/sdk " + QString::fromUtf8(body)},
                                  {Command::Accept, "<name>VMware ESXi</name>"},
                                  {Command::Show, "<version>"}}),
                     wait, stopped);
        QVERIFY(plain.has_value());
        QVERIFY(plain->shown.isEmpty());
    }

    void an_encrypted_port_is_talked_to_encrypted()
    {
        if (QProcess::execute(QStringLiteral("openssl"), {QStringLiteral("version")}) != 0) {
            QSKIP("openssl is needed to make the test's certificate");
        }
        QTemporaryDir folder;
        const QString certificate = folder.filePath(QStringLiteral("cert.pem"));
        const QString key = folder.filePath(QStringLiteral("key.pem"));
        QCOMPARE(QProcess::execute(QStringLiteral("openssl"),
                                   {"req", "-x509", "-newkey", "rsa:2048", "-nodes", "-keyout", key, "-out",
                                    certificate, "-days", "1", "-subj", "/CN=localhost"}),
                 0);
        // A real encrypted web server: openssl's, serving the folder's files.
        QFile page(folder.filePath(QStringLiteral("status.php")));
        QVERIFY(page.open(QIODevice::WriteOnly));
        page.write("{\"installed\":true,\"productname\":\"Nextcloud\"}");
        page.close();
        QTcpServer free;
        free.listen(QHostAddress::LocalHost, 0);
        const quint16 port = free.serverPort();
        free.close();
        QProcess server;
        server.setWorkingDirectory(folder.path());
        server.start(QStringLiteral("openssl"), {"s_server", "-accept", QString::number(port), "-cert", certificate,
                                                 "-key", key, "-WWW", "-quiet"});
        QVERIFY(server.waitForStarted());
        QTRY_VERIFY_WITH_TIMEOUT(QTcpSocket::staticMetaObject.className() != nullptr && [port] {
            QTcpSocket knock;
            knock.connectToHost(QHostAddress::LocalHost, port);
            return knock.waitForConnected(100);
        }(), 5000);
        const std::atomic<bool> stopped = false;
        const std::optional<Recognition> cloud = converse(
            localhost, port, fingerprint({{Command::Get, "/status.php"}, {Command::Accept, "nextcloud"}}), wait,
            stopped);
        server.kill();
        server.waitForFinished();
        QVERIFY(cloud.has_value());
        QVERIFY(cloud->secure);
    }

    void wait_lets_a_late_reply_arrive_before_it_is_checked()
    {
        // The server says its second line 1.2 seconds after the first; each check has a server of its own.
        const QList<Rule> late = {{.heard = "NOOP", .answer = "250 late\r\n", .delay = 1200}};
        const ScriptServer hurried("220 first\r\n", late);
        const ScriptServer patient("220 first\r\n", late);
        const std::atomic<bool> stopped = false;
        QVERIFY(!converse(localhost, hurried.port(),
                          fingerprint({{Command::Send, "NOOP"}, {Command::Accept, "late"}}), 300, stopped));
        QVERIFY(converse(localhost, patient.port(),
                         fingerprint({{Command::Send, "NOOP"}, {Command::Wait, "2"}, {Command::Accept, "late"}}), 300,
                         stopped));
    }

    void one_row_per_port_for_the_fingerprints()
    {
        const auto asked = [](quint16 port) {
            return ServiceRequest{.name = {}, .kind = DeviceService::Kind::Https, .port = port,
                                  .protocol = ServiceProtocol::Tcp, .ask = ServiceAsk::Fingerprint};
        };
        const auto row = [](quint16 port, const QString& recognized, const QString& unrecognized) {
            return DeviceService{.name = QStringLiteral("HTTPS"), .kind = DeviceService::Kind::Https, .port = port,
                                 .protocol = DeviceService::Protocol::Tcp, .banner = {}, .recognized = recognized,
                                 .unrecognized = unrecognized};
        };
        const QList<ServiceRequest> requests = {asked(443), asked(443), asked(443), asked(8096), asked(8096),
                                                ServiceRequest{.name = QStringLiteral("SSH"), .port = 22}};
        // Port 443: three conversations, none matched: one row. Port 8096: one matched: only the match.
        std::vector<std::optional<DeviceService>> found = {
            row(443, {}, "Immich"), row(443, {}, "Nextcloud"), row(443, {}, "ownCloud"),
            row(8096, {}, "Jellyfin"), row(8096, "Emby", {}),
            DeviceService{.name = QStringLiteral("SSH"), .port = 22}};
        QList<DeviceService> shown = answered(requests, found);
        QCOMPARE(shown.size(), 3);
        QCOMPARE(serviceHeading(shown.at(0)), QStringLiteral("HTTPS (443), not recognized"));
        QCOMPARE(serviceHeading(shown.at(1)), QStringLiteral("HTTPS (8096) Emby"));
        QCOMPARE(serviceHeading(shown.at(2)), QStringLiteral("SSH (22)"));
        // While a conversation on the port still runs, the port shows one plain row.
        found[2] = row(443, {}, {});
        shown = answered(requests, found);
        QCOMPARE(shown.size(), 3);
        QCOMPARE(serviceHeading(shown.at(0)), QStringLiteral("HTTPS (443)"));
    }

    void a_fingerprints_port_shows_at_once_and_gets_its_name_when_recognized()
    {
        const ScriptServer server({}, webRules);
        const std::atomic<bool> stopped = false;
        Fingerprint cloud = fingerprint({{Command::Get, "/status.php"}, {Command::Accept, "nextcloud"}});
        cloud.type = QStringLiteral("https");
        Fingerprint other = cloud;
        other.key = QStringLiteral("other");
        other.name = QStringLiteral("Other");
        other.steps = {{Command::Get, "/status.php"}, {Command::Accept, "not in the answer"}};
        const QString ports = QString::number(server.port());
        // A fingerprint is a service with a conversation (D-016): the service's name shows when it is recognized.
        const ServiceEntry recognized{.key = "cloud", .name = "My cloud", .group = {}, .lines = {{.ports = ports}},
                                      .type = "https", .steps = cloud.steps};
        const ServiceEntry unrecognized{.key = "other", .name = "Other", .group = {}, .lines = {{.ports = ports}},
                                        .type = "https", .steps = other.steps};
        const QList<ServiceRequest> requests = requestsOf(recognized) + requestsOf(unrecognized);
        QCOMPARE(requests.size(), 2);
        QList<QList<DeviceService>> early;
        const QList<DeviceService> found =
            askServices(localhost, requests, wait, 1, stopped, [&early](const QList<DeviceService>& sofar) { early.append(sofar); });
        // The row shows as soon as the port is open, before the conversation: the fingerprint's type names it. (One
        // port at a time: the test server talks to one connection after the other.)
        QCOMPARE(early.size(), 2);
        QCOMPARE(early.first().size(), 1);
        QCOMPARE(serviceHeading(early.first().first()), QStringLiteral("HTTPS (%1)").arg(ports));
        // Recognized: the fingerprint is added to that row, the web type as the port answered (plain here). The
        // port's other fingerprint did not match, so it has no row of its own (the owner, 5 December 2026).
        QCOMPARE(found.size(), 1);
        QCOMPARE(serviceHeading(found.at(0)), QStringLiteral("HTTP (%1) My cloud").arg(ports));
        QCOMPARE(found.at(0).kind, DeviceService::Kind::Http);
        // A conversation runs only on TCP: a UDP line is asked as its type says.
        ServiceEntry onUdp = recognized;
        onUdp.lines = {{.ports = ports, .protocol = ServiceProtocol::Udp}};
        QCOMPARE(requestsOf(onUdp).first().ask, serviceType(QStringLiteral("https")).ask);
        // Switched off: asked as a plain service of its type (the owner, Q96).
        ServiceEntry off = recognized;
        off.fingerprintOn = false;
        QCOMPARE(requestsOf(off).first().ask, serviceType(QStringLiteral("https")).ask);
        // A port with a type of its own takes that type: 465 is SMTPS whatever the fingerprint speaks.
        QCOMPARE(typeForPort(465).name, QStringLiteral("SMTPS"));
    }

};

QTEST_GUILESS_MAIN(TestFingerprint)
#include "test_fingerprint.moc"
