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

#include <QList>
#include <QString>
#include <QtGlobal>

// --- Version ------------------------------------------------------------
// ip_ranges.h 0.0.6

// --- Version history ----------------------------------------------------
// v0.0.6: Initial release

namespace chrono_ip_scanner {

// The addresses of the range box (REQUIREMENTS.md, B5.1): single addresses, ranges "192.0.2.1-100" and
// "192.0.2.1-192.0.2.100", and networks "192.0.2.0/24", separated by commas, spaces or semicolons.
struct ParsedRanges
{
    QList<quint32> addresses{}; // IPv4, in the order typed, each once
    QString error{};            // empty when every part was understood
};

// At most this many addresses in one scan, so a typing error never starts a scan of millions.
inline constexpr int largestScan = 65536;

ParsedRanges parseRanges(const QString& text);
// The hosts of a network: its first and last address left out where it has more than two.
QString networkRange(quint32 network, int prefixLength);

} // namespace chrono_ip_scanner
