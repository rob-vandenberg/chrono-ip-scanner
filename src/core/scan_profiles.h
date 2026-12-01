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

// --- Version ------------------------------------------------------------
// scan_profiles.h 1.0.36

// --- Version history ----------------------------------------------------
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

    // Default is always there; it can be changed, not deleted.
    bool isDefault() const { return key == defaultProfileKey; }
    // All services is always there and ticks every service: it can be neither changed nor deleted.
    bool isAllServices() const { return key == allServicesProfileKey; }
};

// What a new installation has: Default (the reference program's ticks), All services, then Web, Email, Remote
// access, Windows, Printers, Network devices and Quick.
QList<ScanProfile> predefinedProfiles();
// Default as it starts: shared folders, NetBIOS group, HTTP, HTTPS and FTP.
ScanProfile defaultProfile();
// Default and All services first, then the others by name.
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

// Reads both; before 1.0.36 there were none: then the predefined ones, with the person's 1.0.32 ticks (Settings >
// Resources, Services and Custom services) in Default, and writes them.
ScanSetup readScanSetup(QSettings& settings);
void writeScanSetup(QSettings& settings, const ScanSetup& setup);

// The profile the main window has chosen; Default when none, or when it is gone.
QString chosenProfileKey(const QSettings& settings);
void setChosenProfileKey(QSettings& settings, const QString& key);
ScanProfile chosenProfile(QSettings& settings);

// One request per port of every service the profile ticks (All services: every service), in the list's order.
QList<ServiceRequest> requestsFor(const ScanProfile& profile, const ServiceList& services);

QJsonArray profilesToJson(const QList<ScanProfile>& profiles);
// Default and All services are always in what it gives back.
QList<ScanProfile> profilesFromJson(const QJsonArray& json);
// Import... with Add: a profile of the same name (in any letter case) is replaced; the others are added. Services
// the file names by keys the list does not have are left out.
QList<ScanProfile> addProfiles(QList<ScanProfile> mine, const QList<ScanProfile>& added);

} // namespace chrono_ip_scanner
