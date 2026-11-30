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

#include "device.h"

// --- Version ------------------------------------------------------------
// device.cpp 1.0.32

// --- Version history ----------------------------------------------------
// v1.0.32: Services with a name and a port: serviceName, serviceHeading, serviceAddress
// v0.0.5: Initial release

namespace chrono_ip_scanner {

QString shownName(const Device& device)
{
    if (!device.givenName.isEmpty()) {
        return device.givenName;
    }
    if (!device.name.isEmpty()) {
        return device.name;
    }
    if (!device.address.isNull()) {
        return device.address.toString();
    }
    return device.mac;
}

QString deviceKey(const Device& device)
{
    return device.mac.isEmpty() ? device.address.toString() : device.mac;
}

QString serviceKindName(DeviceService::Kind kind)
{
    switch (kind) {
    case DeviceService::Kind::Other:
        return {};
    case DeviceService::Kind::Http:
        return QStringLiteral("HTTP");
    case DeviceService::Kind::Https:
        return QStringLiteral("HTTPS");
    case DeviceService::Kind::Ftp:
        return QStringLiteral("FTP");
    case DeviceService::Kind::Ssh:
        return QStringLiteral("SSH");
    case DeviceService::Kind::Telnet:
        return QStringLiteral("Telnet");
    case DeviceService::Kind::Rdp:
        return QStringLiteral("RDP");
    }
    return {};
}

QString serviceName(const DeviceService& service)
{
    return service.name.isEmpty() ? serviceKindName(service.kind) : service.name;
}

QString serviceHeading(const DeviceService& service)
{
    return QStringLiteral("%1 (%2)").arg(serviceName(service)).arg(service.port);
}

QString serviceText(const DeviceService& service)
{
    const QString heading = serviceHeading(service);
    return service.banner.isEmpty() ? heading : heading + QStringLiteral(", ") + service.banner;
}

QString serviceAddress(const Device& device, const DeviceService& service)
{
    return device.address.toString() + QLatin1Char(':') + QString::number(service.port);
}

} // namespace chrono_ip_scanner
