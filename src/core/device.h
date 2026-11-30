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

#include <QDateTime>
#include <QHostAddress>
#include <QList>
#include <QString>

// --- Version ------------------------------------------------------------
// device.h 0.0.5

// --- Version history ----------------------------------------------------
// v0.0.5: Initial release

namespace chrono_ip_scanner {

// What a scan found out about an address (REQUIREMENTS.md, B6.5).
enum class DeviceStatus {
    Unknown, // not scanned yet, or nothing answered and nothing is known
    Alive,   // it answered
    Dead,    // it answered before, or is a favorite, and did not answer now
};

// A service a device offers, shown as a row under it (B6.7): "HTTP, Apache/2".
struct DeviceService
{
    enum class Kind { Http, Https, Ftp, Rdp };
    Kind kind = Kind::Http;
    quint16 port = 0;
    QString banner{}; // what the server tells about itself; may be empty
};

// A shared folder or printer of a device, shown as a row under it (B6.7).
struct DeviceShare
{
    QString name{};
    bool isPrinter = false;
    QString remark{};
};

struct Device
{
    QHostAddress address{};
    DeviceStatus status = DeviceStatus::Unknown;
    QString name{};          // DNS or NetBIOS name; empty when none was found
    QString netbiosGroup{};
    QString manufacturer{};
    QString mac{};           // "00:11:22:33:44:55", upper case; empty when unknown
    QString user{};          // the active user, when that resource is scanned
    QString date{};          // the date, time and time zone it reports, when that resource is scanned
    QString comment{};       // the person's own, kept per device
    QString givenName{};     // a name the person gave it (Rename), kept per device
    QList<DeviceService> services{};
    QList<DeviceShare> shares{};
};

// The name the list shows: the person's own, else the found one, else the IP address, else the MAC address.
QString shownName(const Device& device);
// The key a device's own name and comment are kept under: its MAC address, or its IP address without one.
QString deviceKey(const Device& device);
// "HTTP", "HTTPS", "FTP", "RDP".
QString serviceKindName(DeviceService::Kind kind);
// "HTTP, Apache/2"; just "HTTP" without a banner.
QString serviceText(const DeviceService& service);

} // namespace chrono_ip_scanner
