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
#include <QtGlobal>

#include <optional>

// --- Version ------------------------------------------------------------
// resource_probe.h 1.0.32

// --- Version history ----------------------------------------------------
// v1.0.32: The web check takes its port; FTP and RDP are asked by the service probe
// v0.0.7: Initial release

namespace chrono_ip_scanner {

// The resources a scan asks every living device for (REQUIREMENTS.md, B6.7, B10.3). Each returns nothing when the
// device does not offer it.

// HTTP or HTTPS on the port: the server's own name from its "Server" header (empty when it gives none). The other
// services are asked by the service probe (service_probe.h).
std::optional<DeviceService> webService(quint32 address, quint16 port, bool secure, int milliseconds);
// The shared folders and printers, through the Samba tools (smbclient), as a guest.
QList<DeviceShare> sharesOf(quint32 address, int milliseconds);
// The date, time and time zone the device keeps, through the Samba tools (net time); empty when unknown.
QString dateOf(quint32 address, int milliseconds);

// Reads what the tools and servers answer; for the tests.
QString serverHeader(const QByteArray& response);
QString ftpGreeting(const QByteArray& greeting);
QList<DeviceShare> readShareList(const QByteArray& smbclientOutput);

} // namespace chrono_ip_scanner
