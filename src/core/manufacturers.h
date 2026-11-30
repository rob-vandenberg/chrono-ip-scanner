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

#include <QHash>
#include <QString>

// --- Version ------------------------------------------------------------
// manufacturers.h 0.0.6

// --- Version history ----------------------------------------------------
// v0.0.6: Initial release

namespace chrono_ip_scanner {

// The manufacturer of a network card, from the first part of its MAC address (REQUIREMENTS.md, B6.6), through the
// list carried with the program (data/manufacturers.tsv, from the public IEEE registry).
class Manufacturers
{
public:
    // Reads the list from the program's own copy.
    static const Manufacturers& carried();
    // Reads a list in the same form from text; for the tests.
    explicit Manufacturers(const QByteArray& list);

    // "00:11:22:33:44:55" or "00-11-22-33-44-55"; empty when the prefix is not in the list.
    QString of(const QString& mac) const;
    qsizetype size() const { return m_byPrefix.size(); }

private:
    QHash<QString, QString> m_byPrefix; // 6, 7 or 9 hex digits, upper case
};

} // namespace chrono_ip_scanner
