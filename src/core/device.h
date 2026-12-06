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
// device.h 1.3.120

// --- Version history ----------------------------------------------------
// v1.3.120: A row shows what its conversation's SHOW steps found: "HTTPS (443) VMware ESXi 6.7.0 build-15160138"
// v1.2.74: A row whose conversation did not match keeps the service's name: "..., not recognized"
// v1.2.97: portsAsked: whether the device's ports were asked
// v1.1.69: A service row knows the fingerprint that recognized it
// v1.0.32: A service has a name, a protocol and a known kind for the Tools
// v0.0.5: Initial release

namespace chrono_ip_scanner {

// What a scan found out about an address (REQUIREMENTS.md, B6.5).
enum class DeviceStatus {
    Unknown, // not scanned yet, or nothing answered and nothing is known
    Alive,   // it answered
    Dead,    // it answered before, or is a favorite, and did not answer now
};

// A service a device offers, shown as a row under it (B6.7): "SMTP (25), ESMTP Postfix"; "SMTP (25) Exim".
struct DeviceService
{
    // The services the Tools can open (B7.2); every other service is Other.
    enum class Kind { Other, Http, Https, Ftp, Ssh, Telnet, Rdp };
    enum class Protocol { Tcp, Udp };
    QString name{};   // "SMTP", or the person's own name for a service of their own
    Kind kind = Kind::Other;
    quint16 port = 0; // the port that answered
    Protocol protocol = Protocol::Tcp;
    QString banner{}; // what the server tells about itself; may be empty
    QString recognized{}; // the fingerprint its conversation recognized ("Exim"); empty when none (B10.6)
    QString unrecognized{}; // the service whose conversation the port answered but did not match ("Emby"); empty when none
    QString shown{}; // what the conversation's SHOW steps found ("6.7.0 build-15160138"); empty when none (B10.6)
};

// What follows a service whose conversation did not match: "HTTPS (8096) Emby, not recognized" (the owner, B6.7).
QString notRecognizedText();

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
    // Its ports were asked: listening with a row under it, silent without; not asked (Quick) is neither (the owner,
    // 4 December 2026).
    bool portsAsked = false;
};

// The name the list shows: the person's own, else the found one, else the IP address, else the MAC address.
QString shownName(const Device& device);
// The key a device's own name and comment are kept under: its MAC address, or its IP address without one.
QString deviceKey(const Device& device);
// "HTTP", "HTTPS", "FTP", "SSH", "Telnet", "RDP"; empty for Other.
QString serviceKindName(DeviceService::Kind kind);
// The service's name; the name of its kind where it has none (a favorites file of an earlier version).
QString serviceName(const DeviceService& service);
// "SMTP (25)".
QString serviceHeading(const DeviceService& service);
// "SMTP (25), ESMTP Postfix"; just "SMTP (25)" without a banner.
QString serviceText(const DeviceService& service);
// "192.0.2.10:5432".
QString serviceAddress(const Device& device, const DeviceService& service);

} // namespace chrono_ip_scanner
