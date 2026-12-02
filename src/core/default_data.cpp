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

#include "default_data.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QStandardPaths>

// --- Version ------------------------------------------------------------
// default_data.cpp 1.1.70

// --- Version history ----------------------------------------------------
// v1.1.70: personalDataFolder and copyDefaultFiles
// v1.1.69: Initial release

namespace chrono_ip_scanner {

namespace {

std::optional<QByteArray> readData(const QString& name, QString* why)
{
    QFile file(QDir(defaultDataFolder()).filePath(name));
    if (!file.open(QIODevice::ReadOnly)) {
        if (why != nullptr) {
            *why = QCoreApplication::translate("DefaultData", "The program's file %1 cannot be read: %2")
                       .arg(QDir::toNativeSeparators(file.fileName()), file.errorString());
        }
        return std::nullopt;
    }
    return file.readAll();
}

} // namespace

QString defaultDataFolder()
{
    const QString named = qEnvironmentVariable("CHRONO_IP_SCANNER_DATA");
    return !named.isEmpty() ? named : QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("data"));
}

std::optional<ScanSetupFile> defaultServices(QString* why)
{
    const std::optional<QByteArray> bytes = readData(QStringLiteral("services.json"), why);
    return bytes ? readScanSetupFile(*bytes, why) : std::nullopt;
}

std::optional<QList<Fingerprint>> defaultFingerprints(QString* why)
{
    const std::optional<QByteArray> bytes = readData(QStringLiteral("fingerprints.json"), why);
    return bytes ? readFingerprintFile(*bytes, why) : std::nullopt;
}

QString personalDataFolder()
{
    const QString named = qEnvironmentVariable("CHRONO_IP_SCANNER_DOCUMENTS");
    if (!named.isEmpty()) {
        return named;
    }
    return QDir(QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation))
        .filePath(QStringLiteral("chrono-ip-scanner"));
}

void copyDefaultFiles()
{
    // Nothing is lost when it fails (a full disk, no Documents folder): the files are still beside the program.
    const QDir target(personalDataFolder());
    if (!QDir().mkpath(target.path())) {
        return;
    }
    for (const QString& name : {QStringLiteral("services.json"), QStringLiteral("fingerprints.json")}) {
        const QString copy = target.filePath(name);
        if (!QFile::exists(copy) && QFile::copy(QDir(defaultDataFolder()).filePath(name), copy)) {
            // The package installs it read-only for others; the person's copy is the person's to change.
            QFile::setPermissions(copy, QFile::permissions(copy) | QFile::WriteOwner);
        }
    }
}

QString importFolder()
{
    const QString folder = personalDataFolder();
    return QDir(folder).exists() ? folder : QDir::homePath();
}

} // namespace chrono_ip_scanner
