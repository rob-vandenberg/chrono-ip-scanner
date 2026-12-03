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

#include "device.h"

#include <QSortFilterProxyModel>

// --- Version ------------------------------------------------------------
// device_filter_model.h 1.2.90

// --- Version history ----------------------------------------------------
// v1.2.90: View > Show unrecognized
// v0.0.5: Initial release

namespace chrono_ip_scanner {

// What the list shows of its devices: View > Show alive, Show dead and Show unknown (B3.4), the service rows that
// were not recognized with View > Show unrecognized (B3.4), and the text in the Search box (B5.6). Sorts by the column clicked, the IP column by number (B6.3).
class DeviceFilterModel : public QSortFilterProxyModel
{
    Q_OBJECT

public:
    explicit DeviceFilterModel(QObject* parent = nullptr);

    void setShown(DeviceStatus status, bool shown);
    bool isShown(DeviceStatus status) const;
    void setSearchText(const QString& text);
    // Off hides every "not recognized" service row, and a device whose rows are all such rows.
    void setUnrecognizedShown(bool shown);

protected:
    bool filterAcceptsRow(int sourceRow, const QModelIndex& sourceParent) const override;
    bool lessThan(const QModelIndex& left, const QModelIndex& right) const override;

private:
    bool m_showAlive = true;
    bool m_showDead = true;
    bool m_showUnknown = false;
    bool m_showUnrecognized = true;
    QString m_search;
};

} // namespace chrono_ip_scanner
