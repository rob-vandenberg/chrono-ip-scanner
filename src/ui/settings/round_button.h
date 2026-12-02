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

#include <QToolButton>

// --- Version ------------------------------------------------------------
// round_button.h 1.0.55

// --- Version history ----------------------------------------------------
// v1.0.55: Initial release

namespace chrono_ip_scanner {

// A small button drawn as a circle (the owner, 2 December 2026): nothing until the mouse is on it, then a round
// backdrop a shade off the background (also when reached with the keyboard), deeper while pressed; while it is on (checked), an outline of the circle.
// Its icon or text stands in the middle of the circle.
class RoundButton : public QToolButton
{
    Q_OBJECT

public:
    explicit RoundButton(QWidget* parent = nullptr);

protected:
    void paintEvent(QPaintEvent* event) override;
    void focusInEvent(QFocusEvent* event) override;
    void focusOutEvent(QFocusEvent* event) override;
    void enterEvent(QEnterEvent* event) override;
    void leaveEvent(QEvent* event) override;
};

} // namespace chrono_ip_scanner
