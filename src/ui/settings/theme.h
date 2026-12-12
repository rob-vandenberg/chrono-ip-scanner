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

#include <QColor>
#include <QPalette>

// --- Version ------------------------------------------------------------
// theme.h 1.5.133

// --- Version history ----------------------------------------------------
// v1.5.133: slider_fill, slider_handle and slider_tick: 51 named colours (changelist CQ)
// v1.5.131: The 48 named colours of application-requirements.md (APPLICATION-REQUIREMENTS.md 3.9.2), changelist CO
// v0.0.3: Initial release, adapted from Chrono Rename

namespace chrono_ip_scanner {

enum class Theme { System, Light, Dark };

QString themeName(Theme theme);
Theme themeFromName(const QString& name);

// What the choice comes to now. A system that does not say counts as light.
bool isDark(Theme theme);

// The program's own colours, the same in every Chrono program (APPLICATION-REQUIREMENTS.md, section 3.9.2), by
// name. Every colour the program draws comes from here.
enum class ThemeColour {
    Window,
    WindowText,
    Base,
    AlternateBase,
    Text,
    Placeholder,
    DisabledText,
    Button,
    ButtonTop,
    ButtonBottom,
    ButtonPressed,
    ButtonBorder,
    ButtonText,
    FieldBorder,
    ViewBorder,
    Frame,
    HeaderTop,
    HeaderBottom,
    HeaderBorder,
    Highlight,
    HighlightedText,
    Focus,
    TooltipBase,
    TooltipText,
    Link,
    LinkVisited,
    BrightText,
    Light,
    Midlight,
    Mid,
    Dark,
    Shadow,
    ScrollbarGroove,
    ScrollbarHandle,
    ScrollbarHandleHover,
    SliderGroove,
    SliderFill,
    SliderHandle,
    SliderTick,
    IndicatorBorder,
    IndicatorFill,
    IndicatorMark,
    MenuBase,
    Separator,
    Icon,
    IconFolder,
    IconInformation,
    IconWarning,
    IconCritical,
    IconOnColour,
    Danger,
};

// The colour of that name in the theme in use (useDarkColours).
QColor themeColour(ThemeColour name);
// The colour of that name in the dark or the light theme.
QColor themeColour(ThemeColour name, bool dark);
// Which of the two themes themeColour() answers from: set whenever the theme is shown.
void useDarkColours(bool dark);
bool usesDarkColours();

// The colors of every window, built from the named colours.
QPalette lightPalette();
QPalette darkPalette();

} // namespace chrono_ip_scanner
