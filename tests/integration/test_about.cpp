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
#include "settings/appearance.h"
#include "settings/program_scale.h"
#include "updater.h"
#include "version.h"

#include <QImage>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSettings>
#include <QScopeGuard>
#include <QTemporaryDir>
#include <QtTest>

// --- Version ------------------------------------------------------------
// test_about.cpp 1.4.126

// --- Version history ----------------------------------------------------
// v1.4.126: 16 pixels after the icon, 16 below the last visible row, 17 below the icon (the owner)
// v1.4.125: The licence text starts 13 scaled pixels below the icon (changelist CK)
// v1.4.124: The name, the copyright and the link together exactly as high as the icon (changelist CJ)
// v0.0.29: The release check moved to test_release_check; Check for update answers in the box
// v0.0.12: Initial release

using namespace chrono_ip_scanner;

namespace {

// Where a part of the About box starts and ends, from the top of the box.
int topIn(const QWidget* box, const QWidget* part) { return part->mapTo(box, QPoint(0, 0)).y(); }
int bottomIn(const QWidget* box, const QWidget* part) { return topIn(box, part) + part->height(); }

// The last row of a label that shows anything, from the top of the box: where the eye sees its text end.
int lastVisibleRowIn(const QWidget* box, QLabel* label)
{
    QImage image(label->size(), QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    label->render(&image, QPoint(), QRegion(), QWidget::DrawChildren);
    for (int row = image.height() - 1; row >= 0; --row) {
        for (int column = 0; column < image.width(); ++column) {
            if (qAlpha(image.pixel(column, row)) != 0) {
                return topIn(box, label) + row;
            }
        }
    }
    return -1;
}

void verifyLinedUpWithTheIcon(const AboutBox* about)
{
    const auto* icon = about->findChild<QLabel*>(QStringLiteral("aboutIcon"));
    const auto* name = about->findChild<QLabel*>(QStringLiteral("aboutName"));
    const auto* copyright = about->findChild<QLabel*>(QStringLiteral("aboutCopyright"));
    auto* link = about->findChild<QLabel*>(QStringLiteral("aboutLink"));
    const auto* licence = about->findChild<QPlainTextEdit*>();
    QVERIFY(icon && name && copyright && link && licence);
    // The owner's empty pixels at 100%: 16 between the icon and the lines, 17 between the icon and the licence text,
    // 16 between the link's last visible row (its underline) and the licence text.
    for (const QLabel* line : {name, copyright, static_cast<const QLabel*>(link)}) {
        QCOMPARE(line->mapTo(about, QPoint(0, 0)).x() - (icon->mapTo(about, QPoint(0, 0)).x() + icon->width()),
                 scaledSize(16));
    }
    QCOMPARE(topIn(about, licence) - bottomIn(about, icon), scaledSize(17));
    QCOMPARE(topIn(about, licence) - (lastVisibleRowIn(about, link) + 1), scaledSize(16));
    QCOMPARE(icon->height(), icon->pixmap().deviceIndependentSize().toSize().height());
    // The copyright in the middle between the middles of the name and the link, to the pixel.
    const double nameMiddle = (topIn(about, name) + bottomIn(about, name)) / 2.0;
    const double linkMiddle = (topIn(about, link) + bottomIn(about, link)) / 2.0;
    const double copyrightMiddle = (topIn(about, copyright) + bottomIn(about, copyright)) / 2.0;
    QVERIFY2(qAbs(copyrightMiddle - (nameMiddle + linkMiddle) / 2.0) <= 1.0,
             qPrintable(QStringLiteral("copyright middle %1, name %2, link %3").arg(copyrightMiddle).arg(nameMiddle).arg(linkMiddle)));
}

} // namespace

class TestAbout : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase() { setUpApplication(); }

    void a_copy_not_from_a_package_says_so_in_the_about_box()
    {
        QTemporaryDir folder;
        QSettings settings(folder.filePath(QStringLiteral("test.conf")), QSettings::IniFormat);
        Appearance appearance(settings);
        MainWindow window(settings, appearance);
        // The test program does not run from the package's folder, so no request goes to GitHub.
        window.updater().setInstallKindForTests(InstallKind::None);
        AboutBox* about = window.showAbout();
        about->checkButton()->click();
        QCOMPARE(window.updater().state(), Updater::State::NotInstalled);
        QVERIFY(about->answerLabel()->text().contains(QStringLiteral("not installed from a package")));
        QVERIFY(about->checkButton()->isEnabled());
        about->accept();
    }

    void the_lines_stand_16_pixels_from_the_icon_and_the_licence_text()
    {
        QTemporaryDir folder;
        QSettings settings(folder.filePath(QStringLiteral("test.conf")), QSettings::IniFormat);
        Appearance appearance(settings);
        MainWindow window(settings, appearance);
        AboutBox* about = window.showAbout();
        QVERIFY(QTest::qWaitForWindowExposed(about));
        verifyLinedUpWithTheIcon(about);
        if (QTest::currentTestFailed()) {
            return;
        }
        // Also after a change of the scale while the box is open.
        const auto scaleBack = qScopeGuard([scaleBefore = programScale()] { setProgramScale(scaleBefore); });
        setProgramScale(150);
        QCoreApplication::processEvents();
        QCoreApplication::processEvents();
        verifyLinedUpWithTheIcon(about);
        about->accept();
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
