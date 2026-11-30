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

#include "manufacturers.h"

#include <QFile>

// --- Version ------------------------------------------------------------
// manufacturers.cpp 0.0.6

// --- Version history ----------------------------------------------------
// v0.0.6: Initial release

namespace chrono_ip_scanner {

const Manufacturers& Manufacturers::carried()
{
    static const Manufacturers list = [] {
        QFile file(QStringLiteral(":/data/manufacturers.tsv"));
        return Manufacturers(file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray());
    }();
    return list;
}

Manufacturers::Manufacturers(const QByteArray& list)
{
    for (const QByteArray& line : list.split('\n')) {
        if (line.isEmpty() || line.startsWith('#')) {
            continue;
        }
        const qsizetype tab = line.indexOf('\t');
        if (tab > 0) {
            m_byPrefix.insert(QString::fromLatin1(line.left(tab)).toUpper(), QString::fromUtf8(line.mid(tab + 1)).trimmed());
        }
    }
}

QString Manufacturers::of(const QString& mac) const
{
    QString digits;
    for (const QChar character : mac) {
        if (character.isLetterOrNumber()) {
            digits.append(character.toUpper());
        }
    }
    if (digits.size() != 12) {
        return {};
    }
    // The longest assignment first: a 36-bit block inside a 24-bit one belongs to its own owner.
    for (const int length : {9, 7, 6}) {
        const auto found = m_byPrefix.constFind(digits.left(length));
        if (found != m_byPrefix.constEnd()) {
            return *found;
        }
    }
    return {};
}

} // namespace chrono_ip_scanner
