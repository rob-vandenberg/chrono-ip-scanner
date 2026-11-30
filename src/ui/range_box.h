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

#include <QLineEdit>

// --- Version ------------------------------------------------------------
// range_box.h 0.0.5

// --- Version history ----------------------------------------------------
// v0.0.5: Initial release

namespace chrono_ip_scanner {

// The box for the addresses to scan (REQUIREMENTS.md, B5): at its right end, in grey, an example of what it takes,
// as long as there is room beside what was typed.
class RangeBox : public QLineEdit
{
    Q_OBJECT

public:
    explicit RangeBox(QWidget* parent = nullptr);

    void setExample(const QString& example);
    QString example() const { return m_example; }

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    QString m_example;
};

} // namespace chrono_ip_scanner
