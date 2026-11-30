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

#include "range_box.h"

#include "settings/program_scale.h"

#include <QPainter>
#include <QStyle>
#include <QStyleOptionFrame>

// --- Version ------------------------------------------------------------
// range_box.cpp 0.0.5

// --- Version history ----------------------------------------------------
// v0.0.5: Initial release

namespace chrono_ip_scanner {

namespace {

// Room kept between what was typed and the example, and at the right end, in pixels at 100%.
constexpr int gap = 6;

} // namespace

RangeBox::RangeBox(QWidget* parent)
    : QLineEdit(parent)
{
}

void RangeBox::setExample(const QString& example)
{
    m_example = example;
    update();
}

void RangeBox::paintEvent(QPaintEvent* event)
{
    QLineEdit::paintEvent(event);
    if (m_example.isEmpty() || !isEnabled()) {
        return;
    }
    QStyleOptionFrame option;
    initStyleOption(&option);
    const QRect inside = style()->subElementRect(QStyle::SE_LineEditContents, &option, this);
    QFont font = this->font();
    font.setItalic(true);
    const QFontMetrics metrics(font);
    const int exampleWidth = metrics.horizontalAdvance(m_example);
    const int typedEnd = inside.left() + fontMetrics().horizontalAdvance(text()) + scaledSize(gap);
    const QRect place(inside.right() - scaledSize(gap) - exampleWidth, inside.top(), exampleWidth, inside.height());
    // Only where it does not cover what was typed.
    if (place.left() < typedEnd) {
        return;
    }
    QPainter painter(this);
    painter.setFont(font);
    QColor grey = palette().color(QPalette::Text);
    grey.setAlphaF(0.5F);
    painter.setPen(grey);
    painter.drawText(place, Qt::AlignVCenter | Qt::AlignRight, m_example);
}

} // namespace chrono_ip_scanner
