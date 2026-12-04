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
#include "settings/scan_setup_draft.h"
#include "settings/section_scanning.h"
#include "settings/settings_section_registry.h"
#include "settings/settings_window.h"
#include "version.h"

#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QTimer>
#include <QFile>
#include <QFontInfo>
#include <QIcon>
#include <QScopeGuard>
#include <QLabel>
#include <QLayout>
#include <QLineEdit>
#include <QTreeWidget>
#include <QRadioButton>
#include <QSettings>
#include <QSlider>
#include <QTemporaryDir>
#include <QtTest>

#include <algorithm>
#include <memory>

// --- Version ------------------------------------------------------------
// test_settings_window.cpp 1.3.113

// --- Version history ----------------------------------------------------
// v1.3.113: Misc is gone: Apps last, the charset in Performance, the alternate rows in General; the Language list
//          has the language in use first (changelist BX)
// v1.2.108: The Keyboard shortcuts section last in the sidebar
// v1.2.96: Apply is greyed while no change is pending
// v1.2.87: Apply saves as OK does and keeps the window open; the buttons in the desktop's order
// v1.2.73: No Fingerprints section (D-016)
// v1.1.70: Restore Defaults asks first and leaves no message; the icons follow the program's theme
// v1.1.66: Frames at 105% only (the smallest size on the test screen)
// v1.1.64: The spacing standard: 18 beside the sidebar, 24 above the buttons, 6 between them; dropdowns open below
// v1.1.61: Fingerprints in the sidebar
// v1.0.59: The frames of a list and a text box drawn to their last pixel at every scale
// v1.0.58: A margin of 12 pixels on all four sides
// v1.0.51: Enter never closes the window; Esc asks after a change
// v1.0.47: Profiles, Services is one section
// v1.0.37: Profiles replaces Resources; the resources are tested with the profiles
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
    void the_window_has_a_margin_of_12_pixels_on_every_side();
    void the_spacing_standard_holds_beside_the_sidebar_and_around_the_buttons();
    void a_dropdown_opens_below_its_box();
    void enter_never_closes_the_window();
    void esc_closes_at_once_without_changes_and_asks_after_one();
    void the_slider_goes_from_50_to_200_in_steps_of_5_with_a_mark_every_25();
    void the_slider_scales_the_program_at_once();
    void cancel_puts_back_the_theme_and_the_scaling();
    void ok_keeps_the_theme_and_the_scaling_in_the_file();
    void the_settings_window_grows_and_shrinks_with_the_scaling();
    void the_frames_of_a_list_and_a_text_box_have_all_four_lines_at_every_scale();
    void the_main_window_keeps_its_own_size_when_scaled();
    void the_settings_window_comes_back_at_its_place();
    void options_opens_one_settings_window();
    void the_sections_are_general_performance_profiles_services_shortcuts_and_apps();
    void the_language_in_use_is_first_then_the_others_by_name();
    void high_accuracy_is_ticked_at_the_first_start();
    void ok_keeps_performance_and_apps();
    void the_speed_sets_how_many_addresses_are_asked_at_once();
    void the_lists_follow_alternate_background_color();
    void restore_defaults_asks_first_and_cancel_changes_nothing();
    void apply_saves_like_ok_and_keeps_the_window_open();
    void apply_is_greyed_without_pending_changes();
    void the_icons_follow_the_programs_theme_not_the_desktops();

private:
    void choose(SettingsWindow& window, const QString& theme) const;
    // OK, Apply and Cancel from left to right, in whatever order the desktop puts them.
    static QList<QPushButton*> buttonsLeftToRight(const SettingsWindow& window);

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

QList<QPushButton*> TestSettingsWindow::buttonsLeftToRight(const SettingsWindow& window)
{
    QList<QPushButton*> buttons = window.findChild<QDialogButtonBox*>()->findChildren<QPushButton*>();
    std::sort(buttons.begin(), buttons.end(),
              [](const QPushButton* one, const QPushButton* other) { return one->x() < other->x(); });
    return buttons;
}

