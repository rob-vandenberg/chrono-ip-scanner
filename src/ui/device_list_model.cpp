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

#include "device_list_model.h"

#include "toolbar_icon.h"

#include <QIcon>
#include <QPixmap>

// --- Version ------------------------------------------------------------
// device_list_model.cpp 1.3.119

// --- Version history ----------------------------------------------------
// v1.3.119: The blank icon is as large as the real ones, so every service name lines up
// v1.2.95: No tooltips in the list (the owner)
// v1.2.74: "not recognized" grey at the end of a service's row
// v1.0.32: Services with a name and a port; a blank icon for the services without one of their own
// v0.0.24: A device row can be dragged (onto the Favorites tab)
// v0.0.5: Initial release

namespace chrono_ip_scanner {

namespace {

// A row under a device carries its device's row plus one; a device's own row carries none.
constexpr quintptr noParent = 0;

QString statusIcon(DeviceStatus status)
{
    switch (status) {
    case DeviceStatus::Alive:
        return QStringLiteral("alive");
    case DeviceStatus::Dead:
        return QStringLiteral("dead");
    case DeviceStatus::Unknown:
        break;
    }
    return QStringLiteral("unknown");
}

QString serviceIcon(DeviceService::Kind kind)
{
    switch (kind) {
    case DeviceService::Kind::Other:
    case DeviceService::Kind::Ssh:
    case DeviceService::Kind::Telnet:
        return {};
    case DeviceService::Kind::Http:
        return QStringLiteral("http");
    case DeviceService::Kind::Https:
        return QStringLiteral("https");
    case DeviceService::Kind::Ftp:
        return QStringLiteral("ftp");
    case DeviceService::Kind::Rdp:
        return QStringLiteral("rdp");
    }
    return {};
}

} // namespace

DeviceListModel::DeviceListModel(QObject* parent)
    : QAbstractItemModel(parent)
{
}

QString DeviceListModel::columnName(int column)
{
    switch (column) {
    case Status:
        return tr("Status");
    case Name:
        return tr("Name");
    case Ip:
        return tr("IP");
    case NetbiosGroup:
        return tr("NetBIOS group");
    case Manufacturer:
        return tr("Manufacturer");
    case Mac:
        return tr("MAC address");
    case User:
        return tr("User");
    case Date:
        return tr("Date");
    case Comments:
        return tr("Comments");
    default:
        return {};
    }
}

QModelIndex DeviceListModel::index(int row, int column, const QModelIndex& parent) const
{
    if (row < 0 || column < 0 || column >= ColumnCount) {
        return {};
    }
    if (!parent.isValid()) {
        return row < m_devices.size() ? createIndex(row, column, noParent) : QModelIndex();
    }
    if (parent.internalId() != noParent || parent.row() >= m_devices.size()) {
        return {};
    }
    const Device& device = m_devices.at(parent.row());
    if (row >= device.services.size() + device.shares.size()) {
        return {};
    }
    return createIndex(row, column, static_cast<quintptr>(parent.row()) + 1);
}

QModelIndex DeviceListModel::parent(const QModelIndex& child) const
{
    if (!child.isValid() || child.internalId() == noParent) {
        return {};
    }
    return createIndex(static_cast<int>(child.internalId() - 1), 0, noParent);
}

int DeviceListModel::rowCount(const QModelIndex& parent) const
{
    if (!parent.isValid()) {
        return static_cast<int>(m_devices.size());
    }
    if (parent.internalId() != noParent || parent.column() != 0 || parent.row() >= m_devices.size()) {
        return 0;
    }
    const Device& device = m_devices.at(parent.row());
    return static_cast<int>(device.services.size() + device.shares.size());
}

int DeviceListModel::columnCount(const QModelIndex& /*parent*/) const
{
    return ColumnCount;
}

const Device* DeviceListModel::deviceOf(const QModelIndex& index) const
{
    if (!index.isValid()) {
        return nullptr;
    }
    const int row = index.internalId() == noParent ? index.row() : static_cast<int>(index.internalId() - 1);
    return row < m_devices.size() ? &m_devices.at(row) : nullptr;
}

QVariant DeviceListModel::data(const QModelIndex& index, int role) const
{
    const Device* device = deviceOf(index);
    if (device == nullptr) {
        return {};
    }
    if (index.internalId() == noParent) {
        return deviceData(*device, index.column(), role);
    }
    return detailData(*device, index.row(), index.column(), role);
}

QVariant DeviceListModel::deviceData(const Device& device, int column, int role) const
{
    if (role == KindRole) {
        return QVariant::fromValue(static_cast<int>(RowKind::Device));
    }
    if (role == Qt::DecorationRole && column == Status) {
        return toolbarIcon(statusIcon(device.status));
    }
    if (role == SortRole && (column == Ip || column == Status)) {
        // An address sorts by its number; the status column sorts like the IP column.
        return QVariant::fromValue(device.address.toIPv4Address());
    }
    // The list's cells show no tooltips (the owner, 3 December 2026).
    if (role != Qt::DisplayRole && role != Qt::EditRole && role != SortRole) {
        return {};
    }
    switch (column) {
    case Name:
        return shownName(device);
    case Ip:
        return device.address.toString();
    case NetbiosGroup:
        return device.netbiosGroup;
    case Manufacturer:
        return device.manufacturer;
    case Mac:
        return device.mac;
    case User:
        return device.user;
    case Date:
        return device.date;
    case Comments:
        return device.comment;
    default:
        return {};
    }
}

QVariant DeviceListModel::detailData(const Device& device, int detail, int column, int role) const
{
    const bool isService = detail < device.services.size();
    if (role == KindRole) {
        return QVariant::fromValue(static_cast<int>(isService ? RowKind::Service : RowKind::Share));
    }
    if (role == DetailRole) {
        return isService ? detail : detail - static_cast<int>(device.services.size());
    }
    // The text and icon of a row under a device stand in the first column, which spans the whole row.
    if (column != Status) {
        return {};
    }
    if (isService) {
        const DeviceService& service = device.services.at(detail);
        if (role == Qt::DisplayRole) {
            return serviceText(service);
        }
        // "not recognized" stands last and grey (the owner, 3 December 2026).
        if (role == GreyTailRole) {
            return !service.unrecognized.isEmpty() ? notRecognizedText() : QString();
        }
        if (role == Qt::DecorationRole) {
            const QString icon = serviceIcon(service.kind);
            if (icon.isEmpty()) {
                // A service without an icon of its own keeps its text in line with the others. A picture is never
                // drawn larger than it is, so the blank is larger than any icon size and shrinks to the list's.
                static const QIcon blank = [] {
                    QPixmap empty(256, 256);
                    empty.fill(Qt::transparent);
                    return QIcon(empty);
                }();
                return blank;
            }
            return toolbarIcon(icon);
        }
        return {};
    }
    const DeviceShare& share = device.shares.at(detail - device.services.size());
    if (role == Qt::DisplayRole) {
        return share.name;
    }
    if (role == Qt::DecorationRole) {
        return toolbarIcon(share.isPrinter ? QStringLiteral("printer") : QStringLiteral("shared-folder"));
    }
    return {};
}

QVariant DeviceListModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    if (orientation != Qt::Horizontal || role != Qt::DisplayRole) {
        return {};
    }
    return columnName(section);
}

