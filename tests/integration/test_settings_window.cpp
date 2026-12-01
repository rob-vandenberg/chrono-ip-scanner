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
#include "device_view.h"
#include "main_window.h"
#include "settings/appearance.h"
#include "settings/program_scale.h"
#include "settings/section_scanning.h"
#include "settings/settings_section_registry.h"
#include "settings/settings_window.h"
#include "version.h"

#include <QApplication>
#include <QCheckBox>
#include <QListWidget>
#include <QFile>
#include <QFontInfo>
#include <QRadioButton>
#include <QSettings>
#include <QSlider>
#include <QTemporaryDir>
#include <QtTest>

#include <memory>

// --- Version ------------------------------------------------------------
// test_settings_window.cpp 1.0.35

// --- Version history ----------------------------------------------------
// v1.0.35: Custom services is part of Services
// v1.0.32: Services and Custom services; HTTP, HTTPS, FTP and RDP moved out of Resources
// v0.0.8: Performance, Resources and Misc
// v0.0.3: Initial release

using namespace chrono_ip_scanner;

class TestSettingsWindow : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase() { setUpApplication(); }
    void init();
    void cleanup();
    void it_opens_on_general_with_the_name_and_the_version();
    void the_slider_goes_from_50_to_200_in_steps_of_5_with_a_mark_every_25();
    void the_slider_scales_the_program_at_once();
    void cancel_puts_back_the_theme_and_the_scaling();
    void ok_keeps_the_theme_and_the_scaling_in_the_file();
    void the_settings_window_grows_and_shrinks_with_the_scaling();
    void the_main_window_keeps_its_own_size_when_scaled();
    void the_settings_window_comes_back_at_its_place();
    void options_opens_one_settings_window();
    void the_sections_are_general_performance_resources_services_custom_services_and_misc();
    void the_resources_start_as_the_reference_programs();
    void ok_keeps_performance_resources_and_misc();
    void the_speed_sets_how_many_addresses_are_asked_at_once();
    void the_lists_follow_alternate_background_color();

private:
    void choose(SettingsWindow& window, const QString& theme) const;

    std::unique_ptr<QTemporaryDir> m_folder;
    std::unique_ptr<QSettings> m_settings;
    std::unique_ptr<Appearance> m_appearance;
};

void TestSettingsWindow::init()
{
    m_folder = std::make_unique<QTemporaryDir>();
    QVERIFY(m_folder->isValid());
    m_settings = std::make_unique<QSettings>(m_folder->filePath(QStringLiteral("test.conf")), QSettings::IniFormat);
    m_appearance = std::make_unique<Appearance>(*m_settings);
}

void TestSettingsWindow::cleanup()
{
    m_appearance->setTheme(Theme::System);
    m_appearance->setScale(100);
    m_appearance.reset();
    m_settings.reset();
    m_folder.reset();
}

void TestSettingsWindow::choose(SettingsWindow& window, const QString& theme) const
{
    for (QRadioButton* button : window.findChildren<QRadioButton*>()) {
        if (button->text() == theme) {
            button->click();
        }
    }
}

void TestSettingsWindow::it_opens_on_general_with_the_name_and_the_version()
{
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    QCOMPARE(window.windowTitle(), QStringLiteral("Chrono IP Scanner %1 - Settings").arg(programVersion()));
    QCOMPARE(window.currentSection(), settings_sections::general);
}

void TestSettingsWindow::the_slider_goes_from_50_to_200_in_steps_of_5_with_a_mark_every_25()
{
    QCOMPARE(validProgramScale(10), 50);
    QCOMPARE(validProgramScale(250), 200);
    QCOMPARE(validProgramScale(112), 110);
    QCOMPARE(validProgramScale(113), 115);
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    auto* slider = window.section(settings_sections::general)->findChild<QSlider*>();
    QVERIFY(slider != nullptr);
    QCOMPARE(slider->minimum(), 50);
    QCOMPARE(slider->maximum(), 200);
    QCOMPARE(slider->singleStep(), 5);
    QCOMPARE(slider->tickInterval(), 25);
    QCOMPARE(slider->value(), 100);
}

void TestSettingsWindow::the_slider_scales_the_program_at_once()
{
    const int pixelsAtFullSize = QFontInfo(QApplication::font()).pixelSize();
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    window.section(settings_sections::general)->findChild<QSlider*>()->setValue(150);
    QCOMPARE(programScale(), 150);
    QVERIFY(QFontInfo(QApplication::font()).pixelSize() > pixelsAtFullSize);
    QCOMPARE(scaledSize(100), 150);
}

void TestSettingsWindow::cancel_puts_back_the_theme_and_the_scaling()
{
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    window.section(settings_sections::general)->findChild<QSlider*>()->setValue(175);
    choose(window, QStringLiteral("Dark"));
    QCOMPARE(m_appearance->theme(), Theme::Dark);
    window.reject();
    QCOMPARE(programScale(), 100);
    QCOMPARE(m_appearance->theme(), Theme::System);
    QVERIFY(!m_settings->contains(QStringLiteral("appearance/scale")));
}

