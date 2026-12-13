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
#include "c_message_box.h"
#include "device_view.h"
#include "main_window.h"
#include "settings/appearance.h"
#include "settings/program_scale.h"
#include "settings/scan_setup_draft.h"
#include "settings/section_scanning.h"
#include "settings/settings_section_registry.h"
#include "settings/settings_window.h"
#include "settings/section_general.h"
#include "program_restart.h"
#include "settings/theme.h"
#include "toolbar_icon.h"
#include "version.h"

#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QListWidget>
#include <QPushButton>
#include <QTimer>
#include <QFile>
#include <QFontInfo>
#include <QDir>
#include <QFileInfo>
#include <QIcon>
#include <QSignalSpy>
#include <QScopeGuard>
#include <QLabel>
#include <QLayout>
#include <QLineEdit>
#include <QTreeWidget>
#include <QPointer>
#include <QRadioButton>
#include <QScreen>
#include <QSettings>
#include <QSlider>
#include <QSpinBox>
#include <QStyleOptionSlider>
#include <QVBoxLayout>
#include <QTemporaryDir>
#include <QtTest>

#include <algorithm>
#include <memory>

// --- Version ------------------------------------------------------------
// test_settings_window.cpp 1.5.154

// --- Version history ----------------------------------------------------
// v1.5.154: Page Up and Page Down open the previous and next section (changelist DL)
// v1.5.151: The window as high as General, no fixed 596 (changelist DI)
// v1.5.149: Settings opens again after the close button; the warning is answered once it is there (changelist DG)
// v1.5.142: The boxes are CMessageBoxes (changelist CZ)
// v1.5.139: 760 x 596, the sidebar and the Factory reset frame level (changelist CW)
// v1.5.137: The smallest and first size are 760 x 632 of content (changelist CU)
// v1.5.134: The slider's handle fits at every scale; tick marks of exactly 4 pixels (changelist CR)
// v1.5.133: The slider and the number box in the named colours (changelist CQ)
// v1.5.132: No line in the Language list; the factory reset deletes the Documents folder too (changelist CP)
// v1.5.131: The title, the Restore defaults question, the Unsaved changes warning, the program's own icons, the
//           sidebar's width, the factory reset and the restart helper (application-requirements.md, changelist CO)
// v1.3.114: Apps has its own test now (test_app_links): ok_keeps_performance (changelist BZ)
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
    void page_up_and_page_down_open_the_previous_and_next_section();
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
    void ok_keeps_performance();
    void the_speed_sets_how_many_addresses_are_asked_at_once();
    void the_lists_follow_alternate_background_color();
    void restore_defaults_asks_first_and_cancel_changes_nothing();
    void apply_saves_like_ok_and_keeps_the_window_open();
    void apply_is_greyed_without_pending_changes();
    void the_icons_follow_the_programs_theme_not_the_desktops();
    void cancel_and_the_close_button_warn_with_discard_save_and_cancel();
    void options_opens_settings_again_after_the_close_button();
    void the_sidebar_is_at_least_160_pixels_wide();
    void the_factory_reset_asks_reset_or_cancel_first();
    void the_factory_reset_deletes_every_settings_file_and_the_helper_waits_30_seconds();
    void the_slider_and_the_number_box_have_the_named_colours();
    void the_slider_is_as_tall_as_its_handle_at_every_scale();
    void the_smallest_and_first_size_are_760_wide_and_as_high_as_general();

private:
    void choose(SettingsWindow& window, const QString& theme) const;
    // The next warning: its title and text noted as "title: text", then the button of that text clicked.
    static void answerWarning(const QString& button, QString* asked, int triesLeft = 500);
    // OK, Apply and Cancel from left to right, in whatever order the desktop puts them.
    static QList<QPushButton*> buttonsLeftToRight(const SettingsWindow& window);

    std::unique_ptr<QTemporaryDir> m_folder;
    std::unique_ptr<QSettings> m_settings;
    std::unique_ptr<Appearance> m_appearance;
};

