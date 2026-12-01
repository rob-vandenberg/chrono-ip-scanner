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
#include <QString>
#include <QtGlobal>

// --- Version ------------------------------------------------------------
// port_list.h 1.0.40

// --- Version history ----------------------------------------------------
// v1.0.40: Comments point at the renumbered requirement sections
// v1.0.32: Initial release

namespace chrono_ip_scanner {

// One port, or a range of them from first to last.
struct PortRange
{
    quint16 first = 0;
    quint16 last = 0;
};

// The ports a person typed for a service of their own (REQUIREMENTS.md, B10.4): "22, 25, 8876-8889".
struct PortList
{
    QList<PortRange> ranges{};
    QString error{}; // why the text is not a list of ports; empty when it is

    bool isValid() const { return error.isEmpty(); }
    // The lowest port; 0 for a list that is not valid.
    quint16 lowest() const;
    // Every port, each once, from low to high.
    QList<quint16> ports() const;
};

// Ports run from 1 to 65535; a range runs forwards (8876-8889, not 8889-8876); no part is empty.
PortList readPortList(const QString& text);

} // namespace chrono_ip_scanner
