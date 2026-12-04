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

#include <QHeaderView>

class QToolButton;
class QTreeView;

// --- Version ------------------------------------------------------------
// expand_collapse_header.h 1.2.96

// --- Version history ----------------------------------------------------
// v1.2.96: A sticky Expand/Collapse button, drawn pressed in while it is on (the device lists)
// v1.0.57: Initial release: the header of Settings > Profiles, Services, shared with the device lists

namespace chrono_ip_scanner {

// A list's header with the Expand/Collapse button in its corner above the fold arrows, in a header cell of its own
// (the owner, 1 and 2 December 2026); the first section's word starts right of it. With a push cell, a second
// button stands right of it in a cell of its own, drawn pressed in while it is on (Hide unused in Profiles,
// Services). A sticky Expand/Collapse button is drawn pressed in the same way while it is on (the device lists, the
// owner, 4 December 2026). The owner of the header gives the buttons their icons, tooltips and actions.
class ExpandCollapseHeader : public QHeaderView
{
    Q_OBJECT

public:
    ExpandCollapseHeader(QTreeView* tree, bool withPushCell, bool stickyButton = false);

    QToolButton* button() const { return m_button; }
    // The second button, or nullptr without a push cell.
    QToolButton* pushCell() const { return m_push; }
    // The cells' width together: the room the first section's word gives up.
    int cellsWidth() const;

protected:
    void resizeEvent(QResizeEvent* event) override;
    QSize sectionSizeFromContents(int logicalIndex) const override;
    void paintSection(QPainter* painter, const QRect& rect, int logicalIndex) const override;

private:
    const QTreeView* m_tree;
    QToolButton* m_button;
    QToolButton* m_push = nullptr;
};

} // namespace chrono_ip_scanner
