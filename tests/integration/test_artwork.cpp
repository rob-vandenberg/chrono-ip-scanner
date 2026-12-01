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

#include "app_setup.h"
#include "settings/appearance.h"
#include "settings/theme.h"
#include "toolbar_icon.h"

#include <QApplication>
#include <QSettings>
#include <QTemporaryDir>
#include <QtTest>

// --- Version ------------------------------------------------------------
// test_artwork.cpp 1.0.46

// --- Version history ----------------------------------------------------
// v1.0.46: The eye icon
// v1.0.44: The double-arrow Expand/Collapse icon
// v1.0.43: The Expand/Collapse icon
// v0.0.4: Initial release

using namespace chrono_ip_scanner;

class TestArtwork : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase() { setUpApplication(); }

    void the_program_has_its_own_icon()
    {
        QVERIFY(!programIcon().isNull());
        QVERIFY(!programIcon().pixmap(64, 64).isNull());
    }

    void every_icon_is_there_in_the_light_and_the_dark_theme()
    {
        QTemporaryDir folder;
        QSettings settings(folder.filePath(QStringLiteral("test.conf")), QSettings::IniFormat);
        Appearance appearance(settings);
        for (const Theme theme : {Theme::Light, Theme::Dark}) {
            appearance.setTheme(theme);
            for (const char* name : {"about", "alive", "collapse-all", "dead", "expand-all", "expand-collapse", "explore", "eye", "favorites", "ftp", "http", "https", "options", "pause", "print-preview", "print", "printer", "rdp", "save", "scan", "shared-folder", "stop", "subnet-class-c", "subnet-this", "support", "toolbar-more", "unknown"}) {
                const QIcon icon = toolbarIcon(QLatin1String(name));
                QVERIFY2(!icon.pixmap(24, 24).isNull(), name);
            }
        }
        appearance.setTheme(Theme::System);
    }
};

QTEST_MAIN(TestArtwork)
#include "test_artwork.moc"
