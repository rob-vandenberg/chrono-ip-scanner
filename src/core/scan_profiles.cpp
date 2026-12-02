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

#include <QCoreApplication>
#include <QJsonDocument>
#include <QHash>
#include <QJsonObject>
#include <QSettings>

#include <algorithm>

// --- Version ------------------------------------------------------------
// scan_profiles.cpp 1.1.68

// --- Version history ----------------------------------------------------
// v1.1.68: A list of 1.1.60 to 1.1.67 is written again without the fingerprints those versions came with
// v1.1.62: A profile file carries the fingerprints of its services
// v1.1.60: The requests know the list's fingerprints
// v1.0.41: All services last; Save profile and Load profile
// v1.0.36: Initial release

namespace chrono_ip_scanner {

namespace {

const QString servicesKey = QStringLiteral("scan-setup/services");
const QString profilesKey = QStringLiteral("scan-setup/profiles");
const QString chosenKey = QStringLiteral("scan-setup/chosen");

QString tr(const char* text)
{
    return QCoreApplication::translate("ScanProfiles", text);
}

ScanProfile made(const QString& key, const QString& name, const QStringList& services, bool shares = false,
                 bool group = false, bool user = false, bool date = false)
{
    return {.key = key, .name = name, .shares = shares, .netbiosGroup = group, .user = user, .date = date,
            .services = services};
}

// Default as the person had it in 1.0.32: the ticks of Resources and Services, and the own services that were on.
ScanProfile formerDefault(const QSettings& settings, const ServiceList& services)
{
    ScanProfile profile = defaultProfile();
    const auto tick = [&settings](const char* key, bool standard) {
        return settings.value(QStringLiteral("resources/") + QLatin1String(key), standard).toBool();
    };
    profile.shares = tick("shares", profile.shares);
    profile.netbiosGroup = tick("netbios-group", profile.netbiosGroup);
    profile.user = tick("user", profile.user);
    profile.date = tick("date", profile.date);
    profile.services.clear();
    for (const ServiceGroup& group : serviceCatalog()) {
        for (const CatalogService& service : group.services) {
            if (isTicked(settings, service)) {
                profile.services.append(service.id);
            }
        }
    }
    const QJsonArray own = QJsonDocument::fromJson(settings.value(QStringLiteral("custom-services/list")).toByteArray())
                               .object()
                               .value(QStringLiteral("services"))
                               .toArray();
    for (const QJsonValue& value : own) {
        const QJsonObject object = value.toObject();
        if (!object.value(QStringLiteral("on")).toBool(true)) {
            continue;
        }
        // The services list carried the own services over by their name.
        const QString name = object.value(QStringLiteral("name")).toString().trimmed();
        for (const ServiceEntry& service : services.services) {
            if (service.key.startsWith(QLatin1String("own-")) && service.name == name && !profile.services.contains(service.key)) {
                profile.services.append(service.key);
                break;
            }
        }
    }
    return profile;
}

} // namespace

ScanProfile defaultProfile()
{
    return made(defaultProfileKey, tr("Default"), {"http", "https", "ftp"}, true, true);
}

QList<ScanProfile> predefinedProfiles()
{
    return {
        defaultProfile(),
        made(allServicesProfileKey, tr("All services"), {}),
        made(QStringLiteral("web"), tr("Web"), {"http", "https", "http-8080", "https-8443"}),
        made(QStringLiteral("email"), tr("Email"), {"smtp", "smtps", "submission", "pop3", "pop3s", "imap", "imaps"}),
        made(QStringLiteral("remote-access"), tr("Remote access"), {"ssh", "telnet", "rdp", "vnc"}),
        made(QStringLiteral("windows"), tr("Windows"), {"rdp"}, true, true, true, true),
        made(QStringLiteral("printers"), tr("Printers"), {"ipp", "lpd", "raw-printing", "snmp"}),
        made(QStringLiteral("network-devices"), tr("Network devices"),
             {"snmp", "upnp", "mdns", "mqtt", "mqtt-tls", "http", "https"}),
        made(QStringLiteral("quick"), tr("Quick"), {}),
    };
}

QList<ScanProfile> sortedProfiles(QList<ScanProfile> profiles)
{
    std::stable_sort(profiles.begin(), profiles.end(), [](const ScanProfile& one, const ScanProfile& other) {
        const int mine = one.isDefault() ? 0 : one.isAllServices() ? 2 : 1;
        const int theirs = other.isDefault() ? 0 : other.isAllServices() ? 2 : 1;
        if (mine != theirs) {
            return mine < theirs;
        }
        return one.name.compare(other.name, Qt::CaseInsensitive) < 0;
    });
    return profiles;
}

const ScanProfile* ScanSetup::profile(const QString& key) const
{
    const auto found = std::find_if(profiles.cbegin(), profiles.cend(), [&key](const ScanProfile& each) {
        return each.key == key;
    });
    return found == profiles.cend() ? nullptr : &*found;
}

int ScanSetup::profilesUsing(const QString& serviceKey) const
{
    return static_cast<int>(std::count_if(profiles.cbegin(), profiles.cend(), [&serviceKey](const ScanProfile& each) {
        return !each.isAllServices() && each.services.contains(serviceKey);
    }));
}

void ScanSetup::forgetGoneServices()
{
    for (ScanProfile& profile : profiles) {
        profile.services.removeIf([this](const QString& key) { return services.service(key) == nullptr; });
    }
}

ScanSetup readScanSetup(QSettings& settings)
{
    ScanSetup setup;
    setup.services = readServiceList(settings);
    if (storedByFormerVersion(settings)) {
        writeServiceList(settings, setup.services);
    }
    const QByteArray stored = settings.value(profilesKey).toByteArray();
    if (settings.contains(servicesKey) && !stored.isEmpty()) {
        setup.profiles = profilesFromJson(QJsonDocument::fromJson(stored).array());
        setup.forgetGoneServices();
        return setup;
    }
    // Before 1.0.36: the predefined profiles, Default as the person had it, kept from now on.
    setup.profiles = predefinedProfiles();
    setup.profiles.first() = formerDefault(settings, setup.services);
    writeScanSetup(settings, setup);
    // What 1.0.32 kept is in the services and Default now.
    settings.remove(QStringLiteral("custom-services"));
    settings.remove(QStringLiteral("services"));
    for (const char* key : {"shares", "http", "https", "ftp", "netbios-group", "user", "rdp", "date"}) {
        settings.remove(QStringLiteral("resources/") + QLatin1String(key));
    }
    return setup;
}

void writeScanSetup(QSettings& settings, const ScanSetup& setup)
{
    writeServiceList(settings, setup.services);
    settings.setValue(profilesKey, QString::fromUtf8(QJsonDocument(profilesToJson(setup.profiles)).toJson(QJsonDocument::Compact)));
}

QString chosenProfileKey(const QSettings& settings)
{
    return settings.value(chosenKey, defaultProfileKey).toString();
}

void setChosenProfileKey(QSettings& settings, const QString& key)
{
    settings.setValue(chosenKey, key);
}

ScanProfile chosenProfile(QSettings& settings)
{
    const ScanSetup setup = readScanSetup(settings);
    const ScanProfile* chosen = setup.profile(chosenProfileKey(settings));
    if (chosen == nullptr) {
        chosen = setup.profile(defaultProfileKey);
    }
    return chosen != nullptr ? *chosen : defaultProfile();
}

QList<ServiceRequest> requestsFor(const ScanProfile& profile, const ServiceList& services)
{
    QList<ServiceRequest> requests;
    for (const ServiceEntry& service : services.services) {
        if (profile.isAllServices() || profile.services.contains(service.key)) {
            requests.append(requestsOf(service, services.fingerprints));
        }
    }
    return requests;
}

QJsonArray profilesToJson(const QList<ScanProfile>& profiles)
{
    QJsonArray list;
    for (const ScanProfile& profile : profiles) {
        list.append(QJsonObject{{QStringLiteral("key"), profile.key},
                                {QStringLiteral("name"), profile.name},
                                {QStringLiteral("shares"), profile.shares},
                                {QStringLiteral("netbios-group"), profile.netbiosGroup},
                                {QStringLiteral("user"), profile.user},
                                {QStringLiteral("date"), profile.date},
                                {QStringLiteral("services"), QJsonArray::fromStringList(profile.services)}});
    }
    return list;
}

QList<ScanProfile> profilesFromJson(const QJsonArray& json)
{
    QList<ScanProfile> profiles;
    for (const QJsonValue& value : json) {
        const QJsonObject object = value.toObject();
        ScanProfile profile{.key = object.value(QStringLiteral("key")).toString(),
                            .name = object.value(QStringLiteral("name")).toString().trimmed(),
                            .shares = object.value(QStringLiteral("shares")).toBool(),
                            .netbiosGroup = object.value(QStringLiteral("netbios-group")).toBool(),
                            .user = object.value(QStringLiteral("user")).toBool(),
                            .date = object.value(QStringLiteral("date")).toBool(),
                            .services = {}};
        for (const QJsonValue& key : object.value(QStringLiteral("services")).toArray()) {
            profile.services.append(key.toString());
        }
        const bool taken = std::any_of(profiles.cbegin(), profiles.cend(), [&profile](const ScanProfile& each) {
            return each.key == profile.key;
        });
        if (profile.key.isEmpty() || profile.name.isEmpty() || taken) {
            continue;
        }
        profiles.append(profile);
    }
    const auto has = [&profiles](const QString& key) {
        return std::any_of(profiles.cbegin(), profiles.cend(), [&key](const ScanProfile& each) { return each.key == key; });
    };
    if (!has(allServicesProfileKey)) {
        profiles.prepend(predefinedProfiles().at(1));
    }
    if (!has(defaultProfileKey)) {
        profiles.prepend(defaultProfile());
    }
    return profiles;
}

QList<ScanProfile> addProfiles(QList<ScanProfile> mine, const QList<ScanProfile>& added)
{
    for (ScanProfile profile : added) {
        if (profile.isAllServices()) {
            continue;
        }
        const auto same = std::find_if(mine.begin(), mine.end(), [&profile](const ScanProfile& each) {
            return each.key == profile.key || each.name.compare(profile.name, Qt::CaseInsensitive) == 0;
        });
        if (same != mine.end()) {
            profile.key = same->key;
            *same = profile;
        } else {
            mine.append(profile);
        }
    }
    return mine;
}

QByteArray profileFile(const ScanProfile& profile, const ServiceList& services)
{
    ServiceList ticked;
    for (const ServiceEntry& service : services.services) {
        if (!profile.isAllServices() && !profile.services.contains(service.key)) {
            continue;
        }
        ticked.services.append(service);
        const ServiceGroupEntry* group = services.group(service.group);
        if (group != nullptr && ticked.group(group->key) == nullptr) {
            ticked.groups.append(*group);
        }
    }
    ticked.fingerprints = services.fingerprints;
    return exportFile(ticked, profilesToJson({profile}));
}

std::optional<ProfileFile> readProfileFile(const QByteArray& bytes, QString* why)
{
    const std::optional<ScanSetupFile> read = readScanSetupFile(bytes, why);
    if (!read) {
        return std::nullopt;
    }
    // profilesFromJson adds Default and All services when the file lacks them: only what the file holds counts.
    QStringList held;
    for (const QJsonValue& value : read->profiles) {
        held.append(value.toObject().value(QStringLiteral("key")).toString());
    }
    ProfileFile file{.services = read->services, .profiles = {}};
    for (const ScanProfile& profile : profilesFromJson(read->profiles)) {
        if (held.contains(profile.key) && !profile.isAllServices()) {
            file.profiles.append(profile);
        }
    }
    if (file.profiles.isEmpty()) {
        if (why != nullptr) {
            *why = QCoreApplication::translate("ScanProfiles", "The file holds no profile to load.");
        }
        return std::nullopt;
    }
    return file;
}

ScanSetup loadProfiles(ScanSetup mine, const ProfileFile& file, QString* firstKey)
{
    QHash<QString, QString> renamed;
    ServiceList theirs = file.services;
    takeFingerprints(mine.services, theirs);
    mine.services = addServiceList(mine.services, theirs, &renamed);
    QList<ScanProfile> added;
    for (ScanProfile profile : file.profiles) {
        for (QString& service : profile.services) {
            service = renamed.value(service, service);
        }
        const auto sameName = [&profile](const ScanProfile& each) {
            return each.name.compare(profile.name, Qt::CaseInsensitive) == 0;
        };
        const auto sameKey = [&profile](const ScanProfile& each) { return each.key == profile.key; };
        if (std::none_of(mine.profiles.cbegin(), mine.profiles.cend(), sameName)
            && std::any_of(mine.profiles.cbegin(), mine.profiles.cend(), sameKey)) {
            profile.key = newServiceKey();
        }
        added.append(profile);
    }
    mine.profiles = addProfiles(mine.profiles, added);
    mine.forgetGoneServices();
    if (firstKey != nullptr && !added.isEmpty()) {
        for (const ScanProfile& profile : mine.profiles) {
            if (profile.name.compare(added.first().name, Qt::CaseInsensitive) == 0) {
                *firstKey = profile.key;
            }
        }
    }
    return mine;
}

} // namespace chrono_ip_scanner
