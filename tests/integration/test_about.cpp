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
#include <QFile>
#include <QScrollBar>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSettings>
#include <QScopeGuard>
#include <QTemporaryDir>
#include <QtTest>

// --- Version ------------------------------------------------------------
// test_about.cpp 1.5.159

// --- Version history ----------------------------------------------------
// v1.5.159: The License border in frame, checked on its left side (rounded corners)
// v1.5.158: The scroll bar has no border: its edge is the groove
// v1.5.148: Minimize button; the size kept at 100% and taken over from the old geometry (changelist DF)
// v1.5.131: The colours of the theme file, 640 x 480, 320 px answer, Check for Update (changelist CO)
// v1.4.127: The measures, colours, scroll bar, keyboard and licence text of APPLICATION-REQUIREMENTS.md section 6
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

int leftIn(const QWidget* box, const QWidget* part) { return part->mapTo(box, QPoint(0, 0)).x(); }
int rightIn(const QWidget* box, const QWidget* part) { return leftIn(box, part) + part->width(); }

template<typename Part>
Part* partOf(const AboutBox* about, const char* name)
{
    return about->findChild<Part*>(QString::fromLatin1(name));
}

// Every measure of APPLICATION-REQUIREMENTS.md section 6.1, in pixels at 100%, scaled.
void verifyMeasures(const AboutBox* about)
{
    const auto* icon = partOf<QLabel>(about, "aboutIcon");
    const auto* name = partOf<QLabel>(about, "aboutName");
    const auto* copyright = partOf<QLabel>(about, "aboutCopyright");
    auto* link = partOf<QLabel>(about, "aboutLink");
    const auto* licence = partOf<QPlainTextEdit>(about, "aboutLicence");
    const auto* scrollBar = partOf<QScrollBar>(about, "aboutScrollBar");
    const auto* check = partOf<QPushButton>(about, "aboutCheck");
    const auto* close = partOf<QPushButton>(about, "aboutClose");
    const auto* answer = partOf<QLabel>(about, "aboutAnswer");
    QVERIFY(icon && name && copyright && link && licence && scrollBar && check && close && answer);
    const int margin = scaledSize(18);
    // 18 around; the icon 80 x 80 in the top-left corner.
    QCOMPARE(leftIn(about, icon), margin);
    QCOMPARE(topIn(about, icon), margin);
    QCOMPARE(icon->size(), QSize(scaledSize(80), scaledSize(80)));
    QCOMPARE(icon->pixmap().deviceIndependentSize().toSize(), icon->size());
    // The lines 18 after the icon: the name's top at the icon's top, the link's underline on its last row, the
    // copyright centred between them.
    for (const QLabel* line : {name, copyright, static_cast<const QLabel*>(link)}) {
        QCOMPARE(leftIn(about, line) - rightIn(about, icon), scaledSize(18));
    }
    QCOMPARE(topIn(about, name), topIn(about, icon));
    QCOMPARE(lastVisibleRowIn(about, link), bottomIn(about, icon) - 1);
    const double nameMiddle = (topIn(about, name) + bottomIn(about, name)) / 2.0;
    const double linkMiddle = (topIn(about, link) + bottomIn(about, link)) / 2.0;
    const double copyrightMiddle = (topIn(about, copyright) + bottomIn(about, copyright)) / 2.0;
    QVERIFY(qAbs(copyrightMiddle - (nameMiddle + linkMiddle) / 2.0) <= 1.0);
    QVERIFY(bottomIn(about, name) <= topIn(about, copyright));
    // The licence field 18 below the icon; its scroll bar 6 beside it, 18 wide, as high, 18 from the right edge.
    QCOMPARE(topIn(about, licence) - bottomIn(about, icon), scaledSize(18));
    QCOMPARE(leftIn(about, licence), margin);
    QCOMPARE(leftIn(about, scrollBar) - rightIn(about, licence), scaledSize(6));
    QCOMPARE(scrollBar->width(), scaledSize(18));
    QCOMPARE(topIn(about, scrollBar), topIn(about, licence));
    QCOMPARE(scrollBar->height(), licence->height());
    QVERIFY(scrollBar->isVisible());
    QCOMPARE(about->width() - rightIn(about, scrollBar), margin);
    // 12 between the border and the text on all four sides.
    const QRect text = licence->viewport()->geometry();
    const int inside = scaledSize(1) + scaledSize(12);
    QCOMPARE(text.left(), inside);
    QCOMPARE(text.top(), inside);
    QCOMPARE(licence->width() - (text.right() + 1), inside);
    QCOMPARE(licence->height() - (text.bottom() + 1), inside);
    // The buttons 24 below the field, in the bottom corners: 150 and 100 wide, 36 high; the answer 16 after the
    // check button, 320 wide.
    QCOMPARE(topIn(about, check) - bottomIn(about, licence), scaledSize(24));
    QCOMPARE(check->size(), QSize(scaledSize(150), scaledSize(36)));
    QCOMPARE(close->size(), QSize(scaledSize(100), scaledSize(36)));
    QCOMPARE(leftIn(about, check), margin);
    QCOMPARE(about->width() - rightIn(about, close), margin);
    QCOMPARE(about->height() - bottomIn(about, check), margin);
    QCOMPARE(about->height() - bottomIn(about, close), margin);
    QCOMPARE(leftIn(about, answer) - rightIn(about, check), scaledSize(16));
    QCOMPARE(answer->width(), scaledSize(320));
    QVERIFY(answer->wordWrap());
    QVERIFY(close->isDefault());
}

