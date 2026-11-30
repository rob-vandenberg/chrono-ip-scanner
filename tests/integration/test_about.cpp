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

#include "about_box.h"
#include "app_setup.h"
#include "main_window.h"
#include "release_check.h"
#include "settings/appearance.h"
#include "version.h"

#include <QLabel>
#include <QPushButton>
#include <QSettings>
#include <QTemporaryDir>
#include <QtTest>

// --- Version ------------------------------------------------------------
// test_about.cpp 0.0.12

// --- Version history ----------------------------------------------------
// v0.0.12: Initial release

using namespace chrono_ip_scanner;

class TestAbout : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase() { setUpApplication(); }

    void versions_compare_number_by_number()
    {
        QCOMPARE(compareVersions(QStringLiteral("0.0.10"), QStringLiteral("0.0.9")), 1);
        QCOMPARE(compareVersions(QStringLiteral("1.0.0"), QStringLiteral("1.0.0")), 0);
        QCOMPARE(compareVersions(QStringLiteral("0.9.0"), QStringLiteral("1.0")), -1);
    }

    void githubs_answer_says_newer_current_or_none()
    {
        const QByteArray newer = R"({"tag_name":"v0.1.0","html_url":"https://example.org/r/0.1.0"})";
        const ReleaseAnswer later = readRelease(newer, 200, QStringLiteral("0.0.12"));
        QCOMPARE(later.kind, ReleaseAnswer::Kind::Newer);
        QCOMPARE(later.version, QStringLiteral("0.1.0"));
        QCOMPARE(later.page, QUrl(QStringLiteral("https://example.org/r/0.1.0")));
        QCOMPARE(readRelease(R"({"tag_name":"0.0.12"})", 200, QStringLiteral("0.0.12")).kind,
                 ReleaseAnswer::Kind::Current);
        QCOMPARE(readRelease("{}", 404, QStringLiteral("0.0.12")).kind, ReleaseAnswer::Kind::NoRelease);
        QCOMPARE(readRelease("not json", 200, QStringLiteral("0.0.12")).kind, ReleaseAnswer::Kind::Unreadable);
        QCOMPARE(readRelease("", 0, QStringLiteral("0.0.12")).kind, ReleaseAnswer::Kind::Unreadable);
    }

    void f1_opens_one_about_box_that_is_a_window()
    {
        QTemporaryDir folder;
        QSettings settings(folder.filePath(QStringLiteral("test.conf")), QSettings::IniFormat);
        Appearance appearance(settings);
        MainWindow window(settings, appearance);
        QCOMPARE(window.actions().about->shortcut(), QKeySequence(Qt::Key_F1));
        window.actions().about->trigger();
        AboutBox* about = window.showAbout();
        QCOMPARE(window.showAbout(), about);
        QVERIFY(QTest::qWaitForWindowExposed(about));
        QCOMPARE(about->windowTitle(), QStringLiteral("About Chrono IP Scanner"));
        // A window: it can be resized, unlike a dialog box.
        QVERIFY(about->minimumSize() != about->maximumSize());
        QVERIFY(about->windowFlags() & Qt::WindowMaximizeButtonHint);
        QStringList texts;
        for (const QLabel* label : about->findChildren<QLabel*>()) {
            texts.append(label->text());
        }
        QVERIFY(texts.contains(QStringLiteral("Chrono IP Scanner %1").arg(programVersion())));
        QVERIFY(texts.contains(QStringLiteral("Copyright © 2026 Rob Vandenberg")));
        QVERIFY(texts.join(QLatin1Char(' ')).contains(QStringLiteral("github.com/rob-vandenberg/chrono-ip-scanner")));
        QVERIFY(about->licenceText().contains(QStringLiteral("GNU AFFERO GENERAL PUBLIC LICENSE")));
        QStringList buttons;
        for (const QPushButton* button : about->findChildren<QPushButton*>()) {
            buttons.append(button->text());
        }
        QCOMPARE(buttons, QStringList({"Check for update", "Close"}));
        about->move(40, 50);
        about->resize(500, 400);
        QTRY_COMPARE(about->size(), QSize(500, 400));
        about->accept();
        QVERIFY(settings.contains(QStringLiteral("about/geometry")));
    }
};

QTEST_MAIN(TestAbout)
#include "test_about.moc"