void TestSettingsWindow::it_opens_on_general_with_the_name_and_the_version()
{
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    QCOMPARE(window.windowTitle(), QStringLiteral("Chrono IP Scanner %1 - Settings").arg(programVersion()));
    QCOMPARE(window.currentSection(), settings_sections::general);
}

void TestSettingsWindow::the_window_has_a_margin_of_12_pixels_on_every_side()
{
    // Part A, section 5, item 3: 12 pixels at 100% around the sidebar, the section and the buttons.
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    const auto place = [&window](const QWidget* widget) {
        return QRect(widget->mapTo(&window, QPoint(0, 0)), widget->size());
    };
    // The rightmost of OK, Apply and Cancel, whichever the desktop puts there.
    QPushButton* cancel = buttonsLeftToRight(window).last();
    const QRect sidebar = place(window.findChild<QListWidget*>());
    QCOMPARE(sidebar.left(), scaledSize(12));
    QCOMPARE(sidebar.top(), scaledSize(12));
    QCOMPARE(window.width() - 1 - place(cancel).right(), scaledSize(12));
    QCOMPARE(window.height() - 1 - place(cancel).bottom(), scaledSize(12));
    // The General section's content ends where the last button ends.
    SettingsSection* general = window.section(settings_sections::general);
    const int contentRight = place(general).right() - general->layout()->contentsMargins().right();
    QCOMPARE(contentRight, place(cancel).right());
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

void TestSettingsWindow::the_frames_of_a_list_and_a_text_box_have_all_four_lines_at_every_scale()
{
    // The right and bottom lines were cut off above 100% (the owner's screenshot of 1.0.58): each frame's last
    // column and row are the colour of its first column. Only 105%: on the test's small screen (800 by 600) the
    // window cannot be as large as its smallest size at higher scales, and the list runs past its edge.
    for (const int scale : {105}) {
        m_appearance->setScale(scale);
        SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
        window.showSection(settings_sections::profiles);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        QTest::qWait(50);
        const QImage image = window.grab().toImage();
        QList<QWidget*> framed{window.section(settings_sections::profiles)->findChild<QTreeWidget*>()};
        for (QLineEdit* box : window.findChildren<QLineEdit*>()) {
            if (box->isVisible()) {
                framed.append(box);
            }
        }
        QCOMPARE_GE(framed.size(), 2);
        for (QWidget* each : framed) {
            const QRect place(each->mapTo(&window, QPoint(0, 0)), each->size());
            const QColor line = image.pixelColor(place.left(), place.center().y());
            QCOMPARE(image.pixelColor(place.right(), place.center().y()), line);
            QCOMPARE(image.pixelColor(place.center().x(), place.bottom()), line);
        }
    }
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

void TestSettingsWindow::the_sections_are_general_performance_profiles_services_shortcuts_and_apps()
{
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    auto* sidebar = window.findChild<QListWidget*>();
    QStringList names;
    for (int row = 0; row < sidebar->count(); ++row) {
        names.append(sidebar->item(row)->text());
    }
    // Misc is gone; Apps comes last (the owner, changelist BX).
    QCOMPARE(names, QStringList({"General", "Performance", "Profiles, Services", "Keyboard shortcuts", "Apps"}));
}

void TestSettingsWindow::the_language_in_use_is_first_then_the_others_by_name()
{
    // Q191: the language in use at the top, a line, then the others in the order of their own names; the list keeps
    // that order while another language is tried.
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    QComboBox* list = nullptr;
    for (QComboBox* box : window.section(settings_sections::general)->findChildren<QComboBox*>()) {
        if (box->findData(QStringLiteral("en_US")) >= 0) {
            list = box;
        }
    }
    QVERIFY(list != nullptr);
    QStringList expected = {QStringLiteral("en_US"), QString()};
    for (const Appearance::Language& language : Appearance::languages()) {
        if (language.code != QLatin1String("en_US")) {
            expected.append(language.code);
        }
    }
    const auto codes = [list] {
        QStringList shown;
        for (int row = 0; row < list->count(); ++row) {
            shown.append(list->itemData(row).toString());
        }
        return shown;
    };
    QCOMPARE(codes(), expected);
    QCOMPARE(list->currentData().toString(), QStringLiteral("en_US"));
    list->setCurrentIndex(list->findData(QStringLiteral("nl")));
    QCOMPARE(codes(), expected);
    window.reject();
    QCOMPARE(m_appearance->language(), QStringLiteral("en_US"));
}

void TestSettingsWindow::high_accuracy_is_ticked_at_the_first_start()
{
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    const auto performance = window.section(settings_sections::performance)->findChildren<QCheckBox*>();
    QCOMPARE(performance.size(), 1);
    QVERIFY(performance.first()->isChecked());
}

void TestSettingsWindow::ok_keeps_performance_and_apps()
{
    {
        SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
        SettingsSection* performance = window.section(settings_sections::performance);
        performance->findChild<QSlider*>()->setValue(7);
        // The NetBIOS names charset is in Performance now (changelist BX).
        auto* charset = performance->findChild<QComboBox*>();
        QCOMPARE(charset->currentData().toString(), QStringLiteral("windows-1252"));
        charset->setCurrentIndex(charset->findData(QStringLiteral("UTF-8")));
        window.section(settings_sections::apps)->findChildren<QLineEdit*>().constFirst()->setText(
            QStringLiteral("/usr/bin/ssh"));
        window.accept();
    }
    QCOMPARE(m_settings->value(scan_settings::speed).toInt(), 7);
    QCOMPARE(m_settings->value(scan_settings::netbiosCharset).toString(), QStringLiteral("UTF-8"));
    QCOMPARE(m_settings->value(scan_settings::sshProgram).toString(), QStringLiteral("/usr/bin/ssh"));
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
    // In General now, below the theme (changelist BX).
    for (QCheckBox* box : window->section(settings_sections::general)->findChildren<QCheckBox*>()) {
        box->setChecked(true);
    }
    window->accept();
    QVERIFY(main.currentView()->alternatingRowColors());
}

void TestSettingsWindow::the_spacing_standard_holds_beside_the_sidebar_and_around_the_buttons()
{
    // APPLICATION-REQUIREMENTS.md, section 2.5, at 100%.
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    const auto place = [&window](QWidget* widget) { return QRect(widget->mapTo(&window, QPoint(0, 0)), widget->size()); };
    const QRect sidebar = place(window.findChild<QListWidget*>());
    const QRect section = place(window.section(settings_sections::general));
    QPushButton* restore = nullptr;
    for (QPushButton* each : window.findChildren<QPushButton*>()) {
        restore = each->text().remove(QLatin1Char('&')) == QLatin1String("Restore Defaults") ? each : restore;
    }
    QVERIFY(restore != nullptr);
    QCOMPARE(section.left() - sidebar.right() - 1, 18);
    // Restore Defaults where the section starts, OK, Apply and Cancel at the right, 6 apart, 24 below the section.
    QCOMPARE(place(restore).left(), section.left());
    const QList<QPushButton*> buttons = buttonsLeftToRight(window);
    QCOMPARE(buttons.size(), 3);
    for (qsizetype index = 1; index < buttons.size(); ++index) {
        QCOMPARE(place(buttons[index]).left() - place(buttons[index - 1]).right() - 1, 6);
    }
    QCOMPARE(place(buttons.first()).top() - section.bottom() - 1, 24);
}

void TestSettingsWindow::a_dropdown_opens_below_its_box()
{
    // Not over the box around the chosen item, which put the list above it with the last item chosen (the owner).
    QCOMPARE(QApplication::style()->styleHint(QStyle::SH_ComboBox_Popup), 0);
}

void TestSettingsWindow::enter_never_closes_the_window()
{
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    window.showSection(settings_sections::performance);
    auto* accuracy = window.section(settings_sections::performance)->findChild<QCheckBox*>();
    const bool ticked = accuracy->isChecked();
    accuracy->setFocus();
    QTest::keyClick(&window, Qt::Key_Return);
    QTest::keyClick(&window, Qt::Key_Enter);
    QVERIFY(window.isVisible());
    // A tick box with the focus is left alone.
    QCOMPARE(accuracy->isChecked(), ticked);
    for (QPushButton* each : window.findChildren<QPushButton*>()) {
        QVERIFY(!each->isDefault());
    }
}

void TestSettingsWindow::esc_closes_at_once_without_changes_and_asks_after_one()
{
    {
        SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        QTest::keyClick(&window, Qt::Key_Escape);
        QVERIFY(!window.isVisible());
        QCOMPARE(window.result(), int(QDialog::Rejected));
    }
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    auto* accuracy = window.section(settings_sections::performance)->findChild<QCheckBox*>();
    const bool before = accuracy->isChecked();
    accuracy->click();
    const auto answer = [](QMessageBox::StandardButton choice, QString* asked) {
        QTimer::singleShot(0, [choice, asked] {
            for (QWidget* each : QApplication::topLevelWidgets()) {
                if (auto* box = qobject_cast<QMessageBox*>(each); box != nullptr && box->isVisible()) {
                    *asked = box->text();
                    box->button(choice)->click();
                }
            }
        });
    };
    QString asked;
    answer(QMessageBox::Cancel, &asked);
    QTest::keyClick(&window, Qt::Key_Escape);
    QCOMPARE(asked, QStringLiteral("Discard your changes?"));
    QVERIFY(window.isVisible());
    asked.clear();
    answer(QMessageBox::Discard, &asked);
    QTest::keyClick(&window, Qt::Key_Escape);
    QVERIFY(!asked.isEmpty());
    QVERIFY(!window.isVisible());
    SettingsWindow again({.settings = *m_settings, .appearance = *m_appearance});
    QCOMPARE(again.section(settings_sections::performance)->findChild<QCheckBox*>()->isChecked(), before);
}

void TestSettingsWindow::restore_defaults_asks_first_and_cancel_changes_nothing()
{
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    choose(window, QStringLiteral("Dark"));
    QPushButton* restore = nullptr;
    for (QPushButton* each : window.findChildren<QPushButton*>()) {
        restore = each->text() == QLatin1String("Restore Defaults") ? each : restore;
    }
    QVERIFY(restore != nullptr);
    // The warning comes first, Cancel is what Enter chooses; it names the section and says everything is overwritten.
    const auto answer = [](const QString& button, QString* asked) {
        QTimer::singleShot(0, [button, asked] {
            auto* box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
            QVERIFY(box != nullptr);
            *asked = box->text();
            QCOMPARE(box->defaultButton(), box->button(QMessageBox::Cancel));
            for (QAbstractButton* each : box->buttons()) {
                if (each->text().remove(QLatin1Char('&')) == button) {
                    each->click();
                }
            }
        });
    };
    QString asked;
    answer(QStringLiteral("Cancel"), &asked);
    restore->click();
    QCOMPARE(asked, QStringLiteral("Restore the defaults of General? Everything will be overwritten."));
    QCOMPARE(m_appearance->theme(), Theme::Dark);
    answer(QStringLiteral("Restore Defaults"), &asked);
    restore->click();
    QCOMPARE(m_appearance->theme(), Theme::System);
    // No message afterwards (the owner, 2 December 2026).
    for (const QLabel* label : window.findChildren<QLabel*>()) {
        QVERIFY(!label->text().contains(QLatin1String("defaults are shown")));
    }
    window.reject();
}

void TestSettingsWindow::the_icons_follow_the_programs_theme_not_the_desktops()
{
    // Breeze Dark's icons are white: in the light theme they could not be seen (the owner, 2 December 2026).
    // Off screen Qt looks in no icon folder of the system; a desktop's Qt does.
    const QStringList before = QIcon::themeSearchPaths();
    const auto putBack = qScopeGuard([&before] { QIcon::setThemeSearchPaths(before); });
    QIcon::setThemeSearchPaths(before + QStringList{QStringLiteral("/usr/share/icons")});
    const auto installed = [](const QString& name) {
        for (const QString& folder : QIcon::themeSearchPaths()) {
            if (QFile::exists(folder + QLatin1Char('/') + name + QStringLiteral("/index.theme"))) {
                return true;
            }
        }
        return false;
    };
    if (!installed(QStringLiteral("breeze")) || !installed(QStringLiteral("breeze-dark"))) {
        QSKIP("Breeze is not installed here.");
    }
    m_appearance->setTheme(Theme::Light);
    QCOMPARE(QIcon::themeName(), QStringLiteral("breeze"));
    m_appearance->setTheme(Theme::Dark);
    QCOMPARE(QIcon::themeName(), QStringLiteral("breeze-dark"));
}

void TestSettingsWindow::apply_saves_like_ok_and_keeps_the_window_open()
{
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    // OK, Apply and Cancel are there, in the desktop's order.
    QDialogButtonBox* box = window.findChild<QDialogButtonBox*>();
    QPushButton* apply = box->button(QDialogButtonBox::Apply);
    QVERIFY(box->button(QDialogButtonBox::Ok) != nullptr && apply != nullptr
            && box->button(QDialogButtonBox::Cancel) != nullptr);
    // Apply saves what is shown, as OK does, and the window stays open.
    QSignalSpy applied(&window, &SettingsWindow::applied);
    choose(window, QStringLiteral("Dark"));
    apply->click();
    QCOMPARE(applied.count(), 1);
    QVERIFY(window.isVisible());
    QCOMPARE(m_settings->value(QStringLiteral("appearance/theme")).toString(), QStringLiteral("dark"));
    // Nothing changed since Apply: Esc closes at once, without asking.
    QVERIFY(!window.section(settings_sections::general)->hasChanges());
    // A change after Apply: Cancel takes back only that one.
    choose(window, QStringLiteral("Light"));
    QCOMPARE(m_appearance->theme(), Theme::Light);
    window.reject();
    QCOMPARE(m_appearance->theme(), Theme::Dark);
    QCOMPARE(m_settings->value(QStringLiteral("appearance/theme")).toString(), QStringLiteral("dark"));
}

void TestSettingsWindow::apply_is_greyed_without_pending_changes()
{
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    QPushButton* apply = window.findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Apply);
    // Nothing changed yet.
    QVERIFY(!apply->isEnabled());
    // A change enables it; set back, it is greyed again.
    const QString before = m_appearance->theme() == Theme::Dark ? QStringLiteral("Dark")
                           : m_appearance->theme() == Theme::Light ? QStringLiteral("Light")
                                                                   : QStringLiteral("Follow the system");
    choose(window, QStringLiteral("Dark") == before ? QStringLiteral("Light") : QStringLiteral("Dark"));
    QVERIFY(apply->isEnabled());
    choose(window, before);
    QVERIFY(!apply->isEnabled());
    // Applied: greyed until the next change.
    choose(window, QStringLiteral("Dark") == before ? QStringLiteral("Light") : QStringLiteral("Dark"));
    apply->click();
    QVERIFY(!apply->isEnabled());
    // Restore Defaults shows defaults that differ from what is saved: Apply is enabled.
    window.showSection(settings_sections::general);
    QTimer::singleShot(0, [] {
        auto* box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
        QVERIFY(box != nullptr);
        for (QAbstractButton* each : box->buttons()) {
            if (each->text().remove(QLatin1Char('&')) == QStringLiteral("Restore Defaults")) {
                each->click();
            }
        }
    });
    for (QPushButton* each : window.findChildren<QPushButton*>()) {
        if (each->text() == QLatin1String("Restore Defaults")) {
            each->click();
        }
    }
    QVERIFY(apply->isEnabled());
    apply->click();
    QVERIFY(!apply->isEnabled());
    // A change in Profiles, Services (the services and profiles being edited) enables it too.
    const std::shared_ptr<ScanSetupDraft> draft = ScanSetupDraft::shared(*m_settings);
    QList<ScanProfile> profiles = draft->profiles();
    QVERIFY(!profiles.isEmpty());
    profiles.first().shares = !profiles.first().shares;
    draft->setProfiles(profiles);
    QVERIFY(apply->isEnabled());
    window.reject();
}

QTEST_MAIN(TestSettingsWindow)
#include "test_settings_window.moc"
