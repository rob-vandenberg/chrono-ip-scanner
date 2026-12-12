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

class QFileDialog;
class QWidget;

// --- Version ------------------------------------------------------------
// file_dialogs.h 1.5.131

// --- Version history ----------------------------------------------------
// v1.5.131: Initial release: every file dialog is Qt's own, in the program's colours and icons (changelist CO)

namespace chrono_ip_scanner {

// Every file dialog of the program is Qt's own, never the system's, so it shows the program's colours, and its
// icons are the program's own (application-requirements.md, sections 9.2 item 6 and 9.4).
void useOwnFileDialog(QFileDialog& dialog);

// The file chosen to open, or empty when the person cancelled. The filter as QFileDialog takes it.
[[nodiscard]] QString chooseFileToOpen(QWidget* parent, const QString& caption, const QString& folder,
                                       const QString& filter = {});
// The file chosen to save to, or empty; a folder or a proposed file path to start from.
[[nodiscard]] QString chooseFileToSave(QWidget* parent, const QString& caption, const QString& proposed,
                                       const QString& filter);

} // namespace chrono_ip_scanner
