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
#include <QCryptographicHash>
#include <QJsonArray>
#include <QHash>
#include <QJsonDocument>
#include <QSet>
#include <QSettings>
#include <QUuid>

#include <algorithm>

// --- Version ------------------------------------------------------------
// service_list.cpp 1.1.68

// --- Version history ----------------------------------------------------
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
const QString formerListKey = QStringLiteral("custom-services/list"); // 1.0.32
const QString programName = QStringLiteral("Chrono IP Scanner");
constexpr int fileFormat = 3;
constexpr int formerFileFormat = 2; // 1.0.35 to 1.1.61: no fingerprints

QString tr(const char* text)
{
    return QCoreApplication::translate("ServiceList", text);
}

// The fingerprints 1.1.60 to 1.1.67 came with, each as those versions stored it unchanged (with the default ports of
// 1.1.65 and without them): the SHA-256 of its JSON. Only to take them out of a list once (REQUIREMENTS.md, B10.6).
const QSet<QByteArray> formerBuiltInFingerprints{
    "4c907f01cda16ac5b3fd6faf4f75fb53265f54fc5904f46fb4f50bb15928e168", // cockpit
    "2ccc089a097b2859be2c7923c5fc7ec76e9b4c5017a317d3b32a7acfb1f838da", // cockpit-noports
    "4d76537dd470dddc5d73437e8fca5978ac11ac65df15b63ac977c81799cc4397", // cpanel
    "bf0ae7f03ab34be019bcd09f6bdc26f18b2ab0fecf805a766d0ca998dde79bb4", // cpanel-noports
    "1985fb2bc749534be5e1a1e6e02070d3ef9a0b2baeb52d4c21dda239273fff2c", // directadmin
    "d25220500594f130697a5526809e95c35d583d1d234b4e4463ca2f26de5e23ae", // directadmin-noports
    "06e9f064408870ac3ec86ac0b60e1133cc1fbfd94a0bc97be75d4fcd533c34a1", // emby
    "b90ada02268a31a64de74d5f17b048dc7dd2ec883dd10e3514b0f13c1b8c320b", // emby-noports
    "14fa593bd64d2c03df5cf77dd726f72c77a94bb15f712c5e12c5b36feb371faf", // grafana
    "a8ba594e271c71dcd61c20a51d7dd6cff82a65d4e2137b62160c4a4e85578d02", // grafana-noports
    "6e267a87384bec66da713b8a900def6cbe023cf6f5d1ca07d6b4c5bf3cff6657", // home-assistant
    "53ba0161c4d4fb2d571a15dd64dc8e274bb829b55009db1ae679203d9bee20db", // home-assistant-noports
    "4b3aafa9b50cb5fd7c40e23cff1f6ccf014df68ff7e4100c65df2a6fb9a35843", // immich
    "eb92f195922320e47ec7dc9989009503945887b026e127c9467c133b69ae18ee", // immich-noports
    "e2bded685625956061226900daf0853101a00568bde90e93a3017e3c380b46a6", // jellyfin
    "9030e57de54c1c7da365737fc37bbe9a89d44ba5f84c095b615dffe81dcc9c99", // jellyfin-noports
    "0b4c865d43c6e20ae88c88e2eec7f49843f64d8fe090915ae7b65011aa804c84", // nextcloud
    "6c20be45cdce8d33224a1a25ff67a03f3de604d139059b3e93659e611dfce4f0", // nextcloud-noports
    "55b1fc1cd5f832a5a1488895ce3aae10061ae927ff6527a8dc33cabd2e0cf16f", // node-red
    "15cd4ca104437399d1a5961191d2d1a0065841c9e5c5c70b79c1cb8d196b4ce7", // node-red-noports
    "34bb8bc3e51a23d24f58df1cdc6cfb19e4cf649fbbad9ba865a9880ea64f780b", // owncloud
    "22fa0efeeef27ec99c2b3355a404ddc33264b061d9752b00d9d5af22983c564a", // owncloud-noports
    "f174252f0271973eab0458314f1fb4d11254a561cbc2ce99c43a7123f31f6ca7", // plex
    "b2ebd7fb3f9de3afcb82b49188cbf63a758dade17b843381741abf8fbf2a80dd", // plex-noports
    "a37c7e789046be94fb4ceefd58a4dcf62cc71aeabde628576c538c3ee40beff3", // plesk
    "05acba3a1d47072da8e3e6cb088114a89d69a28f25e83a2e19c5af0b973b26a2", // plesk-noports
    "8fafce39d9fe64365645f06b5d2a36566aeeaf733dcd13cd54ee5fb41cd4a338", // portainer
    "391a0de183cda535d008ad3425f74c9e12dcbcf7c8a7d154140aad5d715f4470", // portainer-noports
    "e9b76565a5e1d9f392f0b4823ee3ce286793417721f6b8b88602b90f5bf91b08", // proxmox-ve
    "842dbd8af3d35434d95ec71c0ab7e982d87f471901db14cd63bc9d3dc352f8cd", // proxmox-ve-noports
    "08591cb8335d30f001d127ebab1376175735961d57f03bd809fc47b6f62cec62", // synology-dsm
    "31fdd82a6e5bb6a3bb49c49a4b540a12dc33415b86160aa696ef58a7281187e7", // synology-dsm-noports
    "5e3b85cd78600b4895530c0ebdb59732aa17f7c1e5e23ea58c860e7a301ed53f", // unifi-network
    "9d156f8db11775455d70f1ce6f86996e19f1e38d5fd15bc697aec266ff650d17", // unifi-network-noports
    "d41c9c70f0e071a16e5b7689104add0a9ff665e80d48be9327b1bd9e11aef21f", // webmin
    "eb4a74512f9f314c08dd13cb6f59c1b4f6101f9fe8c917b45c39708a5596507a", // webmin-noports
    "d7207cc3631476fc8f61e9471cdf16f72cb9476f0602663f80898d7da4ab8ce5", // whm
    "da3b47296749ede2da61f00493d5e952b6a944a23018ddb7ff90220d6dec70f3", // whm-noports
};

bool isFormerBuiltIn(const QJsonObject& stored)
{
    const QByteArray text = QJsonDocument(stored).toJson(QJsonDocument::Compact);
    return formerBuiltInFingerprints.contains(QCryptographicHash::hash(text, QCryptographicHash::Sha256).toHex());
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
    list.fingerprints = fingerprintsFromJson(json.value(QStringLiteral("fingerprints")).toArray());
    // A list stored by 1.1.60 to 1.1.67 (only they kept "removed-fingerprints") still holds the fingerprints those
    // versions came with: each one the person did not change and no service uses is left out.
    if (!strict && json.contains(QStringLiteral("removed-fingerprints"))) {
        for (const QJsonValue& value : json.value(QStringLiteral("fingerprints")).toArray()) {
            const QString key = value.toObject().value(QStringLiteral("key")).toString();
            if (isFormerBuiltIn(value.toObject()) && servicesUsing(list, key).isEmpty()) {
                list.fingerprints.removeIf([&key](const Fingerprint& each) { return each.key == key; });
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

bool storedByFormerVersion(const QSettings& settings)
{
    const QJsonObject stored = QJsonDocument::fromJson(settings.value(listKey).toByteArray()).object();
    return stored.contains(QStringLiteral("removed-fingerprints"));
}

void writeServiceList(QSettings& settings, const ServiceList& list)
{
    settings.setValue(listKey, QString::fromUtf8(QJsonDocument(serviceListToJson(list)).toJson(QJsonDocument::Compact)));
}

} // namespace chrono_ip_scanner
