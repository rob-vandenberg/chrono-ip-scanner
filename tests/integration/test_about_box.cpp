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

#include "c_about_box.h"
#include "app_setup.h"
#include "main_window.h"
#include "settings/appearance.h"
#include "settings/program_scale.h"
#include "settings/theme.h"
#include "updater.h"
#include "version.h"

#include <QLabel>
#include <QPlainTextEdit>
#include <QPointer>
#include <QPushButton>
#include <QScrollBar>
#include <QSettings>
#include <QStyleOptionSlider>
#include <QTemporaryDir>
#include <QtTest>

// --- Version ------------------------------------------------------------
// test_about_box.cpp 1.5.160

// --- Version history ----------------------------------------------------
// v1.5.160: Initial release: the shared CAboutBox in place of the program's own About box (changelist DM)

using namespace chrono_ip_scanner;

namespace {

QPushButton* buttonOf(const QWidget* about, const QString& text)
{
    for (QPushButton* button : about->findChildren<QPushButton*>()) {
        if (button->text() == text) {
            return button;
        }
    }
    return nullptr;
}

QStringList labelTexts(const QWidget* about)
{
    QStringList texts;
    for (const QLabel* label : about->findChildren<QLabel*>()) {
        texts.append(label->text());
    }
    return texts;
}

} // namespace

class TestAboutBox : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase() { setUpApplication(); }

    void f1_opens_one_about_box_with_the_program_and_its_license()
    {
        QTemporaryDir folder;
        QSettings settings(folder.filePath(QStringLiteral("test.conf")), QSettings::IniFormat);
        Appearance appearance(settings);
        MainWindow window(settings, appearance);
        QCOMPARE(window.actions().about->shortcut(), QKeySequence(Qt::Key_F1));
        window.actions().about->trigger();
        QPointer<CAboutBox> about = window.showAbout();
        QVERIFY(about != nullptr);
        QCOMPARE(window.showAbout(), about.data());
        QVERIFY(QTest::qWaitForWindowExposed(about));
        QCOMPARE(about->windowTitle(), QStringLiteral("About Chrono IP Scanner"));
        const QString labels = labelTexts(about).join(QLatin1Char('\n'));
        QVERIFY(labels.contains(QStringLiteral("Chrono IP Scanner %1").arg(programVersion())));
        QVERIFY(labels.contains(QStringLiteral("Copyright © 2026 Rob Vandenberg")));
        QVERIFY(labels.contains(QStringLiteral("https://github.com/rob-vandenberg/chrono-ip-scanner")));
        // The project's own LICENSE, without hard wraps inside a sentence (chapter 16 item 5).
        const auto* text = about->findChild<QPlainTextEdit*>();
        QVERIFY(text != nullptr);
        QVERIFY(text->toPlainText().contains(QStringLiteral("GNU AFFERO GENERAL PUBLIC LICENSE")));
        QVERIFY(text->toPlainText().contains(QStringLiteral(
            "  The GNU Affero General Public License is a free, copyleft license for software and other kinds of works, "
            "specifically designed to ensure cooperation with the community in the case of network server software.\n")));
        QVERIFY(buttonOf(about, QStringLiteral("Check for Update")) != nullptr);
        QPushButton* close = buttonOf(about, QStringLiteral("Close"));
        QVERIFY(close != nullptr);
        // Its size at 100% and its place are kept under a key of its own (section 2.3).
        about->move(40, 50);
        about->resize(760, 560);
        QTRY_COMPARE(about->size(), QSize(760, 560));
        close->click();
        QTRY_VERIFY(about.isNull());
        QCOMPARE(settings.value(QStringLiteral("about/place-size")).toSizeF(), QSizeF(760, 560) * 100.0 / programScale());
        QVERIFY(settings.contains(QStringLiteral("about/place-position")));
    }

    void check_for_update_shows_its_answer_beside_the_button()
    {
        QTemporaryDir folder;
        QSettings settings(folder.filePath(QStringLiteral("test.conf")), QSettings::IniFormat);
        Appearance appearance(settings);
        MainWindow window(settings, appearance);
        // The test program does not run from the package's folder, so no request goes to GitHub.
        window.updater().setInstallKindForTests(InstallKind::None);
        QPointer<CAboutBox> about = window.showAbout();
        buttonOf(about, QStringLiteral("Check for Update"))->click();
        QCOMPARE(window.updater().state(), Updater::State::NotInstalled);
        QVERIFY(labelTexts(about).join(QLatin1Char(' ')).contains(QStringLiteral("not installed from a package")));
        about->close();
        QTRY_VERIFY(about.isNull());
    }

    void a_scroll_bar_has_no_arrows_no_border_and_its_handle_reaches_both_ends()
    {
        QTemporaryDir folder;
        QSettings settings(folder.filePath(QStringLiteral("test.conf")), QSettings::IniFormat);
        Appearance appearance(settings);
        QScrollBar bar(Qt::Vertical);
        bar.resize(18, 300);
        bar.setRange(0, 100);
        bar.setPageStep(50);
        QStyleOptionSlider option;
        const auto optionAt = [&bar, &option](int value) {
            bar.setValue(value);
            option.initFrom(&bar);
            option.orientation = bar.orientation();
            option.minimum = bar.minimum();
            option.maximum = bar.maximum();
            option.pageStep = bar.pageStep();
            option.singleStep = bar.singleStep();
            option.sliderPosition = bar.sliderPosition();
            option.sliderValue = bar.value();
            option.subControls = QStyle::SC_All;
        };
        const QStyle* style = bar.style();
        optionAt(0);
        QVERIFY(style->subControlRect(QStyle::CC_ScrollBar, &option, QStyle::SC_ScrollBarSubLine, &bar).isEmpty());
        QVERIFY(style->subControlRect(QStyle::CC_ScrollBar, &option, QStyle::SC_ScrollBarAddLine, &bar).isEmpty());
        QCOMPARE(style->subControlRect(QStyle::CC_ScrollBar, &option, QStyle::SC_ScrollBarSlider, &bar).top(), 0);
        optionAt(100);
        QCOMPARE(style->subControlRect(QStyle::CC_ScrollBar, &option, QStyle::SC_ScrollBarSlider, &bar).bottom(),
                 bar.height() - 1);
        // No border: halfway down, where the handle is not, the edge is the groove's own colour.
        optionAt(0);
        const QImage image = bar.grab().toImage();
        const QPoint edge = QPoint(0, bar.height() - bar.height() / 8) * bar.devicePixelRatioF();
        QCOMPARE(image.pixelColor(edge), themeColour(ThemeColour::ScrollbarGroove));
    }
};

QTEST_MAIN(TestAboutBox)
#include "test_about_box.moc"
