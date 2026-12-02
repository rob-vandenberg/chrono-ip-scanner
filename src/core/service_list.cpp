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
// service_list.cpp 1.1.65

// --- Version history ----------------------------------------------------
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
const QString formerListKey = QStringLiteral("custom-services/list"); // 1.0.32
const QString programName = QStringLiteral("Chrono IP Scanner");
constexpr int fileFormat = 3;
constexpr int formerFileFormat = 2; // 1.0.35 to 1.1.61: no fingerprints

QString tr(const char* text)
{
    return QCoreApplication::translate("ServiceList", text);
}

// The service type of a predefined service: its own id where that is a type, HTTP and HTTPS for their second ports.
QString typeOf(const CatalogService& service)
{
    static const QStringList types = {"http", "https", "smtp",   "submission", "smtps", "pop3", "pop3s",
                                      "imap", "imaps", "ssh",    "telnet",     "rdp",   "vnc",  "ftp",
                                      "ftps", "dns",   "ntp",    "snmp",       "mdns",  "upnp"};
    if (types.contains(service.id)) {
        return service.id;
    }
    if (service.id == QLatin1String("http-8080")) {
        return QStringLiteral("http");
    }
    if (service.id == QLatin1String("https-8443")) {
        return QStringLiteral("https");
    }
    return QStringLiteral("generic");
}

ServiceEntry entryOf(const CatalogService& service, const QString& group)
{
    return {.key = service.id,
            .name = service.name,
            .group = group,
            .lines = {{.ports = QString::number(service.port), .protocol = service.protocol}},
            .type = typeOf(service)};
}

const ServiceGroup* catalogGroup(const QString& key)
{
    for (const ServiceGroup& group : serviceCatalog()) {
        if (group.key == key) {
            return &group;
        }
    }
    return nullptr;
}

bool byName(const QString& one, const QString& other)
{
    const int compared = one.compare(other, Qt::CaseInsensitive);
    return compared != 0 ? compared < 0 : one < other;
}

