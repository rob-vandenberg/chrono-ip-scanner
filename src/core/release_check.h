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
#include <QString>
#include <QUrl>

// --- Version ------------------------------------------------------------
// release_check.h 0.0.12

// --- Version history ----------------------------------------------------
// v0.0.12: Initial release

namespace chrono_ip_scanner {

// The program's page on GitHub (REQUIREMENTS.md, B3.6, B12).
inline const QUrl repositoryPage(QStringLiteral("https://github.com/rob-vandenberg/chrono-ip-scanner"));
// Where GitHub tells the newest release.
inline const QUrl latestReleaseQuestion(
    QStringLiteral("https://api.github.com/repos/rob-vandenberg/chrono-ip-scanner/releases/latest"));

// What GitHub's answer says about this version.
struct ReleaseAnswer
{
    enum class Kind { Newer, Current, NoRelease, Unreadable };
    Kind kind = Kind::Unreadable;
    QString version{}; // the newest release's version, "x.y.z"
    QUrl page{};       // its page on GitHub
};

// Reads GitHub's answer to latestReleaseQuestion: its tag "v1.2.3" or "1.2.3" against the running version.
ReleaseAnswer readRelease(const QByteArray& answer, int httpStatus, const QString& running);
// -1, 0 or 1, number by number: 0.0.10 is newer than 0.0.9.
int compareVersions(const QString& left, const QString& right);

} // namespace chrono_ip_scanner
