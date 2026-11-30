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

#include "custom_services.h"

#include <QList>
#include <QStringList>
#include <QWidget>

// --- Version ------------------------------------------------------------
// custom_service_rows.h 1.0.32

// --- Version history ----------------------------------------------------
// v1.0.32: Initial release

class QGridLayout;
class QLabel;
class QVBoxLayout;

namespace chrono_ip_scanner {

// The services of the person's own, edited in place (REQUIREMENTS.md, B10.5): per service a row with On, Name,
// Group, its first line of ports with their protocol, [+] and [×]; a row for each further line of ports with its
// [×]; under it, in red, why the service is not right, as long as it is not.
class CustomServiceRows : public QWidget
{
    Q_OBJECT

public:
    explicit CustomServiceRows(QWidget* parent = nullptr);

    void setServices(const QList<CustomService>& services);
    QList<CustomService> services() const { return m_services; }
    // Adds an empty service at the end, the cursor in its Name.
    void addService();

signals:
    void changed();

private:
    enum class Focus { None, Name, Ports };
    // Builds every row again from the list; the cursor goes to the field asked for.
    void build(int focusService = -1, int focusLine = -1, Focus focus = Focus::None);
    void showProblem(int service);
    QStringList groups() const;

    QList<CustomService> m_services;
    QVBoxLayout* m_outer;
    QWidget* m_body = nullptr;
    QList<QLabel*> m_problems; // by service
};

} // namespace chrono_ip_scanner
