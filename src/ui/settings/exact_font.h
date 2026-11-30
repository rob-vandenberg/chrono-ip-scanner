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

#include <QByteArray>
#include <QFont>

#include <optional>

class QFontDialog;
class QWidget;

// --- Version ------------------------------------------------------------
// exact_font.h 0.0.3

// --- Version history ----------------------------------------------------
// v0.0.3: Initial release, adapted from Chrono Rename
namespace chrono_ip_scanner {

// Qt draws a font in whole pixels only, so 80% and 85% can be the same text. The program's own fonts come out at every
// size: the next whole size is drawn from a copy of the font, in memory, that says of itself how much larger or
// smaller it is (Chrono Rename's D-030).

// This font, so large: in pixels, with parts of them. Fonts that are not the program's own come out in whole pixels.
QFont exactFont(const QFont& font, double pixels);
// How large it really is drawn.
double exactPixelSize(const QFont& font);
// The font as it is named without any of this.
QFont plainFont(const QFont& font);
// The copies are nothing to choose.
void hideExactFonts(QFontDialog& dialog);
// Asks the person for a font, starting from this one. None when it was canceled.
std::optional<QFont> chooseFont(QWidget* parent, const QFont& font, const QString& title, bool monospaced = false);
// From here on other sizes are asked for; the copies that were only for the sizes before are let go by the second.
void startNewExactFonts();
void forgetUnusedExactFonts();

// The font file with this many units to its size instead of its own, under this name. Empty when it is no such file.
QByteArray fontWithUnits(const QByteArray& file, int units, const QString& family);
int unitsOfFont(const QByteArray& file);

} // namespace chrono_ip_scanner
