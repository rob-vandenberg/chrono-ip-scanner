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

#include <QByteArray>
#include <QString>
#include <QtGlobal>

// --- Version ------------------------------------------------------------
// name_lookup.h 0.0.7

// --- Version history ----------------------------------------------------
// v0.0.7: Initial release

namespace chrono_ip_scanner {

// The name the DNS gives an address (its PTR record), without the trailing dot; empty when it has none.
QString dnsName(quint32 address);

// What a device tells about itself in NetBIOS (REQUIREMENTS.md, B6.5, B10.3).
struct NetbiosNames
{
    QString name{};  // the computer's name
    QString group{}; // its workgroup or domain
    QString user{};  // the user signed in, where the device still tells it
};

// Asks the device for its NetBIOS names (a node status request on UDP port 137).
NetbiosNames netbiosNames(quint32 address, int milliseconds);
// Reads a node status answer; for the tests.
NetbiosNames readNodeStatus(const QByteArray& answer);

} // namespace chrono_ip_scanner
