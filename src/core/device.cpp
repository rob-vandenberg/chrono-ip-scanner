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
// device.cpp 0.0.5

// --- Version history ----------------------------------------------------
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
    case DeviceService::Kind::Http:
        return QStringLiteral("HTTP");
    case DeviceService::Kind::Https:
        return QStringLiteral("HTTPS");
    case DeviceService::Kind::Ftp:
        return QStringLiteral("FTP");
    case DeviceService::Kind::Rdp:
        return QStringLiteral("RDP");
    }
    return {};
}

QString serviceText(const DeviceService& service)
{
    const QString kind = serviceKindName(service.kind);
    return service.banner.isEmpty() ? kind : kind + QStringLiteral(", ") + service.banner;
}

} // namespace chrono_ip_scanner
