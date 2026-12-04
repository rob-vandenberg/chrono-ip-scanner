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
// device_filter_model.cpp 1.2.96

// --- Version history ----------------------------------------------------
// v1.2.96: Show listening (recognized, unrecognized), Show silent, Show dead, Show unknown; every row shown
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

void DeviceFilterModel::setShown(Kind kind, bool shown)
{
    beginFilterChange();
    switch (kind) {
    case Kind::Listening:
        m_showListening = shown;
        break;
    case Kind::Recognized:
        m_showRecognized = shown;
        break;
    case Kind::Unrecognized:
        m_showUnrecognized = shown;
        break;
    case Kind::Silent:
        m_showSilent = shown;
        break;
    case Kind::Dead:
        m_showDead = shown;
        break;
    case Kind::Unknown:
        m_showUnknown = shown;
        break;
    }
    endFilterChange(Direction::Rows);
}

bool DeviceFilterModel::isShown(Kind kind) const
{
    switch (kind) {
    case Kind::Listening:
        return m_showListening;
    case Kind::Recognized:
        return m_showRecognized;
    case Kind::Unrecognized:
        return m_showUnrecognized;
    case Kind::Silent:
        return m_showSilent;
    case Kind::Dead:
        return m_showDead;
    case Kind::Unknown:
        break;
    }
    return m_showUnknown;
}

bool DeviceFilterModel::shows(const Device& device) const
{
    switch (device.status) {
    case DeviceStatus::Dead:
        return m_showDead;
    case DeviceStatus::Unknown:
        return m_showUnknown;
    case DeviceStatus::Alive:
        break;
    }
    // Listening: a scanned port answered, so the device has a row under it; silent: none (the owner, 4 December 2026).
    if (device.services.isEmpty() && device.shares.isEmpty()) {
        return m_showSilent;
    }
    if (!m_showListening) {
        return false;
    }
    if (!m_showRecognized && !m_showUnrecognized) {
        return true;
    }
    const auto any = [&device](auto has) { return std::any_of(device.services.cbegin(), device.services.cend(), has); };
    return (m_showRecognized && any([](const DeviceService& service) { return !service.recognized.isEmpty(); }))
           || (m_showUnrecognized && any([](const DeviceService& service) { return !service.unrecognized.isEmpty(); }));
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
    // The rows under a device come and go with it.
    if (sourceParent.isValid()) {
        return true;
    }
    if (sourceRow >= model->devices().size()) {
        return false;
    }
    if (!shows(model->devices().at(sourceRow))) {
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
