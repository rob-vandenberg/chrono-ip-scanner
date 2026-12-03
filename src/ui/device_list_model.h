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

#include <QAbstractItemModel>
#include <QList>

// --- Version ------------------------------------------------------------
// device_list_model.h 1.2.74

// --- Version history ----------------------------------------------------
// v1.2.74: GreyTailRole
// v0.0.5: Initial release

namespace chrono_ip_scanner {

// The devices of the Results or the Favorites tab (REQUIREMENTS.md, B6): one row per device, and under it a row per
// service and per shared folder or printer.
class DeviceListModel : public QAbstractItemModel
{
    Q_OBJECT

public:
    // In the order of the reference program's column menu.
    enum Column { Status, Name, Ip, NetbiosGroup, Manufacturer, Mac, User, Date, Comments, ColumnCount };
    enum Role {
        SortRole = Qt::UserRole + 1, // IP addresses as numbers, everything else as text
        KindRole,                    // RowKind
        DetailRole,                  // a service's or share's own index under its device
        GreyTailRole,                // the part of a row's text drawn grey: "not recognized"; empty for none
    };
    enum class RowKind { Device, Service, Share };

    explicit DeviceListModel(QObject* parent = nullptr);

    QModelIndex index(int row, int column, const QModelIndex& parent = {}) const override;
    QModelIndex parent(const QModelIndex& child) const override;
    int rowCount(const QModelIndex& parent = {}) const override;
    int columnCount(const QModelIndex& parent = {}) const override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation orientation, int role = Qt::DisplayRole) const override;
    Qt::ItemFlags flags(const QModelIndex& index) const override;
    bool setData(const QModelIndex& index, const QVariant& value, int role = Qt::EditRole) override;

    static QString columnName(int column);

    void clear();
    // Adds it, or puts it in place of the device with the same address.
    void putDevice(const Device& device);
    void removeDevice(int row);
    const QList<Device>& devices() const { return m_devices; }
    // The device a row belongs to, its own row or one under it; nullptr for an invalid index.
    const Device* deviceOf(const QModelIndex& index) const;
    int rowOf(const QHostAddress& address) const;
    int count(DeviceStatus status) const;

signals:
    // The person renamed a device or edited its comment in the list itself.
    void deviceEdited(const chrono_ip_scanner::Device& device);

private:
    QVariant deviceData(const Device& device, int column, int role) const;
    QVariant detailData(const Device& device, int detail, int column, int role) const;

    QList<Device> m_devices;
};

} // namespace chrono_ip_scanner
