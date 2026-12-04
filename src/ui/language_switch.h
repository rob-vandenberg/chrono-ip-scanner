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

#include <QString>

#include <functional>

// --- Version ------------------------------------------------------------
// language_switch.h 1.3.111

// --- Version history ----------------------------------------------------
// v1.3.111: Initial release: the language changes at once (changelist BW)

class QWidget;

namespace chrono_ip_scanner {

// Puts this language in use ("nl", "en_US"): the program's texts and Qt's own (buttons, the file and print windows,
// key names). US English, installed by setUpApplication, stays underneath. Every open window is told, and shows its
// texts again in the new language.
void showLanguage(const QString& code);

// Sets texts now, and again whenever the language changes, for as long as the owner lives. The owner is the widget
// the texts belong to, or one that lives as long as they do.
void showTranslated(QWidget* owner, std::function<void()> setTexts);

} // namespace chrono_ip_scanner