Qt::ItemFlags DeviceListModel::flags(const QModelIndex& index) const
{
    if (!index.isValid()) {
        return Qt::NoItemFlags;
    }
    Qt::ItemFlags flags = Qt::ItemIsEnabled | Qt::ItemIsSelectable;
    // Rename and Edit comment edit the cell in the list itself (B7.6); they open the editor, a double-click does not.
    if (index.internalId() == noParent && (index.column() == Name || index.column() == Comments)) {
        flags |= Qt::ItemIsEditable;
    }
    // A device, not a row under it, can be dragged onto the Favorites tab (B7.5).
    if (index.internalId() == noParent) {
        flags |= Qt::ItemIsDragEnabled;
    }
    return flags;
}

bool DeviceListModel::setData(const QModelIndex& index, const QVariant& value, int role)
{
    if (role != Qt::EditRole || !index.isValid() || index.internalId() != noParent || index.row() >= m_devices.size()) {
        return false;
    }
    Device& device = m_devices[index.row()];
    const QString text = value.toString().trimmed();
    if (index.column() == Name) {
        // An empty name gives the found name back.
        device.givenName = text == device.name ? QString() : text;
    } else if (index.column() == Comments) {
        device.comment = text;
    } else {
        return false;
    }
    emit dataChanged(this->index(index.row(), 0), this->index(index.row(), ColumnCount - 1));
    emit deviceEdited(device);
    return true;
}

void DeviceListModel::clear()
{
    beginResetModel();
    m_devices.clear();
    endResetModel();
}

int DeviceListModel::rowOf(const QHostAddress& address) const
{
    for (int row = 0; row < m_devices.size(); ++row) {
        if (m_devices.at(row).address == address) {
            return row;
        }
    }
    return -1;
}

void DeviceListModel::putDevice(const Device& device)
{
    const int row = rowOf(device.address);
    if (row < 0) {
        const int at = static_cast<int>(m_devices.size());
        beginInsertRows({}, at, at);
        m_devices.append(device);
        endInsertRows();
        return;
    }
    const QModelIndex parent = index(row, 0);
    const int before = rowCount(parent);
    const int after = static_cast<int>(device.services.size() + device.shares.size());
    if (before > 0) {
        beginRemoveRows(parent, 0, before - 1);
        m_devices[row].services.clear();
        m_devices[row].shares.clear();
        endRemoveRows();
    }
    if (after > 0) {
        beginInsertRows(parent, 0, after - 1);
    }
    m_devices[row] = device;
    if (after > 0) {
        endInsertRows();
    }
    emit dataChanged(index(row, 0), index(row, ColumnCount - 1));
}

void DeviceListModel::removeDevice(int row)
{
    if (row < 0 || row >= m_devices.size()) {
        return;
    }
    beginRemoveRows({}, row, row);
    m_devices.removeAt(row);
    endRemoveRows();
}

int DeviceListModel::count(DeviceStatus status) const
{
    return static_cast<int>(std::count_if(m_devices.cbegin(), m_devices.cend(),
                                          [status](const Device& device) { return device.status == status; }));
}

} // namespace chrono_ip_scanner
