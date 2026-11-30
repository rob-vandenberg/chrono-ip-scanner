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

#include <QtGlobal>

// --- Version ------------------------------------------------------------
// probe.h 0.0.6

// --- Version history ----------------------------------------------------
// v0.0.6: Initial release

namespace chrono_ip_scanner {

// One ICMP echo through Linux's unprivileged ping socket (no root needed where net.ipv4.ping_group_range allows the
// person's group, the default on current distributions). True when the address answered within the time.
bool answersPing(quint32 address, int milliseconds);
// True when the address answers on this TCP port: it accepts, or it refuses (a refusal comes from a living device).
bool answersTcp(quint32 address, quint16 port, int milliseconds);

} // namespace chrono_ip_scanner
