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

#include "arp_table.h"

#include <QFile>
#include <QHostAddress>
#include <QRegularExpression>

// --- Version ------------------------------------------------------------
// arp_table.cpp 0.0.6

// --- Version history ----------------------------------------------------
// v0.0.6: Initial release

namespace chrono_ip_scanner {

namespace {

// The flag of a complete entry, in the kernel's table.
constexpr int completeFlag = 0x2;

} // namespace

QHash<quint32, QString> readArpTable(const QString& path)
{
    QHash<quint32, QString> table;
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return table;
    }
    static const QRegularExpression spaces(QStringLiteral("\\s+"));
    file.readLine(); // the column names
    while (!file.atEnd()) {
        const QStringList parts = QString::fromLatin1(file.readLine()).trimmed().split(spaces);
        if (parts.size() < 4) {
            continue;
        }
        bool isNumber = false;
        const int flags = parts.at(2).toInt(&isNumber, 16);
        const QHostAddress address(parts.at(0));
        const QString mac = parts.at(3).toUpper();
        if (!isNumber || (flags & completeFlag) == 0 || address.isNull() || mac == QLatin1String("00:00:00:00:00:00")) {
            continue;
        }
        table.insert(address.toIPv4Address(), mac);
    }
    return table;
}

} // namespace chrono_ip_scanner
