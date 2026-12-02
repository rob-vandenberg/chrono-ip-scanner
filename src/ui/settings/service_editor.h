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

#include <QWidget>

// --- Version ------------------------------------------------------------
// service_editor.h 1.1.61

// --- Version history ----------------------------------------------------
// v1.1.61: The fingerprints in Service type
// v1.0.48: The fields of the service's window
// v1.0.35: Initial release

class QComboBox;
class QGridLayout;
class QLabel;
class QLineEdit;

namespace chrono_ip_scanner {

// The fields of the service's window (REQUIREMENTS.md, B10.4.1), field by field:
// Name, Group, its lines of ports each with a protocol, and its service type. Typing a usual port (25) proposes its
// type (SMTP) until the person picks a type themselves.
class ServiceEditor : public QWidget
{
    Q_OBJECT

public:
    explicit ServiceEditor(QWidget* parent = nullptr);

    // Shows the service; nothing is edited yet.
    void showService(const ServiceEntry& service, const ServiceList& list);
    // Shows nothing, the fields greyed.
    void showNothing(const ServiceList& list);
    // The service as the fields hold it now.
    ServiceEntry service() const { return m_service; }
    void focusName();

signals:
    // The person changed a field.
    void edited();

private:
    void fillGroups(const ServiceList& list);
    void fillTypes(const ServiceList& list);
    void buildLines(int focusLine = -1);
    void showProblem();
    void changed();
    void portsTyped();
    void setType(const QString& key);

    ServiceEntry m_service;
    bool m_typeChosen = false;     // the person picked the type, or the service had one: typing a port leaves it
    bool m_protocolChosen = false; // the person picked the first line's protocol
    QLineEdit* m_name;
    QComboBox* m_group;
    QComboBox* m_type;
    QWidget* m_lines = nullptr;
    QGridLayout* m_linesLayout = nullptr;
    QWidget* m_linesHolder;
    QLabel* m_problem;
};

} // namespace chrono_ip_scanner
