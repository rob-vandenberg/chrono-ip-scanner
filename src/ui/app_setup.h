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

#include "settings/theme.h"

#include <QByteArray>
#include <QString>
#include <QStringList>

#include <optional>
#include <vector>

// --- Version ------------------------------------------------------------
// app_setup.h 1.2.87

// --- Version history ----------------------------------------------------
// v1.2.87: --dark and --light: the theme of this run
// v0.0.21: --reset: a start as if freshly installed
// v0.0.2: Initial release, adapted from Chrono Rename

class QIcon;
class QSettings;

namespace chrono_ip_scanner {

// The names every window shares and the bundled Noto fonts, set once before the first window.
void setUpApplication();

QIcon programIcon();

// The option that starts the program as if it was freshly installed (REQUIREMENTS.md, Part A).
inline constexpr const char* resetOption = "--reset";

// With --reset among the program's own arguments, every stored setting and every stored piece of data is removed
// before anything reads them; from then on everything is recorded again as normal. Tells whether it reset.
bool resetWhenAsked(QSettings& settings, const QStringList& arguments);

// The options that start the program in the dark or the light theme for this run only (REQUIREMENTS.md, Part A).
inline constexpr const char* darkOption = "--dark";
inline constexpr const char* lightOption = "--light";

// The theme the program's own arguments ask for: the last of --dark and --light; none without either.
std::optional<Theme> themeAsked(const QStringList& arguments);

// The switch that keeps Qt from grabbing the keyboard and mouse for an open dropdown, menu or pop-up (L-9).
inline constexpr const char* noGrabSwitch = "-nograb";

// The arguments Qt is given: the program's own, with -nograb right after the program's name, so that on X11 no
// dropdown or menu ever takes the whole system's keyboard (L-9). Lives as long as the QApplication made from it.
class QtArguments
{
public:
    QtArguments(int argc, char** argv);
    QtArguments(const QtArguments&) = delete;
    QtArguments& operator=(const QtArguments&) = delete;

    int& count() { return m_count; }
    char** values() { return m_pointers.data(); }

private:
    std::vector<QByteArray> m_kept;
    std::vector<char*> m_pointers;
    int m_count = 0;
};

// The program's own arguments after Qt took its options: the -nograb that QtArguments put in is taken out where Qt
// left it in (Qt on Wayland does not know it).
QStringList withoutNoGrab(QStringList arguments);

} // namespace chrono_ip_scanner
