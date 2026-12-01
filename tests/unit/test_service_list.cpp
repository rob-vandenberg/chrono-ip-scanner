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

#include "service_list.h"

#include <QJsonDocument>
#include <QSettings>
#include <QTemporaryDir>
#include <QTest>

// --- Version ------------------------------------------------------------
// test_service_list.cpp 1.0.33

// --- Version history ----------------------------------------------------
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
    void a_new_installation_has_the_nine_groups_and_their_services()
    {
        const ServiceList list = predefinedServiceList();
        QCOMPARE(list.groups.size(), 9);
        QCOMPARE(list.services.size(), 37);
        QCOMPARE(list.sortedGroups().first().name, QStringLiteral("Databases"));
        QCOMPARE(namesIn(list, QStringLiteral("remote-access")), QStringList({"RDP", "SSH", "Telnet", "VNC"}));
        QCOMPARE(list.service(QStringLiteral("smtp"))->type, QStringLiteral("smtp"));
        QCOMPARE(list.service(QStringLiteral("http-8080"))->type, QStringLiteral("http"));
        QCOMPARE(list.service(QStringLiteral("mysql"))->type, QStringLiteral("generic"));
        QCOMPARE(list.service(QStringLiteral("dns"))->lines.first().protocol, ServiceProtocol::TcpAndUdp);
        QVERIFY(namesIn(list, {}).isEmpty());
    }

    void adding_a_group_brings_back_only_its_missing_predefined_services()
    {
        ServiceList list = predefinedServiceList();
        list.services.removeIf([](const ServiceEntry& each) {
            return each.key == QLatin1String("smtp") || each.key == QLatin1String("pop3");
        });
        // A service of the person's own in the group, and one moved out of it.
        list.services.append({.key = newServiceKey(), .name = QStringLiteral("Mail panel"), .group = QStringLiteral("email"),
                              .lines = {{.ports = QStringLiteral("8443"), .protocol = ServiceProtocol::Tcp}},
                              .type = QStringLiteral("https")});
        for (ServiceEntry& each : list.services) {
            if (each.key == QLatin1String("imap")) {
                each.group.clear();
            }
        }
        QCOMPARE(missingPredefined(list, QStringLiteral("email")), 2);
        list = withPredefinedGroup(list, QStringLiteral("email"));
        QCOMPARE(missingPredefined(list, QStringLiteral("email")), 0);
        QCOMPARE(namesIn(list, QStringLiteral("email")),
                 QStringList({"IMAPS", "Mail panel", "POP3", "POP3S", "SMTP", "SMTPS", "Submission"}));
        QCOMPARE(namesIn(list, {}), QStringList({"IMAP"}));
    }

    void a_deleted_group_comes_back_with_only_its_predefined_services()
    {
        ServiceList list = predefinedServiceList();
        list.services.append({.key = newServiceKey(), .name = QStringLiteral("Own web"), .group = QStringLiteral("web"),
                              .lines = {{.ports = QStringLiteral("81"), .protocol = ServiceProtocol::Tcp}}, .type = {}});
        list.groups.removeIf([](const ServiceGroupEntry& each) { return each.key == QLatin1String("web"); });
        list.services.removeIf([](const ServiceEntry& each) { return each.group == QLatin1String("web"); });
        QCOMPARE(missingPredefined(list, QStringLiteral("web")), 4);
        list = withPredefinedGroup(list, QStringLiteral("web"));
        QCOMPARE(list.group(QStringLiteral("web"))->name, QStringLiteral("Web"));
        QCOMPARE(namesIn(list, QStringLiteral("web")), QStringList({"HTTP", "HTTP", "HTTPS", "HTTPS"}));
    }

    void a_renamed_group_keeps_its_key_and_is_not_missing()
    {
        ServiceList list = predefinedServiceList();
        list.groups.first().name = QStringLiteral("Websites");
        list = withPredefinedGroup(list, list.groups.first().key);
        QCOMPARE(list.groups.size(), 9);
        QCOMPARE(list.groups.first().name, QStringLiteral("Websites"));
    }

    void the_list_goes_through_json_and_back()
    {
        ServiceList list = predefinedServiceList();
        list.groups.append({.key = newServiceKey(), .name = QStringLiteral("Smart home")});
        list.services.append({.key = newServiceKey(), .name = QStringLiteral("Home Assistant"), .group = list.groups.last().key,
                              .lines = {{.ports = QStringLiteral("8123"), .protocol = ServiceProtocol::Tcp},
                                        {.ports = QStringLiteral("8200-8210"), .protocol = ServiceProtocol::TcpAndUdp}},
                              .type = QStringLiteral("http")});
        QString why;
        const auto read = serviceListFromJson(serviceListToJson(list), &why);
        QVERIFY2(read.has_value(), qPrintable(why));
        QCOMPARE(read->services.size(), 38);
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

    void the_own_services_of_1_0_32_are_carried_over()
    {
        QTemporaryDir folder;
        QSettings settings(folder.filePath(QStringLiteral("test.conf")), QSettings::IniFormat);
        settings.setValue(QStringLiteral("custom-services/list"), QStringLiteral(R"({"program": "Chrono IP Scanner", "format": 1,
            "services": [{"name": "NAS", "group": "Mine", "on": true, "ports": [{"ports": "5000", "protocol": "TCP"}]},
                         {"name": "Mail web", "group": "email", "on": false, "ports": [{"ports": "70000", "protocol": "UDP"}]},
                         {"name": "Root one", "group": "", "on": true, "ports": [{"ports": "7", "protocol": "TCP+UDP"}]}]})"));
        const ServiceList list = readServiceList(settings);
        QCOMPARE(list.services.size(), 40);
        QCOMPARE(list.groups.size(), 10);
        QCOMPARE(namesIn(list, {}), QStringList({"Root one"}));
        QVERIFY(namesIn(list, QStringLiteral("email")).contains(QStringLiteral("Mail web")));
        // Kept as typed, though not right.
        writeServiceList(settings, list);
        const ServiceList again = readServiceList(settings);
        QCOMPARE(again.services.size(), 40);
        QCOMPARE(again.services.at(38).lines.first().ports, QStringLiteral("70000"));
    }
};

QTEST_GUILESS_MAIN(TestServiceList)
#include "test_service_list.moc"
