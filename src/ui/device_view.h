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

#include <QList>
#include <QPixmap>
#include <QTreeView>

// --- Version ------------------------------------------------------------
// device_view.h 1.2.96

// --- Version history ----------------------------------------------------
// v1.2.96: setExpandAll and expandsAll: Expand/Collapse is a sticky toggle
// v1.2.93: A chosen row under a device marked across the whole row
// v1.2.91: View > Fit columns: the columns share the list's width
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
    // View > Fit columns (B3, B6.4): on, the shown columns together fill the list's width, each keeping its share;
    // off, each column has its own width.
    void setFitColumns(bool fit);
    // The picture of the selected rows while they are dragged: the visible part of them, 30% opaque, so the place
    // to drop shows through (B7.5). hotSpot is where the pointer stands in it.
    QPixmap dragPicture(QPoint* hotSpot) const;
    // The Expand/Collapse button in the header's corner (B6, item 10); for the tests too.
    QToolButton* expandCollapseButton() const { return m_toggle; }
    // The sticky Expand/Collapse toggle (B6, item 10): on, every device is open, also those that come later; off,
    // every device is closed. Remembered per list; View > Expand all and Collapse all set it too.
    void setExpandAll(bool on);
    bool expandsAll() const;

protected:
    void startDrag(Qt::DropActions supportedActions) override;
    void changeEvent(QEvent* event) override;
    bool eventFilter(QObject* watched, QEvent* event) override;
    void drawRow(QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const override;

private:
    void showColumnMenu(const QPoint& at);
    void spanDetailRows(const QModelIndex& parent, int first, int last);
    // Greyed while no device shown has an arrow.
    void openNewRows(const QModelIndex& parent, int first, int last);
    // The shown columns set to their shares of the list's width.
    void fitColumns();
    // A column dragged while the columns fit: its neighbour gives or takes the room, and the shares are kept.
    void columnDragged(int column, int before, int after);
    void keepShares();

    DeviceListModel& m_model;
    DeviceFilterModel& m_filter;
    QSettings& m_settings;
    QString m_group;
    bool m_userAndDateAvailable = false;
    QToolButton* m_toggle = nullptr;
    bool m_fit = false;
    bool m_fitting = false;   // the columns are being set, not dragged
    QList<int> m_ownWidths;   // each column's own width, used while the columns do not fit
    QList<double> m_shares;   // each column's part of the list's width while they fit; a hidden column keeps its own
};

} // namespace chrono_ip_scanner
