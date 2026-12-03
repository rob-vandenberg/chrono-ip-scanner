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

#include <QWidget>

#include <optional>

// --- Version ------------------------------------------------------------
// details_pane.h 1.2.90

// --- Version history ----------------------------------------------------
// v1.2.90: Print and Save on the main window's tab bar; the columns resizable and remembered
// v1.0.32: A service row opens through its whole service
// v0.0.9: Initial release

class QLabel;
class QTableWidget;
class QSettings;

namespace chrono_ip_scanner {

// View > Show the Details pane (REQUIREMENTS.md, B3): beside the list, everything known about the chosen device,
// and a table of its services and shares whose names open them.
class DetailsPane : public QWidget
{
    Q_OBJECT

public:
    explicit DetailsPane(QSettings& settings, QWidget* parent = nullptr);

    void showDevice(const std::optional<Device>& device);
    const std::optional<Device>& device() const { return m_device; }
    // The text the pane shows, as it prints and saves.
    QString asText() const;

signals:
    void serviceOpened(const chrono_ip_scanner::Device& device, const chrono_ip_scanner::DeviceService& service);
    void shareOpened(const chrono_ip_scanner::Device& device, const QString& share);
    void printRequested();
    void saveRequested();

private:
    std::optional<Device> m_device;
    // The Service column as the person left it, else as wide as its names.
    void fitServiceColumn();

    QSettings& m_settings;
    bool m_fitting = false; // the column is being set, not dragged
    QLabel* m_title;
    QLabel* m_fields;
    QTableWidget* m_services;
};

} // namespace chrono_ip_scanner
