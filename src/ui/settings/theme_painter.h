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

#include <QStyle>

class QPainter;
class QStyleOption;
class QStyleOptionComplex;
class QWidget;

// --- Version ------------------------------------------------------------
// theme_painter.h 1.5.133

// --- Version history ----------------------------------------------------
// v1.5.133: The slider and the number box as a whole (changelist CQ)
// v1.5.131: Initial release: the parts Fusion would shade itself, drawn from the named colours (changelist CO)

namespace chrono_ip_scanner {

// The parts Fusion would otherwise shade by itself from the palette, drawn by the program from the theme's named
// colours (application-requirements.md, section 9.3 item 3): button fill and outline, field outlines, frames, column
// headers, scroll bars, the slider groove, tick boxes and round buttons, and menu separators. Each is drawn at its
// real size, its one-pixel lines through the middle of whole pixels, also when the painter is enlarged or reduced
// (section 10.8, trap 14). Each returns false for a part it does not draw.
bool paintThemedPrimitive(QStyle::PrimitiveElement element, const QStyleOption* option, QPainter* painter,
                          const QWidget* widget);
bool paintThemedControl(QStyle::ControlElement element, const QStyleOption* option, QPainter* painter,
                        const QWidget* widget);
// The scroll bar, the slider and the number box, each as a whole.
bool paintThemedComplex(const QStyle* style, QStyle::ComplexControl control, const QStyleOptionComplex* option,
                        QPainter* painter, const QWidget* widget);

} // namespace chrono_ip_scanner
