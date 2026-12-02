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

#include "port_list.h"
#include "service_type.h"

#include <QCoreApplication>
#include <QJsonArray>
#include <QHash>
#include <QJsonDocument>
#include <QSettings>
#include <QUuid>

#include <algorithm>

// --- Version ------------------------------------------------------------
// service_list.cpp 1.1.72

// --- Version history ----------------------------------------------------
// v1.1.72: The Windows resources kept in the list, written, read and joined like the services; a file's services
//          are matched by name only to the services that were there before (both HTTP come in)
// v1.1.69: No catalogue: the lists come from the program's files; Import only adds, Restore Defaults overwrites;
//          nothing of older versions is read
// v1.1.68: No built-in fingerprints; the ones 1.1.60 to 1.1.67 came with leave the list once, unless changed or used
// v1.0.36: addServiceList says which keys of the file became keys of the list
// v1.1.65: A stored predefined fingerprint without default ports takes them (lists from 1.1.64)
// v1.1.64: The fingerprints file: write, read, add
// v1.1.62: Files of format 3 with their fingerprints (2 is still read); takeFingerprints
// v1.1.61: typeName, servicesUsing, addPredefinedFingerprint
// v1.1.60: The fingerprints: kept with the services; a predefined one the list misses comes back unless deleted
// v1.0.35: The export file; Import with Add
// v1.0.33: Initial release

