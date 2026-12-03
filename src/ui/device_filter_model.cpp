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

#include "device_filter_model.h"

#include "device_list_model.h"

#include <algorithm>

// --- Version ------------------------------------------------------------
// device_filter_model.cpp 1.2.90

// --- Version history ----------------------------------------------------
// v1.2.90: View > Show unrecognized
// v0.0.5: Initial release

namespace chrono_ip_scanner {

DeviceFilterModel::DeviceFilterModel(QObject* parent)
    : QSortFilterProxyModel(parent)
{
    setSortRole(DeviceListModel::SortRole);
    setSortCaseSensitivity(Qt::CaseInsensitive);
    setDynamicSortFilter(true);
}

void DeviceFilterModel::setShown(DeviceStatus status, bool shown)
{
    beginFilterChange();
    switch (status) {
    case DeviceStatus::Alive:
        m_showAlive = shown;
        break;
    case DeviceStatus::Dead:
        m_showDead = shown;
        break;
    case DeviceStatus::Unknown:
        m_showUnknown = shown;
        break;
    }
    endFilterChange(Direction::Rows);
}

bool DeviceFilterModel::isShown(DeviceStatus status) const
{
    switch (status) {
    case DeviceStatus::Alive:
        return m_showAlive;
    case DeviceStatus::Dead:
        return m_showDead;
    case DeviceStatus::Unknown:
        break;
    }
    return m_showUnknown;
}

void DeviceFilterModel::setUnrecognizedShown(bool shown)
{
    beginFilterChange();
    m_showUnrecognized = shown;
    endFilterChange(Direction::Rows);
}

void DeviceFilterModel::setSearchText(const QString& text)
{
    beginFilterChange();
    m_search = text.trimmed();
    endFilterChange(Direction::Rows);
}

bool DeviceFilterModel::filterAcceptsRow(int sourceRow, const QModelIndex& sourceParent) const
{
    const auto* model = qobject_cast<const DeviceListModel*>(sourceModel());
    if (model == nullptr) {
        return false;
    }
    // The rows under a device come and go with it; a "not recognized" service row only while Show unrecognized is
    // ticked (B3.4). The services come first, then the shares.
    if (sourceParent.isValid()) {
        if (m_showUnrecognized || sourceParent.row() >= model->devices().size()) {
            return true;
        }
        const QList<DeviceService>& services = model->devices().at(sourceParent.row()).services;
        return sourceRow >= services.size() || services.at(sourceRow).unrecognized.isEmpty();
    }
    if (sourceRow >= model->devices().size()) {
        return false;
    }
    const Device& device = model->devices().at(sourceRow);
    if (!isShown(device.status)) {
        return false;
    }
    // A device found only through services that were not recognized is hidden with them (the owner).
    if (!m_showUnrecognized && !device.services.isEmpty() && device.shares.isEmpty()
        && std::all_of(device.services.cbegin(), device.services.cend(),
                       [](const DeviceService& service) { return !service.unrecognized.isEmpty(); })) {
        return false;
    }
    if (m_search.isEmpty()) {
        return true;
    }
    for (int column = 0; column < DeviceListModel::ColumnCount; ++column) {
        const QString text = model->index(sourceRow, column).data(Qt::DisplayRole).toString();
        if (text.contains(m_search, Qt::CaseInsensitive)) {
            return true;
        }
    }
    return false;
}

bool DeviceFilterModel::lessThan(const QModelIndex& left, const QModelIndex& right) const
{
    // The rows under a device keep the order they were found in.
    if (left.parent().isValid()) {
        return left.row() < right.row();
    }
    const QVariant a = left.data(DeviceListModel::SortRole);
    const QVariant b = right.data(DeviceListModel::SortRole);
    if (a.typeId() == QMetaType::UInt && b.typeId() == QMetaType::UInt) {
        return a.toUInt() < b.toUInt();
    }
    return QString::localeAwareCompare(a.toString(), b.toString()) < 0;
}

} // namespace chrono_ip_scanner
