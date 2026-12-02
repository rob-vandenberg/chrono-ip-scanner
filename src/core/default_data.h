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

#include <optional>

// --- Version ------------------------------------------------------------
// default_data.h 1.1.70

// --- Version history ----------------------------------------------------
// v1.1.70: The program's files copied to the person's Documents folder
// v1.1.69: Initial release

namespace chrono_ip_scanner {

// The program's own files (REQUIREMENTS.md, B10.4 and B10.6): data/services.json (the groups, the services and the
// profiles) and data/fingerprints.json, beside the program as the package installs them. They are read at the first
// run (also after Delete stored data) and by Restore Defaults; changing them changes no code.

// Their folder: "data" beside the program, or the folder CHRONO_IP_SCANNER_DATA names (the tests).
QString defaultDataFolder();
// The services file; nothing when it cannot be read, and `why` says why.
std::optional<ScanSetupFile> defaultServices(QString* why = nullptr);
// The fingerprints file; nothing when it cannot be read, and `why` says why.
std::optional<QList<Fingerprint>> defaultFingerprints(QString* why = nullptr);

// The person's own folder for the program's files, where Import services... and Import fingerprints... open:
// "chrono-ip-scanner" in the Documents folder (whatever the desktop calls it), or the folder
// CHRONO_IP_SCANNER_DOCUMENTS names (the tests).
QString personalDataFolder();
// The first run copies the program's two files there (the owner, 2 December 2026); a file already there is kept.
void copyDefaultFiles();
// Where Import services... and Import fingerprints... open: that folder, or the home folder when it is not there.
QString importFolder();

} // namespace chrono_ip_scanner
