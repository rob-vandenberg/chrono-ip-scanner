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
#include "language_switch.h"
#include "main_window.h"
#include "device_list_model.h"
#include "settings/appearance.h"
#include "settings/settings_section.h"
#include "settings/settings_section_registry.h"
#include "settings/settings_window.h"

#include <QAction>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QHostAddress>
#include <QListWidget>
#include <QMenuBar>
#include <QPushButton>
#include <QSettings>
#include <QTabWidget>
#include <QTemporaryDir>
#include <QtTest>

#include <memory>

// --- Version ------------------------------------------------------------
// test_language_change.cpp 1.5.131

// --- Version history ----------------------------------------------------
// v1.5.131: The first start keeps its language at once (changelist CO)
// v1.3.113: The charset is in Performance (changelist BX)
// v1.3.112: Every word of a dropdown fits after the change (Q190)
// v1.3.111: Initial release: a language chosen shows at once, Cancel puts it back, OK keeps it (changelist BW)

using namespace chrono_ip_scanner;

namespace {

QString mainWindowText(const char* text)
{
    return QCoreApplication::translate("chrono_ip_scanner::MainWindow", text);
}

} // namespace

class TestLanguageChange : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase() { setUpApplication(); }
    void init();
    void cleanup();
    void a_language_chosen_shows_at_once_and_the_devices_stay();
    void cancel_puts_back_the_language_and_ok_keeps_it();

private:
    // Chooses this language in Settings > General, as the person does.
    static void choose(SettingsWindow& settings, const QString& code);

    std::unique_ptr<QTemporaryDir> m_folder;
    std::unique_ptr<QSettings> m_settings;
    std::unique_ptr<Appearance> m_appearance;
    std::unique_ptr<MainWindow> m_window;
};

void TestLanguageChange::init()
{
    m_folder = std::make_unique<QTemporaryDir>();
    QVERIFY(m_folder->isValid());
    m_settings = std::make_unique<QSettings>(m_folder->filePath(QStringLiteral("test.conf")), QSettings::IniFormat);
    m_appearance = std::make_unique<Appearance>(*m_settings);
    m_window = std::make_unique<MainWindow>(*m_settings, *m_appearance);
}

void TestLanguageChange::cleanup()
{
    m_window.reset();
    showLanguage(QStringLiteral("en_US"));
    m_appearance.reset();
    m_settings.reset();
    m_folder.reset();
}

void TestLanguageChange::choose(SettingsWindow& settings, const QString& code)
{
    for (QComboBox* box : settings.section(settings_sections::general)->findChildren<QComboBox*>()) {
        if (const int at = box->findData(code); at >= 0) {
            box->setCurrentIndex(at);
        }
    }
}

void TestLanguageChange::a_language_chosen_shows_at_once_and_the_devices_stay()
{
    // Part A section 5.1: every window shows the chosen language at once; the devices found stay.
    Device found;
    found.address = QHostAddress(QStringLiteral("192.0.2.5"));
    found.status = DeviceStatus::Alive;
    found.name = QStringLiteral("printer");
    m_window->results().putDevice(found);
    SettingsWindow* settings = m_window->showSettings();
    // Cancel: OK is "OK" in Dutch too.
    QPushButton* cancel = settings->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Cancel);
    const QString englishCancel = cancel->text();
    choose(*settings, QStringLiteral("nl"));
    const QString file = mainWindowText("&File");
    QVERIFY2(file != QLatin1String("&File"), "the Dutch translation is not in use");
    QTRY_COMPARE(m_window->menuBar()->actions().constFirst()->text(), file);
    QCOMPARE(m_window->actions().scan->text(), mainWindowText("Scan"));
    QCOMPARE(m_window->actions().ping->text(), mainWindowText("Ping"));
    QCOMPARE(m_window->tabs()->tabText(0), mainWindowText("Results"));
    QCOMPARE(settings->findChild<QListWidget*>()->item(0)->text(),
             QCoreApplication::translate("SettingsSections", "General"));
    QVERIFY2(cancel->text() != englishCancel, "Qt's own Cancel is still in English");
    // Every word of a dropdown fits after the change (Q190): Check for updates and the NetBIOS names charset.
    for (const QString& id : {settings_sections::general, settings_sections::performance}) {
        for (QComboBox* box : settings->section(id)->findChildren<QComboBox*>()) {
            QTRY_VERIFY2(box->width() >= box->sizeHint().width(), qPrintable(box->currentText()));
        }
    }
    QCOMPARE(m_window->results().rowCount(), 1);
    QCOMPARE(m_window->results().devices().constFirst().name, QStringLiteral("printer"));
    settings->reject();
}

void TestLanguageChange::cancel_puts_back_the_language_and_ok_keeps_it()
{
    SettingsWindow* settings = m_window->showSettings();
    choose(*settings, QStringLiteral("de"));
    QTRY_VERIFY(m_window->menuBar()->actions().constFirst()->text() != QLatin1String("&File"));
    settings->reject();
    QTRY_VERIFY(m_window->findChild<SettingsWindow*>() == nullptr);
    QTRY_COMPARE(m_window->menuBar()->actions().constFirst()->text(), QStringLiteral("&File"));
    QCOMPARE(m_appearance->language(), QStringLiteral("en_US"));
    // Cancel left the language of the first start as it was kept (application-requirements.md, section 8.1).
    QCOMPARE(m_settings->value(QStringLiteral("appearance/language")).toString(), QStringLiteral("en_US"));

    settings = m_window->showSettings();
    choose(*settings, QStringLiteral("de"));
    settings->accept();
    QTRY_COMPARE(m_window->menuBar()->actions().constFirst()->text(), mainWindowText("&File"));
    QCOMPARE(m_appearance->language(), QStringLiteral("de"));
    QCOMPARE(m_settings->value(QStringLiteral("appearance/language")).toString(), QStringLiteral("de"));
}

QTEST_MAIN(TestLanguageChange)
#include "test_language_change.moc"
