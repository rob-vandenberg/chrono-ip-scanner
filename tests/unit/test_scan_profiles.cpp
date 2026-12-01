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

#include "scan_profiles.h"

#include <QSettings>
#include <QTemporaryDir>
#include <QTest>

// --- Version ------------------------------------------------------------
// test_scan_profiles.cpp 1.0.36

// --- Version history ----------------------------------------------------
// v1.0.36: Initial release

using namespace chrono_ip_scanner;

namespace {

QStringList names(const QList<ScanProfile>& profiles)
{
    QStringList found;
    for (const ScanProfile& each : profiles) {
        found.append(each.name);
    }
    return found;
}

QStringList asked(const QList<ServiceRequest>& requests)
{
    QStringList found;
    for (const ServiceRequest& each : requests) {
        found.append(each.name + QLatin1Char(' ') + QString::number(each.port));
    }
    return found;
}

} // namespace

class TestScanProfiles : public QObject
{
    Q_OBJECT

private slots:
    void a_new_installation_has_default_all_services_and_the_suggested_profiles()
    {
        QCOMPARE(names(sortedProfiles(predefinedProfiles())),
                 QStringList({"Default", "All services", "Email", "Network devices", "Printers", "Quick",
                              "Remote access", "Web", "Windows"}));
        const ScanProfile standard = defaultProfile();
        QVERIFY(standard.isDefault());
        QVERIFY(standard.shares && standard.netbiosGroup && !standard.user && !standard.date);
        QCOMPARE(standard.services, QStringList({"http", "https", "ftp"}));
    }

    void a_profile_asks_its_ticked_services_and_all_services_asks_every_one()
    {
        const ServiceList services = predefinedServiceList();
        QCOMPARE(asked(requestsFor(defaultProfile(), services)), QStringList({"HTTP 80", "HTTPS 443", "FTP 21"}));
        QCOMPARE(requestsFor(predefinedProfiles().at(1), services).size(), 37);
        QVERIFY(requestsFor(predefinedProfiles().last(), services).isEmpty());
    }

    void the_ticks_of_1_0_32_go_into_default_and_are_kept()
    {
        QTemporaryDir folder;
        QSettings settings(folder.filePath(QStringLiteral("test.conf")), QSettings::IniFormat);
        settings.setValue(QStringLiteral("resources/http"), false);
        settings.setValue(QStringLiteral("resources/rdp"), true);
        settings.setValue(QStringLiteral("resources/user"), true);
        settings.setValue(QStringLiteral("services/smtp"), true);
        settings.setValue(QStringLiteral("custom-services/list"), QStringLiteral(R"({"program": "Chrono IP Scanner", "format": 1,
            "services": [{"name": "NAS", "group": "", "on": true, "ports": [{"ports": "5000", "protocol": "TCP"}]},
                         {"name": "Game", "group": "", "on": false, "ports": [{"ports": "27015", "protocol": "UDP"}]}]})"));
        const ScanSetup setup = readScanSetup(settings);
        const ScanProfile* standard = setup.profile(defaultProfileKey);
        QVERIFY(standard->shares && standard->netbiosGroup && standard->user && !standard->date);
        QCOMPARE(asked(requestsFor(*standard, setup.services)),
                 QStringList({"HTTPS 443", "SMTP 25", "RDP 3389", "FTP 21", "NAS 5000"}));
        QCOMPARE(setup.profiles.size(), 9);
        // Carried over once: what 1.0.32 kept is gone, and the next read gives the same.
        QVERIFY(!settings.contains(QStringLiteral("resources/rdp")));
        QVERIFY(!settings.contains(QStringLiteral("custom-services/list")));
        const ScanSetup again = readScanSetup(settings);
        QCOMPARE(again.profile(defaultProfileKey)->services, standard->services);
        QCOMPARE(again.services.services.size(), 39);
    }

    void the_chosen_profile_falls_back_to_default()
    {
        QTemporaryDir folder;
        QSettings settings(folder.filePath(QStringLiteral("test.conf")), QSettings::IniFormat);
        QCOMPARE(chosenProfile(settings).key, defaultProfileKey);
        setChosenProfileKey(settings, QStringLiteral("email"));
        QCOMPARE(chosenProfile(settings).name, QStringLiteral("Email"));
        setChosenProfileKey(settings, QStringLiteral("gone"));
        QCOMPARE(chosenProfile(settings).key, defaultProfileKey);
    }

    void default_and_all_services_are_always_there_and_gone_services_leave_the_profiles()
    {
        const QList<ScanProfile> read = profilesFromJson(QJsonArray());
        QCOMPARE(names(read), QStringList({"Default", "All services"}));
        ScanSetup setup{.services = predefinedServiceList(), .profiles = predefinedProfiles()};
        QCOMPARE(setup.profilesUsing(QStringLiteral("snmp")), 2);
        setup.services.services.removeIf([](const ServiceEntry& each) { return each.key == QLatin1String("snmp"); });
        setup.forgetGoneServices();
        QCOMPARE(setup.profilesUsing(QStringLiteral("snmp")), 0);
        QVERIFY(!setup.profile(QStringLiteral("printers"))->services.contains(QStringLiteral("snmp")));
    }

    void add_replaces_a_profile_of_the_same_name_and_adds_the_rest()
    {
        QList<ScanProfile> theirs = {{.key = QStringLiteral("own-1"), .name = QStringLiteral("email"), .services = {"smtp"}},
                                     {.key = QStringLiteral("own-2"), .name = QStringLiteral("Cameras"), .services = {"rdp"}},
                                     predefinedProfiles().at(1)};
        const QList<ScanProfile> result = addProfiles(predefinedProfiles(), theirs);
        QCOMPARE(result.size(), 10);
        const auto email = std::find_if(result.cbegin(), result.cend(), [](const ScanProfile& each) {
            return each.key == QLatin1String("email");
        });
        QCOMPARE(email->services, QStringList({"smtp"}));
        QCOMPARE(result.last().name, QStringLiteral("Cameras"));
    }
};

QTEST_GUILESS_MAIN(TestScanProfiles)
#include "test_scan_profiles.moc"
