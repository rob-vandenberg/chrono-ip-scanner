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
#include "settings/program_scale.h"
#include "settings/settings_section_registry.h"
#include "settings/settings_window.h"

#include <QFrame>
#include <QListWidget>
#include <QScreen>
#include <QScrollArea>
#include <QScrollBar>
#include <QSettings>
#include <QSlider>
#include <QStyle>
#include <QStyleOptionSlider>
#include <QTemporaryDir>
#include <QtTest>

// --- Version ------------------------------------------------------------
// test_settings_scales.cpp 1.5.151

// --- Version history ----------------------------------------------------
// v1.5.151: The slider 19 pixels high, its handle 13 at the bottom; no fixed 596 (changelist DI)
// v1.5.150: Initial release: Settings > General fits at every scale, the sidebar level with Factory reset (changelist DH)

using namespace chrono_ip_scanner;

namespace {

// How Settings > General stands: whether its page needs a scroll bar, and the bottom of the sidebar and of the last
// frame, in the window.
struct GeneralFit {
    bool scrolls = true;
    int sidebarBottom = 0;
    int lastFrameBottom = 0;
};

GeneralFit fitOf(const SettingsWindow& window)
{
    GeneralFit fit;
    const SettingsSection* general = window.section(settings_sections::general);
    const auto* area = qobject_cast<const QScrollArea*>(general->parentWidget()->parentWidget());
    const auto* sidebar = window.findChild<QListWidget*>();
    const QList<QFrame*> frames = general->findChildren<QFrame*>(Qt::FindDirectChildrenOnly);
    if (area == nullptr || sidebar == nullptr || frames.isEmpty()) {
        return fit;
    }
    fit.scrolls = area->verticalScrollBar()->maximum() > 0;
    fit.sidebarBottom = sidebar->mapTo(&window, QPoint(0, sidebar->height())).y();
    fit.lastFrameBottom = frames.last()->mapTo(&window, QPoint(0, frames.last()->height())).y();
    return fit;
}

void settle()
{
    for (int turn = 0; turn < 5; ++turn) {
        QCoreApplication::processEvents();
        QTest::qWait(10);
    }
}

} // namespace

class TestSettingsScales : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase() { setUpApplication(); }

    void general_fits_at_every_scale_with_the_sidebar_level_with_factory_reset()
    {
        // The window's least height is General's own, measured at the scale in use (changelist DH): no scroll bar on
        // General and the sidebar ending on the bottom line of the Factory reset frame, at each of the 31 scales the
        // slider has, as the scale changes while the window is open.
        QTemporaryDir folder;
        QSettings settings(folder.filePath(QStringLiteral("test.conf")), QSettings::IniFormat);
        Appearance appearance(settings);
        SettingsWindow window({.settings = settings, .appearance = appearance});
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        settle();
        for (int scale = smallestProgramScale; scale <= largestProgramScale; scale += programScaleStep) {
            appearance.setScale(scale);
            settle();
            const GeneralFit fit = fitOf(window);
            // A window taller than 90% of the screen is held at that, so its buttons stay in reach; then General
            // scrolls, and the window is as high as the screen lets it be.
            const int screenLimit = static_cast<int>(window.screen()->availableGeometry().height() * 0.9);
            if (fit.scrolls && window.height() >= screenLimit - 1) {
                continue;
            }
            QVERIFY2(!fit.scrolls, qPrintable(QStringLiteral("General scrolls at %1%").arg(scale)));
            QVERIFY2(fit.sidebarBottom == fit.lastFrameBottom,
                     qPrintable(QStringLiteral("at %1%: sidebar ends at %2, Factory reset at %3")
                                    .arg(scale).arg(fit.sidebarBottom).arg(fit.lastFrameBottom)));
        }
        appearance.setScale(100);
        settle();
        window.reject();
    }

    void the_slider_is_19_pixels_its_handle_13_at_the_bottom()
    {
        // As in Chrono Thumbnails (changelist DI): a horizontal slider 19 pixels high at 100%, from the top of its longest
        // tick mark to the bottom of its handle, scaled once; its handle 13 pixels high at its bottom.
        QTemporaryDir folder;
        QSettings settings(folder.filePath(QStringLiteral("test.conf")), QSettings::IniFormat);
        Appearance appearance(settings);
        SettingsWindow window({.settings = settings, .appearance = appearance});
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        auto* slider = window.section(settings_sections::general)->findChild<QSlider*>();
        QVERIFY(slider != nullptr);
        for (int scale = smallestProgramScale; scale <= largestProgramScale; scale += programScaleStep) {
            appearance.setScale(scale);
            settle();
            QVERIFY2(slider->height() == scaledSize(19),
                     qPrintable(QStringLiteral("at %1%: %2 high").arg(scale).arg(slider->height())));
            QStyleOptionSlider option;
            option.initFrom(slider);
            option.orientation = slider->orientation();
            option.tickPosition = slider->tickPosition();
            option.tickInterval = slider->tickInterval();
            option.minimum = slider->minimum();
            option.maximum = slider->maximum();
            option.sliderPosition = slider->value();
            option.sliderValue = slider->value();
            const QRect handle = slider->style()->subControlRect(QStyle::CC_Slider, &option, QStyle::SC_SliderHandle, slider);
            QCOMPARE(handle.height(), scaledSize(13));
            QCOMPARE(handle.bottom() + 1, slider->height());
        }
        appearance.setScale(100);
        settle();
        window.reject();
    }

    void a_window_opened_at_105_percent_fits_too()
    {
        // The owner's case: Settings opened while the scale is already 105%.
        QTemporaryDir folder;
        QSettings settings(folder.filePath(QStringLiteral("test.conf")), QSettings::IniFormat);
        Appearance appearance(settings);
        appearance.setScale(105);
        SettingsWindow window({.settings = settings, .appearance = appearance});
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        settle();
        const GeneralFit fit = fitOf(window);
        QVERIFY(!fit.scrolls);
        QCOMPARE(fit.sidebarBottom, fit.lastFrameBottom);
        appearance.setScale(100);
        settle();
        window.reject();
    }
};

QTEST_MAIN(TestSettingsScales)
#include "test_settings_scales.moc"
