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

#include "port_list.h"

#include <QCoreApplication>
#include <QStringList>

#include <algorithm>
#include <optional>
#include <vector>

// --- Version ------------------------------------------------------------
// port_list.cpp 1.3.109

// --- Version history ----------------------------------------------------
// v1.3.109: Every shown text translatable, in one sentence with %1 where it was joined, counts with %n (changelist BT)
// v1.0.32: Initial release

namespace chrono_ip_scanner {

namespace {

// A port: only digits, 1 to 65535.
std::optional<quint16> readPort(const QString& text)
{
    if (text.isEmpty() || !std::all_of(text.cbegin(), text.cend(), [](QChar c) { return c.isDigit(); })) {
        return std::nullopt;
    }
    bool ok = false;
    const uint value = text.toUInt(&ok);
    if (!ok || value < 1 || value > 65535) {
        return std::nullopt;
    }
    return static_cast<quint16>(value);
}

} // namespace

quint16 PortList::lowest() const
{
    if (!isValid() || ranges.isEmpty()) {
        return 0;
    }
    quint16 low = ranges.first().first;
    for (const PortRange& range : ranges) {
        low = std::min(low, range.first);
    }
    return low;
}

QList<quint16> PortList::ports() const
{
    std::vector<bool> seen(65536, false);
    for (const PortRange& range : ranges) {
        for (uint port = range.first; port <= range.last; ++port) {
            seen[port] = true;
        }
    }
    QList<quint16> all;
    for (uint port = 1; port <= 65535; ++port) {
        if (seen[port]) {
            all.append(static_cast<quint16>(port));
        }
    }
    return all;
}

PortList readPortList(const QString& text)
{
    PortList list;
    if (text.trimmed().isEmpty()) {
        list.error = QCoreApplication::translate("PortList", "Type one or more ports, for example 22, 25, 8876-8889.");
        return list;
    }
    const QStringList parts = text.split(QLatin1Char(','));
    for (const QString& raw : parts) {
        const QString part = raw.trimmed();
        if (part.isEmpty()) {
            list.error = QCoreApplication::translate("PortList",
                                                     "There is an empty place between two commas, or a comma at the end.");
            list.ranges.clear();
            return list;
        }
        const QStringList ends = part.split(QLatin1Char('-'));
        if (ends.size() > 2) {
            list.error = QCoreApplication::translate("PortList", "\"%1\" is not a port or a range of ports.").arg(part);
            list.ranges.clear();
            return list;
        }
        const std::optional<quint16> first = readPort(ends.first().trimmed());
        const std::optional<quint16> last = ends.size() == 2 ? readPort(ends.last().trimmed()) : first;
        if (!first || !last) {
            list.error =
                QCoreApplication::translate("PortList", "\"%1\" is not a port: ports run from 1 to 65535.").arg(part);
            list.ranges.clear();
            return list;
        }
        if (*first > *last) {
            list.error = QCoreApplication::translate("PortList",
                                                     "The range \"%1\" runs backwards: write the lower port first.")
                             .arg(part);
            list.ranges.clear();
            return list;
        }
        list.ranges.append({.first = *first, .last = *last});
    }
    return list;
}

} // namespace chrono_ip_scanner
