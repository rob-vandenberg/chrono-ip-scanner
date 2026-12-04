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

#include <QProxyStyle>

class QAction;

// --- Version ------------------------------------------------------------
// indented_menu_style.h 1.2.97

// --- Version history ----------------------------------------------------
// v1.2.97: A step per level: the View menu's Only ticks one or two steps in
// v1.2.96: Initial release: View > Show recognized and Show unrecognized one step in under Show listening

namespace chrono_ip_scanner {

// The application's style for one menu, with the items marked by indentMenuItem() drawn one or more steps in: their tick box,
// text and highlight start a tick box and its spacing further right (the owner's mockup, 4 December 2026).
class IndentedMenuStyle : public QProxyStyle
{
    Q_OBJECT

public:
    using QProxyStyle::QProxyStyle;

    void drawControl(ControlElement element, const QStyleOption* option, QPainter* painter,
                     const QWidget* widget = nullptr) const override;
};

// Marks the item to be drawn `level` steps in by a menu with IndentedMenuStyle.
void indentMenuItem(QAction* action, int level);

} // namespace chrono_ip_scanner
