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

#include <QString>

// --- Version ------------------------------------------------------------
// local_network.h 0.0.6

// --- Version history ----------------------------------------------------
// v0.0.6: Initial release

namespace chrono_ip_scanner {

// The hosts of the network this computer is on, from its first running, non-loopback IPv4 interface
// (REQUIREMENTS.md, B4, the IP button); empty when it has none.
QString thisMachineSubnet();
// The class C network of this computer: its first three numbers, .1 to .254 (the C button).
QString classCSubnet();

} // namespace chrono_ip_scanner
