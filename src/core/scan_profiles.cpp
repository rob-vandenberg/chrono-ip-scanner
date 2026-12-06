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

#include <QCoreApplication>
#include <QJsonDocument>
#include <QHash>
#include <QJsonObject>
#include <QSettings>

#include <algorithm>
#include <utility>

// --- Version ------------------------------------------------------------
// scan_profiles.cpp 1.3.120

// --- Version history ----------------------------------------------------
// v1.3.120: Every start lets the Documents copy be renewed
// v1.3.109: Every shown text translatable, in one sentence with %1 where it was joined, counts with %n (changelist BT)
// v1.2.73: The conversations are the services' own: no fingerprints to read, take or carry (D-016)
// v1.1.72: A deleted Windows resource is ticked by no profile; Save profile writes the Windows resources it ticks
// v1.1.71: Import adds the file's ticks a profile of the same name does not have
// v1.1.70: The first run also copies the program's files to the person's Documents folder
// v1.1.69: The first run reads the program's files; All services is a profile like the others; nothing of older
//          versions is read
// v1.1.68: A list of 1.1.60 to 1.1.67 is written again without the fingerprints those versions came with
// v1.1.62: A profile file carries the fingerprints of its services
// v1.1.60: The requests know the list's fingerprints
// v1.0.41: All services last; Save profile and Load profile
// v1.0.36: Initial release

namespace chrono_ip_scanner {

namespace {

const QString profilesKey = QStringLiteral("scan-setup/profiles");
const QString chosenKey = QStringLiteral("scan-setup/chosen");

} // namespace

bool ScanProfile::ticksResource(const QString& resourceKey) const
{
    const bool ticks[] = {shares, netbiosGroup, user, date};
    const qsizetype at = resourceKeys.indexOf(resourceKey);
    return at >= 0 && ticks[at];
}

void ScanProfile::tickResource(const QString& resourceKey, bool on)
{
    bool* ticks[] = {&shares, &netbiosGroup, &user, &date};
    if (const qsizetype at = resourceKeys.indexOf(resourceKey); at >= 0) {
        *ticks[at] = on;
    }
}

ScanProfile defaultProfile()
{
    // Only when a list has no Default: the program's file gives it its ticks.
    return {.key = defaultProfileKey, .name = QCoreApplication::translate("ScanProfiles", "Default")};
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
        // A Windows resource's row carries "#" before its key.
        return serviceKey.startsWith(QLatin1Char('#')) ? each.ticksResource(serviceKey.mid(1))
                                                       : each.services.contains(serviceKey);
    }));
}

void ScanSetup::forgetGoneServices()
{
    for (ScanProfile& profile : profiles) {
        profile.services.removeIf([this](const QString& key) { return services.service(key) == nullptr; });
        // A deleted Windows resource is not asked, as a deleted service (the owner, 2 December 2026).
        for (const QString& key : resourceKeys) {
            if (services.resource(key) == nullptr) {
                profile.tickResource(key, false);
            }
        }
    }
}

ScanSetup defaultSetup(bool* read)
{
    ScanSetup setup;
    const std::optional<ScanSetupFile> file = defaultServices();
    if (read != nullptr) {
        *read = file.has_value();
    }
    if (file) {
        setup.services = file->services;
        setup.profiles = profilesFromJson(file->profiles);
    } else {
        setup.profiles = profilesFromJson({});
    }
    setup.forgetGoneServices();
    return setup;
}

ScanSetup readScanSetup(QSettings& settings)
{
    if (!holdsServiceList(settings)) {
        // The first run, also after Delete stored data: the program's own file, once (B10.4). When it
        // cannot be read (a broken installation) nothing is kept, so the next start tries again.
        bool read = false;
        const ScanSetup setup = defaultSetup(&read);
        if (read) {
            writeScanSetup(settings, setup);
            copyDefaultFiles(settings, true);
        }
        return setup;
    }
    // Once per start: the program's file does not change while it runs (B10.4.8).
    static bool copiedThisStart = false;
    if (!std::exchange(copiedThisStart, true)) {
        copyDefaultFiles(settings, false);
    }
    ScanSetup setup;
    setup.services = readServiceList(settings);
    setup.profiles = profilesFromJson(QJsonDocument::fromJson(settings.value(profilesKey).toByteArray()).array());
    setup.forgetGoneServices();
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
        if (profile.services.contains(service.key)) {
            requests.append(requestsOf(service));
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
    if (!has(defaultProfileKey)) {
        profiles.prepend(defaultProfile());
    }
    return profiles;
}

QList<ScanProfile> addProfiles(QList<ScanProfile> mine, const QList<ScanProfile>& added)
{
    for (ScanProfile profile : added) {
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

QList<ScanProfile> addNewProfiles(QList<ScanProfile> mine, const QList<ScanProfile>& added)
{
    for (const ScanProfile& profile : added) {
        const auto same = std::find_if(mine.begin(), mine.end(), [&profile](const ScanProfile& each) {
            return each.key == profile.key || each.name.compare(profile.name, Qt::CaseInsensitive) == 0;
        });
        if (same == mine.end()) {
            mine.append(profile);
            continue;
        }
        // The profile is there: only the ticks it does not have are added, none is taken off (the owner, 2 December
        // 2026). Deleted services come back ticked where the file ticks them.
        for (const QString& service : profile.services) {
            if (!same->services.contains(service)) {
                same->services.append(service);
            }
        }
        same->shares = same->shares || profile.shares;
        same->netbiosGroup = same->netbiosGroup || profile.netbiosGroup;
        same->user = same->user || profile.user;
        same->date = same->date || profile.date;
    }
    return mine;
}

QByteArray profileFile(const ScanProfile& profile, const ServiceList& services)
{
    ServiceList ticked;
    for (const ServiceEntry& service : services.services) {
        if (!profile.services.contains(service.key)) {
            continue;
        }
        ticked.services.append(service);
        const ServiceGroupEntry* group = services.group(service.group);
        if (group != nullptr && ticked.group(group->key) == nullptr) {
            ticked.groups.append(*group);
        }
    }
    for (const ResourceEntry& resource : services.resources) {
        if (!profile.ticksResource(resource.key)) {
            continue;
        }
        ticked.resources.append(resource);
        const ServiceGroupEntry* group = services.group(resource.group);
        if (group != nullptr && ticked.group(group->key) == nullptr) {
            ticked.groups.append(*group);
        }
    }
    return exportFile(ticked, profilesToJson({profile}));
}

std::optional<ProfileFile> readProfileFile(const QByteArray& bytes, QString* why)
{
    const std::optional<ScanSetupFile> read = readScanSetupFile(bytes, why);
    if (!read) {
        return std::nullopt;
    }
    // profilesFromJson adds Default when the file lacks it: only what the file holds counts.
    QStringList held;
    for (const QJsonValue& value : read->profiles) {
        held.append(value.toObject().value(QStringLiteral("key")).toString());
    }
    ProfileFile file{.services = read->services, .profiles = {}};
    for (const ScanProfile& profile : profilesFromJson(read->profiles)) {
        if (held.contains(profile.key)) {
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
