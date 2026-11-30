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
#include "fixed_dialog.h"

// --- Version ------------------------------------------------------------
// share_properties.h 0.0.9

// --- Version history ----------------------------------------------------
// v0.0.9: Initial release

namespace chrono_ip_scanner {

// Properties of a shared folder or printer (REQUIREMENTS.md, B7): its name, its address, what it is, and the remark
// its device gives it. A dialog box with a Close button.
class ShareProperties : public FixedDialog
{
    Q_OBJECT

public:
    ShareProperties(const Device& device, const DeviceShare& share, QWidget* parent = nullptr);
};

} // namespace chrono_ip_scanner
