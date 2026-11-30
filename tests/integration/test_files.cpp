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
#include "device_list_model.h"
#include "main_window.h"
#include "range_box.h"
#include "settings/appearance.h"

#include <QFile>
#include <QSettings>
#include <QTabWidget>
#include <QTemporaryDir>
#include <QtTest>

#include <memory>

// --- Version ------------------------------------------------------------
// test_files.cpp 1.0.32

// --- Version history ----------------------------------------------------
// v1.0.32: CSV ends with the services
// v0.0.11: Initial release

using namespace chrono_ip_scanner;

namespace {

Device device(const char* address)
{
    Device made;
    made.address = QHostAddress(QLatin1String(address));
    made.status = DeviceStatus::Alive;
    made.name = QStringLiteral("printer-one");
    return made;
}

QByteArray contentOf(const QString& path)
{
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}

} // namespace

class TestFiles : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase() { setUpApplication(); }
    void init();
    void cleanup();
    void save_as_writes_html_xml_and_csv();
    void a_folder_that_cannot_be_written_is_said();
    void load_favorites_reads_a_saved_list();
    void a_file_without_favorites_loads_nothing();
    void scan_from_file_reads_the_ranges();
    void the_favorites_come_back_at_the_next_start();

private:
    std::unique_ptr<QTemporaryDir> m_folder;
    std::unique_ptr<QSettings> m_settings;
    std::unique_ptr<Appearance> m_appearance;
    std::unique_ptr<MainWindow> m_window;
};

void TestFiles::init()
{
    m_folder = std::make_unique<QTemporaryDir>();
    m_settings = std::make_unique<QSettings>(m_folder->filePath(QStringLiteral("test.conf")), QSettings::IniFormat);
    m_appearance = std::make_unique<Appearance>(*m_settings);
    m_window = std::make_unique<MainWindow>(*m_settings, *m_appearance);
}

void TestFiles::cleanup()
{
    m_window.reset();
    m_appearance.reset();
    m_settings.reset();
    m_folder.reset();
}

void TestFiles::save_as_writes_html_xml_and_csv()
{
    const QList<Device> devices = {device("192.0.2.5"), device("192.0.2.6")};
    const QString html = m_folder->filePath(QStringLiteral("list.html"));
    const QString xml = m_folder->filePath(QStringLiteral("list.xml"));
    const QString csv = m_folder->filePath(QStringLiteral("list.csv"));
    QVERIFY(m_window->saveDevices(devices, html, false));
    QVERIFY(m_window->saveDevices(devices, xml, false));
    QVERIFY(m_window->saveDevices(devices, csv, true));
    QVERIFY(contentOf(html).contains("<table>"));
    QVERIFY(contentOf(xml).contains("<devices>"));
    QVERIFY(contentOf(csv).startsWith("Status,Name,IP,Manufacturer,MAC address,Comments,Services\r\n"));
    QVERIFY(contentOf(csv).contains("192.0.2.6"));
}

void TestFiles::a_folder_that_cannot_be_written_is_said()
{
    QVERIFY(!m_window->saveDevices({device("192.0.2.5")}, m_folder->filePath(QStringLiteral("missing/list.html")), false));
}

void TestFiles::load_favorites_reads_a_saved_list()
{
    const QString path = m_folder->filePath(QStringLiteral("favorites.xml"));
    QVERIFY(m_window->saveDevices({device("192.0.2.5"), device("192.0.2.6")}, path, false));
    QVERIFY(m_window->loadFavorites(path));
    QCOMPARE(m_window->favorites().devices().size(), 2);
    QCOMPARE(m_window->tabs()->currentIndex(), 1);
}

void TestFiles::a_file_without_favorites_loads_nothing()
{
    const QString path = m_folder->filePath(QStringLiteral("other.xml"));
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write("<html>not a list</html>");
    file.close();
    QVERIFY(!m_window->loadFavorites(path));
    QVERIFY(!m_window->loadFavorites(m_folder->filePath(QStringLiteral("missing.xml"))));
    QVERIFY(m_window->favorites().devices().isEmpty());
}

void TestFiles::scan_from_file_reads_the_ranges()
{
    const QString path = m_folder->filePath(QStringLiteral("ranges.txt"));
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write("# the office\n192.0.2.1-20\n\n192.0.2.200\n");
    file.close();
    QVERIFY(m_window->readRanges(path));
    QCOMPARE(m_window->rangeBox()->text(), QStringLiteral("192.0.2.1-20, 192.0.2.200"));
}

void TestFiles::the_favorites_come_back_at_the_next_start()
{
    m_window->addToFavorites({device("192.0.2.5")});
    m_window.reset();
    MainWindow again(*m_settings, *m_appearance);
    QCOMPARE(again.favorites().devices().size(), 1);
    QCOMPARE(again.favorites().devices().first().address, QHostAddress(QStringLiteral("192.0.2.5")));
    // Delete stored data takes them away for good.
    m_settings->remove(QStringLiteral("favorites"));
    MainWindow emptied(*m_settings, *m_appearance);
    QVERIFY(emptied.favorites().devices().isEmpty());
}

QTEST_MAIN(TestFiles)
#include "test_files.moc"
