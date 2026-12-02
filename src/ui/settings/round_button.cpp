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

#include "settings/round_button.h"

#include <QPainter>
#include <QPainterPath>

#include <algorithm>

// --- Version ------------------------------------------------------------
// round_button.cpp 1.0.56

// --- Version history ----------------------------------------------------
// v1.0.56: Text centred on what is seen
// v1.0.55: Initial release

namespace chrono_ip_scanner {

namespace {

// A shade off the background: darker on a light one, lighter on a dark one, so it is seen in both themes.
QColor shade(const QColor& background, int steps)
{
    return background.lightness() >= 128 ? background.darker(100 + 12 * steps) : background.lighter(100 + 35 * steps);
}

} // namespace

RoundButton::RoundButton(QWidget* parent)
    : QToolButton(parent)
{
    setAutoRaise(true);
    setAttribute(Qt::WA_Hover);
}

void RoundButton::paintEvent(QPaintEvent*)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    const int side = std::min(width(), height());
    const QRectF circle(QPointF((width() - side) / 2.0, (height() - side) / 2.0), QSizeF(side, side));
    const QColor background = palette().color(QPalette::Window);
    const bool hovered = underMouse() && isEnabled();
    // Focus reached with the keyboard shows as the mouse does, so a person who tabs here sees where they are.
    const bool focused = hasFocus() && window()->testAttribute(Qt::WA_KeyboardFocusChange);
    if (hovered || focused || isDown()) {
        painter.setPen(Qt::NoPen);
        painter.setBrush(shade(background, isDown() ? 2 : 1));
        painter.drawEllipse(circle.adjusted(0.5, 0.5, -0.5, -0.5));
    }
    if (isChecked()) {
        painter.setBrush(Qt::NoBrush);
        painter.setPen(QPen(shade(background, 3), std::max(1.0, side / 18.0)));
        painter.drawEllipse(circle.adjusted(1, 1, -1, -1));
    }
    // The icon or the text in the middle of the circle.
    if (!icon().isNull()) {
        const QSize size = iconSize();
        const QRect place(QPoint((width() - size.width()) / 2, (height() - size.height()) / 2), size);
        icon().paint(&painter, place, Qt::AlignCenter, isEnabled() ? QIcon::Normal : QIcon::Disabled);
    } else {
        // Centred on what is seen, not on the letter's box: the box of "⋮" stands off its dots.
        QPainterPath shape;
        shape.addText(0, 0, font(), text());
        const QRectF ink = shape.boundingRect();
        painter.translate(QRectF(rect()).center() - ink.center());
        painter.fillPath(shape, palette().color(isEnabled() ? QPalette::Active : QPalette::Disabled, QPalette::ButtonText));
    }
}

void RoundButton::focusInEvent(QFocusEvent* event)
{
    QToolButton::focusInEvent(event);
    update();
}

void RoundButton::focusOutEvent(QFocusEvent* event)
{
    QToolButton::focusOutEvent(event);
    update();
}

void RoundButton::enterEvent(QEnterEvent* event)
{
    QToolButton::enterEvent(event);
    update();
}

void RoundButton::leaveEvent(QEvent* event)
{
    QToolButton::leaveEvent(event);
    update();
}

} // namespace chrono_ip_scanner
