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

#include "service_type.h"

#include <QCoreApplication>

// --- Version ------------------------------------------------------------
// service_type.cpp 1.3.111

// --- Version history ----------------------------------------------------
// v1.3.111: Generic is kept untranslated: typeName shows it in the language in use (changelist BW)
// v1.0.34: Initial release

namespace chrono_ip_scanner {

namespace {

using Kind = DeviceService::Kind;
using Ask = ServiceAsk;
constexpr auto tcp = ServiceProtocol::Tcp;
constexpr auto udp = ServiceProtocol::Udp;
constexpr auto both = ServiceProtocol::TcpAndUdp;

QList<ServiceType> makeTypes()
{
    return {
        {"generic", QT_TRANSLATE_NOOP("ServiceTypes", "Generic"), 0, tcp, Ask::Connect, Kind::Other},
        {"http", "HTTP", 80, tcp, Ask::Http, Kind::Http},
        {"https", "HTTPS", 443, tcp, Ask::Https, Kind::Https},
        {"smtp", "SMTP", 25, tcp, Ask::Greeting, Kind::Other},
        {"submission", "Submission", 587, tcp, Ask::Greeting, Kind::Other},
        {"smtps", "SMTPS", 465, tcp, Ask::Connect, Kind::Other},
        {"pop3", "POP3", 110, tcp, Ask::Greeting, Kind::Other},
        {"pop3s", "POP3S", 995, tcp, Ask::Connect, Kind::Other},
        {"imap", "IMAP", 143, tcp, Ask::Greeting, Kind::Other},
        {"imaps", "IMAPS", 993, tcp, Ask::Connect, Kind::Other},
        {"ssh", "SSH", 22, tcp, Ask::Greeting, Kind::Ssh},
        {"telnet", "Telnet", 23, tcp, Ask::Connect, Kind::Telnet},
        {"rdp", "RDP", 3389, tcp, Ask::Connect, Kind::Rdp},
        {"vnc", "VNC", 5900, tcp, Ask::Connect, Kind::Other},
        {"ftp", "FTP", 21, tcp, Ask::Greeting, Kind::Ftp},
        {"ftps", "FTPS", 990, tcp, Ask::Connect, Kind::Other},
        {"dns", "DNS", 53, both, Ask::Dns, Kind::Other},
        {"ntp", "NTP", 123, udp, Ask::Ntp, Kind::Other},
        {"snmp", "SNMP", 161, udp, Ask::Snmp, Kind::Other},
        {"mdns", "mDNS", 5353, udp, Ask::Mdns, Kind::Other},
        {"upnp", "UPnP", 1900, udp, Ask::Upnp, Kind::Other},
    };
}

} // namespace

const QList<ServiceType>& serviceTypes()
{
    static const QList<ServiceType> types = makeTypes();
    return types;
}

const ServiceType& serviceType(const QString& key)
{
    for (const ServiceType& type : serviceTypes()) {
        if (type.key == key) {
            return type;
        }
    }
    return serviceTypes().first();
}

const ServiceType& typeForPort(quint16 port)
{
    for (const ServiceType& type : serviceTypes()) {
        if (type.port != 0 && type.port == port) {
            return type;
        }
    }
    return serviceTypes().first();
}

} // namespace chrono_ip_scanner
