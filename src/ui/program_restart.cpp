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

#include "program_restart.h"

#include "default_data.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QProcess>

#include <cstdlib>

#ifdef Q_OS_WIN
#include <windows.h>
#endif

// --- Version ------------------------------------------------------------
// program_restart.cpp 1.5.132

// --- Version history ----------------------------------------------------
// v1.5.132: The factory reset deletes the Documents folder too (changelist CP)
// v1.5.131: Initial release: the one restart of the update and the factory reset (changelist CO)

namespace chrono_ip_scanner {

namespace {

bool asked = false;
bool deleteAsked = false;

// Looks every 0.2 seconds, 150 times: at most 30 seconds.
const QString linuxScript = QStringLiteral(
    "i=0; while kill -0 \"$1\" 2>/dev/null; do i=$((i+1)); [ \"$i\" -gt 150 ] && break; sleep 0.2; done; exec \"$2\"");

// The installed program on Linux; the copy that runs otherwise.
QString programToStart()
{
#ifndef Q_OS_WIN
    const QString installed = QStringLiteral("/opt/chrono-ip-scanner/chrono-ip-scanner");
    if (QFileInfo(QCoreApplication::applicationDirPath()) == QFileInfo(QStringLiteral("/opt/chrono-ip-scanner"))) {
        return installed;
    }
#endif
    return QCoreApplication::applicationFilePath();
}

void startHelper()
{
    const qint64 processNumber = QCoreApplication::applicationPid();
#ifdef Q_OS_WIN
    QProcess helper;
    helper.setProgram(QStringLiteral("powershell.exe"));
    helper.setNativeArguments(QStringLiteral("-NoProfile -NonInteractive -WindowStyle Hidden -Command \"%1\"")
                                  .arg(windowsHelperCommand(processNumber, programToStart())));
    // Hidden and in its own group, never DETACHED_PROCESS: PowerShell started that way ends at once (section 11.8,
    // mistake 2).
    helper.setCreateProcessArgumentsModifier([](QProcess::CreateProcessArguments* arguments) {
        arguments->flags &= ~static_cast<DWORD>(DETACHED_PROCESS | CREATE_NEW_CONSOLE);
        arguments->flags |= CREATE_NO_WINDOW | CREATE_NEW_PROCESS_GROUP;
    });
    helper.startDetached();
#else
    // Qt starts a detached process in a session of its own, so it outlives this process.
    QProcess::startDetached(QStringLiteral("/bin/sh"), linuxHelperArguments(processNumber, programToStart()));
#endif
}

} // namespace

void requestRestart(bool deleteSettings)
{
    asked = true;
    deleteAsked = deleteAsked || deleteSettings;
    // At once: no window is asked to close, so none can ask a question or keep the program alive.
    QCoreApplication::exit(0);
}

bool restartRequested()
{
    return asked;
}

void deleteAllSettings(QSettings& settings)
{
    const QString file = settings.fileName();
    settings.clear();
    settings.sync();
    if (settings.format() == QSettings::NativeFormat && !QFileInfo(file).isAbsolute()) {
        // The Windows registry: clear() removed every value.
        return;
    }
    // The settings file lives in the program's own folder (~/.config/chrono-ip-scanner): the whole folder goes,
    // with whatever else the program kept there. What cannot be deleted is skipped.
    const QFileInfo info(file);
    QDir folder = info.absoluteDir();
    if (folder.dirName() == QCoreApplication::organizationName()) {
        folder.removeRecursively();
    } else {
        QFile::remove(file);
    }
}

void deleteEverythingCreated(QSettings& settings)
{
    // As right after the install (the owner, Q246): the settings and the folder the first start fills in Documents
    // (~/Documents/chrono-ip-scanner); the next start copies services.json there again. Files the person saved
    // elsewhere, and downloaded updates, stay (the owner, Q247).
    deleteAllSettings(settings);
    QDir(personalDataFolder()).removeRecursively();
}

void finishRestart(QSettings& settings)
{
    if (!asked) {
        return;
    }
    if (deleteAsked) {
        deleteEverythingCreated(settings);
    } else {
        settings.sync();
    }
    startHelper();
    // At once, so no thread can hold the process.
    std::_Exit(0);
}

QStringList linuxHelperArguments(qint64 processNumber, const QString& programFile)
{
    return {QStringLiteral("-c"), linuxScript, QStringLiteral("chrono-ip-scanner-restart"),
            QString::number(processNumber), programFile};
}

QString windowsHelperCommand(qint64 processNumber, const QString& programFile)
{
    QString quoted = programFile;
    quoted.replace(QLatin1Char('\''), QStringLiteral("''"));
    return QStringLiteral("Wait-Process -Id %1 -Timeout 30 -ErrorAction SilentlyContinue; Start-Process '%2'")
        .arg(processNumber)
        .arg(quoted);
}

} // namespace chrono_ip_scanner
