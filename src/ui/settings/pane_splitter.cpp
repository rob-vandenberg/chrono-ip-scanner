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

#include "settings/pane_splitter.h"

#include "language_switch.h"
#include "settings/program_scale.h"

#include <QApplication>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QSplitterHandle>

// --- Version ------------------------------------------------------------
// pane_splitter.cpp 1.5.140

// --- Version history ----------------------------------------------------
// v1.5.140: The tab's triangle points right: the pane opens outward (changelist CX)
// v1.3.111: Its tooltip follows a change of language (changelist BW)
// v1.0.54: The handle: five dots, no band
// v1.0.53: Initial release

namespace chrono_ip_scanner {

namespace {

constexpr int activeWidth = 8; // pixels at 100%, where the mouse takes it

// The band a little darker than the window, so it is seen and does not shout.
QColor bandColour(const QPalette& palette)
{
    return palette.color(QPalette::Button).darker(112);
}

class PaneHandle : public QSplitterHandle
{
public:
    using QSplitterHandle::QSplitterHandle;

protected:
    void paintEvent(QPaintEvent*) override
    {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        // Only five dots in the middle, on the window's own background; the whole width to the mouse (the owner,
        // 2 December 2026: no band).
        const qreal dot = std::max(1.5, scaledSize(2) / 1.2);
        const qreal gap = dot * 2.5;
        painter.setPen(Qt::NoPen);
        painter.setBrush(palette().color(QPalette::PlaceholderText));
        for (int at = -2; at <= 2; ++at) {
            painter.drawEllipse(QPointF(width() / 2.0, height() / 2.0 + at * gap), dot / 2, dot / 2);
        }
    }
};

} // namespace

PaneSplitter::PaneSplitter(QWidget* parent)
    : QSplitter(Qt::Horizontal, parent)
{
    whenScaled(this, [this] { setHandleWidth(scaledSize(activeWidth)); });
}

QSplitterHandle* PaneSplitter::createHandle()
{
    return new PaneHandle(orientation(), this);
}

ClosedPaneStrip::ClosedPaneStrip(QWidget* parent)
    : QWidget(parent)
{
    setMouseTracking(true);
    setCursor(Qt::SplitHCursor);
    showTranslated(this, [this] { setToolTip(tr("Details")); });
}

QRect ClosedPaneStrip::tab() const
{
    // Narrow, against the list's edge, in the middle of its height.
    const int wide = std::min(width(), std::max(5, scaledSize(7)));
    const int high = fontMetrics().height() * 2;
    return {0, (height() - high) / 2, wide, high};
}

void ClosedPaneStrip::paintEvent(QPaintEvent*)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    const QRect place = tab();
    painter.fillRect(place, bandColour(palette()));
    // A small triangle pointing right: the pane opens outward, the window growing (the owner, changelist CX).
    const qreal size = place.width() * 0.45;
    const QPointF centre = QRectF(place).center();
    QPainterPath arrow;
    arrow.moveTo(centre.x() + size / 2, centre.y());
    arrow.lineTo(centre.x() - size / 2, centre.y() - size);
    arrow.lineTo(centre.x() - size / 2, centre.y() + size);
    arrow.closeSubpath();
    painter.fillPath(arrow, palette().color(QPalette::PlaceholderText));
}

void ClosedPaneStrip::mousePressEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton) {
        m_pressAt = event->position().toPoint();
        m_dragging = false;
    }
}

void ClosedPaneStrip::mouseMoveEvent(QMouseEvent* event)
{
    const QPoint at = event->position().toPoint();
    if (!(event->buttons() & Qt::LeftButton) || m_pressAt.x() < 0) {
        // The tab is clicked, the rest is dragged.
        setCursor(tab().contains(at) ? Qt::PointingHandCursor : Qt::SplitHCursor);
        return;
    }
    if (!m_dragging && (at - m_pressAt).manhattanLength() >= QApplication::startDragDistance()) {
        m_dragging = true;
    }
    if (m_dragging) {
        emit dragged(qRound(event->globalPosition().x()));
    }
}

void ClosedPaneStrip::mouseReleaseEvent(QMouseEvent* event)
{
    if (event->button() != Qt::LeftButton || m_pressAt.x() < 0) {
        return;
    }
    const bool onTab = tab().contains(m_pressAt);
    m_pressAt = QPoint(-1, -1);
    if (m_dragging) {
        m_dragging = false;
        emit dragEnded();
    } else if (onTab) {
        emit clicked();
    }
}

} // namespace chrono_ip_scanner
