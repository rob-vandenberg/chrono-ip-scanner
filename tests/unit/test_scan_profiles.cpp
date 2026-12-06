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

#include "default_data.h"

#include <QDir>
#include <QFile>
#include <QScopeGuard>
#include <QSettings>
#include <QTemporaryDir>
#include <QTest>

#include <optional>

// --- Version ------------------------------------------------------------
// test_scan_profiles.cpp 1.3.120

// --- Version history ----------------------------------------------------
// v1.3.120: 21 services with a conversation: VMware ESXi; the Documents copy is renewed unless the person changed it
// v1.2.73: The conversations are the services' own (D-016)
// v1.1.71: Import gives a profile that is there the ticks it lacks
// v1.1.70: The first run copies the program's files to the person's folder, where Import opens
// v1.1.69: The profiles of the program's file; the first run; All services a profile like the others
// v1.0.41: All services last; the profile file of Save profile and Load profile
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
    void the_first_run_has_the_profiles_of_the_programs_file()
    {
        const ScanSetup defaults = defaultSetup();
        QCOMPARE(names(sortedProfiles(defaults.profiles)),
                 QStringList({"Default", "Email", "Network devices", "Printers", "Quick", "Remote access", "Web",
                              "Windows", "All services"}));
        const ScanProfile* standard = defaults.profile(defaultProfileKey);
        QVERIFY(standard->shares && standard->netbiosGroup && !standard->user && !standard->date);
        QCOMPARE(standard->services, QStringList({"http", "https", "ftp"}));
        // All services starts with every service of the file ticked.
        QCOMPARE(defaults.profile(allServicesProfileKey)->services.size(), defaults.services.services.size());
        QVERIFY(!defaults.services.service(QStringLiteral("exim"))->steps.isEmpty());
    }

    void a_profile_asks_its_ticked_services()
    {
        const ScanSetup defaults = defaultSetup();
        QCOMPARE(asked(requestsFor(*defaults.profile(defaultProfileKey), defaults.services)),
                 QStringList({"HTTP 80", "HTTPS 443", "FTP 21"}));
        qsizetype ports = 0;
        for (const ServiceEntry& service : defaults.services.services) {
            ports += requestsOf(service).size();
        }
        QCOMPARE(requestsFor(*defaults.profile(allServicesProfileKey), defaults.services).size(), ports);
        QVERIFY(requestsFor(*defaults.profile(QStringLiteral("quick")), defaults.services).isEmpty());
    }

    void the_first_run_reads_the_programs_files_once()
    {
        QTemporaryDir folder;
        QSettings settings(folder.filePath(QStringLiteral("test.conf")), QSettings::IniFormat);
        QVERIFY(!holdsServiceList(settings));
        ScanSetup setup = readScanSetup(settings);
        QVERIFY(holdsServiceList(settings));
        QCOMPARE(setup.profiles.size(), 9);
        // The 21 services with a conversation (D-016).
        QCOMPARE(std::count_if(setup.services.services.cbegin(), setup.services.services.cend(),
                               [](const ServiceEntry& each) { return !each.steps.isEmpty(); }),
                 21);
        // What the person changed stays: the files are not read again.
        setup.services.services.clear();
        setup.forgetGoneServices();
        writeScanSetup(settings, setup);
        QVERIFY(readScanSetup(settings).services.services.isEmpty());
        // Without the program's files the first run starts with an empty Default.
        QTemporaryDir empty;
        const QByteArray data = qgetenv("CHRONO_IP_SCANNER_DATA");
        qputenv("CHRONO_IP_SCANNER_DATA", empty.path().toUtf8());
        QSettings fresh(empty.filePath(QStringLiteral("fresh.conf")), QSettings::IniFormat);
        const ScanSetup bare = readScanSetup(fresh);
        qputenv("CHRONO_IP_SCANNER_DATA", data);
        QCOMPARE(names(bare.profiles), QStringList({"Default"}));
        QVERIFY(bare.services.services.isEmpty());
        // Nothing is kept then: the next start, with the files back, reads them.
        QVERIFY(!holdsServiceList(fresh));
        QCOMPARE(readScanSetup(fresh).profiles.size(), 9);
        // The services file alone is all there is: it is kept (D-016).
        QTemporaryDir half;
        QVERIFY(QFile::copy(QDir(QString::fromUtf8(data)).filePath(QStringLiteral("services.json")),
                            half.filePath(QStringLiteral("services.json"))));
        qputenv("CHRONO_IP_SCANNER_DATA", half.path().toUtf8());
        QSettings third(half.filePath(QStringLiteral("third.conf")), QSettings::IniFormat);
        readScanSetup(third);
        qputenv("CHRONO_IP_SCANNER_DATA", data);
        QVERIFY(holdsServiceList(third));
    }

    void the_programs_files_are_copied_to_the_persons_folder_and_renewed()
    {
        // The owner, 2 December 2026: the files where a person looks, Documents/chrono-ip-scanner.
        QTemporaryDir documents;
        const QByteArray before = qgetenv("CHRONO_IP_SCANNER_DOCUMENTS");
        const auto putBack = qScopeGuard([&before] { qputenv("CHRONO_IP_SCANNER_DOCUMENTS", before); });
        const QString mine = documents.filePath(QStringLiteral("chrono-ip-scanner"));
        qputenv("CHRONO_IP_SCANNER_DOCUMENTS", mine.toUtf8());
        QCOMPARE(importFolder(), QDir::homePath());
        // A file there from before the program recorded its copies is kept beside the new copy, as services.json.old.
        QVERIFY(QDir().mkpath(mine));
        QFile own(QDir(mine).filePath(QStringLiteral("services.json")));
        QVERIFY(own.open(QIODevice::WriteOnly));
        own.write("mine");
        own.close();
        QSettings settings(documents.filePath(QStringLiteral("test.conf")), QSettings::IniFormat);
        readScanSetup(settings);
        QCOMPARE(importFolder(), mine);
        QFile kept(QDir(mine).filePath(QStringLiteral("services.json.old")));
        QVERIFY(kept.open(QIODevice::ReadOnly));
        QCOMPARE(kept.readAll(), QByteArray("mine"));
        QVERIFY(own.open(QIODevice::ReadOnly));
        QVERIFY(own.readAll() != QByteArray("mine"));
        own.close();
        // A folder without it gets the program's file, the person's to change; there is no fingerprints file (D-016).
        QTemporaryDir other;
        qputenv("CHRONO_IP_SCANNER_DOCUMENTS", other.path().toUtf8());
        QSettings again(other.filePath(QStringLiteral("again.conf")), QSettings::IniFormat);
        readScanSetup(again);
        QFile copy(QDir(other.path()).filePath(QStringLiteral("services.json")));
        QVERIFY(copy.open(QIODevice::ReadOnly));
        QFile original(QDir(defaultDataFolder()).filePath(QStringLiteral("services.json")));
        QVERIFY(original.open(QIODevice::ReadOnly));
        QCOMPARE(copy.readAll(), original.readAll());
        QVERIFY(copy.permissions() & QFile::WriteOwner);
        QVERIFY(!QFile::exists(QDir(other.path()).filePath(QStringLiteral("fingerprints.json"))));
        copy.close();
        // A newer program file renews a copy the person did not change (the owner, 6 December 2026)...
        QTemporaryDir data;
        const QByteArray program = qgetenv("CHRONO_IP_SCANNER_DATA");
        const auto putData = qScopeGuard([&program] { qputenv("CHRONO_IP_SCANNER_DATA", program); });
        QVERIFY(original.seek(0));
        const QByteArray newer = original.readAll() + "\n";
        QFile file(data.filePath(QStringLiteral("services.json")));
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write(newer);
        file.close();
        qputenv("CHRONO_IP_SCANNER_DATA", data.path().toUtf8());
        copyDefaultFiles(again, false); // a later start
        QVERIFY(copy.open(QIODevice::ReadOnly));
        QCOMPARE(copy.readAll(), newer);
        copy.close();
        QVERIFY(!QFile::exists(copy.fileName() + QStringLiteral(".old")));
        // ...and never one the person changed.
        QVERIFY(copy.open(QIODevice::WriteOnly));
        copy.write("edited");
        copy.close();
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write(newer + "\n");
        file.close();
        copyDefaultFiles(again, false); // a later start
        QVERIFY(copy.open(QIODevice::ReadOnly));
        QCOMPARE(copy.readAll(), QByteArray("edited"));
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

    void default_is_always_there_and_gone_services_leave_the_profiles()
    {
        QCOMPARE(names(profilesFromJson(QJsonArray())), QStringList({"Default"}));
        ScanSetup setup = defaultSetup();
        QCOMPARE(setup.profilesUsing(QStringLiteral("snmp")), 3);
        setup.services.services.removeIf([](const ServiceEntry& each) { return each.key == QLatin1String("snmp"); });
        setup.forgetGoneServices();
        QCOMPARE(setup.profilesUsing(QStringLiteral("snmp")), 0);
        QVERIFY(!setup.profile(QStringLiteral("printers"))->services.contains(QStringLiteral("snmp")));
        // All services is a profile like the others: it can lose a tick and be deleted.
        QVERIFY(!setup.profile(allServicesProfileKey)->services.contains(QStringLiteral("snmp")));
        setup.profiles.removeIf([](const ScanProfile& each) { return each.key == allServicesProfileKey; });
        QCOMPARE(names(profilesFromJson(profilesToJson(setup.profiles))).size(), 8);
    }

    void add_replaces_a_profile_of_the_same_name_and_import_only_adds()
    {
        const QList<ScanProfile> mine = defaultSetup().profiles;
        QList<ScanProfile> theirs = {{.key = QStringLiteral("own-1"), .name = QStringLiteral("email"), .services = {"smtp"}},
                                     {.key = QStringLiteral("own-2"), .name = QStringLiteral("Cameras"), .services = {"rdp"}}};
        const QList<ScanProfile> result = addProfiles(mine, theirs);
        QCOMPARE(result.size(), 10);
        const auto email = std::find_if(result.cbegin(), result.cend(), [](const ScanProfile& each) {
            return each.key == QLatin1String("email");
        });
        QCOMPARE(email->services, QStringList({"smtp"}));
        QCOMPARE(result.last().name, QStringLiteral("Cameras"));
        // Import services... adds only what is new: Email stays as it was.
        const QList<ScanProfile> added = addNewProfiles(mine, theirs);
        QCOMPARE(added.size(), 10);
        const auto kept = std::find_if(added.cbegin(), added.cend(), [](const ScanProfile& each) {
            return each.key == QLatin1String("email");
        });
        QVERIFY(kept->services.size() > 1);
        // The owner's case: every service deleted, then imported again: All services gets its ticks back, and a
        // tick of the person's own stays.
        QList<ScanProfile> emptied = mine;
        for (ScanProfile& profile : emptied) {
            profile.services = profile.key == allServicesProfileKey ? QStringList{"own"} : QStringList{};
        }
        const QList<ScanProfile> back = addNewProfiles(emptied, mine);
        const auto all = std::find_if(back.cbegin(), back.cend(), [](const ScanProfile& each) {
            return each.key == allServicesProfileKey;
        });
        QCOMPARE(all->services.size(), defaultSetup().services.services.size() + 1);
        QVERIFY(all->services.contains(QStringLiteral("own")) && all->user && all->date);
    }

    void a_profile_file_carries_its_services_and_loads_them_where_they_are_missing()
    {
        const ScanSetup defaults = defaultSetup();
        ServiceList mine = defaults.services;
        mine.groups.append({.key = QStringLiteral("own-g"), .name = QStringLiteral("Media")});
        mine.services.append({.key = QStringLiteral("own-plex"), .name = QStringLiteral("Plex"),
                              .group = QStringLiteral("own-g"),
                              .lines = {{.ports = QStringLiteral("32400"), .protocol = ServiceProtocol::Tcp}},
                              .type = QStringLiteral("generic")});
        const ScanProfile media{.key = QStringLiteral("own-media"), .name = QStringLiteral("Home media"),
                                .services = {QStringLiteral("own-plex"), QStringLiteral("http")}};
        QString why;
        const std::optional<ProfileFile> read = readProfileFile(profileFile(media, mine), &why);
        QVERIFY2(read.has_value(), qPrintable(why));
        // Only the profile, the services it ticks and their groups.
        QCOMPARE(read->profiles.size(), 1);
        QCOMPARE(read->profiles.first().name, QStringLiteral("Home media"));
        QCOMPARE(read->services.services.size(), 2);
        QCOMPARE(read->services.groups.size(), 2);
        // Loaded where Plex is missing: Plex comes along and is ticked by its key there.
        QString first;
        const ScanSetup loaded = loadProfiles(defaults, *read, &first);
        QCOMPARE(loaded.services.services.size(), defaults.services.services.size() + 1);
        const ScanProfile* profile = loaded.profile(first);
        QVERIFY(profile != nullptr);
        QCOMPARE(profile->name, QStringLiteral("Home media"));
        QCOMPARE(profile->services.size(), 2);
        // A profile of mine with the file's key but another name stays; the file's is added beside it.
        QList<ScanProfile> renamed = defaults.profiles;
        renamed.append({.key = QStringLiteral("own-media"), .name = QStringLiteral("Films")});
        const ScanSetup beside = loadProfiles({.services = defaults.services, .profiles = renamed}, *read, &first);
        QCOMPARE(beside.profiles.size(), renamed.size() + 1);
        QVERIFY(first != QLatin1String("own-media"));
        // All services is saved and loaded like any profile; a broken file loads nothing.
        const std::optional<ProfileFile> all = readProfileFile(profileFile(*defaults.profile(allServicesProfileKey), mine), &why);
        QVERIFY2(all.has_value(), qPrintable(why));
        QCOMPARE(all->profiles.first().name, QStringLiteral("All services"));
        QVERIFY(!readProfileFile("not json", &why).has_value());
        QVERIFY(!why.isEmpty());
    }
};

QTEST_GUILESS_MAIN(TestScanProfiles)
#include "test_scan_profiles.moc"
