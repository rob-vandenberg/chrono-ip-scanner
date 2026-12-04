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

#include "ip_ranges.h"

#include <QCoreApplication>
#include <QHostAddress>
#include <QRegularExpression>
#include <QSet>

// --- Version ------------------------------------------------------------
// ip_ranges.cpp 1.3.109

// --- Version history ----------------------------------------------------
// v1.3.109: Every shown text translatable, in one sentence with %1 where it was joined, counts with %n (changelist BT)
// v0.0.6: Initial release

namespace chrono_ip_scanner {

namespace {

bool parseAddress(const QString& text, quint32& address)
{
    QHostAddress parsed;
    if (!parsed.setAddress(text) || parsed.protocol() != QAbstractSocket::IPv4Protocol) {
        return false;
    }
    // "10" alone is a valid address to Qt; the box wants four numbers.
    if (text.count(QLatin1Char('.')) != 3) {
        return false;
    }
    address = parsed.toIPv4Address();
    return true;
}

QString text(quint32 address)
{
    return QHostAddress(address).toString();
}

} // namespace

QString networkRange(quint32 network, int prefixLength)
{
    prefixLength = std::clamp(prefixLength, 0, 32);
    const quint32 mask = prefixLength == 0 ? 0 : ~quint32(0) << (32 - prefixLength);
    const quint32 first = network & mask;
    const quint32 last = first | ~mask;
    if (last - first < 2) {
        return first == last ? text(first) : text(first) + QLatin1Char('-') + text(last);
    }
    return text(first + 1) + QLatin1Char('-') + text(last - 1);
}

ParsedRanges parseRanges(const QString& input)
{
    ParsedRanges result;
    QSet<quint32> seen;
    const auto add = [&](quint32 address) {
        if (!seen.contains(address)) {
            seen.insert(address);
            result.addresses.append(address);
        }
        return result.addresses.size() <= largestScan;
    };
    static const QRegularExpression separators(QStringLiteral("[,;\\s]+"));
    for (QString part : input.split(separators, Qt::SkipEmptyParts)) {
        part = part.trimmed();
        quint32 first = 0;
        quint32 last = 0;
        if (const qsizetype slash = part.indexOf(QLatin1Char('/')); slash >= 0) {
            bool isNumber = false;
            const int prefix = part.mid(slash + 1).toInt(&isNumber);
            if (!isNumber || prefix < 0 || prefix > 32 || !parseAddress(part.left(slash), first)) {
                result.error = QCoreApplication::translate("IpRanges", "\"%1\" is not an IP address range.").arg(part);
                return result;
            }
            const QStringList ends = networkRange(first, prefix).split(QLatin1Char('-'));
            parseAddress(ends.first(), first);
            parseAddress(ends.last(), last);
        } else if (const qsizetype dash = part.indexOf(QLatin1Char('-')); dash >= 0) {
            const QString start = part.left(dash);
            const QString end = part.mid(dash + 1);
            if (!parseAddress(start, first)) {
                result.error = QCoreApplication::translate("IpRanges", "\"%1\" is not an IP address range.").arg(part);
                return result;
            }
            bool isNumber = false;
            const int lastByte = end.toInt(&isNumber);
            if (isNumber && lastByte >= 0 && lastByte <= 255) {
                last = (first & 0xFFFFFF00U) | static_cast<quint32>(lastByte);
            } else if (!parseAddress(end, last)) {
                result.error = QCoreApplication::translate("IpRanges", "\"%1\" is not an IP address range.").arg(part);
                return result;
            }
            if (last < first) {
                std::swap(first, last);
            }
        } else {
            if (!parseAddress(part, first)) {
                result.error = QCoreApplication::translate("IpRanges", "\"%1\" is not an IP address.").arg(part);
                return result;
            }
            last = first;
        }
        if (last - first >= static_cast<quint32>(largestScan)) {
            //: %1 is what was typed, %2 the largest number of addresses
            result.error = QCoreApplication::translate("IpRanges", "\"%1\" holds more than %2 addresses.")
                               .arg(part)
                               .arg(largestScan);
            return result;
        }
        for (quint32 address = first;; ++address) {
            if (!add(address)) {
                result.error =
                    QCoreApplication::translate("IpRanges", "The ranges hold more than %1 addresses.").arg(largestScan);
                return result;
            }
            if (address == last) {
                break;
            }
        }
    }
    if (result.addresses.isEmpty() && result.error.isEmpty()) {
        result.error = QCoreApplication::translate("IpRanges", "Type the IP addresses to scan, for example %1.")
                           .arg(QStringLiteral("192.0.2.1-100"));
    }
    return result;
}

} // namespace chrono_ip_scanner
