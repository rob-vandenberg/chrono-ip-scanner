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

#include "indented_menu_style.h"

#include <QAction>
#include <QMenu>
#include <QStyleOptionMenuItem>

// --- Version ------------------------------------------------------------
// indented_menu_style.cpp 1.2.97

// --- Version history ----------------------------------------------------
// v1.2.97: A step per level: the View menu's Only ticks one or two steps in
// v1.2.96: Initial release: View > Show recognized and Show unrecognized one step in under Show listening

namespace chrono_ip_scanner {

namespace {

constexpr const char* indentedProperty = "chrono-indented";

} // namespace

void IndentedMenuStyle::drawControl(ControlElement element, const QStyleOption* option, QPainter* painter,
                                    const QWidget* widget) const
{
    const auto* menu = qobject_cast<const QMenu*>(widget);
    const auto* item = qstyleoption_cast<const QStyleOptionMenuItem*>(option);
    if (element == CE_MenuItem && menu != nullptr && item != nullptr) {
        const QAction* action = menu->actionAt(item->rect.center());
        const int level = action != nullptr ? action->property(indentedProperty).toInt() : 0;
        if (level > 0) {
            QStyleOptionMenuItem moved(*item);
            const int step = pixelMetric(PM_IndicatorWidth, nullptr, widget)
                             + pixelMetric(PM_CheckBoxLabelSpacing, nullptr, widget);
            moved.rect.setLeft(moved.rect.left() + level * step);
            QProxyStyle::drawControl(element, &moved, painter, widget);
            return;
        }
    }
    QProxyStyle::drawControl(element, option, painter, widget);
}

void indentMenuItem(QAction* action, int level)
{
    action->setProperty(indentedProperty, level);
}

} // namespace chrono_ip_scanner
