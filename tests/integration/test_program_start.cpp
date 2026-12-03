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
#include "device_list_model.h"
#include "version.h"
#include "fixed_places.h"
#include "main_window.h"
#include "settings/appearance.h"
#include "settings/program_scale.h"
#include "single_instance.h"

#include <QApplication>
#include <QSettings>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include <QUuid>

// --- Version ------------------------------------------------------------
// test_program_start.cpp 1.2.87

// --- Version history ----------------------------------------------------
// v1.2.87: --dark and --light choose the theme of this run
// v0.0.21: The owner's first-start size; --reset starts as if freshly installed
// v0.0.18: The title carries the version
// v0.0.5: The first size is the reference program's, grown with the desktop's text
// v0.0.3: The main window takes the appearance
// v0.0.2: Initial release: -nograb, one running program, the main window's size and place

namespace {

QString uniqueName()
{
    return QStringLiteral("chrono-ip-scanner-test-") + QUuid::createUuid().toString(QUuid::WithoutBraces);
}

} // namespace

class TestProgramStart : public QObject
{
    Q_OBJECT

private slots:
    void qt_is_given_nograb_right_after_the_program_name()
    {
        char program[] = "chrono-ip-scanner";
        char option[] = "--something";
        char* argv[] = {program, option, nullptr};
        chrono_ip_scanner::QtArguments arguments(2, argv);
        QCOMPARE(arguments.count(), 3);
        QCOMPARE(QByteArray(arguments.values()[0]), QByteArray("chrono-ip-scanner"));
        QCOMPARE(QByteArray(arguments.values()[1]), QByteArray("-nograb"));
        QCOMPARE(QByteArray(arguments.values()[2]), QByteArray("--something"));
        QCOMPARE(arguments.values()[3], nullptr);
    }

    void nograb_never_ends_up_among_the_programs_own_arguments()
    {
        const QStringList left = {QStringLiteral("chrono-ip-scanner"), QStringLiteral("-nograb"),
                                  QStringLiteral("192.0.2.1")};
        QCOMPARE(chrono_ip_scanner::withoutNoGrab(left),
                 QStringList({QStringLiteral("chrono-ip-scanner"), QStringLiteral("192.0.2.1")}));
    }

    void the_first_start_runs_and_a_second_start_ends()
    {
        const QString name = uniqueName();
        chrono_ip_scanner::SingleInstance first(name);
        QVERIFY(first.becomeTheOnlyOne());
        QSignalSpy asked(&first, &chrono_ip_scanner::SingleInstance::showRequested);
        bool secondRuns = true;
        // The second start waits for an answer, so it runs while the first keeps handling its events.
        QMetaObject::invokeMethod(this, [&] {
            chrono_ip_scanner::SingleInstance second(name);
            secondRuns = second.becomeTheOnlyOne(QByteArrayLiteral("token-1"));
        }, Qt::QueuedConnection);
        QTRY_COMPARE_WITH_TIMEOUT(asked.count(), 1, 5000);
        QVERIFY(!secondRuns);
        QCOMPARE(asked.first().first().toByteArray(), QByteArrayLiteral("token-1"));
    }

    void a_name_left_by_a_crash_never_blocks_a_start()
    {
        const QString name = uniqueName();
        {
            chrono_ip_scanner::SingleInstance gone(name);
            QVERIFY(gone.becomeTheOnlyOne());
        }
        chrono_ip_scanner::SingleInstance next(name);
        QVERIFY(next.becomeTheOnlyOne());
    }

    void the_main_window_comes_back_at_its_size_and_place()
    {
        QTemporaryDir folder;
        QVERIFY(folder.isValid());
        QSettings settings(folder.filePath(QStringLiteral("test.conf")), QSettings::IniFormat);
        chrono_ip_scanner::Appearance appearance(settings);
        {
            chrono_ip_scanner::MainWindow window(settings, appearance);
            window.show();
            window.setGeometry(120, 140, 700, 500);
            QVERIFY(QTest::qWaitForWindowExposed(&window));
            window.close();
        }
        chrono_ip_scanner::MainWindow again(settings, appearance);
        QCOMPARE(again.size(), QSize(700, 500));
        QCOMPARE(again.windowTitle(), QStringLiteral("Chrono IP Scanner %1").arg(chrono_ip_scanner::programVersion()));
    }

