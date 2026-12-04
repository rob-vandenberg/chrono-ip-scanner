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

#ifdef Q_OS_WIN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <iphlpapi.h>
#endif

// --- Version ------------------------------------------------------------
// arp_table.cpp 1.2.105

// --- Version history ----------------------------------------------------
// v1.2.105: Windows (D-017): the system's own neighbour table
// v0.0.6: Initial release

namespace chrono_ip_scanner {

namespace {

// The flag of a complete entry, in the kernel's table.
constexpr int completeFlag = 0x2;

} // namespace

#ifdef Q_OS_WIN

// Windows (D-017): the system's own neighbour table; the file of the Linux kernel does not exist there.
QHash<quint32, QString> readArpTable(const QString& path)
{
    Q_UNUSED(path);
    QHash<quint32, QString> table;
    MIB_IPNET_TABLE2* rows = nullptr;
    if (::GetIpNetTable2(AF_INET, &rows) != NO_ERROR || rows == nullptr) {
        return table;
    }
    for (ULONG at = 0; at < rows->NumEntries; ++at) {
        const MIB_IPNET_ROW2& row = rows->Table[at];
        if (row.PhysicalAddressLength != 6 || row.State == NlnsUnreachable || row.State == NlnsIncomplete) {
            continue;
        }
        QStringList bytes;
        for (ULONG part = 0; part < row.PhysicalAddressLength; ++part) {
            bytes.append(QStringLiteral("%1").arg(row.PhysicalAddress[part], 2, 16, QLatin1Char('0')).toUpper());
        }
        const QString mac = bytes.join(QLatin1Char(':'));
        if (mac == QLatin1String("00:00:00:00:00:00") || mac == QLatin1String("FF:FF:FF:FF:FF:FF")) {
            continue;
        }
        table.insert(ntohl(row.Address.Ipv4.sin_addr.s_addr), mac);
    }
    ::FreeMibTable(rows);
    return table;
}

#else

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

#endif

} // namespace chrono_ip_scanner
