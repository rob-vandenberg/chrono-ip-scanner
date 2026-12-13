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
// license_file.h 1.5.160

// --- Version history ----------------------------------------------------
// v1.5.160: Initial release (changelist DM)

namespace chrono_ip_scanner {

// The full path of the file LICENSE of the installation package (application-requirements.md, chapter 16 item 5 and
// section 18.2): beside the program on Windows, in the package's documentation folder on Linux, and the project's own
// when the program runs from its source. Empty when there is none.
QString licenseFilePath();

} // namespace chrono_ip_scanner
