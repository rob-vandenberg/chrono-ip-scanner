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

#include <QSettings>
#include <QString>
#include <QStringList>

// --- Version ------------------------------------------------------------
// program_restart.h 1.5.132

// --- Version history ----------------------------------------------------
// v1.5.132: deleteEverythingCreated (changelist CP)
// v1.5.131: Initial release: the one restart of the update and the factory reset (changelist CO)

namespace chrono_ip_scanner {

// The program's one restart (application-requirements.md, section 11.5), for the Restart of an update and for the
// factory reset. The caller stops its busy work first; this ends the event loop at once, without asking any window
// to close. main() then calls finishRestart.
void requestRestart(bool deleteSettings);
[[nodiscard]] bool restartRequested();

// After the event loop has ended: when a restart was asked, deletes every settings file when that was asked too
// (a file that cannot be deleted is skipped), starts the helper that starts the program again once this process is
// gone, and ends this process at once. Returns only when no restart was asked.
void finishRestart(QSettings& settings);

// Deletes every settings file of the program: the settings themselves and their folder (section 12.2).
void deleteAllSettings(QSettings& settings);
// The factory reset: every settings file and the program's folder in Documents, so the program is as after its
// install (section 12.2).
void deleteEverythingCreated(QSettings& settings);

// The helper, apart from the program: what it runs, to wait at most 30 seconds for the process number to be gone
// and then start the program file. On Linux /bin/sh with its arguments; on Windows a hidden PowerShell command.
[[nodiscard]] QStringList linuxHelperArguments(qint64 processNumber, const QString& programFile);
[[nodiscard]] QString windowsHelperCommand(qint64 processNumber, const QString& programFile);

} // namespace chrono_ip_scanner
