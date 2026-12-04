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
// device_filter_model.cpp 1.2.100

// --- Version history ----------------------------------------------------
// v1.2.100: The Only ticks side by side, each adding its own rows: listening, recognized, unrecognized, silent
// v1.2.99: Only recognized and Only unrecognized also hide the fingerprint rows of the unticked kind
// v1.2.97: Show alive back on top; Only listening (Only recognized, Only unrecognized) and Only silent narrow it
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

bool* DeviceFilterModel::tick(Kind kind)
{
    switch (kind) {
    case Kind::Alive:
        return &m_showAlive;
    case Kind::Listening:
        return &m_onlyListening;
    case Kind::Recognized:
        return &m_onlyRecognized;
    case Kind::Unrecognized:
        return &m_onlyUnrecognized;
    case Kind::Silent:
        return &m_onlySilent;
    case Kind::Dead:
        return &m_showDead;
    case Kind::Unknown:
        break;
    }
    return &m_showUnknown;
}

void DeviceFilterModel::setShown(Kind kind, bool shown)
{
    beginFilterChange();
    *tick(kind) = shown;
    endFilterChange(Direction::Rows);
}

bool DeviceFilterModel::isShown(Kind kind) const
{
    return *const_cast<DeviceFilterModel*>(this)->tick(kind);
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
    if (!m_showAlive) {
        return false;
    }
    // Each Only tick adds its own: listening every row of an open port, recognized and unrecognized the fingerprint
    // rows that did or did not match, silent the devices whose ports were asked and none answered; none ticked:
    // every alive device, a Quick result too (the owner, 4 December 2026).
    if (!m_onlyListening && !m_onlyRecognized && !m_onlyUnrecognized && !m_onlySilent) {
        return true;
    }
    if (device.services.isEmpty() && device.shares.isEmpty()) {
        return m_onlySilent && device.portsAsked;
    }
    if (m_onlyListening) {
        return true;
    }
    // Only recognized or Only unrecognized: a row of a ticked kind; Only silent alone shows no device with rows.
    return (m_onlyRecognized || m_onlyUnrecognized)
           && std::any_of(device.services.cbegin(), device.services.cend(),
                          [this](const DeviceService& service) { return rowShown(service); });
}

bool DeviceFilterModel::rowShown(const DeviceService& service) const
{
    if (m_onlyListening || (!m_onlyRecognized && !m_onlyUnrecognized)) {
        return true;
    }
    if (!service.recognized.isEmpty()) {
        return m_onlyRecognized;
    }
    if (!service.unrecognized.isEmpty()) {
        return m_onlyUnrecognized;
    }
    // A plain row: only Only listening shows it.
    return false;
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
    // The rows under a device: with Only recognized or Only unrecognized and not Only listening, only the fingerprint
    // rows of a ticked kind; plain rows and shares only with Only listening. The services come first, then the shares.
    if (sourceParent.isValid()) {
        if (m_onlyListening || (!m_onlyRecognized && !m_onlyUnrecognized)
            || sourceParent.row() >= model->devices().size()) {
            return true;
        }
        const QList<DeviceService>& services = model->devices().at(sourceParent.row()).services;
        return sourceRow < services.size() && rowShown(services.at(sourceRow));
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
