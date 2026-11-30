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

#include <QByteArray>
#include <QList>
#include <QString>
#include <QStringList>

#include <optional>

// --- Version ------------------------------------------------------------
// device_export.h 1.0.32

// --- Version history ----------------------------------------------------
// v1.0.32: CSV carries the services
// v0.0.11: Initial release

namespace chrono_ip_scanner {

// A device list as a file (REQUIREMENTS.md, B8): Save as HTML, XML or CSV, Print, and the favorites.

// One column of the output: its heading and its text for a device.
struct ExportColumn
{
    QString heading;
    QString (*text)(const Device& device);
};

// The columns of the list, in its order: Status, Name, IP, NetBIOS group, Manufacturer, MAC address, User, Date,
// Comments. shown picks them by those headings; empty means all.
QList<ExportColumn> exportColumns(const QStringList& shown = {});

// A table with a row per device and under it its services and shares, as the reference program prints it.
QString toHtml(const QList<Device>& devices, const QList<ExportColumn>& columns, const QString& title);
// Every field of every device, services and shares included: what Load favorites reads back.
QByteArray toXml(const QList<Device>& devices);
std::optional<QList<Device>> fromXml(const QByteArray& xml);
// One line per device, its services in a last column; a semicolon between the fields, or a comma ("Use comma as
// CSV delimiter").
QByteArray toCsv(const QList<Device>& devices, const QList<ExportColumn>& columns, bool comma);

} // namespace chrono_ip_scanner
