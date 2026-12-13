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

#include "license_file.h"

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>

// --- Version ------------------------------------------------------------
// license_file.cpp 1.5.160

// --- Version history ----------------------------------------------------
// v1.5.160: Initial release (changelist DM)

namespace chrono_ip_scanner {

QString licenseFilePath()
{
    const QDir program(QCoreApplication::applicationDirPath());
    // Windows: beside the program.
    if (QFileInfo(program.filePath(QStringLiteral("LICENSE"))).isFile()) {
        return program.filePath(QStringLiteral("LICENSE"));
    }
    // From its source: the program is built in build/src/app inside the project, whose own LICENSE is three folders up.
    QDir folder = program;
    for (int level = 0; level < 3 && folder.cdUp(); ++level) {
        if (QFileInfo(folder.filePath(QStringLiteral("LICENSE"))).isFile()
            && QFileInfo(folder.filePath(QStringLiteral("CMakeLists.txt"))).isFile()) {
            return folder.filePath(QStringLiteral("LICENSE"));
        }
    }
    // Linux: the package's documentation folder (packaging/nfpm.yaml).
    const QString documentation = QStringLiteral("/usr/share/doc/chrono-ip-scanner/LICENSE");
    return QFileInfo(documentation).isFile() ? documentation : QString();
}

} // namespace chrono_ip_scanner
