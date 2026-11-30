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

#include "release_check.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QStringList>

// --- Version ------------------------------------------------------------
// release_check.cpp 0.0.12

// --- Version history ----------------------------------------------------
// v0.0.12: Initial release

namespace chrono_ip_scanner {

namespace {

constexpr int notFound = 404;
constexpr int ok = 200;

} // namespace

int compareVersions(const QString& left, const QString& right)
{
    const QStringList a = left.split(QLatin1Char('.'));
    const QStringList b = right.split(QLatin1Char('.'));
    for (qsizetype part = 0; part < std::max(a.size(), b.size()); ++part) {
        const int x = a.value(part).toInt();
        const int y = b.value(part).toInt();
        if (x != y) {
            return x < y ? -1 : 1;
        }
    }
    return 0;
}

ReleaseAnswer readRelease(const QByteArray& answer, int httpStatus, const QString& running)
{
    // GitHub answers "not found" both before the repository exists and before its first release.
    if (httpStatus == notFound) {
        return {.kind = ReleaseAnswer::Kind::NoRelease, .version = {}, .page = {}};
    }
    if (httpStatus != ok) {
        return {};
    }
    const QJsonObject release = QJsonDocument::fromJson(answer).object();
    QString tag = release.value(QStringLiteral("tag_name")).toString().trimmed();
    if (tag.startsWith(QLatin1Char('v'), Qt::CaseInsensitive)) {
        tag.remove(0, 1);
    }
    static const QRegularExpression form(QStringLiteral("^\\d+(\\.\\d+)*$"));
    if (!form.match(tag).hasMatch()) {
        return {};
    }
    const QUrl page(release.value(QStringLiteral("html_url")).toString());
    const bool newer = compareVersions(tag, running) > 0;
    return {.kind = newer ? ReleaseAnswer::Kind::Newer : ReleaseAnswer::Kind::Current, .version = tag, .page = page};
}

} // namespace chrono_ip_scanner
