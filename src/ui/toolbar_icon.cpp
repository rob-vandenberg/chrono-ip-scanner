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

#include "toolbar_icon.h"

#include <QApplication>
#include <QPalette>

// --- Version ------------------------------------------------------------
// toolbar_icon.cpp 0.0.3

// --- Version history ----------------------------------------------------
// v0.0.3: Initial release, adapted from Chrono Rename

namespace chrono_ip_scanner {

QIcon toolbarIcon(const QString& name)
{
    const bool dark = QApplication::palette().color(QPalette::Window).lightness() < 128;
    return QIcon(QStringLiteral(":/art/icons-%1/%2.svg").arg(dark ? QStringLiteral("dark") : QStringLiteral("light"), name));
}

} // namespace chrono_ip_scanner