void TestSettingsWindow::ok_keeps_the_theme_and_the_scaling_in_the_file()
{
    {
        SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
        window.section(settings_sections::general)->findChild<QSlider*>()->setValue(125);
        choose(window, QStringLiteral("Light"));
        window.accept();
    }
    m_settings->sync();
    // The file itself, as a new start reads it: Qt answers from memory within one run.
    QFile file(m_settings->fileName());
    QVERIFY(file.open(QIODevice::ReadOnly));
    const QByteArray written = file.readAll();
    QVERIFY(written.contains("[appearance]"));
    QVERIFY(written.contains("scale=125"));
    QVERIFY(written.contains("theme=light"));
}

void TestSettingsWindow::the_settings_window_grows_and_shrinks_with_the_scaling()
{
    // Small enough to grow on the test screen of 800 by 600, whose 90% caps every window.
    m_settings->setValue(QStringLiteral("settings-window/size-at-full-scale"), QSizeF(400, 300));
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    const QSize atFullSize = window.size();
    auto* slider = window.section(settings_sections::general)->findChild<QSlider*>();
    slider->setValue(150);
    QTRY_VERIFY(window.width() > atFullSize.width() && window.height() > atFullSize.height());
    slider->setValue(75);
    QTRY_VERIFY(window.width() < atFullSize.width() && window.height() < atFullSize.height());
    slider->setValue(100);
    QTRY_COMPARE(window.size(), atFullSize);
}

void TestSettingsWindow::the_main_window_keeps_its_own_size_when_scaled()
{
    MainWindow main(*m_settings, *m_appearance);
    main.resize(900, 600);
    main.show();
    QVERIFY(QTest::qWaitForWindowExposed(&main));
    const QSize before = main.size();
    m_appearance->setScale(75);
    QTest::qWait(50);
    QCOMPARE(main.size(), before);
    m_appearance->setScale(100);
}

void TestSettingsWindow::the_settings_window_comes_back_at_its_place()
{
    {
        SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        window.move(60, 70);
        QTRY_COMPARE(window.pos(), QPoint(60, 70));
        window.reject();
    }
    SettingsWindow again({.settings = *m_settings, .appearance = *m_appearance});
    QCOMPARE(again.pos(), QPoint(60, 70));
}

void TestSettingsWindow::options_opens_one_settings_window()
{
    MainWindow main(*m_settings, *m_appearance);
    SettingsWindow* first = main.showSettings();
    SettingsWindow* second = main.showSettings();
    QCOMPARE(first, second);
    first->reject();
}

void TestSettingsWindow::the_sections_are_general_performance_resources_services_custom_services_and_misc()
{
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    auto* sidebar = window.findChild<QListWidget*>();
    QStringList names;
    for (int row = 0; row < sidebar->count(); ++row) {
        names.append(sidebar->item(row)->text());
    }
    QCOMPARE(names, QStringList({"General", "Performance", "Resources", "Services", "Misc"}));
}

void TestSettingsWindow::the_resources_start_as_the_reference_programs()
{
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    QStringList ticked;
    QStringList open;
    for (QCheckBox* box : window.section(settings_sections::resources)->findChildren<QCheckBox*>()) {
        (box->isChecked() ? ticked : open).append(box->text());
    }
    QCOMPARE(ticked, QStringList({"Shared folders and printers", "NetBIOS group"}));
    QCOMPARE(open, QStringList({"Active user name", "Date, time, time zone"}));
    const auto performance = window.section(settings_sections::performance)->findChildren<QCheckBox*>();
    QCOMPARE(performance.size(), 1);
    QVERIFY(performance.first()->isChecked());
}

void TestSettingsWindow::ok_keeps_performance_resources_and_misc()
{
    {
        SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
        for (QCheckBox* box : window.section(settings_sections::resources)->findChildren<QCheckBox*>()) {
            if (box->text() == QStringLiteral("Active user name")) {
                box->setChecked(true);
            }
        }
        window.section(settings_sections::performance)->findChild<QSlider*>()->setValue(7);
        window.accept();
    }
    QCOMPARE(m_settings->value(QStringLiteral("resources/user")).toBool(), true);
    QCOMPARE(m_settings->value(QStringLiteral("resources/shares")).toBool(), true);
    QCOMPARE(m_settings->value(scan_settings::speed).toInt(), 7);
    QCOMPARE(m_settings->value(scan_settings::netbiosCharset).toString(), QStringLiteral("windows-1252"));
}

void TestSettingsWindow::the_speed_sets_how_many_addresses_are_asked_at_once()
{
    QCOMPARE(scan_settings::parallelFor(1), 4);
    QCOMPARE(scan_settings::parallelFor(scan_settings::standardSpeed), 16);
    QCOMPARE(scan_settings::parallelFor(10), 192);
    QCOMPARE(scan_settings::parallelFor(99), 192);
}

void TestSettingsWindow::the_lists_follow_alternate_background_color()
{
    MainWindow main(*m_settings, *m_appearance);
    QVERIFY(!main.currentView()->alternatingRowColors());
    SettingsWindow* window = main.showSettings();
    for (QCheckBox* box : window->section(settings_sections::misc)->findChildren<QCheckBox*>()) {
        box->setChecked(true);
    }
    window->accept();
    QVERIFY(main.currentView()->alternatingRowColors());
}

QTEST_MAIN(TestSettingsWindow)
#include "test_settings_window.moc"
