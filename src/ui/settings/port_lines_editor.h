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

#include "port_line.h"

#include <QList>
#include <QWidget>

// --- Version ------------------------------------------------------------
// port_lines_editor.h 1.1.65

// --- Version history ----------------------------------------------------
// v1.1.65: Initial release: the port lines of the service window, shared with the fingerprint window

class QGridLayout;
class QToolButton;

namespace chrono_ip_scanner {

// A small square button with a frame for one sign (+, ×, ↑, ↓), as large at every scale as the program draws it.
QToolButton* squareButton(const QString& sign, const QString& tip);

// Lines of ports, each with its protocol; [+] on the first line adds one, [×] removes its own line.
class PortLinesEditor : public QWidget
{
    Q_OBJECT

public:
    explicit PortLinesEditor(QWidget* parent = nullptr);

    // Shows the lines (at least one, empty); `focusLine` gets the cursor.
    void setLines(const QList<PortLine>& lines, int focusLine = -1);
    QList<PortLine> lines() const { return m_lines; }
    // Another protocol for a line, while its ports field keeps the cursor.
    void setProtocol(int line, ServiceProtocol protocol);
    // Its fields in the order Tab goes through them.
    QList<QWidget*> fields() const;

signals:
    void portsTyped(int line);
    void protocolPicked(int line);
    // A line was added or removed; the fields are new.
    void linesChanged();

private:
    void build(int focusLine);

    QList<PortLine> m_lines;
    QWidget* m_grid = nullptr;
    QList<QWidget*> m_fields;
};

} // namespace chrono_ip_scanner
