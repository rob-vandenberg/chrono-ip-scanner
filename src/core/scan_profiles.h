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

#include "service_list.h"
#include "service_probe.h"

#include <QJsonArray>
#include <QList>
#include <QString>
#include <QStringList>

#include <optional>

// --- Version ------------------------------------------------------------
// scan_profiles.h 1.2.73

// --- Version history ----------------------------------------------------
// v1.2.73: defaultSetup reads one file (D-016)
// v1.1.72: A profile ticks a Windows resource by its key; a deleted one is ticked by none
// v1.1.71: addNewProfiles adds the missing ticks to a profile that is there
// v1.1.69: The first run reads the program's files (defaultSetup); All services a profile like the others
// v1.0.41: All services last; Save profile and Load profile
// v1.0.36: Initial release

class QSettings;

namespace chrono_ip_scanner {

inline const QString defaultProfileKey = QStringLiteral("default");
inline const QString allServicesProfileKey = QStringLiteral("all-services");

// What a scan asks every living device (REQUIREMENTS.md, B10.3): the Windows resources and the services ticked. A
// profile only ticks; the services themselves are in Settings > Services.
struct ScanProfile
{
    QString key{};
    QString name{};
    bool shares = false;
    bool netbiosGroup = false;
    bool user = false;
    bool date = false;
    QStringList services{}; // the keys of the services ticked

    // A Windows resource's tick, by its key (service_list.h, resourceKeys).
    bool ticksResource(const QString& resourceKey) const;
    void tickResource(const QString& resourceKey, bool on);

    // Default is always there; it can be changed, not deleted.
    bool isDefault() const { return key == defaultProfileKey; }
    // All services is a profile like the others (the owner); it only keeps its place, last in the lists.
    bool isAllServices() const { return key == allServicesProfileKey; }
};

// An empty Default, for a list that has none; its ticks come from the program's file.
ScanProfile defaultProfile();
// Default first, then the others by name, All services last (the owner).
QList<ScanProfile> sortedProfiles(QList<ScanProfile> profiles);

// The services and the profiles together, as the settings file keeps them.
struct ScanSetup
{
    ServiceList services{};
    QList<ScanProfile> profiles{};

    const ScanProfile* profile(const QString& key) const;
    // How many profiles tick the service.
    int profilesUsing(const QString& serviceKey) const;
    // Takes out of every profile the services the list no longer has.
    void forgetGoneServices();
};

// The services and profiles of the program's file (default_data.h), as at the first run; `read` tells whether it
// could be read.
ScanSetup defaultSetup(bool* read = nullptr);
// Reads both; when the settings file holds none (the first run, or after Delete stored data), defaultSetup(),
// which is written at once when the file could be read.
ScanSetup readScanSetup(QSettings& settings);
void writeScanSetup(QSettings& settings, const ScanSetup& setup);

// The profile the main window has chosen; Default when none, or when it is gone.
QString chosenProfileKey(const QSettings& settings);
void setChosenProfileKey(QSettings& settings, const QString& key);
ScanProfile chosenProfile(QSettings& settings);

// One request per port of every service the profile ticks, in the list's order.
QList<ServiceRequest> requestsFor(const ScanProfile& profile, const ServiceList& services);

QJsonArray profilesToJson(const QList<ScanProfile>& profiles);
// Default is always in what it gives back.
QList<ScanProfile> profilesFromJson(const QJsonArray& json);
// Load profile... and Restore Defaults: a profile of the same name (in any letter case) is replaced; the others are
// added. Services the file names by keys the list does not have are left out.
QList<ScanProfile> addProfiles(QList<ScanProfile> mine, const QList<ScanProfile>& added);
// Import services...: a profile whose key and name (in any letter case) are new is added; a profile that is there
// gets the file's ticks it does not have. Nothing is replaced, no tick is taken off.
QList<ScanProfile> addNewProfiles(QList<ScanProfile> mine, const QList<ScanProfile>& added);

// Save profile...: the profile, the services it ticks and their groups, in the file
// Export... writes, so that another computer gets the services with it.
QByteArray profileFile(const ScanProfile& profile, const ServiceList& services);
// What Load profile... reads: the profiles the file holds and its services. Nothing, with why, when it cannot be read or holds no profile to load.
struct ProfileFile
{
    ServiceList services{};
    QList<ScanProfile> profiles{};
};
std::optional<ProfileFile> readProfileFile(const QByteArray& bytes, QString* why);
// Load profile...: the file's services are added to mine as Import... with Add adds them, then its profiles, ticking
// those services by the keys they have in mine. A profile of the same name replaces mine; one that has the key of a
// profile of mine by another name is added as a new one. firstKey gets the key of the file's first profile.
ScanSetup loadProfiles(ScanSetup mine, const ProfileFile& file, QString* firstKey = nullptr);

} // namespace chrono_ip_scanner
