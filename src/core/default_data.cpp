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
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QStandardPaths>

// --- Version ------------------------------------------------------------
// default_data.cpp 1.3.120

// --- Version history ----------------------------------------------------
// v1.3.120: The copy in Documents is renewed when the program's file changed and the person did not change the copy
// v1.2.73: Only the services file: no fingerprints file (D-016)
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

QString personalDataFolder()
{
    const QString named = qEnvironmentVariable("CHRONO_IP_SCANNER_DOCUMENTS");
    if (!named.isEmpty()) {
        return named;
    }
    return QDir(QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation))
        .filePath(QStringLiteral("chrono-ip-scanner"));
}

void copyDefaultFiles(QSettings& settings, bool firstRun)
{
    // Nothing is lost when it fails (a full disk, no Documents folder): the files are still beside the program.
    const QDir target(personalDataFolder());
    const auto fingerprintOf = [](const QString& path) -> QByteArray {
        QFile file(path);
        if (!file.open(QIODevice::ReadOnly)) {
            return {};
        }
        return QCryptographicHash::hash(file.readAll(), QCryptographicHash::Sha256).toHex();
    };
    for (const QString& name : {QStringLiteral("services.json")}) {
        const QString source = QDir(defaultDataFolder()).filePath(name);
        const QString copy = target.filePath(name);
        const QString recordKey = QStringLiteral("documents/") + name;
        const QByteArray program = fingerprintOf(source);
        if (program.isEmpty()) {
            continue;
        }
        if (QFile::exists(copy)) {
            const QByteArray mine = fingerprintOf(copy);
            const QByteArray recorded = settings.value(recordKey).toByteArray();
            if (mine == program) {
                settings.setValue(recordKey, program);
                continue;
            }
            // Changed by the person since the program copied it: it is theirs and stays as it is.
            if (!recorded.isEmpty() && mine != recorded) {
                continue;
            }
            // The new copy is written beside the old one first: a full disk never leaves the person without one.
            const QString fresh = copy + QStringLiteral(".new");
            QFile::remove(fresh); // a half-written copy of the program's own from an earlier try
            if (!QFile::copy(source, fresh)) {
                QFile::remove(fresh);
                continue;
            }
            QFile::setPermissions(fresh, QFile::permissions(fresh) | QFile::WriteOwner);
            // A copy from before the program recorded its copies may hold the person's changes: it stays beside, as
            // .old; QFile::rename never replaces a file, so an earlier .old is never lost and the copy then stays.
            const bool setAside = recorded.isEmpty() ? QFile::rename(copy, copy + QStringLiteral(".old"))
                                                     : QFile::remove(copy);
            if (setAside && QFile::rename(fresh, copy)) {
                settings.setValue(recordKey, program);
            } else {
                QFile::remove(fresh);
            }
            continue;
        } else if (!firstRun || !QDir().mkpath(target.path())) {
            // A copy the person removed is not brought back.
            continue;
        }
        if (QFile::copy(source, copy)) {
            // The package installs it read-only for others; the person's copy is the person's to change.
            QFile::setPermissions(copy, QFile::permissions(copy) | QFile::WriteOwner);
            settings.setValue(recordKey, program);
        }
    }
}

QString importFolder()
{
    const QString folder = personalDataFolder();
    return QDir(folder).exists() ? folder : QDir::homePath();
}

} // namespace chrono_ip_scanner
