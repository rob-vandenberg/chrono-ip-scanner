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

#include "service_catalog.h"

#include <QCoreApplication>
#include <QSettings>

// --- Version ------------------------------------------------------------
// service_catalog.cpp 1.0.33

// --- Version history ----------------------------------------------------
// v1.0.33: Every group has a key
// v1.0.32: Initial release

namespace chrono_ip_scanner {

namespace {

using Kind = DeviceService::Kind;
using Ask = ServiceAsk;
constexpr auto tcp = ServiceProtocol::Tcp;
constexpr auto udp = ServiceProtocol::Udp;
constexpr auto both = ServiceProtocol::TcpAndUdp;

QString group(const char* name)
{
    return QCoreApplication::translate("ServiceGroups", name);
}

QList<ServiceGroup> makeCatalog()
{
    // HTTP, HTTPS, FTP and RDP were ticks of Settings > Resources: they keep the person's tick and its standard.
    return {
        {"web", group(QT_TRANSLATE_NOOP("ServiceGroups", "Web")),
         {{"http", "HTTP", 80, tcp, Ask::Http, Kind::Http, true, "resources/http"},
          {"https", "HTTPS", 443, tcp, Ask::Https, Kind::Https, true, "resources/https"},
          {"http-8080", "HTTP", 8080, tcp, Ask::Http, Kind::Http, false, {}},
          {"https-8443", "HTTPS", 8443, tcp, Ask::Https, Kind::Https, false, {}}}},
        {"email", group(QT_TRANSLATE_NOOP("ServiceGroups", "Email")),
         {{"smtp", "SMTP", 25, tcp, Ask::Greeting, Kind::Other, false, {}},
          {"smtps", "SMTPS", 465, tcp, Ask::Connect, Kind::Other, false, {}},
          {"submission", "Submission", 587, tcp, Ask::Greeting, Kind::Other, false, {}},
          {"pop3", "POP3", 110, tcp, Ask::Greeting, Kind::Other, false, {}},
          {"pop3s", "POP3S", 995, tcp, Ask::Connect, Kind::Other, false, {}},
          {"imap", "IMAP", 143, tcp, Ask::Greeting, Kind::Other, false, {}},
          {"imaps", "IMAPS", 993, tcp, Ask::Connect, Kind::Other, false, {}}}},
        {"remote-access", group(QT_TRANSLATE_NOOP("ServiceGroups", "Remote access")),
         {{"ssh", "SSH", 22, tcp, Ask::Greeting, Kind::Ssh, false, {}},
          {"telnet", "Telnet", 23, tcp, Ask::Connect, Kind::Telnet, false, {}},
          {"rdp", "RDP", 3389, tcp, Ask::Connect, Kind::Rdp, false, "resources/rdp"},
          {"vnc", "VNC", 5900, tcp, Ask::Connect, Kind::Other, false, {}}}},
        {"file-transfer", group(QT_TRANSLATE_NOOP("ServiceGroups", "File transfer")),
         {{"ftp", "FTP", 21, tcp, Ask::Greeting, Kind::Ftp, true, "resources/ftp"},
          {"ftps", "FTPS", 990, tcp, Ask::Connect, Kind::Other, false, {}},
          {"nfs", "NFS", 2049, tcp, Ask::Connect, Kind::Other, false, {}},
          {"rsync", "rsync", 873, tcp, Ask::Connect, Kind::Other, false, {}}}},
        {"name-and-time", group(QT_TRANSLATE_NOOP("ServiceGroups", "Name and time")),
         {{"dns", "DNS", 53, both, Ask::Dns, Kind::Other, false, {}},
          {"ntp", "NTP", 123, udp, Ask::Ntp, Kind::Other, false, {}},
          {"mdns", "mDNS", 5353, udp, Ask::Mdns, Kind::Other, false, {}}}},
        {"printing", group(QT_TRANSLATE_NOOP("ServiceGroups", "Printing")),
         {{"ipp", "IPP", 631, tcp, Ask::Connect, Kind::Other, false, {}},
          {"lpd", "LPD", 515, tcp, Ask::Connect, Kind::Other, false, {}},
          {"raw-printing", "Raw printing", 9100, tcp, Ask::Connect, Kind::Other, false, {}}}},
        {"directory", group(QT_TRANSLATE_NOOP("ServiceGroups", "Directory")),
         {{"ldap", "LDAP", 389, tcp, Ask::Connect, Kind::Other, false, {}},
          {"ldaps", "LDAPS", 636, tcp, Ask::Connect, Kind::Other, false, {}},
          {"kerberos", "Kerberos", 88, tcp, Ask::Connect, Kind::Other, false, {}}}},
        {"databases", group(QT_TRANSLATE_NOOP("ServiceGroups", "Databases")),
         {{"mysql", "MySQL", 3306, tcp, Ask::Connect, Kind::Other, false, {}},
          {"postgresql", "PostgreSQL", 5432, tcp, Ask::Connect, Kind::Other, false, {}},
          {"sql-server", "SQL Server", 1433, tcp, Ask::Connect, Kind::Other, false, {}},
          {"redis", "Redis", 6379, tcp, Ask::Connect, Kind::Other, false, {}},
          {"mongodb", "MongoDB", 27017, tcp, Ask::Connect, Kind::Other, false, {}}}},
        {"network-devices", group(QT_TRANSLATE_NOOP("ServiceGroups", "Network devices")),
         {{"snmp", "SNMP", 161, udp, Ask::Snmp, Kind::Other, false, {}},
          {"upnp", "UPnP", 1900, udp, Ask::Upnp, Kind::Other, false, {}},
          {"mqtt", "MQTT", 1883, tcp, Ask::Connect, Kind::Other, false, {}},
          {"mqtt-tls", "MQTT TLS", 8883, tcp, Ask::Connect, Kind::Other, false, {}}}},
    };
}

} // namespace

const QList<ServiceGroup>& serviceCatalog()
{
    static const QList<ServiceGroup> catalog = makeCatalog();
    return catalog;
}

QString catalogCaption(const CatalogService& service)
{
    switch (service.protocol) {
    case ServiceProtocol::Tcp:
        break;
    case ServiceProtocol::Udp:
        return QCoreApplication::translate("ServiceGroups", "%1 (%2, UDP)").arg(service.name).arg(service.port);
    case ServiceProtocol::TcpAndUdp:
        return QCoreApplication::translate("ServiceGroups", "%1 (%2, TCP and UDP)").arg(service.name).arg(service.port);
    }
    return QStringLiteral("%1 (%2)").arg(service.name).arg(service.port);
}

QString catalogKey(const CatalogService& service)
{
    return QStringLiteral("services/") + service.id;
}

bool isTicked(const QSettings& settings, const CatalogService& service)
{
    const QString key = catalogKey(service);
    if (settings.contains(key)) {
        return settings.value(key).toBool();
    }
    if (!service.formerKey.isEmpty() && settings.contains(service.formerKey)) {
        return settings.value(service.formerKey).toBool();
    }
    return service.byDefault;
}

} // namespace chrono_ip_scanner
