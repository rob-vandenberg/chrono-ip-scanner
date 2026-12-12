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
// pane_splitter.h 1.5.141

// --- Version history ----------------------------------------------------
// v1.5.141: Always shown, click only; the triangle points left while the pane is open (changelist CY)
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

// In the window's right margin, right of the list or of the open pane: its tab opens the pane when clicked, with a
// small right-pointing triangle, and closes it, pointing left. It is clicked only, never dragged: so close to the
// window's edge a drag was taken for the other (the owner, changelist CY).
class ClosedPaneStrip : public QWidget
{
    Q_OBJECT

public:
    explicit ClosedPaneStrip(QWidget* parent);
    // The triangle points left while the pane is open: a click closes it.
    void setPaneOpen(bool open);

signals:
    void clicked();

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;

private:
    QRect tab() const;

    QPoint m_pressAt{-1, -1};
    bool m_paneOpen = false;
};

} // namespace chrono_ip_scanner
