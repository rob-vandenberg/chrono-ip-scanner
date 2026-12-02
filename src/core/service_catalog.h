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

#include "device.h"

#include <QList>
#include <QString>

// --- Version ------------------------------------------------------------
// service_catalog.h 1.1.60

// --- Version history ----------------------------------------------------
// v1.1.60: A service recognized by a fingerprint
// v1.0.33: Every group has a key
// v1.0.32: Initial release

class QSettings;

namespace chrono_ip_scanner {

// Which protocol a service is asked on.
enum class ServiceProtocol { Tcp, Udp, TcpAndUdp };

// How a service is asked whether it is there (REQUIREMENTS.md, B6.7).
enum class ServiceAsk {
    Connect,  // a TCP connection that is taken
    Greeting, // a TCP connection, and the first line the server sends (SSH, SMTP, POP3, IMAP, FTP)
    Http,     // a HEAD request; the "Server" header
    Https,    // the same, encrypted
    Dns,      // a query for the root's name servers
    Ntp,      // a time request
    Snmp,     // the system description, with the community "public"
    Mdns,     // a query for the services the device announces
    Upnp,     // an SSDP search; the "Server" header
    Empty,    // an empty datagram (the person's own UDP services): shown only when it answers
    Fingerprint, // a TCP connection that holds a fingerprint's conversation to the end (B10.6)
};

// A service of the catalogue in Settings > Services (B10.4).
struct CatalogService
{
    QString id{};   // its key in the settings file: "services/<id>"
    QString name{}; // "SMTP"
    quint16 port = 0;
    ServiceProtocol protocol = ServiceProtocol::Tcp;
    ServiceAsk ask = ServiceAsk::Connect;
    DeviceService::Kind kind = DeviceService::Kind::Other;
    bool byDefault = false;
    QString formerKey{}; // its tick in Settings > Resources before 1.0.32; empty for a new one
};

struct ServiceGroup
{
    QString key{};  // "web": what a services list and its profiles know the group by
    QString name{}; // "Web"
    QList<CatalogService> services{};
};

// The nine groups, in the order of the tree: Web, Email, Remote access, File transfer, Name and time, Printing,
// Directory, Databases, Network devices.
const QList<ServiceGroup>& serviceCatalog();

// The tree's caption of a service: "SMTP (25)", "NTP (123, UDP)", "DNS (53, TCP and UDP)".
QString catalogCaption(const CatalogService& service);

// The settings key of a service's tick.
QString catalogKey(const CatalogService& service);
// Whether the service is ticked: its own tick; else its tick in Settings > Resources from before 1.0.32; else its
// standard value.
bool isTicked(const QSettings& settings, const CatalogService& service);

} // namespace chrono_ip_scanner
