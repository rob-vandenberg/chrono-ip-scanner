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

#include "wake_on_lan.h"

#include <QHostAddress>
#include <QUdpSocket>

// --- Version ------------------------------------------------------------
// wake_on_lan.cpp 0.0.9

// --- Version history ----------------------------------------------------
// v0.0.9: Initial release

namespace chrono_ip_scanner {

namespace {

constexpr quint16 wakePort = 9;
constexpr int macBytes = 6;
constexpr int repeats = 16;

} // namespace

QByteArray wakeUpPacket(const QString& mac)
{
    QString digits;
    for (const QChar character : mac) {
        if (character.isLetterOrNumber()) {
            digits.append(character);
        }
    }
    const QByteArray address = QByteArray::fromHex(digits.toLatin1());
    if (digits.size() != 2 * macBytes || address.size() != macBytes || address.toHex().toUpper() != digits.toUpper()) {
        return {};
    }
    QByteArray packet(macBytes, char(0xFF));
    for (int copy = 0; copy < repeats; ++copy) {
        packet.append(address);
    }
    return packet;
}

bool sendWakeUp(const QString& mac)
{
    const QByteArray packet = wakeUpPacket(mac);
    if (packet.isEmpty()) {
        return false;
    }
    QUdpSocket socket;
    return socket.writeDatagram(packet, QHostAddress::Broadcast, wakePort) == packet.size();
}

} // namespace chrono_ip_scanner
