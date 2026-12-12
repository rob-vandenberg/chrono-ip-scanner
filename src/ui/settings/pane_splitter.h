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

#include <QPoint>
#include <QSplitter>

// --- Version ------------------------------------------------------------
// pane_splitter.h 1.5.140

// --- Version history ----------------------------------------------------
// v1.5.140: Dragged outward, the triangle points right (changelist CX)
// v1.0.53: Initial release

namespace chrono_ip_scanner {

// The list and the info pane of Settings > Profiles, Services (REQUIREMENTS.md, B10.3.1, item 13): a handle 8 pixels
// wide to the mouse, drawn as five dots in its middle (the owner, 2 December 2026).
class PaneSplitter : public QSplitter
{
    Q_OBJECT

public:
    explicit PaneSplitter(QWidget* parent = nullptr);

protected:
    QSplitterHandle* createHandle() override;
};

// Right of the list while the pane is closed: dragged to the right it opens the pane outward to where it is let go;
// its tab with a small right-pointing triangle opens it when clicked (the owner, changelist CX).
class ClosedPaneStrip : public QWidget
{
    Q_OBJECT

public:
    explicit ClosedPaneStrip(QWidget* parent);
    // A drag is going on: the strip keeps the mouse until it is let go.
    bool isDragging() const { return m_dragging; }

signals:
    void clicked();
    // The pane's left edge follows the mouse, at this place on the screen.
    void dragged(int globalX);
    void dragEnded();

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;

private:
    QRect tab() const;

    QPoint m_pressAt{-1, -1};
    bool m_dragging = false;
};

} // namespace chrono_ip_scanner