namespace chrono_ip_scanner {

namespace {

const QString listKey = QStringLiteral("scan-setup/services");
const QString programName = QStringLiteral("Chrono IP Scanner");
constexpr int fileFormat = 3;

QString tr(const char* text)
{
    return QCoreApplication::translate("ServiceList", text);
}

bool byName(const QString& one, const QString& other)
{
    const int compared = one.compare(other, Qt::CaseInsensitive);
    return compared != 0 ? compared < 0 : one < other;
}

} // namespace

QString ServiceEntry::problem() const
{
    if (name.trimmed().isEmpty()) {
        return tr("Give the service a name.");
    }
    if (lines.isEmpty()) {
        return tr("Give the service one or more ports.");
    }
    for (const PortLine& line : lines) {
        if (const PortList list = readPortList(line.ports); !list.isValid()) {
            return list.error;
        }
    }
    return {};
}

quint16 ServiceEntry::lowestPort() const
{
    quint16 low = 0;
    for (const PortLine& line : lines) {
        const quint16 port = readPortList(line.ports).lowest();
        if (port != 0 && (low == 0 || port < low)) {
            low = port;
        }
    }
    return low;
}

const Fingerprint* ServiceList::fingerprint(const QString& key) const
{
    const auto found = std::find_if(fingerprints.cbegin(), fingerprints.cend(),
                                    [&key](const Fingerprint& each) { return each.key == key; });
    return found != fingerprints.cend() ? &*found : nullptr;
}

const ResourceEntry* ServiceList::resource(const QString& key) const
{
    const auto found = std::find_if(resources.cbegin(), resources.cend(),
                                    [&key](const ResourceEntry& each) { return each.key == key; });
    return found != resources.cend() ? &*found : nullptr;
}

QList<ResourceEntry> ServiceList::resourcesIn(const QString& groupKey) const
{
    QList<ResourceEntry> in;
    for (const ResourceEntry& each : resources) {
        const bool inside = groupKey.isEmpty() ? each.group.isEmpty() || group(each.group) == nullptr
                                               : each.group == groupKey;
        if (inside) {
            in.append(each);
        }
    }
    return in;
}

const ServiceGroupEntry* ServiceList::group(const QString& key) const
{
    const auto found = std::find_if(groups.cbegin(), groups.cend(), [&key](const ServiceGroupEntry& each) {
        return each.key == key;
    });
    return found == groups.cend() ? nullptr : &*found;
}

const ServiceEntry* ServiceList::service(const QString& key) const
{
    const auto found = std::find_if(services.cbegin(), services.cend(), [&key](const ServiceEntry& each) {
        return each.key == key;
    });
    return found == services.cend() ? nullptr : &*found;
}

QList<ServiceGroupEntry> ServiceList::sortedGroups() const
{
    QList<ServiceGroupEntry> sorted = groups;
    std::stable_sort(sorted.begin(), sorted.end(), [](const ServiceGroupEntry& one, const ServiceGroupEntry& other) {
        return byName(one.name, other.name);
    });
    return sorted;
}

QList<ServiceEntry> ServiceList::servicesIn(const QString& groupKey) const
{
    QList<ServiceEntry> in;
    for (const ServiceEntry& each : services) {
        // A service whose group is gone counts as outside any group.
        const bool inside = groupKey.isEmpty() ? each.group.isEmpty() || group(each.group) == nullptr
                                               : each.group == groupKey;
        if (inside) {
            in.append(each);
        }
    }
    std::stable_sort(in.begin(), in.end(), [](const ServiceEntry& one, const ServiceEntry& other) {
        if (one.name.compare(other.name, Qt::CaseInsensitive) != 0) {
            return byName(one.name, other.name);
        }
        return one.lowestPort() < other.lowestPort();
    });
    return in;
}

QString typeName(const QString& type, const ServiceList& list)
{
    const QString key = fingerprintOfType(type);
    if (key.isEmpty()) {
        return serviceType(type).name;
    }
    const Fingerprint* fingerprint = list.fingerprint(key);
    return fingerprint != nullptr ? fingerprint->name : tr("Missing fingerprint");
}

QStringList servicesUsing(const ServiceList& list, const QString& fingerprintKey)
{
    QStringList names;
    for (const ServiceEntry& service : list.services) {
        if (fingerprintOfType(service.type) == fingerprintKey) {
            names.append(service.name);
        }
    }
    names.sort(Qt::CaseInsensitive);
    return names;
}

QString newServiceKey()
{
    return QStringLiteral("own-") + QUuid::createUuid().toString(QUuid::WithoutBraces);
}

QString protocolText(ServiceProtocol protocol)
{
    switch (protocol) {
    case ServiceProtocol::Tcp:
        break;
    case ServiceProtocol::Udp:
        return QStringLiteral("UDP");
    case ServiceProtocol::TcpAndUdp:
        return QStringLiteral("TCP+UDP");
    }
    return QStringLiteral("TCP");
}

std::optional<ServiceProtocol> protocolFromText(const QString& text)
{
    for (const ServiceProtocol protocol : {ServiceProtocol::Tcp, ServiceProtocol::Udp, ServiceProtocol::TcpAndUdp}) {
        if (text.trimmed().compare(protocolText(protocol), Qt::CaseInsensitive) == 0) {
            return protocol;
        }
    }
    return std::nullopt;
}

QJsonObject serviceListToJson(const ServiceList& list)
{
    QJsonArray groups;
    for (const ServiceGroupEntry& group : list.groups) {
        groups.append(QJsonObject{{QStringLiteral("key"), group.key}, {QStringLiteral("name"), group.name}});
    }
    QJsonArray services;
    for (const ServiceEntry& service : list.services) {
        QJsonArray lines;
        for (const PortLine& line : service.lines) {
            lines.append(QJsonObject{{QStringLiteral("ports"), line.ports},
                                     {QStringLiteral("protocol"), protocolText(line.protocol)}});
        }
        services.append(QJsonObject{{QStringLiteral("key"), service.key},
                                    {QStringLiteral("name"), service.name},
                                    {QStringLiteral("group"), service.group},
                                    {QStringLiteral("type"), service.type},
                                    {QStringLiteral("ports"), lines}});
    }
    QJsonArray resources;
    for (const ResourceEntry& resource : list.resources) {
        resources.append(QJsonObject{{QStringLiteral("key"), resource.key},
                                     {QStringLiteral("name"), resource.name},
                                     {QStringLiteral("group"), resource.group}});
    }
    return {{QStringLiteral("groups"), groups},
            {QStringLiteral("services"), services},
            {QStringLiteral("resources"), resources},
            {QStringLiteral("fingerprints"), fingerprintsToJson(list.fingerprints)}};
}

std::optional<ServiceList> serviceListFromJson(const QJsonObject& json, QString* why, bool strict)
{
    const auto fail = [why](const QString& reason) {
        if (why != nullptr) {
            *why = reason;
        }
        return std::nullopt;
    };
    if (!json.value(QStringLiteral("services")).isArray()) {
        return fail(tr("It holds no list of services."));
    }
    ServiceList list;
    for (const QJsonValue& value : json.value(QStringLiteral("groups")).toArray()) {
        const QJsonObject object = value.toObject();
        ServiceGroupEntry group{.key = object.value(QStringLiteral("key")).toString(),
                                .name = object.value(QStringLiteral("name")).toString().trimmed()};
        if (group.key.isEmpty() || group.name.isEmpty() || list.group(group.key) != nullptr) {
            return fail(tr("Group %1 has no name or no key of its own.").arg(list.groups.size() + 1));
        }
        list.groups.append(group);
    }
    for (const QJsonValue& value : json.value(QStringLiteral("services")).toArray()) {
        const QJsonObject object = value.toObject();
        ServiceEntry service{.key = object.value(QStringLiteral("key")).toString(),
                             .name = object.value(QStringLiteral("name")).toString().trimmed(),
                             .group = object.value(QStringLiteral("group")).toString(),
                             .lines = {},
                             .type = object.value(QStringLiteral("type")).toString(QStringLiteral("generic"))};
        if (service.key.isEmpty() || list.service(service.key) != nullptr) {
            service.key = newServiceKey();
        }
        for (const QJsonValue& entry : object.value(QStringLiteral("ports")).toArray()) {
            const QJsonObject line = entry.toObject();
            const std::optional<ServiceProtocol> protocol = protocolFromText(line.value(QStringLiteral("protocol")).toString());
            if (!protocol && strict) {
                return fail(tr("The service \"%1\" has a protocol that is not TCP, UDP or TCP+UDP.").arg(service.name));
            }
            service.lines.append({.ports = line.value(QStringLiteral("ports")).toString().trimmed(),
                                  .protocol = protocol.value_or(ServiceProtocol::Tcp)});
        }
        if (const QString problem = service.problem(); strict && !problem.isEmpty()) {
            return fail(tr("The service \"%1\" is not right: %2").arg(service.name, problem));
        }
        if (!service.group.isEmpty() && list.group(service.group) == nullptr) {
            service.group.clear();
        }
        list.services.append(service);
    }
    for (const QJsonValue& value : json.value(QStringLiteral("resources")).toArray()) {
        const QJsonObject object = value.toObject();
        ResourceEntry resource{.key = object.value(QStringLiteral("key")).toString(),
                               .name = object.value(QStringLiteral("name")).toString().trimmed(),
                               .group = object.value(QStringLiteral("group")).toString()};
        if (!resourceKeys.contains(resource.key) || list.resource(resource.key) != nullptr) {
            continue;
        }
        if (resource.name.isEmpty()) {
            resource.name = resource.key;
        }
        if (!resource.group.isEmpty() && list.group(resource.group) == nullptr) {
            resource.group.clear();
        }
        list.resources.append(resource);
    }
    list.fingerprints = fingerprintsFromJson(json.value(QStringLiteral("fingerprints")).toArray());
    return list;
}

ServiceList readServiceList(const QSettings& settings)
{
    const QJsonObject stored = QJsonDocument::fromJson(settings.value(listKey).toByteArray()).object();
    ServiceList list = serviceListFromJson(stored, nullptr, false).value_or(ServiceList());
    // A list kept before the Windows resources were kept in it still shows them, in their own group.
    if (!stored.isEmpty() && !stored.contains(QStringLiteral("resources"))) {
        if (list.group(resourcesGroupKey) == nullptr) {
            list.groups.append({.key = resourcesGroupKey, .name = tr("Windows resources")});
        }
        const QString names[] = {tr("Shared folders and printers"), tr("NetBIOS group"), tr("Active user name"),
                                 tr("Date, time, time zone")};
        for (int at = 0; at < 4; ++at) {
            list.resources.append({.key = resourceKeys.at(at), .name = names[at], .group = resourcesGroupKey});
        }
    }
    return list;
}

bool holdsServiceList(const QSettings& settings)
{
    return settings.contains(listKey);
}

namespace {

// The file's group keys, as `mine` knows the same groups (by key, or by name in any letter case); its other groups
// join `mine`.
QHash<QString, QString> joinGroups(ServiceList& mine, const ServiceList& added)
{
    QHash<QString, QString> groupOf;
    for (const ServiceGroupEntry& group : added.groups) {
        const auto same = std::find_if(mine.groups.cbegin(), mine.groups.cend(), [&group](const ServiceGroupEntry& each) {
            return each.key == group.key || each.name.compare(group.name, Qt::CaseInsensitive) == 0;
        });
        if (same != mine.groups.cend()) {
            groupOf.insert(group.key, same->key);
        } else {
            mine.groups.append(group);
            groupOf.insert(group.key, group.key);
        }
    }
    return groupOf;
}

ServiceList joinServices(ServiceList mine, const ServiceList& added, QHash<QString, QString>* renamed, bool overwrite)
{
    const QHash<QString, QString> groupOf = joinGroups(mine, added);
    // Only the services that were there before count as the same by name: the file's own two "HTTP" (80 and 8080)
    // both come in.
    const qsizetype before = mine.services.size();
    for (ServiceEntry service : added.services) {
        service.group = groupOf.value(service.group);
        // The same key first; only a service whose key is not there is matched by its name in its group (Web holds
        // two services named HTTP).
        auto same = std::find_if(mine.services.begin(), mine.services.end(),
                                 [&service](const ServiceEntry& each) { return each.key == service.key; });
        if (same == mine.services.end()) {
            const auto end = mine.services.begin() + before;
            same = std::find_if(mine.services.begin(), end, [&service](const ServiceEntry& each) {
                return each.group == service.group && each.name.compare(service.name, Qt::CaseInsensitive) == 0;
            });
            if (same == end) {
                same = mine.services.end();
            }
        }
        if (same == mine.services.end()) {
            mine.services.append(service);
            continue;
        }
        if (renamed != nullptr && service.key != same->key) {
            renamed->insert(service.key, same->key);
        }
        if (overwrite) {
            service.key = same->key;
            *same = service;
        }
    }
    // The Windows resources the same way: by their key; one that was deleted comes back.
    for (ResourceEntry resource : added.resources) {
        resource.group = groupOf.value(resource.group);
        const auto same = std::find_if(mine.resources.begin(), mine.resources.end(),
                                       [&resource](const ResourceEntry& each) { return each.key == resource.key; });
        if (same == mine.resources.end()) {
            mine.resources.append(resource);
        } else if (overwrite) {
            *same = resource;
        }
    }
    return mine;
}

} // namespace

ServiceList addServiceList(ServiceList mine, const ServiceList& added, QHash<QString, QString>* renamed)
{
    return joinServices(std::move(mine), added, renamed, false);
}

ServiceList overwriteServiceList(ServiceList mine, const ServiceList& file, QHash<QString, QString>* renamed)
{
    return joinServices(std::move(mine), file, renamed, true);
}

QByteArray exportFile(ServiceList list, const QJsonArray& profiles)
{
    list.fingerprints.removeIf([&list](const Fingerprint& fingerprint) { return servicesUsing(list, fingerprint.key).isEmpty(); });
    return scanSetupFile(list, profiles);
}

void takeFingerprints(ServiceList& mine, ServiceList& file)
{
    for (ServiceEntry& service : file.services) {
        const Fingerprint* theirs = file.fingerprint(fingerprintOfType(service.type));
        if (theirs == nullptr) {
            continue;
        }
        const auto same = std::find_if(mine.fingerprints.cbegin(), mine.fingerprints.cend(), [theirs](const Fingerprint& each) {
            return each.key == theirs->key || each.name.compare(theirs->name, Qt::CaseInsensitive) == 0;
        });
        if (same != mine.fingerprints.cend()) {
            service.type = fingerprintType(same->key);
        } else {
            mine.fingerprints.append(*theirs);
        }
    }
}

QByteArray fingerprintFile(const QList<Fingerprint>& fingerprints)
{
    const QJsonObject file{{QStringLiteral("program"), programName},
                           {QStringLiteral("format"), fileFormat},
                           {QStringLiteral("fingerprints"), fingerprintsToJson(fingerprints)}};
    return QJsonDocument(file).toJson(QJsonDocument::Indented);
}

std::optional<QList<Fingerprint>> readFingerprintFile(const QByteArray& bytes, QString* why)
{
    const auto fail = [why](const QString& reason) {
        if (why != nullptr) {
            *why = reason;
        }
        return std::nullopt;
    };
    QJsonParseError error{};
    const QJsonDocument document = QJsonDocument::fromJson(bytes, &error);
    if (error.error != QJsonParseError::NoError || !document.isObject()) {
        return fail(tr("The file is not a list of fingerprints: it is not a JSON file, or it is damaged."));
    }
    const QJsonObject file = document.object();
    if (file.value(QStringLiteral("program")).toString() != programName) {
        return fail(tr("The file is not a list of fingerprints exported by Chrono IP Scanner."));
    }
    if (file.value(QStringLiteral("format")).toInt() > fileFormat) {
        return fail(tr("The file was made by another version of Chrono IP Scanner, in a form this version cannot read."));
    }
    const QList<Fingerprint> fingerprints = fingerprintsFromJson(file.value(QStringLiteral("fingerprints")).toArray());
    if (fingerprints.isEmpty()) {
        return fail(tr("The file holds no fingerprints."));
    }
    return fingerprints;
}

namespace {

int joinFingerprints(ServiceList& mine, const QList<Fingerprint>& theirs, bool overwrite)
{
    int joined = 0;
    for (Fingerprint fingerprint : theirs) {
        if (!fingerprint.problem().isEmpty()) {
            continue;
        }
        const auto same = std::find_if(mine.fingerprints.begin(), mine.fingerprints.end(), [&fingerprint](const Fingerprint& each) {
            return each.key == fingerprint.key || each.name.compare(fingerprint.name, Qt::CaseInsensitive) == 0;
        });
        if (same == mine.fingerprints.end()) {
            mine.fingerprints.append(fingerprint);
            ++joined;
        } else if (overwrite) {
            fingerprint.key = same->key;
            *same = fingerprint;
            ++joined;
        }
    }
    return joined;
}

} // namespace

int addFingerprints(ServiceList& mine, const QList<Fingerprint>& theirs)
{
    return joinFingerprints(mine, theirs, false);
}

int overwriteFingerprints(ServiceList& mine, const QList<Fingerprint>& theirs)
{
    return joinFingerprints(mine, theirs, true);
}

QByteArray scanSetupFile(const ServiceList& list, const QJsonArray& profiles)
{
    QJsonObject file = serviceListToJson(list);
    file.insert(QStringLiteral("program"), programName);
    file.insert(QStringLiteral("format"), fileFormat);
    file.insert(QStringLiteral("profiles"), profiles);
    return QJsonDocument(file).toJson(QJsonDocument::Indented);
}

std::optional<ScanSetupFile> readScanSetupFile(const QByteArray& bytes, QString* why)
{
    const auto fail = [why](const QString& reason) {
        if (why != nullptr) {
            *why = reason;
        }
        return std::nullopt;
    };
    QJsonParseError error{};
    const QJsonDocument document = QJsonDocument::fromJson(bytes, &error);
    if (error.error != QJsonParseError::NoError || !document.isObject()) {
        return fail(tr("The file is not a list of services: it is not a JSON file, or it is damaged."));
    }
    const QJsonObject file = document.object();
    if (file.value(QStringLiteral("program")).toString() != programName) {
        return fail(tr("The file is not a list of services exported by Chrono IP Scanner."));
    }
    const int format = file.value(QStringLiteral("format")).toInt();
    if (format != fileFormat) {
        return fail(tr("The file was made by another version of Chrono IP Scanner, in a form this version cannot read."));
    }
    QString reason;
    const std::optional<ServiceList> list = serviceListFromJson(file, &reason);
    if (!list) {
        return fail(tr("The file is damaged. %1").arg(reason));
    }
    return ScanSetupFile{.services = *list, .profiles = file.value(QStringLiteral("profiles")).toArray()};
}

void writeServiceList(QSettings& settings, const ServiceList& list)
{
    settings.setValue(listKey, QString::fromUtf8(QJsonDocument(serviceListToJson(list)).toJson(QJsonDocument::Compact)));
}

} // namespace chrono_ip_scanner
