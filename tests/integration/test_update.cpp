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

#include "c_message_box.h"
#include "app_setup.h"
#include "main_window.h"
#include "settings/appearance.h"
#include "settings/section_general.h"
#include "settings/settings_section_registry.h"
#include "settings/settings_window.h"
#include "settings/settings_section.h"
#include "update_available_dialog.h"
#include "updater.h"
#include "version.h"

#include <QComboBox>
#include <QFile>
#include <QLabel>
#include <QPushButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QSettings>
#include <QTemporaryDir>
#include <QTimer>
#include <QWindow>
#include <QtTest>

// --- Version ------------------------------------------------------------
// test_update.cpp 1.5.160

// --- Version history ----------------------------------------------------
// v1.5.160: No longer includes the old about_box.h (changelist DM)
// v1.5.155: Check Now's answer keeps the window's height
// v1.5.153: The Check Now answer lasts only while Settings is open (changelist DK)
// v1.5.152: Modal after a check by hand; the automatic offer not modal, above Settings until a button (changelist DJ)
// v1.5.142: The boxes are CMessageBoxes (changelist CZ)
// v1.5.131: The texts and buttons of application-requirements.md 11.4 and 11.7; Quarterly (changelist CO)
// v1.3.121: The masters' package names: -amd64.deb, -x86_64.rpm (changelist CH)
// v1.3.118: The package names without the system (changelist CC)
// v1.3.117: The package names with hyphens (changelist CB)
// v0.0.30: Close after the install closes only the box; Restart closes the program
// v0.0.29: Initial release

using namespace chrono_ip_scanner;

namespace {

// GitHub's list with one release above every version this program will have for a long time, carrying both packages.
QByteArray newerRelease(const QString& sha256)
{
    const QString file = QStringLiteral("{\"name\":\"chrono-ip-scanner-99.0.0-%1\",\"browser_download_url\":"
                                        "\"https://github.com/x/chrono-ip-scanner-99.0.0-%1\",\"digest\":\"sha256:%2\",\"size\":5}");
    return QStringLiteral("[{\"tag_name\":\"99.0.0\",\"html_url\":"
                          "\"https://github.com/rob-vandenberg/chrono-ip-scanner/releases/tag/99.0.0\",\"assets\":[%1,%2]}]")
        .arg(file.arg(QStringLiteral("amd64.deb"), sha256), file.arg(QStringLiteral("x86_64.rpm"), sha256))
        .toUtf8();
}

const QString someFingerprint = QStringLiteral("0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef");

} // namespace

