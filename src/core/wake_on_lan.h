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

// --- Version ------------------------------------------------------------
// wake_on_lan.h 0.0.9

// --- Version history ----------------------------------------------------
// v0.0.9: Initial release

namespace chrono_ip_scanner {

// The wake-up packet for a MAC address (REQUIREMENTS.md, B7.2.5): six bytes 0xFF, then the address sixteen times.
// Empty when the text is not a MAC address.
QByteArray wakeUpPacket(const QString& mac);
// Sends it to the whole local network, on UDP port 9; false when it could not be sent.
bool sendWakeUp(const QString& mac);

} // namespace chrono_ip_scanner
