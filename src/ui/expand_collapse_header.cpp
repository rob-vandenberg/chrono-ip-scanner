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

#include "expand_collapse_header.h"

#include <QPainter>
#include <QStyleOptionHeader>
#include <QToolButton>
#include <QTreeView>

// --- Version ------------------------------------------------------------
// expand_collapse_header.cpp 1.2.96

// --- Version history ----------------------------------------------------
// v1.2.96: A sticky Expand/Collapse button, drawn pressed in while it is on, as the push cell
// v1.0.57: Initial release: the header of Settings > Profiles, Services, shared with the device lists

namespace chrono_ip_scanner {

namespace {

// Only the icon: the header draws the cell, pressed in or out.
class CellButton : public QToolButton
{
public:
    using QToolButton::QToolButton;

protected:
    void paintEvent(QPaintEvent*) override
    {
        QPainter painter(this);
        const QSize size = iconSize();
        const QRect place(QPoint((width() - size.width()) / 2, (height() - size.height()) / 2), size);
        icon().paint(&painter, place, Qt::AlignCenter, isEnabled() ? QIcon::Normal : QIcon::Disabled);
    }
};

} // namespace

ExpandCollapseHeader::ExpandCollapseHeader(QTreeView* tree, bool withPushCell, bool stickyButton)
    : QHeaderView(Qt::Horizontal, tree)
    , m_tree(tree)
    , m_button(stickyButton ? new CellButton(this) : new QToolButton(this))
{
    m_button->setAutoRaise(true);
    m_button->setFocusPolicy(Qt::NoFocus);
    if (stickyButton) {
        m_button->setCheckable(true);
        connect(m_button, &QToolButton::toggled, viewport(), [this] { viewport()->update(); });
    }
    if (withPushCell) {
        m_push = new CellButton(this);
        m_push->setCheckable(true);
        m_push->setFocusPolicy(Qt::NoFocus);
        // Pushed in or out: the header draws its cell so (the owner's mockups, 1 December 2026).
        connect(m_push, &QToolButton::toggled, viewport(), [this] { viewport()->update(); });
    }
}

int ExpandCollapseHeader::cellsWidth() const
{
    return (m_push != nullptr ? 2 : 1) * m_tree->indentation();
}

void ExpandCollapseHeader::resizeEvent(QResizeEvent* event)
{
    QHeaderView::resizeEvent(event);
    const int cell = m_tree->indentation();
    m_button->setGeometry(0, 0, cell, height());
    if (m_push != nullptr) {
        m_push->setGeometry(cell, 0, cell, height());
    }
}

QSize ExpandCollapseHeader::sectionSizeFromContents(int logicalIndex) const
{
    QSize size = QHeaderView::sectionSizeFromContents(logicalIndex);
    if (logicalIndex == 0) {
        size.rwidth() += cellsWidth();
    }
    return size;
}

void ExpandCollapseHeader::paintSection(QPainter* painter, const QRect& rect, int logicalIndex) const
{
    if (logicalIndex != 0) {
        QHeaderView::paintSection(painter, rect, logicalIndex);
        return;
    }
    // Each button in a cell of its own, with the style's dividing lines, the push cell pressed in while it is on; the
    // section's word and sort arrow right of them.
    QStyleOptionHeader option;
    initStyleOption(&option);
    initStyleOptionForIndex(&option, logicalIndex);
    option.rect = rect;
    QStyleOptionHeader bare = option;
    bare.text.clear();
    bare.sortIndicator = QStyleOptionHeader::None;
    // The button cells are never pressed with the first section; only by their own state.
    QStyleOptionHeader corner = bare;
    corner.state &= ~(QStyle::State_Sunken | QStyle::State_On | QStyle::State_MouseOver);
    const int cells = m_push != nullptr ? 2 : 1;
    const int cell = qMin(m_tree->indentation(), rect.width() / 2);
    corner.rect = QRect(rect.left(), rect.top(), cell, rect.height());
    if (m_button->isChecked()) {
        corner.state |= QStyle::State_Sunken | QStyle::State_On;
    }
    style()->drawControl(QStyle::CE_Header, &corner, painter, this);
    if (m_button->isChecked()) {
        // Pressed in as the push cell is.
        painter->fillRect(corner.rect.adjusted(0, 0, -1, -1), palette().color(QPalette::Button).darker(125));
    }
    if (m_push != nullptr) {
        QStyleOptionHeader pushed = corner;
        pushed.rect = QRect(rect.left() + cell, rect.top(), cell, rect.height());
        if (m_push->isChecked()) {
            pushed.state |= QStyle::State_Sunken | QStyle::State_On;
        }
        style()->drawControl(QStyle::CE_Header, &pushed, painter, this);
        if (m_push->isChecked()) {
            // The style draws a pressed section as a released one: the cell darker inside its lines, as the owner's
            // mockup shows it pushed in.
            painter->fillRect(pushed.rect.adjusted(0, 0, -1, -1), palette().color(QPalette::Button).darker(125));
        }
    }
    bare.rect = rect.adjusted(cells * cell, 0, 0, 0);
    style()->drawControl(QStyle::CE_Header, &bare, painter, this);
    QStyleOptionHeader shifted = option;
    shifted.rect = rect.adjusted(cells * cell, 0, 0, 0);
    QStyleOptionHeader label = shifted;
    label.rect = style()->subElementRect(QStyle::SE_HeaderLabel, &shifted, this);
    style()->drawControl(QStyle::CE_HeaderLabel, &label, painter, this);
    if (option.sortIndicator != QStyleOptionHeader::None) {
        QStyleOptionHeader arrow = shifted;
        arrow.rect = style()->subElementRect(QStyle::SE_HeaderArrow, &shifted, this);
        style()->drawPrimitive(QStyle::PE_IndicatorHeaderArrow, &arrow, painter, this);
    }
}

} // namespace chrono_ip_scanner
