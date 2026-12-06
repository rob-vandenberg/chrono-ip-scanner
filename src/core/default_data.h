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

#include "service_list.h"

#include <QList>
#include <QString>

#include <QSettings>

#include <optional>

// --- Version ------------------------------------------------------------
// default_data.h 1.3.120

// --- Version history ----------------------------------------------------
// v1.3.120: The copy in Documents is renewed when the program's file changed and the person did not change the copy
// v1.2.73: Only the services file: the conversations are in it (D-016)
// v1.1.70: The program's files copied to the person's Documents folder
// v1.1.69: Initial release

namespace chrono_ip_scanner {

// The program's own file (REQUIREMENTS.md, B10.4): data/services.json (the groups, the services with their
// conversations, the Windows resources and the profiles), beside the program as the package installs it. They are read at the first
// run (also after Delete stored data) and by Restore Defaults; changing them changes no code.

// Their folder: "data" beside the program, or the folder CHRONO_IP_SCANNER_DATA names (the tests).
QString defaultDataFolder();
// The services file; nothing when it cannot be read, and `why` says why.
std::optional<ScanSetupFile> defaultServices(QString* why = nullptr);

// The person's own folder for the program's files, where Import services... opens:
// "chrono-ip-scanner" in the Documents folder (whatever the desktop calls it), or the folder
// CHRONO_IP_SCANNER_DOCUMENTS names (the tests).
QString personalDataFolder();
// The first run copies the program's file there (the owner, 2 December 2026). Later starts renew the copy when the
// program's file changed, unless the person changed the copy (the owner, 6 December 2026); a copy made before this
// was recorded is kept beside it as services.json.old. `settings` records what was copied.
void copyDefaultFiles(QSettings& settings, bool firstRun);
// Where Import services... opens: that folder, or the home folder when it is not there.
QString importFolder();

} // namespace chrono_ip_scanner
