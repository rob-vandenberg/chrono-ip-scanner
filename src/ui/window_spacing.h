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

// --- Version ------------------------------------------------------------
// window_spacing.h 1.1.66

// --- Version history ----------------------------------------------------
// v1.1.66: Initial release: the spacing standard for every window but the main one

class QBoxLayout;

namespace chrono_ip_scanner {

// The spacing standard (APPLICATION-REQUIREMENTS.md, section 2.5), scaled: 12 pixels between the window's edge and
// its content on all four sides, and 24 above the row of buttons, which is the layout's last item. Six between two
// buttons comes from the program's style.
void applySpacingStandard(QBoxLayout* windowLayout);

// The same for every message box of Qt (QMessageBox), from the moment it shows.
void spaceMessageBoxes();

} // namespace chrono_ip_scanner