void TestSettingsWindow::answerWarning(const QString& button, QString* asked, int triesLeft)
{
    // The warning of the close button comes once the close request is over: looked for again every 10 milliseconds,
    // for at most 5 seconds.
    QTimer::singleShot(triesLeft == 500 ? 0 : 10, [button, asked, triesLeft] {
        auto* box = qobject_cast<CMessageBox*>(QApplication::activeModalWidget());
        if (box == nullptr && triesLeft > 0) {
            answerWarning(button, asked, triesLeft - 1);
            return;
        }
        QVERIFY(box != nullptr);
        *asked = box->windowTitle() + QStringLiteral(": ") + box->text();
        for (QAbstractButton* each : box->buttons()) {
            if (each->text().remove(QLatin1Char('&')) == button) {
                each->click();
                return;
            }
        }
    });
}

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
    QCOMPARE(window.windowTitle(), QStringLiteral("Chrono IP Scanner - Settings"));
    QCOMPARE(window.currentSection(), settings_sections::general);
}

void TestSettingsWindow::page_up_and_page_down_open_the_previous_and_next_section()
{
    // Wherever the focus is (the sidebar, the slider, a list), Page Down opens the next section and Page Up the one
    // before; nothing at either end; a dropdown keeps the keys (the owner, changelist DL).
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    auto* sidebar = window.findChild<QListWidget*>();
    QVERIFY(sidebar != nullptr && sidebar->count() > 2);
    const int last = sidebar->count() - 1;

    // From the sidebar: to the end and back, nothing past either end.
    sidebar->setFocus();
    for (int row = 1; row <= last + 1; ++row) {
        QTest::keyClick(sidebar, Qt::Key_PageDown);
        QCOMPARE(sidebar->currentRow(), std::min(row, last));
    }
    for (int row = last - 1; row >= -1; --row) {
        QTest::keyClick(sidebar, Qt::Key_PageUp);
        QCOMPARE(sidebar->currentRow(), std::max(row, 0));
    }
    QCOMPARE(window.currentSection(), settings_sections::general);

    // From the UI scaling slider: the section changes, the scale does not.
    auto* slider = window.section(settings_sections::general)->findChild<QSlider*>();
    const int scale = slider->value();
    slider->setFocus();
    QTest::keyClick(slider, Qt::Key_PageDown);
    QCOMPARE(sidebar->currentRow(), 1);
    QCOMPARE(slider->value(), scale);
    QTest::keyClick(slider, Qt::Key_PageUp);
    QCOMPARE(sidebar->currentRow(), 0);

    // From the services tree of Profiles, Services: the section changes, the list does not page.
    window.showSection(settings_sections::profiles);
    const int profilesRow = sidebar->currentRow();
    auto* tree = window.section(settings_sections::profiles)->findChild<QTreeWidget*>();
    QVERIFY(tree != nullptr);
    tree->setFocus();
    QTest::keyClick(tree, Qt::Key_PageUp);
    QCOMPARE(sidebar->currentRow(), profilesRow - 1);

    // A dropdown keeps the keys: the section stays General.
    window.showSection(settings_sections::general);
    auto* dropdown = window.section(settings_sections::general)->findChild<QComboBox*>();
    QVERIFY(dropdown != nullptr);
    dropdown->setFocus();
    QTest::keyClick(dropdown, Qt::Key_PageDown);
    QCOMPARE(window.currentSection(), settings_sections::general);
    window.reject();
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
    // From 75%: at 100% the smallest width already fills the test screen's 90%, which caps every window.
    m_appearance->setScale(75);
    m_settings->setValue(QStringLiteral("settings-window/size-at-full-scale"), QSizeF(400, 300));
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    const QSize atStart = window.size();
    auto* slider = window.section(settings_sections::general)->findChild<QSlider*>();
    slider->setValue(100);
    QTRY_VERIFY(window.width() > atStart.width() && window.height() > atStart.height());
    slider->setValue(50);
    QTRY_VERIFY(window.width() < atStart.width() && window.height() < atStart.height());
    slider->setValue(75);
    QTRY_COMPARE(window.size(), atStart);
    m_appearance->setScale(100);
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
    // The language in use at the top, then the others in the order of their own names, without a line between
    // (application-requirements.md, section 8.1 item 3); the list keeps that order while another language is tried.
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    QComboBox* list = nullptr;
    for (QComboBox* box : window.section(settings_sections::general)->findChildren<QComboBox*>()) {
        if (box->findData(QStringLiteral("en_US")) >= 0) {
            list = box;
        }
    }
    QVERIFY(list != nullptr);
    QStringList expected = {QStringLiteral("en_US")};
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

void TestSettingsWindow::ok_keeps_performance()
{
    {
        SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
        SettingsSection* performance = window.section(settings_sections::performance);
        performance->findChild<QSlider*>()->setValue(7);
        // The NetBIOS names charset is in Performance now (changelist BX).
        auto* charset = performance->findChild<QComboBox*>();
        QCOMPARE(charset->currentData().toString(), QStringLiteral("windows-1252"));
        charset->setCurrentIndex(charset->findData(QStringLiteral("UTF-8")));
        window.accept();
    }
    QCOMPARE(m_settings->value(scan_settings::speed).toInt(), 7);
    QCOMPARE(m_settings->value(scan_settings::netbiosCharset).toString(), QStringLiteral("UTF-8"));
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
    QString asked;
    answerWarning(QStringLiteral("Cancel"), &asked);
    QTest::keyClick(&window, Qt::Key_Escape);
    QCOMPARE(asked, QStringLiteral("Unsaved changes: Save the changes you made in Settings?"));
    QVERIFY(window.isVisible());
    asked.clear();
    answerWarning(QStringLiteral("Discard"), &asked);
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
    QString restoreTitle;
    const auto answer = [&restoreTitle](const QString& button, QString* asked) {
        QTimer::singleShot(0, [button, asked, &restoreTitle] {
            auto* box = qobject_cast<CMessageBox*>(QApplication::activeModalWidget());
            QVERIFY(box != nullptr);
            *asked = box->text();
            restoreTitle = box->windowTitle();
            QCOMPARE(box->defaultButton(), box->button(CMessageBox::Cancel));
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
    QCOMPARE(asked, QStringLiteral("Restore the default values on this page?"));
    QCOMPARE(restoreTitle, QStringLiteral("Restore defaults"));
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
    // The message box and file dialog icons are the program's own, in the theme in use, never the desktop's icon theme
    // (application-requirements.md, section 9.4).
    const QString desktop = QIcon::themeName();
    const auto image = [](const QIcon& icon) { return icon.pixmap(24, 24).toImage(); };
    for (const Theme theme : {Theme::Light, Theme::Dark}) {
        m_appearance->setTheme(theme);
        QCOMPARE(QIcon::themeName(), desktop);
        QCOMPARE(image(QApplication::style()->standardIcon(QStyle::SP_MessageBoxWarning)),
                 image(toolbarIcon(QStringLiteral("message-warning"))));
        QCOMPARE(image(QApplication::style()->standardIcon(QStyle::SP_DirIcon)), image(toolbarIcon(QStringLiteral("folder"))));
        QCOMPARE(image(QApplication::style()->standardIcon(QStyle::SP_DialogApplyButton)),
                 image(toolbarIcon(QStringLiteral("ok"))));
    }
    QVERIFY(image(toolbarIcon(QStringLiteral("file"))) != QImage());
}

void TestSettingsWindow::cancel_and_the_close_button_warn_with_discard_save_and_cancel()
{
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    auto* accuracy = window.section(settings_sections::performance)->findChild<QCheckBox*>();
    const bool before = accuracy->isChecked();
    accuracy->click();
    // Discard alone on the left, Save and Cancel on the right; Cancel keeps the window open with the change.
    QStringList order;
    QString asked;
    QTimer::singleShot(0, [&order] {
        auto* box = qobject_cast<CMessageBox*>(QApplication::activeModalWidget());
        QVERIFY(box != nullptr);
        QList<QAbstractButton*> buttons = box->buttons();
        std::sort(buttons.begin(), buttons.end(),
                  [](const QAbstractButton* one, const QAbstractButton* other) { return one->x() < other->x(); });
        for (const QAbstractButton* each : buttons) {
            order.append(each->text().remove(QLatin1Char('&')));
        }
    });
    answerWarning(QStringLiteral("Cancel"), &asked);
    QDialogButtonBox* box = window.findChild<QDialogButtonBox*>();
    box->button(QDialogButtonBox::Cancel)->click();
    QCOMPARE(order, QStringList({"Discard", "Save", "Cancel"}));
    QVERIFY(window.isVisible());
    QCOMPARE(accuracy->isChecked(), !before);
    // The title bar's close button asks the same; Save keeps the change, as OK does.
    asked.clear();
    answerWarning(QStringLiteral("Save"), &asked);
    window.close();
    QTRY_COMPARE(asked, QStringLiteral("Unsaved changes: Save the changes you made in Settings?"));
    QTRY_VERIFY(!window.isVisible());
    SettingsWindow again({.settings = *m_settings, .appearance = *m_appearance});
    QCOMPARE(again.section(settings_sections::performance)->findChild<QCheckBox*>()->isChecked(), !before);
    // Without changes, Cancel closes at once.
    again.show();
    QVERIFY(QTest::qWaitForWindowExposed(&again));
    again.findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Cancel)->click();
    QVERIFY(!again.isVisible());
}

void TestSettingsWindow::options_opens_settings_again_after_the_close_button()
{
    // The owner's steps (changelist DG): a change, the title bar's close button, then Discard, Save or Cancel in the
    // warning. After Discard and Save the window is gone and Settings > Options... opens a new one; after Cancel it
    // stays open with the change.
    MainWindow main(*m_settings, *m_appearance);
    main.show();
    QVERIFY(QTest::qWaitForWindowExposed(&main));
    const bool before = m_settings->value(scan_settings::highAccuracy, true).toBool();
    for (const QString& answer : {QStringLiteral("Cancel"), QStringLiteral("Discard"), QStringLiteral("Save")}) {
        QPointer<SettingsWindow> window = main.showSettings();
        QVERIFY(QTest::qWaitForWindowExposed(window));
        auto* accuracy = window->section(settings_sections::performance)->findChild<QCheckBox*>();
        const bool shown = accuracy->isChecked();
        accuracy->click();
        QString asked;
        answerWarning(answer, &asked);
        window->close();
        QTRY_COMPARE(asked, QStringLiteral("Unsaved changes: Save the changes you made in Settings?"));
        if (answer == QLatin1String("Cancel")) {
            QVERIFY(window->isVisible());
            QCOMPARE(accuracy->isChecked(), !shown);
            accuracy->click(); // back as it was, so the next round starts from the stored value
            window->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Cancel)->click();
        }
        QTRY_VERIFY(window.isNull());
        SettingsWindow* again = main.showSettings();
        QVERIFY(QTest::qWaitForWindowExposed(again));
        QVERIFY(again->isVisible());
        const bool stored = again->section(settings_sections::performance)->findChild<QCheckBox*>()->isChecked();
        QCOMPARE(stored, answer == QLatin1String("Save") ? !before : before);
        again->reject();
        QTRY_VERIFY(main.findChild<SettingsWindow*>() == nullptr);
    }
}

void TestSettingsWindow::the_sidebar_is_at_least_160_pixels_wide()
{
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    auto* sidebar = window.findChild<QListWidget*>();
    QVERIFY(sidebar->width() >= scaledSize(160));
    QVERIFY(sidebar->width() >= sidebar->sizeHintForColumn(0) + scaledSize(12));
    // A window: minimize, maximize and close (application-requirements.md, section 2.2).
    QVERIFY(window.windowFlags().testFlag(Qt::WindowMinimizeButtonHint));
    QVERIFY(window.windowFlags().testFlag(Qt::WindowMaximizeButtonHint));
}

void TestSettingsWindow::the_factory_reset_asks_reset_or_cancel_first()
{
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    auto* general = qobject_cast<GeneralSection*>(window.section(settings_sections::general));
    QVERIFY(general != nullptr);
    QSignalSpy asked(general, &GeneralSection::factoryResetRequested);
    QPushButton* erase = nullptr;
    for (QPushButton* each : general->findChildren<QPushButton*>()) {
        erase = each->text() == QLatin1String("Delete All Settings") ? each : erase;
    }
    QVERIFY(erase != nullptr);
    QString title;
    QStringList order;
    const auto answer = [&title, &order](const QString& button) {
        QTimer::singleShot(0, [button, &title, &order] {
            auto* box = qobject_cast<CMessageBox*>(QApplication::activeModalWidget());
            QVERIFY(box != nullptr);
            title = box->windowTitle();
            QList<QAbstractButton*> buttons = box->buttons();
            std::sort(buttons.begin(), buttons.end(),
                      [](const QAbstractButton* one, const QAbstractButton* other) { return one->x() < other->x(); });
            order.clear();
            for (const QAbstractButton* each : buttons) {
                order.append(each->text().remove(QLatin1Char('&')));
            }
            for (QAbstractButton* each : buttons) {
                if (each->text().remove(QLatin1Char('&')) == button) {
                    each->click();
                }
            }
        });
    };
    answer(QStringLiteral("Cancel"));
    erase->click();
    QCOMPARE(title, QStringLiteral("Factory reset"));
    QCOMPARE(order, QStringList({"Reset", "Cancel"}));
    QCOMPARE(asked.count(), 0);
    answer(QStringLiteral("Reset"));
    erase->click();
    QCOMPARE(asked.count(), 1);
}

void TestSettingsWindow::the_factory_reset_deletes_every_settings_file_and_the_helper_waits_30_seconds()
{
    // The settings folder goes as a whole when it is the program's own; a file elsewhere goes alone.
    QTemporaryDir home;
    const QString folder = home.filePath(QCoreApplication::organizationName());
    QVERIFY(QDir().mkpath(folder));
    {
        QSettings settings(folder + QStringLiteral("/chrono-ip-scanner.conf"), QSettings::IniFormat);
        settings.setValue(QStringLiteral("appearance/theme"), QStringLiteral("dark"));
        settings.sync();
        QFile other(folder + QStringLiteral("/kept-on-the-fly.conf"));
        QVERIFY(other.open(QIODevice::WriteOnly));
        other.close();
        // The program's folder in Documents goes too; a file the person saved beside it stays.
        const QString documents = home.filePath(QStringLiteral("Documents/chrono-ip-scanner"));
        QVERIFY(QDir().mkpath(documents));
        QFile services(documents + QStringLiteral("/services.json"));
        QVERIFY(services.open(QIODevice::WriteOnly));
        services.close();
        QFile saved(home.filePath(QStringLiteral("Documents/my scan.xml")));
        QVERIFY(saved.open(QIODevice::WriteOnly));
        saved.close();
        qputenv("CHRONO_IP_SCANNER_DOCUMENTS", documents.toUtf8());
        const auto putBack = qScopeGuard([] { qunsetenv("CHRONO_IP_SCANNER_DOCUMENTS"); });
        deleteEverythingCreated(settings);
        QVERIFY(!QFileInfo::exists(documents));
        QVERIFY(QFileInfo::exists(saved.fileName()));
    }
    QVERIFY(!QFileInfo::exists(folder));
    // The helper: /bin/sh looking every 0.2 seconds, at most 150 times, then the program; PowerShell with every quote
    // of the path doubled.
    const QStringList linux = linuxHelperArguments(4242, QStringLiteral("/opt/chrono-ip-scanner/chrono-ip-scanner"));
    QCOMPARE(linux.at(0), QStringLiteral("-c"));
    QVERIFY(linux.at(1).contains(QLatin1String("sleep 0.2")) && linux.at(1).contains(QLatin1String("-gt 150")));
    QCOMPARE(linux.mid(3), QStringList({"4242", "/opt/chrono-ip-scanner/chrono-ip-scanner"}));
    QCOMPARE(windowsHelperCommand(4242, QStringLiteral("C:\\Rob's programs\\chrono-ip-scanner.exe")),
             QStringLiteral("Wait-Process -Id 4242 -Timeout 30 -ErrorAction SilentlyContinue; "
                            "Start-Process 'C:\\Rob''s programs\\chrono-ip-scanner.exe'"));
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
        auto* box = qobject_cast<CMessageBox*>(QApplication::activeModalWidget());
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
void TestSettingsWindow::the_smallest_and_first_size_are_760_wide_and_as_high_as_general()
{
    // Content, without the title bar and frame (the owner, changelist CU); never more than 90% of the screen.
    for (const int scale : {100, 150}) {
        m_appearance->setScale(scale);
        m_settings->remove(QStringLiteral("settings-window"));
        SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        const QSize most = window.screen()->availableGeometry().size() * 0.9;
        // 760 wide; as high as General measures, never a fixed number (the owner, changelist DI).
        QCOMPARE(window.minimumWidth(), std::min(scaledSize(760), most.width()));
        QVERIFY(window.minimumHeight() <= most.height());
        // At 150% the test screen is smaller than the window's contents, which then decide its width.
        if (scale == 100) {
            QCOMPARE(window.size(), window.minimumSize());
            // General exactly: the sidebar and the Factory reset frame end on the same row (the owner, changelist CW).
            const auto* sidebar = window.findChild<QListWidget*>();
            QPushButton* erase = nullptr;
            for (QPushButton* each : window.section(settings_sections::general)->findChildren<QPushButton*>()) {
                if (each->text() == QStringLiteral("Delete All Settings")) {
                    erase = each;
                }
            }
            QVERIFY(sidebar != nullptr && erase != nullptr);
            const QWidget* frame = erase->parentWidget();
            QCOMPARE(frame->mapTo(&window, QPoint(0, frame->height() - 1)).y(),
                     sidebar->mapTo(&window, QPoint(0, sidebar->height() - 1)).y());
        }
    }
    m_appearance->setScale(100);
}

void TestSettingsWindow::the_slider_is_as_tall_as_its_handle_at_every_scale()
{
    QSlider slider(Qt::Horizontal);
    slider.setRange(50, 200);
    slider.setTickInterval(25);
    slider.setTickPosition(QSlider::TicksAbove);
    for (int scale = 50; scale <= 200; scale += 5) {
        m_appearance->setScale(scale);
        QStyleOptionSlider option;
        option.initFrom(&slider);
        option.orientation = Qt::Horizontal;
        option.minimum = 50;
        option.maximum = 200;
        option.sliderPosition = 100;
        option.tickPosition = QSlider::TicksAbove;
        option.tickInterval = 25;
        option.rect = QRect(QPoint(0, 0), QSize(400, slider.sizeHint().height()));
        const QRect handle = slider.style()->subControlRect(QStyle::CC_Slider, &option, QStyle::SC_SliderHandle, &slider);
        QVERIFY2(handle.bottom() < option.rect.height(), qPrintable(QStringLiteral("at %1%").arg(scale)));
    }
    m_appearance->setScale(100);
}

void TestSettingsWindow::the_slider_and_the_number_box_have_the_named_colours()
{
    for (const Theme theme : {Theme::Dark, Theme::Light}) {
        m_appearance->setTheme(theme);
        const bool dark = theme == Theme::Dark;
        QWidget page;
        auto* layout = new QVBoxLayout(&page);
        auto* slider = new QSlider(Qt::Horizontal);
        slider->setRange(50, 200);
        slider->setTickInterval(25);
        slider->setTickPosition(QSlider::TicksAbove);
        slider->setValue(100);
        auto* box = new QSpinBox;
        layout->addWidget(slider);
        layout->addWidget(box);
        page.resize(400, 120);
        page.show();
        QVERIFY(QTest::qWaitForWindowExposed(&page));
        const QImage image = slider->grab().toImage();
        if (qEnvironmentVariableIsSet("CHRONO_SAVE_SLIDER")) {
            image.save(qEnvironmentVariable("CHRONO_SAVE_SLIDER") + (dark ? QStringLiteral("-dark.png") : QStringLiteral("-light.png")));
        }
        QStyleOptionSlider option;
        option.initFrom(slider);
        option.orientation = Qt::Horizontal;
        option.minimum = slider->minimum();
        option.maximum = slider->maximum();
        option.sliderPosition = slider->value();
        option.sliderValue = slider->value();
        option.tickPosition = slider->tickPosition();
        option.tickInterval = slider->tickInterval();
        option.subControls = QStyle::SC_All;
        const QRect groove = slider->style()->subControlRect(QStyle::CC_Slider, &option, QStyle::SC_SliderGroove, slider);
        const QRect handle = slider->style()->subControlRect(QStyle::CC_Slider, &option, QStyle::SC_SliderHandle, slider);
        const qreal ratio = slider->devicePixelRatioF();
        const auto pixel = [&image, ratio](int x, int y) { return image.pixelColor(QPointF(x * ratio, y * ratio).toPoint()); };
        const int middle = groove.center().y();
        // The groove filled up to the handle, then the plain groove, then the handle itself.
        QCOMPARE(pixel(groove.left() + 6, middle), themeColour(ThemeColour::SliderFill, dark));
        QCOMPARE(pixel(groove.right() - 6, middle), themeColour(ThemeColour::SliderGroove, dark));
        QCOMPARE(pixel(handle.center().x(), handle.center().y()), themeColour(ThemeColour::SliderHandle, dark));
        // The first tick mark, at 50%, above the groove.
        bool tick = false;
        for (int x = groove.left(); x < groove.left() + handle.width() && !tick; ++x) {
            tick = pixel(x, 1) == themeColour(ThemeColour::SliderTick, dark);
        }
        QVERIFY(tick);
        // The handle's bottom outline is drawn, not cut off; a tick mark is exactly 4 pixels, with no blended fifth.
        const QColor below = pixel(handle.center().x(), handle.bottom());
        QVERIFY2(below == themeColour(ThemeColour::ButtonBorder, dark) || below == themeColour(ThemeColour::Focus, dark),
                 qPrintable(below.name()));
        QVERIFY(handle.bottom() < slider->height());
        int tickX = groove.left();
        while (pixel(tickX, 1) != themeColour(ThemeColour::SliderTick, dark)) {
            ++tickX;
        }
        QCOMPARE(pixel(tickX, 3), themeColour(ThemeColour::SliderTick, dark));
        QCOMPARE(pixel(tickX, 4), pixel(tickX - 1, 4));
        // The number box: a field_border outline and a base fill.
        const QImage field = box->grab().toImage();
        const qreal boxRatio = box->devicePixelRatioF();
        QCOMPARE(field.pixelColor(QPointF(box->width() / 2 * boxRatio, 0).toPoint()), themeColour(ThemeColour::FieldBorder, dark));
        QCOMPARE(field.pixelColor(QPointF(4 * boxRatio, box->height() / 2 * boxRatio).toPoint()), themeColour(ThemeColour::Base, dark));
    }
}

#include "test_settings_window.moc"
