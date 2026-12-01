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

#include "service_list.h"

#include <QDialog>

// --- Version ------------------------------------------------------------
// service_window.h 1.0.47

// --- Version history ----------------------------------------------------
// v1.0.47: Initial release

class QPushButton;

namespace chrono_ip_scanner {

class ServiceEditor;

// The window of one service (REQUIREMENTS.md, B10.3): New service and Edit open it; OK keeps the fields, Cancel
// leaves the service as it was. OK waits until the service is right.
class ServiceWindow : public QDialog
{
    Q_OBJECT

public:
    ServiceWindow(const ServiceEntry& service, const ServiceList& list, QWidget* parent = nullptr);
    // The service as the fields hold it, its name trimmed.
    ServiceEntry service() const;

private:
    void showOk();

    ServiceEditor* m_editor;
    QPushButton* m_ok;
};

} // namespace chrono_ip_scanner
