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

#include <QPixmap>
#include <QTreeView>

// --- Version ------------------------------------------------------------
// device_view.h 1.0.57

// --- Version history ----------------------------------------------------
// v1.0.57: The Expand/Collapse button in the header's corner
// v0.0.25: The dragged rows 30% opaque
// v0.0.5: Initial release

class QSettings;
class QToolButton;

namespace chrono_ip_scanner {

class DeviceFilterModel;
class DeviceListModel;

// The list of the Results or the Favorites tab (REQUIREMENTS.md, B6): its columns, the column menu on the header,
// sorting, and the rows under a device drawn from the Name column across the row.
class DeviceView : public QTreeView
{
    Q_OBJECT

public:
    // The view keeps its columns under group in settings.
    DeviceView(DeviceListModel& model, DeviceFilterModel& filter, QSettings& settings, const QString& group,
               QWidget* parent = nullptr);

    // User and Date can be chosen in the column menu only while their resources are scanned (B6.2).
    void setUserAndDateAvailable(bool available);
    void keepColumns();
    // The picture of the selected rows while they are dragged: the visible part of them, 30% opaque, so the place
    // to drop shows through (B7.5). hotSpot is where the pointer stands in it.
    QPixmap dragPicture(QPoint* hotSpot) const;
    // The Expand/Collapse button in the header's corner (B6, item 10); for the tests too.
    QToolButton* expandCollapseButton() const { return m_toggle; }
    // One device row shown closed: every device row shown opens; else they all close.
    void toggleRows();

protected:
    void startDrag(Qt::DropActions supportedActions) override;
    void changeEvent(QEvent* event) override;

private:
    void showColumnMenu(const QPoint& at);
    void spanDetailRows(const QModelIndex& parent, int first, int last);
    // Greyed while no device shown has an arrow.
    void showToggle();

    DeviceListModel& m_model;
    DeviceFilterModel& m_filter;
    QSettings& m_settings;
    QString m_group;
    bool m_userAndDateAvailable = false;
    QToolButton* m_toggle = nullptr;
};

} // namespace chrono_ip_scanner