// The colour of one pixel of the box as it is drawn.
QColor pixelOf(AboutBox* about, QPoint place)
{
    return about->grab().toImage().pixelColor(place * about->devicePixelRatioF());
}

void verifyColors(AboutBox* about, bool dark)
{
    const auto* licence = partOf<QPlainTextEdit>(about, "aboutLicence");
    const auto* scrollBar = partOf<QScrollBar>(about, "aboutScrollBar");
    QVERIFY(licence && scrollBar);
    const QPoint field = licence->mapTo(about, QPoint(0, 0));
    QCOMPARE(pixelOf(about, QPoint(2, 2)), QColor(dark ? "#202326" : "#eff0f1"));
    // The border in frame, checked halfway down its left side: its corners are rounded.
    const QPoint leftSide = field + QPoint(0, licence->height() / 2);
    QCOMPARE(pixelOf(about, leftSide), QColor(dark ? "#303336" : "#c6c8ca"));
    QCOMPARE(pixelOf(about, leftSide + QPoint(scaledSize(1) + 2, 0)), QColor(dark ? "#1a1c1f" : "#ffffff"));
    QCOMPARE(pixelOf(about, scrollBar->mapTo(about, QPoint(0, scrollBar->height() / 2))),
             QColor(dark ? "#1a1c1f" : "#ffffff"));
    QCOMPARE(about->palette().color(QPalette::WindowText), QColor(dark ? "#fcfcfc" : "#232629"));
    QCOMPARE(about->palette().color(QPalette::Link), QColor(dark ? "#1d99f3" : "#2980b9"));
    QCOMPARE(about->palette().color(QPalette::Highlight), QColor("#3daee9"));
    QCOMPARE(about->palette().color(QPalette::HighlightedText), QColor(dark ? "#fcfcfc" : "#ffffff"));
    // The buttons' gradient: the top colour just inside the border, the bottom one just above it.
    const auto* close = partOf<QPushButton>(about, "aboutClose");
    const QPoint button = close->mapTo(about, QPoint(close->width() / 2, 0));
    QCOMPARE(pixelOf(about, button), QColor(dark ? "#505357" : "#b8babc"));
    const QColor top = pixelOf(about, button + QPoint(0, scaledSize(1)));
    const QColor bottom = pixelOf(about, button + QPoint(0, close->height() - scaledSize(1) - 1));
    const QColor wantedTop(dark ? "#3d4044" : "#fcfcfc");
    const QColor wantedBottom(dark ? "#34373a" : "#f0f0f1");
    QVERIFY2(qAbs(top.red() - wantedTop.red()) <= 2 && qAbs(bottom.red() - wantedBottom.red()) <= 2,
             qPrintable(QStringLiteral("top %1, bottom %2").arg(top.name(), bottom.name())));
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

    void the_about_box_has_the_measures_of_section_6()
    {
        QTemporaryDir folder;
        QSettings settings(folder.filePath(QStringLiteral("test.conf")), QSettings::IniFormat);
        Appearance appearance(settings);
        MainWindow window(settings, appearance);
        AboutBox* about = window.showAbout();
        QVERIFY(QTest::qWaitForWindowExposed(about));
        // 640 x 480 at first, and never smaller.
        QCOMPARE(about->size(), QSize(640, 480));
        QCOMPARE(about->minimumSize(), QSize(640, 480));
        verifyMeasures(about);
        if (QTest::currentTestFailed()) {
            return;
        }
        // A larger window gives all the extra room to the licence field.
        const QSize field = about->findChild<QPlainTextEdit*>()->size();
        about->resize(about->width() + 100, about->height() + 80);
        QTRY_COMPARE(about->findChild<QPlainTextEdit*>()->size(), field + QSize(100, 80));
        verifyMeasures(about);
        if (QTest::currentTestFailed()) {
            return;
        }
        // Also after a change of the scale while the box is open.
        const auto scaleBack = qScopeGuard([scaleBefore = programScale()] { setProgramScale(scaleBefore); });
        setProgramScale(150);
        QCoreApplication::processEvents();
        QCoreApplication::processEvents();
        verifyMeasures(about);
        about->accept();
    }

    void it_opens_at_its_size_at_100_percent_times_the_scale()
    {
        // The size the person gave it is kept at 100% (application-requirements.md, section 2.3 item 6): at 120% it
        // opens 1.2 times as large. A size kept the old way, in screen pixels, is taken over once and removed.
        QTemporaryDir folder;
        QSettings settings(folder.filePath(QStringLiteral("test.conf")), QSettings::IniFormat);
        settings.setValue(QStringLiteral("about/geometry"), QByteArray("not a geometry"));
        settings.setValue(QStringLiteral("about/place-size"), QSizeF(660, 490));
        Appearance appearance(settings);
        MainWindow window(settings, appearance);
        const auto scaleBack = qScopeGuard([scaleBefore = programScale()] { setProgramScale(scaleBefore); });
        setProgramScale(120);
        AboutBox* about = window.showAbout();
        QVERIFY(QTest::qWaitForWindowExposed(about));
        QTRY_COMPARE(about->size(), QSize(792, 588));
        QVERIFY(!settings.contains(QStringLiteral("about/geometry")));
        about->accept();
        QCOMPARE(settings.value(QStringLiteral("about/place-size")).toSizeF(), QSizeF(660, 490));
    }

    void the_font_is_11_points_and_the_name_14_times_that()
    {
        QTemporaryDir folder;
        QSettings settings(folder.filePath(QStringLiteral("test.conf")), QSettings::IniFormat);
        Appearance appearance(settings);
        MainWindow window(settings, appearance);
        AboutBox* about = window.showAbout();
        QFont font = programFontAtFullSize();
        font.setPointSizeF(11);
        QCOMPARE(QFontInfo(about->font()).pixelSize(), QFontInfo(scaledFont(font)).pixelSize());
        const auto* name = about->findChild<QLabel*>(QStringLiteral("aboutName"));
        QVERIFY(name->font().bold());
        QCOMPARE(name->font().pointSizeF(), about->font().pointSizeF() * 1.4);
        about->accept();
    }

    void the_colors_of_both_themes_follow_a_change_of_theme()
    {
        QTemporaryDir folder;
        QSettings settings(folder.filePath(QStringLiteral("test.conf")), QSettings::IniFormat);
        Appearance appearance(settings);
        const auto themeBack = qScopeGuard([&appearance] { appearance.setTheme(Theme::Light); });
        appearance.setTheme(Theme::Dark);
        MainWindow window(settings, appearance);
        AboutBox* about = window.showAbout();
        QVERIFY(QTest::qWaitForWindowExposed(about));
        verifyColors(about, true);
        if (QTest::currentTestFailed()) {
            return;
        }
        appearance.setTheme(Theme::Light);
        QCoreApplication::processEvents();
        verifyColors(about, false);
        about->accept();
    }

    void the_keyboard_scrolls_the_licence_and_escape_closes()
    {
        QTemporaryDir folder;
        QSettings settings(folder.filePath(QStringLiteral("test.conf")), QSettings::IniFormat);
        Appearance appearance(settings);
        MainWindow window(settings, appearance);
        AboutBox* about = window.showAbout();
        QVERIFY(QTest::qWaitForWindowActive(about));
        auto* licence = about->findChild<QPlainTextEdit*>(QStringLiteral("aboutLicence"));
        const auto* scrollBar = about->findChild<QScrollBar*>(QStringLiteral("aboutScrollBar"));
        QTRY_COMPARE(QApplication::focusWidget(), licence);
        QVERIFY(scrollBar->maximum() > 0);
        QCOMPARE(scrollBar->value(), 0);
        QTest::keyClick(licence, Qt::Key_Down);
        QCOMPARE(scrollBar->value(), 1);
        QTest::keyClick(licence, Qt::Key_Up);
        QCOMPARE(scrollBar->value(), 0);
        QTest::keyClick(licence, Qt::Key_PageDown);
        QCOMPARE(scrollBar->value(), licence->verticalScrollBar()->pageStep());
        QCOMPARE(scrollBar->pageStep(), licence->verticalScrollBar()->pageStep());
        QTest::keyClick(licence, Qt::Key_PageUp);
        QCOMPARE(scrollBar->value(), 0);
        QTest::keyClick(licence, Qt::Key_End);
        QCOMPARE(scrollBar->value(), scrollBar->maximum());
        QTest::keyClick(licence, Qt::Key_Home);
        QCOMPARE(scrollBar->value(), 0);
        // The scroll bar beside the text scrolls it too.
        const_cast<QScrollBar*>(scrollBar)->triggerAction(QAbstractSlider::SliderPageStepAdd);
        QCOMPARE(licence->verticalScrollBar()->value(), scrollBar->value());
        QVERIFY(scrollBar->value() > 0);
        QTest::keyClick(licence, Qt::Key_Escape);
        QTRY_VERIFY(!about->isVisible());
    }

    void the_box_shows_only_the_licence_file()
    {
        QTemporaryDir folder;
        QSettings settings(folder.filePath(QStringLiteral("test.conf")), QSettings::IniFormat);
        Appearance appearance(settings);
        MainWindow window(settings, appearance);
        AboutBox* about = window.showAbout();
        QFile file(QStringLiteral(":/LICENSE"));
        QVERIFY(file.open(QIODevice::ReadOnly));
        const QString wanted = QString::fromUtf8(file.readAll());
        QCOMPARE(about->findChild<QPlainTextEdit*>()->toPlainText(), wanted);
        QVERIFY(wanted.startsWith(QStringLiteral("                    GNU AFFERO GENERAL PUBLIC LICENSE")));
        // No hard wrap inside a sentence: the first sentence of the preamble is one line.
        QVERIFY(wanted.contains(QStringLiteral(
            "  The GNU Affero General Public License is a free, copyleft license for software and other kinds of works, "
            "specifically designed to ensure cooperation with the community in the case of network server software.\n")));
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
        // Minimize, maximize and close, as every window (application-requirements.md, section 2.1).
        QVERIFY(about->windowFlags() & Qt::WindowMinimizeButtonHint);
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
        QCOMPARE(buttons, QStringList({"Check for Update", "Close"}));
        about->move(40, 50);
        about->resize(760, 560);
        QTRY_COMPARE(about->size(), QSize(760, 560));
        about->accept();
        // Its size at 100%, so it follows the UI scaling (section 2.3 item 6), and its place.
        QCOMPARE(settings.value(QStringLiteral("about/place-size")).toSizeF(), QSizeF(760, 560) * 100.0 / programScale());
        QVERIFY(settings.contains(QStringLiteral("about/place-position")));
    }
};

QTEST_MAIN(TestAbout)
#include "test_about.moc"
