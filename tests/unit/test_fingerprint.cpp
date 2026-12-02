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
// test_fingerprint.cpp 1.1.65

// --- Version history ----------------------------------------------------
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
        Fingerprint nameless = fingerprint({{Command::Accept, "x"}});
        nameless.name = QStringLiteral(" ");
        QVERIFY(!nameless.problem().isEmpty());
    }

    void fingerprints_go_into_json_and_come_back()
    {
        const Fingerprint one = fingerprint({{Command::Send, "HELO"}, {Command::Or, {}}, {Command::Accept, "a"},
                                             {Command::Reject, "b"}, {Command::Wait, "5"}, {Command::Get, "/x"}});
        QCOMPARE(fingerprintsFromJson(fingerprintsToJson({one})), QList<Fingerprint>({one}));
        // Default ports, with their protocols.
        Fingerprint ported = one;
        ported.ports = {{.ports = "8096, 8920", .protocol = ServiceProtocol::Tcp}, {.ports = "7359", .protocol = ServiceProtocol::Udp}};
        QCOMPARE(fingerprintsFromJson(fingerprintsToJson({ported})), QList<Fingerprint>({ported}));
        for (const Fingerprint& each : predefinedFingerprints()) {
            QVERIFY2(!each.ports.isEmpty() && !each.ports.first().ports.isEmpty(), qPrintable(each.name));
        }
        // Wrong ports in a file are left out.
        QJsonArray bad = fingerprintsToJson({ported});
        QJsonObject first = bad.at(0).toObject();
        first.insert(QStringLiteral("ports"), QJsonArray{QJsonObject{{"ports", "70000"}, {"protocol", "TCP"}}});
        bad.replace(0, first);
        QVERIFY(fingerprintsFromJson(bad).first().ports.isEmpty());
        // A predefined fingerprint stored by 1.1.64, without "ports", takes them; one the person emptied stays empty.
        ServiceList stored = predefinedServiceList();
        for (Fingerprint& each : stored.fingerprints) {
            each.ports.clear();
        }
        QJsonObject storedJson = serviceListToJson(stored);
        const std::optional<ServiceList> emptied = serviceListFromJson(storedJson, nullptr, false);
        QVERIFY(emptied->fingerprint(QStringLiteral("directadmin"))->ports.isEmpty());
        QJsonArray former = storedJson.value(QStringLiteral("fingerprints")).toArray();
        for (qsizetype at = 0; at < former.size(); ++at) {
            QJsonObject each = former.at(at).toObject();
            each.remove(QStringLiteral("ports"));
            former.replace(at, each);
        }
        storedJson.insert(QStringLiteral("fingerprints"), former);
        const std::optional<ServiceList> upgraded = serviceListFromJson(storedJson, nullptr, false);
        QCOMPARE(upgraded->fingerprint(QStringLiteral("directadmin"))->ports.first().ports, QStringLiteral("2222"));
        // A command this version does not know leaves the fingerprint out.
        QJsonArray json = fingerprintsToJson({one});
        QJsonObject object = json.at(0).toObject();
        object.insert(QStringLiteral("steps"), QJsonArray{QJsonObject{{"command", "POST"}, {"text", "/"}}});
        json.replace(0, object);
        QVERIFY(fingerprintsFromJson(json).isEmpty());
        QCOMPARE(fingerprintOfType(fingerprintType(QStringLiteral("nextcloud"))), QStringLiteral("nextcloud"));
        QVERIFY(fingerprintOfType(QStringLiteral("https")).isEmpty());
    }

    void the_service_list_keeps_its_fingerprints_and_the_ones_deleted()
    {
        ServiceList list = predefinedServiceList();
        list.fingerprints.append(fingerprint({{Command::Accept, "x"}}));
        list.removedFingerprints.append(QStringLiteral("gone"));
        const std::optional<ServiceList> back = serviceListFromJson(serviceListToJson(list), nullptr);
        QVERIFY(back.has_value());
        QCOMPARE(back->fingerprints, list.fingerprints);
        QCOMPARE(back->removedFingerprints, QStringList({"gone"}));
        QVERIFY(back->fingerprint(QStringLiteral("test")) != nullptr);
    }

    void the_predefined_fingerprints_can_all_be_held_and_a_new_list_has_them()
    {
        const QList<Fingerprint> predefined = predefinedFingerprints();
        QCOMPARE(predefined.size(), 19);
        QStringList keys;
        for (const Fingerprint& each : predefined) {
            QVERIFY2(each.problem().isEmpty(), qPrintable(each.name));
            QVERIFY(!keys.contains(each.key));
            keys.append(each.key);
        }
        QCOMPARE(predefinedServiceList().fingerprints, predefined);
        // A list stored before they existed gets them, except one the person deleted.
        ServiceList stored;
        stored.removedFingerprints = {QStringLiteral("grafana")};
        const std::optional<ServiceList> read = serviceListFromJson(serviceListToJson(stored) , nullptr, false);
        QCOMPARE(read->fingerprints.size(), 18);
        QVERIFY(read->fingerprint(QStringLiteral("grafana")) == nullptr);
    }

    void nextcloud_and_owncloud_are_told_apart()
    {
        const auto steps = [](const QString& key) {
            for (const Fingerprint& each : predefinedFingerprints()) {
                if (each.key == key) {
                    return each.steps.mid(1); // the checks after the GET
                }
            }
            return QList<FingerprintStep>();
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

    void a_fingerprints_file_is_read_back_and_import_replaces_one_of_the_same_name()
    {
        Fingerprint mine = fingerprint({{Command::Accept, "old"}});
        mine.key = QStringLiteral("mine");
        mine.name = QStringLiteral("Example");
        Fingerprint theirs = fingerprint({{Command::Accept, "new"}});
        theirs.key = QStringLiteral("theirs");
        theirs.name = QStringLiteral("EXAMPLE");
        Fingerprint other = fingerprint({{Command::Accept, "x"}});
        other.key = QStringLiteral("other");
        other.name = QStringLiteral("Other");
        const std::optional<QList<Fingerprint>> read = readFingerprintFile(fingerprintFile({theirs, other}), nullptr);
        QVERIFY(read.has_value());
        ServiceList list;
        list.fingerprints = {mine};
        QCOMPARE(addFingerprints(list, *read), 2);
        QCOMPARE(list.fingerprints.size(), 2);
        // The same name: the file's conversation, under my key, so my services keep it.
        QCOMPARE(list.fingerprint(QStringLiteral("mine"))->steps, theirs.steps);
        QVERIFY(list.fingerprint(QStringLiteral("other")) != nullptr);
        // A services file is read too; anything else changes nothing and says why.
        ServiceList withOne;
        withOne.fingerprints = {other};
        withOne.services.append({.key = "s", .name = "S", .group = {}, .lines = {{.ports = "80"}},
                                 .type = fingerprintType(QStringLiteral("other"))});
        QVERIFY(readFingerprintFile(exportFile(withOne, {}), nullptr).has_value());
        QString why;
        QVERIFY(!readFingerprintFile("not json", &why).has_value());
        QVERIFY(!why.isEmpty());
    }

    void a_predefined_fingerprint_never_takes_a_name_already_there()
    {
        ServiceList list;
        Fingerprint own = fingerprint({{Command::Accept, "x"}});
        own.name = QStringLiteral("Nextcloud");
        list.fingerprints.append(own);
        Fingerprint predefined = fingerprint({{Command::Accept, "y"}});
        predefined.key = QStringLiteral("nextcloud");
        predefined.name = QStringLiteral("NEXTCLOUD");
        addPredefinedFingerprint(list, predefined);
        QCOMPARE(list.fingerprint(QStringLiteral("nextcloud"))->name, QStringLiteral("NEXTCLOUD (predefined)"));
        // Restored again: it replaces itself and keeps its name.
        addPredefinedFingerprint(list, predefined);
        QCOMPARE(list.fingerprints.size(), 2);
    }

    void a_file_carries_the_fingerprints_its_services_use_and_import_adds_the_missing_ones()
    {
        ServiceList list;
        Fingerprint used = fingerprint({{Command::Accept, "x"}});
        used.key = QStringLiteral("used");
        used.name = QStringLiteral("Used");
        Fingerprint unused = used;
        unused.key = QStringLiteral("unused");
        unused.name = QStringLiteral("Unused");
        list.fingerprints = {used, unused};
        list.removedFingerprints = {QStringLiteral("gone")};
        list.services.append({.key = "s", .name = "Service", .group = {}, .lines = {{.ports = "80"}},
                              .type = fingerprintType(QStringLiteral("used"))});
        const std::optional<ScanSetupFile> read = readScanSetupFile(exportFile(list, {}), nullptr);
        QVERIFY(read.has_value());
        QCOMPARE(read->services.fingerprints, QList<Fingerprint>({used}));
        QVERIFY(read->services.removedFingerprints.isEmpty());
        // Mine has a fingerprint of the same name under another key: the file's service takes mine.
        ServiceList mine;
        Fingerprint same = used;
        same.key = QStringLiteral("mine");
        same.name = QStringLiteral("USED");
        mine.fingerprints = {same};
        ServiceList theirs = read->services;
        takeFingerprints(mine, theirs);
        QCOMPARE(mine.fingerprints.size(), 1);
        QCOMPARE(theirs.services.first().type, fingerprintType(QStringLiteral("mine")));
        // Mine without it: it joins, and the service keeps naming it.
        ServiceList empty;
        theirs = read->services;
        takeFingerprints(empty, theirs);
        QCOMPARE(empty.fingerprints, QList<Fingerprint>({used}));
        QCOMPARE(theirs.services.first().type, fingerprintType(QStringLiteral("used")));
        // A file of format 2, from before fingerprints, is still read.
        QByteArray former = exportFile(list, {});
        former.replace("\"format\": 3", "\"format\": 2");
        QVERIFY(readScanSetupFile(former, nullptr).has_value());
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

    void a_recognized_port_stands_in_for_its_http_row()
    {
        const ScriptServer server({}, webRules);
        const std::atomic<bool> stopped = false;
        ServiceList list;
        list.fingerprints = {
            fingerprint({{Command::Get, "/status.php"}, {Command::Accept, "nextcloud"}})};
        const QString ports = QString::number(server.port());
        const ServiceEntry cloud{.key = "cloud", .name = "Nextcloud", .group = {}, .lines = {{.ports = ports}},
                                 .type = fingerprintType(QStringLiteral("test"))};
        const ServiceEntry web{.key = "web", .name = "HTTP", .group = {}, .lines = {{.ports = ports}},
                               .type = QStringLiteral("http")};
        const QList<ServiceRequest> requests = requestsOf(web, list.fingerprints) + requestsOf(cloud, list.fingerprints);
        QCOMPARE(requests.size(), 2);
        const QList<DeviceService> found = askServices(localhost, requests, wait, 1, stopped);
        QCOMPARE(found.size(), 1);
        QCOMPARE(found.first().name, QStringLiteral("Nextcloud"));
        QCOMPARE(found.first().kind, DeviceService::Kind::Http);
        // A fingerprint the list does not have asks nothing.
        QVERIFY(requestsOf(cloud, {}).isEmpty());
    }
};

QTEST_GUILESS_MAIN(TestFingerprint)
#include "test_fingerprint.moc"
