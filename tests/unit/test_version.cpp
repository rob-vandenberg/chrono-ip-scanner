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

#include "version.h"

#include <QRegularExpression>
#include <QTest>

// --- Version ------------------------------------------------------------
// test_version.cpp 0.0.2

// --- Version history ----------------------------------------------------
// v0.0.2: Initial release

class TestVersion : public QObject
{
    Q_OBJECT

private slots:
    void the_version_is_the_one_of_the_project_line()
    {
        QCOMPARE(chrono_ip_scanner::programVersion(), QStringLiteral(CHRONO_IP_SCANNER_PROJECT_VERSION));
    }

    void the_version_has_three_numbers_and_dots_only()
    {
        const QRegularExpression form(QStringLiteral("^\\d+\\.\\d+\\.\\d+$"));
        QVERIFY(form.match(chrono_ip_scanner::programVersion()).hasMatch());
    }
};

QTEST_GUILESS_MAIN(TestVersion)
#include "test_version.moc"
