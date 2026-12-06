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

#include "default_data.h"
#include "service_list.h"

#include <QJsonDocument>
#include <QSettings>
#include <QTemporaryDir>
#include <QTest>

// --- Version ------------------------------------------------------------
// test_service_list.cpp 1.3.120

// --- Version history ----------------------------------------------------
// v1.3.120: 58 services in the program's file: VMware ESXi
// v1.2.85: A conversation on UDP only does not count in the service's problem
// v1.2.80: A conversation on or off is kept
// v1.2.73: Exim is SMTP with a conversation; Import and Restore Defaults carry conversations (D-016)
// v1.1.72: The Windows resources are in the program's file, in a group of their own
// v1.1.69: The services of the program's file; Import adds only, Restore Defaults overwrites; no catalogue, nothing of
//          older versions
// v1.0.33: Initial release

using namespace chrono_ip_scanner;

namespace {

QStringList namesIn(const ServiceList& list, const QString& group)
{
    QStringList names;
    for (const ServiceEntry& each : list.servicesIn(group)) {
        names.append(each.name);
    }
    return names;
}

} // namespace

class TestServiceList : public QObject
{
    Q_OBJECT

private slots:
    void the_programs_file_has_eleven_groups_and_their_services()
    {
        const std::optional<ScanSetupFile> file = defaultServices();
        QVERIFY(file.has_value());
        const ServiceList& list = file->services;
        // Eleven groups of services and the Windows resources' own.
        QCOMPARE(list.groups.size(), 12);
        QCOMPARE(list.resourcesIn(resourcesGroupKey).size(), 4);
        // Imported into an empty list, the file's two HTTP and two HTTPS all come in.
        const ServiceList imported = addServiceList({}, list);
        QCOMPARE(imported.services.size(), 58);
        QCOMPARE(imported.resources.size(), 4);
        QCOMPARE(list.services.size(), 58);
        QCOMPARE(list.sortedGroups().first().name, QStringLiteral("Control Panels"));
        QCOMPARE(namesIn(list, QStringLiteral("remote-access")), QStringList({"RDP", "SSH", "Telnet", "VNC"}));
        QCOMPARE(list.service(QStringLiteral("smtp"))->type, QStringLiteral("smtp"));
        QCOMPARE(list.service(QStringLiteral("http-8080"))->type, QStringLiteral("http"));
        QCOMPARE(list.service(QStringLiteral("mysql"))->type, QStringLiteral("generic"));
        QCOMPARE(list.service(QStringLiteral("dns"))->lines.first().protocol, ServiceProtocol::TcpAndUdp);
        QCOMPARE(list.service(QStringLiteral("exim"))->group, QStringLiteral("email"));
        // Exim is SMTP with a conversation (D-016).
        QCOMPARE(list.service(QStringLiteral("exim"))->type, QStringLiteral("smtp"));
        QVERIFY(!list.service(QStringLiteral("exim"))->steps.isEmpty());
        // On unless the file says otherwise; switched off it is kept so (the owner, Q96).
        QVERIFY(list.service(QStringLiteral("exim"))->fingerprintOn);
        ServiceList off = list;
        for (ServiceEntry& each : off.services) {
            each.fingerprintOn = each.key != QLatin1String("exim");
        }
        QVERIFY(!serviceListFromJson(serviceListToJson(off), nullptr)->service(QStringLiteral("exim"))->fingerprintOn);
        // A conversation without ACCEPT or REJECT counts on TCP, not on UDP only, where it does not run (a reviewer).
        ServiceEntry sendOnly = *list.service(QStringLiteral("exim"));
        sendOnly.steps = {{.command = FingerprintStep::Command::Send, .text = {}}};
        QVERIFY(!sendOnly.problem().isEmpty());
        QVERIFY(sendOnly.holdsConversation());
        for (PortLine& line : sendOnly.lines) {
            line.protocol = ServiceProtocol::Udp;
        }
        QVERIFY(!sendOnly.holdsConversation());
        QVERIFY(sendOnly.problem().isEmpty());
        QVERIFY(namesIn(list, {}).isEmpty());
    }

