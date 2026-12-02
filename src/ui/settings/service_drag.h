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
#include <QStringList>

// --- Version ------------------------------------------------------------
// service_drag.h 1.0.52

// --- Version history ----------------------------------------------------
// v1.0.52: Requirement items written as "B10.3.1, item n"
// v1.0.49: Initial release

class QMimeData;
class QTreeWidget;
class QTreeWidgetItem;

namespace chrono_ip_scanner {

// Services dragged onto a group in Settings > Profiles, Services (REQUIREMENTS.md, B10.3.1, item 10).
namespace service_drag {

// The services' keys, for the drag.
QMimeData* mimeData(const QStringList& keys);
// The keys a drag carries; empty when it carries no services.
QStringList keys(const QMimeData* data);
// The rows as they are drawn, 30% opaque, so the group under them stays visible (the owner, 2 December 2026).
QPixmap picture(QTreeWidget* tree, const QList<QTreeWidgetItem*>& rows);

} // namespace service_drag

} // namespace chrono_ip_scanner