    void reset_starts_as_if_freshly_installed()
    {
        QTemporaryDir folder;
        QVERIFY(folder.isValid());
        QSettings settings(folder.filePath(QStringLiteral("test.conf")), QSettings::IniFormat);
        {
            chrono_ip_scanner::Appearance appearance(settings);
            chrono_ip_scanner::MainWindow earlier(settings, appearance);
            earlier.resize(500, 400);
            settings.setValue(QStringLiteral("window/geometry"), earlier.saveGeometry());
        }
        settings.setValue(QStringLiteral("favorites/list"), QStringLiteral("kept"));
        // Without --reset everything stays.
        QVERIFY(!chrono_ip_scanner::resetWhenAsked(settings, {QStringLiteral("chrono-ip-scanner")}));
        QVERIFY(settings.contains(QStringLiteral("favorites/list")));
        // With it, nothing stored is left, and the window starts at its first size with no favorites.
        QVERIFY(chrono_ip_scanner::resetWhenAsked(settings, {QStringLiteral("chrono-ip-scanner"), QStringLiteral("--reset")}));
        QVERIFY(settings.allKeys().isEmpty());
        chrono_ip_scanner::Appearance appearance(settings);
        chrono_ip_scanner::MainWindow window(settings, appearance);
        QCOMPARE(window.size(), QSize(chrono_ip_scanner::scaledSize(1092), chrono_ip_scanner::scaledSize(697)));
        QCOMPARE(window.favorites().rowCount(), 0);
    }

    void the_theme_options_choose_the_theme_at_the_start()
    {
        using chrono_ip_scanner::Theme;
        using chrono_ip_scanner::themeAsked;
        const QString program = QStringLiteral("chrono-ip-scanner");
        QVERIFY(!themeAsked({program}).has_value());
        QCOMPARE(themeAsked({program, QStringLiteral("--dark")}), Theme::Dark);
        QCOMPARE(themeAsked({program, QStringLiteral("--light")}), Theme::Light);
        // The last of the two wins; --reset beside it changes nothing.
        QCOMPARE(themeAsked({program, QStringLiteral("--light"), QStringLiteral("--reset"), QStringLiteral("--dark")}),
                 Theme::Dark);
        QTemporaryDir folder;
        QVERIFY(folder.isValid());
        QSettings settings(folder.filePath(QStringLiteral("test.conf")), QSettings::IniFormat);
        settings.setValue(QStringLiteral("appearance/theme"), QStringLiteral("light"));
        {
            // Without an option, the stored theme.
            chrono_ip_scanner::Appearance appearance(settings);
            QCOMPARE(appearance.theme(), Theme::Light);
        }
        {
            // With one, its theme for this run, and the stored theme stays as it was.
            chrono_ip_scanner::Appearance appearance(settings, Theme::Dark);
            QCOMPARE(appearance.theme(), Theme::Dark);
            QCOMPARE(settings.value(QStringLiteral("appearance/theme")).toString(), QStringLiteral("light"));
            appearance.setTheme(Theme::System);
        }
    }

    void a_damaged_kept_size_gives_the_first_size()
    {
        QTemporaryDir folder;
        QVERIFY(folder.isValid());
        QSettings settings(folder.filePath(QStringLiteral("test.conf")), QSettings::IniFormat);
        settings.setValue(QStringLiteral("window/geometry"), QByteArrayLiteral("not a geometry"));
        chrono_ip_scanner::Appearance appearance(settings);
        chrono_ip_scanner::MainWindow window(settings, appearance);
        QCOMPARE(window.size(), QSize(chrono_ip_scanner::scaledSize(1092), chrono_ip_scanner::scaledSize(697)));
    }
};

QTEST_MAIN(TestProgramStart)
#include "test_program_start.moc"
