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
// service_list.cpp 1.3.111

// --- Version history ----------------------------------------------------
// v1.3.111: typeName in the language in use, also after a change of language (changelist BW)
// v1.3.109: Every shown text translatable, in one sentence with %1 where it was joined, counts with %n (changelist BT)
// v1.2.85: The conversation counts in problem() only where it runs, on a TCP line (a reviewer)
// v1.2.80: "fingerprint": on or off, on when a file does not say
// v1.2.73: A service carries its conversation; no fingerprint list, no fingerprint files, no fingerprint service types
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

bool byName(const QString& one, const QString& other)
{
    const int compared = one.compare(other, Qt::CaseInsensitive);
    return compared != 0 ? compared < 0 : one < other;
}

} // namespace

QString ServiceEntry::problem() const
{
    if (name.trimmed().isEmpty()) {
        return QCoreApplication::translate("ServiceList", "Give the service a name.");
    }
    if (lines.isEmpty()) {
        return QCoreApplication::translate("ServiceList", "Give the service one or more ports.");
    }
    for (const PortLine& line : lines) {
        if (const PortList list = readPortList(line.ports); !list.isValid()) {
            return list.error;
        }
    }
    // On UDP only the conversation does not run: the service is asked as a plain one, so its steps do not count.
    if (holdsConversation()) {
        return conversation().problem();
    }
    return {};
}

bool ServiceEntry::holdsConversation() const
{
    return converses()
           && std::any_of(lines.cbegin(), lines.cend(),
                          [](const PortLine& line) { return line.protocol != ServiceProtocol::Udp; });
}

Fingerprint ServiceEntry::conversation() const
{
    return {.key = key, .name = name, .steps = steps, .ports = lines, .type = type};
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

QString typeName(const QString& type)
{
    // In the language in use, also after a change of language: the table is made once (Generic; the other names are
    // names, which no translation holds).
    return QCoreApplication::translate("ServiceTypes", serviceType(type).name.toUtf8().constData());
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
                                    {QStringLiteral("ports"), lines},
                                    {QStringLiteral("conversation"), stepsToJson(service.steps)},
                                    {QStringLiteral("fingerprint"), service.fingerprintOn}});
    }
    QJsonArray resources;
    for (const ResourceEntry& resource : list.resources) {
        resources.append(QJsonObject{{QStringLiteral("key"), resource.key},
                                     {QStringLiteral("name"), resource.name},
                                     {QStringLiteral("group"), resource.group}});
    }
    return {{QStringLiteral("groups"), groups},
            {QStringLiteral("services"), services},
            {QStringLiteral("resources"), resources}};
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
        return fail(QCoreApplication::translate("ServiceList", "It holds no list of services."));
    }
    ServiceList list;
    for (const QJsonValue& value : json.value(QStringLiteral("groups")).toArray()) {
        const QJsonObject object = value.toObject();
        ServiceGroupEntry group{.key = object.value(QStringLiteral("key")).toString(),
                                .name = object.value(QStringLiteral("name")).toString().trimmed()};
        if (group.key.isEmpty() || group.name.isEmpty() || list.group(group.key) != nullptr) {
            return fail(QCoreApplication::translate("ServiceList", "Group %1 has no name or no key of its own.")
                            .arg(list.groups.size() + 1));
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
                return fail(QCoreApplication::translate("ServiceList",
                                                        "The service \"%1\" has a protocol that is not TCP, UDP or TCP+UDP.")
                                .arg(service.name));
            }
            service.lines.append({.ports = line.value(QStringLiteral("ports")).toString().trimmed(),
                                  .protocol = protocol.value_or(ServiceProtocol::Tcp)});
        }
        bool known = true;
        service.steps = stepsFromJson(object.value(QStringLiteral("conversation")).toArray(), &known);
        service.fingerprintOn = object.value(QStringLiteral("fingerprint")).toBool(true);
        if (!known && strict) {
            return fail(QCoreApplication::translate("ServiceList",
                                                    "The service \"%1\" has a conversation step that is not known.")
                            .arg(service.name));
        }
        if (const QString problem = service.problem(); strict && !problem.isEmpty()) {
            //: %1 is the service's name, %2 what is wrong with it
            return fail(QCoreApplication::translate("ServiceList", "The service \"%1\" is not right: %2")
                            .arg(service.name, problem));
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
    return list;
}

ServiceList readServiceList(const QSettings& settings)
{
    const QJsonObject stored = QJsonDocument::fromJson(settings.value(listKey).toByteArray()).object();
    ServiceList list = serviceListFromJson(stored, nullptr, false).value_or(ServiceList());
    // A list kept before the Windows resources were kept in it still shows them, in their own group.
    if (!stored.isEmpty() && !stored.contains(QStringLiteral("resources"))) {
        if (list.group(resourcesGroupKey) == nullptr) {
            list.groups.append(
                {.key = resourcesGroupKey, .name = QCoreApplication::translate("ServiceList", "Windows resources")});
        }
        const QString names[] = {QCoreApplication::translate("ServiceList", "Shared folders and printers"),
                                 QCoreApplication::translate("ServiceList", "NetBIOS group"),
                                 QCoreApplication::translate("ServiceList", "Active user name"),
                                 QCoreApplication::translate("ServiceList", "Date, time, time zone")};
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

QByteArray exportFile(const ServiceList& list, const QJsonArray& profiles)
{
    return scanSetupFile(list, profiles);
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
        return fail(QCoreApplication::translate(
            "ServiceList", "The file is not a list of services: it is not a JSON file, or it is damaged."));
    }
    const QJsonObject file = document.object();
    if (file.value(QStringLiteral("program")).toString() != programName) {
        //: %1 is the program's name
        return fail(QCoreApplication::translate("ServiceList", "The file is not a list of services exported by %1.")
                        .arg(programName));
    }
    const int format = file.value(QStringLiteral("format")).toInt();
    if (format != fileFormat) {
        //: %1 is the program's name
        return fail(QCoreApplication::translate(
                        "ServiceList", "The file was made by another version of %1, in a form this version cannot read.")
                        .arg(programName));
    }
    QString reason;
    const std::optional<ServiceList> list = serviceListFromJson(file, &reason);
    if (!list) {
        //: %1 is what is wrong with the file
        return fail(QCoreApplication::translate("ServiceList", "The file is damaged. %1").arg(reason));
    }
    return ScanSetupFile{.services = *list, .profiles = file.value(QStringLiteral("profiles")).toArray()};
}

void writeServiceList(QSettings& settings, const ServiceList& list)
{
    settings.setValue(listKey, QString::fromUtf8(QJsonDocument(serviceListToJson(list)).toJson(QJsonDocument::Compact)));
}

} // namespace chrono_ip_scanner