// The person's own services as 1.0.32 kept and exported them, added to the list; a group by its name.
void addFormerServices(ServiceList& list, const QJsonArray& former)
{
    for (const QJsonValue& value : former) {
        const QJsonObject object = value.toObject();
        ServiceEntry service{.key = newServiceKey(),
                             .name = object.value(QStringLiteral("name")).toString().trimmed(),
                             .group = {},
                             .lines = {},
                             .type = QStringLiteral("generic")};
        for (const QJsonValue& entry : object.value(QStringLiteral("ports")).toArray()) {
            const QJsonObject line = entry.toObject();
            service.lines.append({.ports = line.value(QStringLiteral("ports")).toString(),
                                  .protocol = protocolFromText(line.value(QStringLiteral("protocol")).toString())
                                                  .value_or(ServiceProtocol::Tcp)});
        }
        if (service.name.isEmpty() && service.lines.isEmpty()) {
            continue;
        }
        const QString groupName = object.value(QStringLiteral("group")).toString().trimmed();
        if (!groupName.isEmpty()) {
            const auto same = std::find_if(list.groups.cbegin(), list.groups.cend(), [&groupName](const ServiceGroupEntry& each) {
                return each.name.compare(groupName, Qt::CaseInsensitive) == 0;
            });
            if (same != list.groups.cend()) {
                service.group = same->key;
            } else {
                list.groups.append({.key = newServiceKey(), .name = groupName});
                service.group = list.groups.last().key;
            }
        }
        list.services.append(service);
    }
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

void addPredefinedFingerprint(ServiceList& list, Fingerprint predefined)
{
    list.fingerprints.removeIf([&predefined](const Fingerprint& each) { return each.key == predefined.key; });
    const auto taken = [&list](const QString& name) {
        return std::any_of(list.fingerprints.cbegin(), list.fingerprints.cend(), [&name](const Fingerprint& each) {
            return each.name.compare(name, Qt::CaseInsensitive) == 0;
        });
    };
    if (taken(predefined.name)) {
        predefined.name = tr("%1 (predefined)").arg(predefined.name);
    }
    list.fingerprints.append(predefined);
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

ServiceList predefinedServiceList()
{
    ServiceList list;
    for (const ServiceGroup& group : serviceCatalog()) {
        list.groups.append({.key = group.key, .name = group.name});
        for (const CatalogService& service : group.services) {
            list.services.append(entryOf(service, group.key));
        }
    }
    list.fingerprints = predefinedFingerprints();
    return list;
}

int missingPredefined(const ServiceList& list, const QString& groupKey)
{
    const ServiceGroup* group = catalogGroup(groupKey);
    if (group == nullptr) {
        return 0;
    }
    return static_cast<int>(std::count_if(group->services.cbegin(), group->services.cend(),
                                          [&list](const CatalogService& each) { return list.service(each.id) == nullptr; }));
}

ServiceList withPredefinedGroup(ServiceList list, const QString& groupKey)
{
    const ServiceGroup* group = catalogGroup(groupKey);
    if (group == nullptr) {
        return list;
    }
    if (list.group(groupKey) == nullptr) {
        list.groups.append({.key = group->key, .name = group->name});
    }
    for (const CatalogService& service : group->services) {
        if (list.service(service.id) == nullptr) {
            list.services.append(entryOf(service, group->key));
        }
    }
    return list;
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
    return {{QStringLiteral("groups"), groups},
            {QStringLiteral("services"), services},
            {QStringLiteral("fingerprints"), fingerprintsToJson(list.fingerprints)},
            {QStringLiteral("removed-fingerprints"), QJsonArray::fromStringList(list.removedFingerprints)}};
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
    list.fingerprints = fingerprintsFromJson(json.value(QStringLiteral("fingerprints")).toArray());
    for (const QJsonValue& key : json.value(QStringLiteral("removed-fingerprints")).toArray()) {
        list.removedFingerprints.append(key.toString());
    }
    // A predefined fingerprint the list does not have yet (a list from before it existed) joins it, unless the
    // person deleted it; a file to import holds only its own.
    // Default ports came in 1.1.65: a predefined fingerprint stored before has no "ports" at all, and takes them; one
    // whose ports the person emptied has an empty "ports", and keeps it empty.
    QStringList storedWithoutPorts;
    for (const QJsonValue& value : json.value(QStringLiteral("fingerprints")).toArray()) {
        if (!value.toObject().contains(QStringLiteral("ports"))) {
            storedWithoutPorts.append(value.toObject().value(QStringLiteral("key")).toString());
        }
    }
    for (const Fingerprint& predefined : strict ? QList<Fingerprint>() : predefinedFingerprints()) {
        if (list.fingerprint(predefined.key) == nullptr && !list.removedFingerprints.contains(predefined.key)) {
            addPredefinedFingerprint(list, predefined);
        }
        for (Fingerprint& stored : list.fingerprints) {
            if (stored.key == predefined.key && storedWithoutPorts.contains(stored.key)) {
                stored.ports = predefined.ports;
            }
        }
    }
    return list;
}

ServiceList readServiceList(const QSettings& settings)
{
    const QByteArray stored = settings.value(listKey).toByteArray();
    if (!stored.isEmpty()) {
        if (const auto list = serviceListFromJson(QJsonDocument::fromJson(stored).object(), nullptr, false)) {
            return *list;
        }
    }
    ServiceList list = predefinedServiceList();
    // The person's own services of 1.0.32, with their group by its name.
    addFormerServices(list, QJsonDocument::fromJson(settings.value(formerListKey).toByteArray())
                                .object()
                                .value(QStringLiteral("services"))
                                .toArray());
    return list;
}

ServiceList addServiceList(ServiceList mine, const ServiceList& added, QHash<QString, QString>* renamed)
{
    // Their group keys, as this list knows the same groups.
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
    for (ServiceEntry service : added.services) {
        service.group = groupOf.value(service.group);
        const auto same = std::find_if(mine.services.begin(), mine.services.end(), [&service](const ServiceEntry& each) {
            return each.key == service.key
                   || (each.group == service.group && each.name.compare(service.name, Qt::CaseInsensitive) == 0);
        });
        if (same != mine.services.end()) {
            if (renamed != nullptr && service.key != same->key) {
                renamed->insert(service.key, same->key);
            }
            service.key = same->key;
            *same = service;
        } else {
            mine.services.append(service);
        }
    }
    return mine;
}

QByteArray exportFile(ServiceList list, const QJsonArray& profiles)
{
    list.fingerprints.removeIf([&list](const Fingerprint& fingerprint) { return servicesUsing(list, fingerprint.key).isEmpty(); });
    list.removedFingerprints.clear();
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
            mine.removedFingerprints.removeAll(theirs->key);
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

int addFingerprints(ServiceList& mine, const QList<Fingerprint>& theirs)
{
    int added = 0;
    for (Fingerprint fingerprint : theirs) {
        if (!fingerprint.problem().isEmpty()) {
            continue;
        }
        const auto same = std::find_if(mine.fingerprints.begin(), mine.fingerprints.end(), [&fingerprint](const Fingerprint& each) {
            return each.key == fingerprint.key || each.name.compare(fingerprint.name, Qt::CaseInsensitive) == 0;
        });
        if (same != mine.fingerprints.end()) {
            fingerprint.key = same->key;
            *same = fingerprint;
        } else {
            mine.removedFingerprints.removeAll(fingerprint.key);
            mine.fingerprints.append(fingerprint);
        }
        ++added;
    }
    return added;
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
    if (format == 1) {
        // 1.0.32: the person's own services only. Each must be right, as Import... of 1.0.32 asked.
        ScanSetupFile read;
        addFormerServices(read.services, file.value(QStringLiteral("services")).toArray());
        for (const ServiceEntry& service : read.services.services) {
            if (const QString problem = service.problem(); !problem.isEmpty()) {
                return fail(tr("The service \"%1\" is not right: %2").arg(service.name, problem));
            }
        }
        return read;
    }
    if (format != fileFormat && format != formerFileFormat) {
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
