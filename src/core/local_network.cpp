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

#include "local_network.h"

#include "ip_ranges.h"

#include <QNetworkInterface>

// --- Version ------------------------------------------------------------
// local_network.cpp 0.0.6

// --- Version history ----------------------------------------------------
// v0.0.6: Initial release

namespace chrono_ip_scanner {

namespace {

QNetworkAddressEntry firstEntry()
{
    for (const QNetworkInterface& interface : QNetworkInterface::allInterfaces()) {
        const auto flags = interface.flags();
        if (!flags.testFlag(QNetworkInterface::IsUp) || !flags.testFlag(QNetworkInterface::IsRunning)
            || flags.testFlag(QNetworkInterface::IsLoopBack)) {
            continue;
        }
        for (const QNetworkAddressEntry& entry : interface.addressEntries()) {
            if (entry.ip().protocol() == QAbstractSocket::IPv4Protocol && !entry.ip().isLoopback()) {
                return entry;
            }
        }
    }
    return {};
}

} // namespace

QString thisMachineSubnet()
{
    const QNetworkAddressEntry entry = firstEntry();
    if (entry.ip().isNull()) {
        return {};
    }
    // A network larger than a class B is cut to this computer's class C: no one means to scan millions.
    const int prefix = entry.prefixLength() < 16 ? 24 : entry.prefixLength();
    return networkRange(entry.ip().toIPv4Address(), prefix);
}

QString classCSubnet()
{
    const QNetworkAddressEntry entry = firstEntry();
    if (entry.ip().isNull()) {
        return {};
    }
    return networkRange(entry.ip().toIPv4Address(), 24);
}

} // namespace chrono_ip_scanner
