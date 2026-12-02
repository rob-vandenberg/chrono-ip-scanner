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

#pragma once

#include "fingerprint.h"
#include "service_catalog.h"

#include <QHash>
#include <QJsonArray>
#include <QJsonObject>
#include <QList>
#include <QString>
#include <QStringList>

#include <optional>

// --- Version ------------------------------------------------------------
// service_list.h 1.1.64

// --- Version history ----------------------------------------------------
// v1.1.64: The fingerprints file: write, read, add
// v1.1.62: Files of format 3 carry the fingerprints their services use; takeFingerprints
// v1.1.61: typeName, servicesUsing, addPredefinedFingerprint
// v1.1.60: The list holds the fingerprints too
// v1.0.36: addServiceList says which keys of the file became keys of the list
// v1.0.35: The export file; Import with Add
// v1.0.33: Initial release

class QSettings;

namespace chrono_ip_scanner {

// One line of ports of a service: "22, 25, 8876-8889" on TCP.
struct PortLine
{
    QString ports{};
    ServiceProtocol protocol = ServiceProtocol::Tcp;
};

// A group of Settings > Services (REQUIREMENTS.md, B10.4): a folder of services.
struct ServiceGroupEntry
{
    QString key{}; // never changes, also when the group is renamed; a predefined group keeps its catalogue key
    QString name{};
};

// A service of Settings > Services. Every service is the person's to change or delete; a predefined one only
// started out in the list.
struct ServiceEntry
{
    QString key{};   // never changes; what the profiles tick
    QString name{};
    QString group{}; // the key of its group; empty for a service outside any group
    QList<PortLine> lines{};
    QString type = QStringLiteral("generic"); // its service type: how it is asked (service_type.h)

    // Why the service cannot be asked for (no name, ports that are not right); empty when it can.
    QString problem() const;
    // The lowest port of its lines; 0 when none is right.
    quint16 lowestPort() const;
};

struct ServiceList
{
    QList<ServiceGroupEntry> groups{};
    QList<ServiceEntry> services{};
    QList<Fingerprint> fingerprints{};
    QStringList removedFingerprints{}; // predefined fingerprints the person deleted: they stay away

    const Fingerprint* fingerprint(const QString& key) const;

    const ServiceGroupEntry* group(const QString& key) const;
    const ServiceEntry* service(const QString& key) const;
    // The groups, then the services of one group (empty: those outside any group), each sorted by name.
    QList<ServiceGroupEntry> sortedGroups() const;
    QList<ServiceEntry> servicesIn(const QString& groupKey) const;
};

// The list a new installation starts with: the nine groups of the catalogue and their 37 services.
ServiceList predefinedServiceList();
// How many of the group's predefined services the list misses (a service moved to another group is not missing).
int missingPredefined(const ServiceList& list, const QString& groupKey);
// Adds the predefined group when the list misses it, and its predefined services the list misses, into it.
ServiceList withPredefinedGroup(ServiceList list, const QString& groupKey);
// A key for a group or service of the person's own.
QString newServiceKey();
// A service type's name for people: a fingerprint's own name, "Missing fingerprint" when the list no longer has it.
QString typeName(const QString& type, const ServiceList& list);
// Adds a predefined fingerprint in place of the one with its key; when one of the person's own already has its name
// (upper and lower case alike), it comes as "Name (predefined)", so no two share a name.
void addPredefinedFingerprint(ServiceList& list, Fingerprint predefined);
// The names of the services recognized by the fingerprint, sorted.
QStringList servicesUsing(const ServiceList& list, const QString& fingerprintKey);

// The list as JSON: {"groups": [{"key", "name"}], "services": [{"key", "name", "group", "type", "ports": [{"ports",
// "protocol"}]}]}.
QJsonObject serviceListToJson(const ServiceList& list);
// Nothing when it is not such a list; `why` then says what is wrong. Not `strict`: a service that is not right is
// kept as it is (the settings file); `strict`: it makes the list wrong (a file to import).
std::optional<ServiceList> serviceListFromJson(const QJsonObject& json, QString* why, bool strict = true);

// Import... with Add: a group of the same key or name (in any letter case) is the same group; a service of the same
// key, or of the same name in the same group, is replaced where it stands; the rest is added. `renamed` gets the
// file's keys that are now another key of the list, so that the file's profiles keep their ticks.
ServiceList addServiceList(ServiceList mine, const ServiceList& added, QHash<QString, QString>* renamed = nullptr);

// The list with its profiles as one text: {"program": "Chrono IP Scanner", "format": 3, "groups", "services",
// "fingerprints", "profiles"}; every fingerprint and the deleted predefined ones (to compare two lists).
QByteArray scanSetupFile(const ServiceList& list, const QJsonArray& profiles);
// The file Export... and Save profile... write: as scanSetupFile, with only the fingerprints the services use.
QByteArray exportFile(ServiceList list, const QJsonArray& profiles);
// The file's fingerprints its services use join `mine` where it does not have them (by key, or by name in any letter
// case); the file's services then name them as `mine` does. Nothing of `mine` is changed or removed.
void takeFingerprints(ServiceList& mine, ServiceList& file);
// The file Export fingerprints... writes: {"program": "Chrono IP Scanner", "format": 3, "fingerprints"}.
QByteArray fingerprintFile(const QList<Fingerprint>& fingerprints);
// The fingerprints of such a file, or of a services file; nothing when it is neither, and `why` says what is wrong.
std::optional<QList<Fingerprint>> readFingerprintFile(const QByteArray& bytes, QString* why);
// Import fingerprints...: one of the same key, or the same name in any letter case, is replaced by the file's
// (keeping its own key, so the services that name it keep it); the others are added. How many came in.
int addFingerprints(ServiceList& mine, const QList<Fingerprint>& theirs);
struct ScanSetupFile
{
    ServiceList services{};
    QJsonArray profiles{}; // as the file holds them; the profiles read them (scan_profiles.h)
};
// Nothing when it is not such a file; `why` then says what is wrong. A file of 1.0.32 (format 1, the person's own
// services only, their group by its name) is read too.
std::optional<ScanSetupFile> readScanSetupFile(const QByteArray& bytes, QString* why);

// The list as the settings file keeps it. Before 1.0.33 there was none: then the predefined list, with the person's
// own services of 1.0.32 added (into groups of their group's name).
ServiceList readServiceList(const QSettings& settings);
void writeServiceList(QSettings& settings, const ServiceList& list);

// "TCP", "UDP", "TCP+UDP".
QString protocolText(ServiceProtocol protocol);
std::optional<ServiceProtocol> protocolFromText(const QString& text);

} // namespace chrono_ip_scanner
