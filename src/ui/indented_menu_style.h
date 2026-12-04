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

class QStyle;
class QStyleOption;
class QStyleOptionMenuItem;
class QWidget;

class QAction;

// --- Version ------------------------------------------------------------
// indented_menu_style.h 1.2.98

// --- Version history ----------------------------------------------------
// v1.2.98: No style of its own: the program's style (ScaledStyle) draws the steps, so the menu keeps its outlined
//          tick boxes and its scaling
// v1.2.97: A step per level: the View menu's Only ticks one or two steps in
// v1.2.96: Initial release: View > Show recognized and Show unrecognized one step in under Show listening

namespace chrono_ip_scanner {

// The View menu's Only ticks stand one or two steps in (the owner's mockup, 4 December 2026): the program's own style
// draws a marked item's tick box, text and highlight a tick box and its spacing further right per step.

// Marks the menu item to be drawn `level` steps in.
void indentMenuItem(QAction* action, int level);
// For a menu item marked by indentMenuItem: its option moved right by its steps into `moved`, and true.
bool indentedMenuItem(const QStyle& style, const QStyleOption* option, const QWidget* widget,
                      QStyleOptionMenuItem* moved);

} // namespace chrono_ip_scanner