class TestUpdate : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase() { setUpApplication(); }

    void a_newer_release_is_offered_with_download_skip_and_cancel()
    {
        QTemporaryDir folder;
        QSettings settings(folder.filePath(QStringLiteral("test.conf")), QSettings::IniFormat);
        Appearance appearance(settings);
        MainWindow window(settings, appearance);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        Updater& updater = window.updater();
        updater.setInstallKindForTests(InstallKind::Deb);
        updater.answerForTests(newerRelease(someFingerprint), true);
        QCOMPARE(updater.state(), Updater::State::Available);
        QCOMPARE(updater.newVersion(), QStringLiteral("99.0.0"));
        UpdateAvailableDialog* dialog = window.updateDialog();
        QVERIFY(dialog != nullptr);
        QTRY_VERIFY(dialog->isVisible());
        QCOMPARE(dialog->windowTitle(), QStringLiteral("Update available"));
        QVERIFY(dialog->downloadButton()->isVisible());
        QVERIFY(dialog->downloadButton()->isDefault());
        QVERIFY(dialog->skipButton()->isVisible());
        QVERIFY(!dialog->installButton()->isVisible());
        QStringList texts;
        for (const QLabel* label : dialog->findChildren<QLabel*>()) {
            texts.append(label->text());
        }
        QVERIFY(texts.join(QLatin1Char(' ')).contains(QStringLiteral("What is new in version 99.0.0")));
        // Skip this update: the automatic check never offers it again, a check by hand does.
        dialog->skipButton()->click();
        QVERIFY(!dialog->isVisible());
        updater.answerForTests(newerRelease(someFingerprint), false);
        QCOMPARE(updater.state(), Updater::State::Idle);
        updater.answerForTests(newerRelease(someFingerprint), true);
        QCOMPARE(updater.state(), Updater::State::Available);
        // Cancel: put aside until the next check.
        dialog->reject();
        QCOMPARE(updater.state(), Updater::State::Idle);
        QVERIFY(!dialog->isVisible());
    }

    void every_offer_is_modal_except_the_automatic_one_until_a_button()
    {
        // Every dialog box is modal (application-requirements.md, section 2.5 rule 4); the one exception is the offer
        // of the automatic check, which comes unasked: without blocking and without the keyboard, and above any other
        // window of the program that opens, until one of its buttons is clicked (changelist DJ).
        QTemporaryDir folder;
        QSettings settings(folder.filePath(QStringLiteral("test.conf")), QSettings::IniFormat);
        Appearance appearance(settings);
        MainWindow window(settings, appearance);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        window.activateWindow();
        Updater& updater = window.updater();
        updater.setInstallKindForTests(InstallKind::Deb);

        // The automatic check: shown without blocking, the main window keeps the keyboard.
        updater.answerForTests(newerRelease(someFingerprint), false);
        UpdateAvailableDialog* dialog = window.updateDialog();
        QVERIFY(dialog != nullptr);
        QTRY_VERIFY(dialog->isVisible());
        QCOMPARE(dialog->windowModality(), Qt::NonModal);
        QVERIFY(QApplication::activeModalWidget() == nullptr);
        QVERIFY(!dialog->isActiveWindow());

        // Settings opens: the offer stands above it; Settings closes: the offer belongs to the main window again.
        SettingsWindow* settingsWindow = window.showSettings();
        QVERIFY(settingsWindow != nullptr);
        QTRY_VERIFY(settingsWindow->isVisible());
        QTRY_VERIFY(dialog->windowHandle()->transientParent() == settingsWindow->windowHandle());
        QVERIFY(dialog->isVisible());
        settingsWindow->reject();
        QTRY_VERIFY(!settingsWindow->isVisible());
        QTRY_VERIFY(dialog->windowHandle()->transientParent() == window.windowHandle());

        // Update leads on modal: the step the Update button takes before the download starts.
        dialog->showInFront();
        QTRY_VERIFY(dialog->isVisible());
        QCOMPARE(dialog->windowModality(), Qt::WindowModal);
        QVERIFY(QApplication::activeModalWidget() == dialog);
        dialog->reject();
        QTRY_VERIFY(!dialog->isVisible());

        // A check by hand: modal at once.
        updater.answerForTests(newerRelease(someFingerprint), true);
        QTRY_VERIFY(dialog->isVisible());
        QCOMPARE(dialog->windowModality(), Qt::WindowModal);
        QVERIFY(QApplication::activeModalWidget() == dialog);
        dialog->reject();
        QTRY_VERIFY(!dialog->isVisible());
    }

    void the_check_now_answer_lasts_only_while_settings_is_open()
    {
        // The answer beside Check Now goes when Settings closes, however it closes; opened again, it is empty until
        // Check Now is clicked (the owner, changelist DK).
        QTemporaryDir folder;
        QSettings settings(folder.filePath(QStringLiteral("test.conf")), QSettings::IniFormat);
        Appearance appearance(settings);
        MainWindow window(settings, appearance);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        window.updater().setInstallKindForTests(InstallKind::None);
        SettingsWindow* settingsWindow = window.showSettings();
        QTRY_VERIFY(settingsWindow->isVisible());
        // Settings is made anew each time it opens, so its General page is looked up each time.
        const auto checkNow = [&settingsWindow] {
            for (QPushButton* button : settingsWindow->section(settings_sections::general)->findChildren<QPushButton*>()) {
                if (button->text() == QStringLiteral("Check Now")) {
                    return button;
                }
            }
            return static_cast<QPushButton*>(nullptr);
        };
        const auto answer = [&settingsWindow] {
            QString text;
            for (const QLabel* label :
                 settingsWindow->section(settings_sections::general)->findChildren<QLabel*>()) {
                if (label->text().contains(QStringLiteral("cannot update itself"))) {
                    text = label->text();
                }
            }
            return text;
        };
        QVERIFY(answer().isEmpty());
        QVERIFY(checkNow() != nullptr);
        checkNow()->click();
        QTRY_VERIFY(!answer().isEmpty());
        // Closed with Cancel, then with OK: each time empty when it opens again.
        for (const bool withOk : {false, true}) {
            if (withOk) {
                settingsWindow->accept();
            } else {
                settingsWindow->reject();
            }
            const QPointer<SettingsWindow> closing = settingsWindow;
            QTRY_VERIFY(closing.isNull());
            settingsWindow = window.showSettings();
            QTRY_VERIFY(settingsWindow->isVisible());
            QVERIFY(answer().isEmpty());
            checkNow()->click();
            QTRY_VERIFY(!answer().isEmpty());
        }
        settingsWindow->reject();
        QTRY_VERIFY(!settingsWindow->isVisible());
    }

    void a_one_line_check_now_answer_keeps_the_window_height()
    {
        // "You have the newest version" fits on its line: Settings keeps its height and General shows no scroll bar
        // (1.5.155: the answer asks for its height at its real width).
        QTemporaryDir folder;
        QSettings settings(folder.filePath(QStringLiteral("test.conf")), QSettings::IniFormat);
        Appearance appearance(settings);
        MainWindow window(settings, appearance);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        Updater& updater = window.updater();
        updater.setInstallKindForTests(InstallKind::None);
        SettingsWindow* settingsWindow = window.showSettings();
        QTRY_VERIFY(settingsWindow->isVisible());
        QTest::qWait(50);
        const int height = settingsWindow->height();
        QPushButton* checkNow = nullptr;
        for (QPushButton* button : settingsWindow->section(settings_sections::general)->findChildren<QPushButton*>()) {
            if (button->text() == QStringLiteral("Check Now")) {
                checkNow = button;
            }
        }
        QVERIFY(checkNow != nullptr);
        checkNow->click();
        // GitHub's answer: this very version is the newest.
        updater.setInstallKindForTests(InstallKind::Deb);
        const QString same = QStringLiteral("[{\"tag_name\":\"%1\",\"html_url\":\"https://github.com/x\",\"assets\":[]}]")
                                 .arg(programVersion());
        updater.answerForTests(same.toUtf8(), true);
        QCOMPARE(updater.state(), Updater::State::Current);
        QTest::qWait(50);
        QCOMPARE(settingsWindow->height(), height);
        auto* area = settingsWindow->findChild<QScrollArea*>();
        QVERIFY(area != nullptr);
        QCOMPARE(area->verticalScrollBar()->maximum(), 0);
        settingsWindow->reject();
    }

    void a_changed_file_is_never_installed()
    {
        QTemporaryDir folder;
        QSettings settings(folder.filePath(QStringLiteral("test.conf")), QSettings::IniFormat);
        Updater updater(settings);
        updater.setInstallKindForTests(InstallKind::Deb);
        updater.answerForTests(newerRelease(someFingerprint), true);
        const QString path = folder.filePath(QStringLiteral("chrono-ip-scanner-99.0.0-amd64.deb"));
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("other");
        file.close();
        QVERIFY(Updater::fingerprintOf(path) != someFingerprint);
        updater.downloadedForTests(path);
        updater.install();
        QCOMPARE(updater.state(), Updater::State::Available);
        QVERIFY(updater.problem().contains(QStringLiteral("not installed")));
    }

    void after_the_install_close_closes_the_box_and_restart_the_program()
    {
        QTemporaryDir folder;
        QSettings settings(folder.filePath(QStringLiteral("test.conf")), QSettings::IniFormat);
        Updater updater(settings);
        updater.setInstallKindForTests(InstallKind::Rpm);
        updater.answerForTests(newerRelease(someFingerprint), true);
        UpdateAvailableDialog dialog(updater);
        // A refused password: the file stays, Install can be tried again.
        updater.installAnsweredForTests(false, QStringLiteral("Not authorized"));
        QCOMPARE(updater.state(), Updater::State::Downloaded);
        QVERIFY(dialog.problemLabel()->text().contains(QStringLiteral("Not authorized")));
        QVERIFY(dialog.installButton()->isEnabled());
        updater.installAnsweredForTests(true, {});
        QCOMPARE(updater.state(), Updater::State::Installed);
        QVERIFY(!dialog.restartButton()->isHidden());
        QSignalSpy quit(&updater, &Updater::quitRequested);
        dialog.show();
        QVERIFY(QTest::qWaitForWindowExposed(&dialog));
        // Close: only the box closes; the update stays installed, Restart still to come.
        dialog.reject();
        QVERIFY(!dialog.isVisible());
        QCOMPARE(quit.count(), 0);
        QVERIFY(!updater.restartArmedForTests());
        QCOMPARE(updater.state(), Updater::State::Installed);
        dialog.show();
        dialog.restartButton()->click();
        QCOMPARE(quit.count(), 1);
        QVERIFY(updater.restartArmedForTests());
    }

    void the_sequence_has_the_titles_and_buttons_of_the_requirements()
    {
        QTemporaryDir folder;
        QSettings settings(folder.filePath(QStringLiteral("test.conf")), QSettings::IniFormat);
        Updater updater(settings);
        updater.setInstallKindForTests(InstallKind::Rpm);
        updater.answerForTests(newerRelease(someFingerprint), true);
        UpdateAvailableDialog dialog(updater);
        dialog.show();
        QVERIFY(QTest::qWaitForWindowExposed(&dialog));
        // The offer: Skip This Update, Update and Close; no text names the program.
        QCOMPARE(dialog.skipButton()->text(), QStringLiteral("Skip This Update"));
        QCOMPARE(dialog.downloadButton()->text(), QStringLiteral("Update"));
        QCOMPARE(dialog.closeButton()->text(), QStringLiteral("Close"));
        QVERIFY(dialog.skipButton()->x() < dialog.downloadButton()->x());
        QVERIFY(dialog.downloadButton()->x() < dialog.closeButton()->x());
        QCOMPARE(updater.message(), QStringLiteral("Version 99.0.0 is available. You have version %1.").arg(programVersion()));
        // Downloaded: Install and Close.
        updater.downloadedForTests(folder.filePath(QStringLiteral("file")));
        QCOMPARE(dialog.windowTitle(), QStringLiteral("Update downloaded"));
        QVERIFY(dialog.installButton()->isVisible());
        QCOMPARE(dialog.closeButton()->text(), QStringLiteral("Close"));
        // Cancel accepted by the installer: the box closes, Installation cancelled says so with only Close.
        QString title;
        QString text;
        QTimer::singleShot(0, [&title, &text] {
            auto* box = qobject_cast<CMessageBox*>(QApplication::activeModalWidget());
            QVERIFY(box != nullptr);
            title = box->windowTitle();
            text = box->text();
            QCOMPARE(box->buttons().size(), 1);
            box->button(CMessageBox::Close)->click();
        });
        updater.cancelAnsweredForTests();
        QCOMPARE(title, QStringLiteral("Installation cancelled"));
        QCOMPARE(text, QStringLiteral("The installation has been cancelled.\nThe update has not been installed."));
        QVERIFY(!dialog.isVisible());
        // Installed: Update complete, Restart the default and Later, which closes only the box.
        updater.installAnsweredForTests(true, {});
        dialog.show();
        QVERIFY(QTest::qWaitForWindowExposed(&dialog));
        QCOMPARE(dialog.windowTitle(), QStringLiteral("Update complete"));
        QCOMPARE(updater.message(), QStringLiteral("Version 99.0.0 has been installed.\nRestart to use the new version."));
        QVERIFY(dialog.restartButton()->isDefault());
        QCOMPARE(dialog.closeButton()->text(), QStringLiteral("Later"));
        dialog.closeButton()->click();
        QVERIFY(!dialog.isVisible());
        // An automatic check later brings it back.
        QSignalSpy offered(&updater, &Updater::offered);
        updater.checkNow();
        QCOMPARE(offered.count(), 1);
    }

    void the_install_is_known_from_the_package_folder_only()
    {
        const QString packaged = QStringLiteral("/opt/chrono-ip-scanner");
        QCOMPARE(Updater::installKindFrom(packaged, true, false), InstallKind::Deb);
        QCOMPARE(Updater::installKindFrom(packaged, false, true), InstallKind::Rpm);
        QCOMPARE(Updater::installKindFrom(packaged, false, false), InstallKind::None);
        QCOMPARE(Updater::installKindFrom(QStringLiteral("/home/someone/build/src/app"), true, false), InstallKind::None);
    }

    void settings_general_has_check_for_updates_daily_by_default()
    {
        QTemporaryDir folder;
        QSettings settings(folder.filePath(QStringLiteral("test.conf")), QSettings::IniFormat);
        Appearance appearance(settings);
        GeneralSection section({.settings = settings, .appearance = appearance});
        section.load();
        auto* choice = section.findChildren<QComboBox*>().last();
        QStringList values;
        for (int index = 0; index < choice->count(); ++index) {
            values.append(choice->itemText(index));
        }
        QCOMPARE(values, QStringList({"Daily", "Weekly", "Monthly", "Quarterly", "Never"}));
        QCOMPARE(choice->currentText(), QStringLiteral("Daily"));
        choice->setCurrentIndex(3);
        section.apply();
        QCOMPARE(settings.value(update_settings::frequency).toInt(), static_cast<int>(CheckFrequency::Quarterly));
        choice->setCurrentIndex(4);
        section.apply();
        QCOMPARE(settings.value(update_settings::frequency).toInt(), static_cast<int>(CheckFrequency::Never));
        section.showDefaults();
        QCOMPARE(choice->currentText(), QStringLiteral("Daily"));
    }
};

QTEST_MAIN(TestUpdate)
#include "test_update.moc"
