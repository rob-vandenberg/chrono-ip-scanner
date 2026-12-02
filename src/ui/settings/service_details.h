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

#include "scan_profiles.h"
#include "service_list.h"

#include <QString>

// --- Version ------------------------------------------------------------
// service_details.h 1.0.52

// --- Version history ----------------------------------------------------
// v1.0.52: Requirement items written as "B10.3.1, item n"
// v1.0.50: Initial release

class QPalette;

namespace chrono_ip_scanner {

// The text of the info pane of Settings > Profiles, Services (REQUIREMENTS.md, B10.3.1, item 13): it only shows, never
// changes. A profile is a link "profile:<key>".
namespace service_details {

QString ofService(const ServiceEntry& service, const ServiceList& list, const QList<ScanProfile>& profiles,
                  const QPalette& palette);
QString ofGroup(const QString& name, int services, int ticked, const QPalette& palette);
QString ofResource(const QString& name, const QPalette& palette);
QString ofSeveral(int rows, const QPalette& palette);
QString ofNothing(const QPalette& palette);

} // namespace service_details

} // namespace chrono_ip_scanner