    void import_adds_only_and_restore_defaults_overwrites()
    {
        const ServiceList file = defaultServices()->services;
        ServiceList mine = file;
        // Mine: SMTP on another port, POP3 deleted, a service of my own.
        for (ServiceEntry& each : mine.services) {
            if (each.key == QLatin1String("smtp")) {
                each.lines.first().ports = QStringLiteral("2525");
            }
        }
        mine.services.removeIf([](const ServiceEntry& each) { return each.key == QLatin1String("pop3"); });
        mine.services.append({.key = newServiceKey(), .name = QStringLiteral("Mail panel"), .group = QStringLiteral("email"),
                              .lines = {{.ports = QStringLiteral("8443"), .protocol = ServiceProtocol::Tcp}},
                              .type = QStringLiteral("https")});
        const ServiceList added = addServiceList(mine, file);
        QCOMPARE(added.service(QStringLiteral("smtp"))->lines.first().ports, QStringLiteral("2525"));
        QVERIFY(added.service(QStringLiteral("pop3")) != nullptr);
        QVERIFY(namesIn(added, QStringLiteral("email")).contains(QStringLiteral("Mail panel")));
        const ServiceList restored = overwriteServiceList(mine, file);
        QCOMPARE(restored.service(QStringLiteral("smtp"))->lines.first().ports, QStringLiteral("25"));
        QVERIFY(restored.service(QStringLiteral("pop3")) != nullptr);
        QVERIFY(namesIn(restored, QStringLiteral("email")).contains(QStringLiteral("Mail panel")));
        // A conversation the same way: Import keeps mine, Restore Defaults puts the file's back.
        ServiceList withMine = file;
        for (ServiceEntry& each : withMine.services) {
            if (each.key == QLatin1String("exim")) {
                each.steps = {{FingerprintStep::Command::Accept, QStringLiteral("mine")}};
            }
        }
        QCOMPARE(addServiceList(withMine, file).service(QStringLiteral("exim"))->steps.first().text, QStringLiteral("mine"));
        QCOMPARE(overwriteServiceList(withMine, file).service(QStringLiteral("exim"))->steps,
                 file.service(QStringLiteral("exim"))->steps);
    }

    void the_list_goes_through_json_and_back()
    {
        ServiceList list = defaultServices()->services;
        list.groups.append({.key = newServiceKey(), .name = QStringLiteral("Smart home")});
        list.services.append({.key = newServiceKey(), .name = QStringLiteral("Home Assistant"), .group = list.groups.last().key,
                              .lines = {{.ports = QStringLiteral("8123"), .protocol = ServiceProtocol::Tcp},
                                        {.ports = QStringLiteral("8200-8210"), .protocol = ServiceProtocol::TcpAndUdp}},
                              .type = QStringLiteral("http")});
        QString why;
        const auto read = serviceListFromJson(serviceListToJson(list), &why);
        QVERIFY2(read.has_value(), qPrintable(why));
        QCOMPARE(read->services.size(), list.services.size());
        const ServiceEntry& own = read->services.last();
        QCOMPARE(own.key, list.services.last().key);
        QCOMPARE(read->group(own.group)->name, QStringLiteral("Smart home"));
        QCOMPARE(own.lines.last().protocol, ServiceProtocol::TcpAndUdp);
        QCOMPARE(own.type, QStringLiteral("http"));
    }

    void a_wrong_list_says_why_unless_it_comes_from_the_settings_file()
    {
        const QJsonObject wrong = QJsonDocument::fromJson(
            R"({"groups": [], "services": [{"key": "a", "name": "X", "group": "", "type": "generic",
                "ports": [{"ports": "9000-8000", "protocol": "TCP"}]}]})").object();
        QString why;
        QVERIFY(!serviceListFromJson(wrong, &why).has_value());
        QVERIFY(why.contains(QStringLiteral("backwards")));
        QVERIFY(serviceListFromJson(wrong, nullptr, false).has_value());
        QVERIFY(!serviceListFromJson(QJsonObject(), &why).has_value());
        QVERIFY(!ServiceEntry{}.problem().isEmpty());
    }

    void a_list_is_kept_as_typed_and_older_files_are_not_read()
    {
        QTemporaryDir folder;
        QSettings settings(folder.filePath(QStringLiteral("test.conf")), QSettings::IniFormat);
        QVERIFY(readServiceList(settings).services.isEmpty());
        ServiceList list;
        list.services.append({.key = QStringLiteral("a"), .name = QStringLiteral("Mail web"), .group = {},
                              .lines = {{.ports = QStringLiteral("70000"), .protocol = ServiceProtocol::Udp}}, .type = {}});
        writeServiceList(settings, list);
        QCOMPARE(readServiceList(settings).services.first().lines.first().ports, QStringLiteral("70000"));
        // A services file of 1.0.32 (format 1) or of 1.0.35 (format 2) is no longer read.
        QString why;
        QVERIFY(!readScanSetupFile(R"({"program": "Chrono IP Scanner", "format": 1, "services": []})", &why).has_value());
        QVERIFY(!readScanSetupFile(R"({"program": "Chrono IP Scanner", "format": 2, "services": []})", &why).has_value());
        QVERIFY(!why.isEmpty());
    }

};

QTEST_GUILESS_MAIN(TestServiceList)
#include "test_service_list.moc"
