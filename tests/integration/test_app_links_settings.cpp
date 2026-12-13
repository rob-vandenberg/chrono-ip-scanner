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

#include "app_links.h"
#include "c_message_box.h"
#include "app_setup.h"
#include "device_tools.h"
#include "scan_profiles.h"
#include "settings/app_link_window.h"
#include "settings/app_links_draft.h"
#include "settings/appearance.h"
#include "settings/service_window.h"
#include "settings/settings_section_registry.h"
#include "settings/round_button.h"
#include "settings/settings_window.h"

#include <QApplication>
#include <QComboBox>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QPushButton>
#include <QRadioButton>
#include <QSettings>
#include <QTemporaryDir>
#include <QTimer>
#include <QTreeWidget>
#include <QtTest>

#include <memory>

// --- Version ------------------------------------------------------------
// test_app_links_settings.cpp 1.5.148

// --- Version history ----------------------------------------------------
// v1.5.148: The application window has minimize and maximize (changelist DF)
// v1.5.142: The boxes are CMessageBoxes (changelist CZ)
// v1.3.116: The card's three dots are a round button; a double-click on a card edits it (changelist CA)
// v1.3.115: The example uses a documentation address (192.0.2.20)
// v1.3.114: Initial release: Settings > Apps, the app link window, Application in Edit service (changelist BZ)

using namespace chrono_ip_scanner;

namespace {

// Clicks the button with this text in the next message box that shows.
void answerNext(const QString& button)
{
    auto* timer = new QTimer;
    QObject::connect(timer, &QTimer::timeout, timer, [timer, button] {
        for (QWidget* each : QApplication::topLevelWidgets()) {
            auto* box = qobject_cast<CMessageBox*>(each);
            if (box == nullptr || !box->isVisible()) {
                continue;
            }
            for (QAbstractButton* choice : box->buttons()) {
                if (choice->text().remove(QLatin1Char('&')) == button) {
                    timer->deleteLater();
                    timer->stop();
                    choice->click();
                    return;
                }
            }
        }
    });
    timer->start(10);
}

QTreeWidgetItem* branch(QTreeWidget* tree, const QString& type)
{
    for (int at = 0; at < tree->topLevelItemCount(); ++at) {
        if (tree->topLevelItem(at)->data(0, Qt::UserRole).toString() == type) {
            return tree->topLevelItem(at);
        }
    }
    return nullptr;
}

} // namespace

class TestAppLinksSettings : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase() { setUpApplication(); }
    void init();
    void cleanup();
    void apps_shows_a_card_per_link_and_add_application();
    void the_desktops_own_program_is_offered_only_for_web_and_ftp();
    void the_example_shows_the_command_with_made_up_values();
    void make_default_for_moves_the_star();
    void delete_asks_first();
    void ok_keeps_the_links_and_cancel_does_not();
    void edit_service_lists_only_the_links_that_open_it();
    void the_default_comes_first_where_the_service_is_opened();
    void a_double_click_on_a_card_edits_it();

private:
    std::unique_ptr<QTemporaryDir> m_folder;
    std::unique_ptr<QSettings> m_settings;
    std::unique_ptr<Appearance> m_appearance;
};

void TestAppLinksSettings::init()
{
    m_folder = std::make_unique<QTemporaryDir>();
    QVERIFY(m_folder->isValid());
    m_settings = std::make_unique<QSettings>(m_folder->filePath(QStringLiteral("test.conf")), QSettings::IniFormat);
    m_appearance = std::make_unique<Appearance>(*m_settings);
}

void TestAppLinksSettings::cleanup()
{
    m_appearance.reset();
    m_settings.reset();
    m_folder.reset();
}

void TestAppLinksSettings::apps_shows_a_card_per_link_and_add_application()
{
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    SettingsSection* apps = window.section(settings_sections::apps);
    for (const char* key : {"ssh", "telnet", "ftp", "web"}) {
        QVERIFY2(apps->findChild<QWidget*>(QStringLiteral("card-") + QLatin1String(key)) != nullptr, key);
        QVERIFY(apps->findChild<QMenu*>(QStringLiteral("card-menu-") + QLatin1String(key)) != nullptr);
        // The three dots on a circle, as above Profiles, Services (changelist CA).
        QVERIFY(apps->findChild<RoundButton*>(QStringLiteral("menu-") + QLatin1String(key)) != nullptr);
    }
    QVERIFY(apps->findChild<QPushButton*>(QStringLiteral("add-application")) != nullptr);
    QCOMPARE(apps->findChild<QLabel*>(QStringLiteral("command-ssh"))->text(), QStringLiteral("ssh -p {port} {ip}"));
    // Nothing changed yet: Apply has nothing to keep.
    QVERIFY(!apps->hasChanges());
}

void TestAppLinksSettings::the_desktops_own_program_is_offered_only_for_web_and_ftp()
{
    const ScanSetup setup = defaultSetup();
    AppLinkWindow window({}, setup.services);
    // A window, its list of variable length: minimize, maximize and close (application-requirements.md, 2.1).
    QVERIFY(window.windowFlags() & Qt::WindowMinimizeButtonHint);
    QVERIFY(window.windowFlags() & Qt::WindowMaximizeButtonHint);
    auto* tree = window.findChild<QTreeWidget*>(QStringLiteral("services"));
    auto* associated = window.findChild<QRadioButton*>(QStringLiteral("associated"));
    auto* ok = window.findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Ok);
    // Nothing ticked: not shown at all (the owner, Q202).
    QVERIFY(associated->isHidden());
    branch(tree, QStringLiteral("https"))->setCheckState(0, Qt::Checked);
    QVERIFY(!associated->isHidden());
    associated->setChecked(true);
    QVERIFY(window.findChild<QLineEdit*>(QStringLiteral("program"))->isHidden()
            || !window.findChild<QLineEdit*>(QStringLiteral("program"))->isVisibleTo(&window));
    window.findChild<QLineEdit*>(QStringLiteral("name"))->setText(QStringLiteral("Browser"));
    QVERIFY(ok->isEnabled());
    QVERIFY(window.link().associated);
    QCOMPARE(window.link().types, QStringList{QStringLiteral("https")});
    // A service without an address of its own: the choice goes, and a program is needed again.
    branch(tree, QStringLiteral("ssh"))->setCheckState(0, Qt::Checked);
    QVERIFY(associated->isHidden());
    QVERIFY(!window.link().associated);
    QVERIFY(!ok->isEnabled());
}

void TestAppLinksSettings::the_example_shows_the_command_with_made_up_values()
{
    const ScanSetup setup = defaultSetup();
    AppLinkWindow window({}, setup.services);
    auto* tree = window.findChild<QTreeWidget*>(QStringLiteral("services"));
    branch(tree, QStringLiteral("ssh"))->setCheckState(0, Qt::Checked);
    window.findChild<QLineEdit*>(QStringLiteral("program"))->setText(QStringLiteral("my tool"));
    auto* options = window.findChild<QLineEdit*>(QStringLiteral("options"));
    options->setText(QStringLiteral("--host "));
    // A value button puts the value at the cursor.
    window.findChild<QPushButton*>(QStringLiteral("value-ip"))->click();
    QCOMPARE(options->text(), QStringLiteral("--host {ip}"));
    QCOMPARE(window.findChild<QLabel*>(QStringLiteral("example"))->text(), QStringLiteral("\"my tool\" --host 192.0.2.20"));
}

void TestAppLinksSettings::make_default_for_moves_the_star()
{
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    SettingsSection* apps = window.section(settings_sections::apps);
    const std::shared_ptr<AppLinksDraft> draft = AppLinksDraft::shared(*m_settings);
    const ScanSetup setup = defaultSetup();
    const ServiceEntry* ftp = setup.services.service(QStringLiteral("ftp"));
    QVERIFY(ftp != nullptr);
    // "Alpha" opens the FTP service too, and comes first by name: it is its default by itself.
    AppLinks links = draft->links();
    links.links.append({.key = QStringLiteral("link-1"), .name = QStringLiteral("Alpha"), .associated = false,
                        .program = QStringLiteral("alpha"), .options = QStringLiteral("{ip}"), .inTerminal = false,
                        .services = {ftp->key}, .types = {}});
    draft->setLinks(links);
    QCOMPARE(apps->findChild<QLabel*>(QStringLiteral("opens-link-1"))->text(), QStringLiteral("★") + ftp->name);
    QVERIFY(!apps->findChild<QLabel*>(QStringLiteral("opens-ftp"))->text().startsWith(QStringLiteral("★")));
    auto* choices = apps->findChild<QMenu*>(QStringLiteral("make-default-ftp"));
    QVERIFY(choices != nullptr);
    QCOMPARE(choices->actions().size(), 1);
    choices->actions().first()->trigger();
    QCOMPARE(draft->links().defaultFor(ftp->key, ftp->type)->key, QStringLiteral("ftp"));
    QTRY_VERIFY(apps->findChild<QLabel*>(QStringLiteral("opens-ftp")) != nullptr
                && apps->findChild<QLabel*>(QStringLiteral("opens-ftp"))->text().startsWith(QStringLiteral("★")));
    QVERIFY(apps->hasChanges());
}

void TestAppLinksSettings::delete_asks_first()
{
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    SettingsSection* apps = window.section(settings_sections::apps);
    const std::shared_ptr<AppLinksDraft> draft = AppLinksDraft::shared(*m_settings);
    QAction* remove = apps->findChild<QMenu*>(QStringLiteral("card-menu-telnet"))->actions().last();
    answerNext(QStringLiteral("No"));
    remove->trigger();
    QVERIFY(draft->links().link(QStringLiteral("telnet")) != nullptr);
    remove = apps->findChild<QMenu*>(QStringLiteral("card-menu-telnet"))->actions().last();
    answerNext(QStringLiteral("Yes"));
    remove->trigger();
    QVERIFY(draft->links().link(QStringLiteral("telnet")) == nullptr);
}

void TestAppLinksSettings::ok_keeps_the_links_and_cancel_does_not()
{
    AppLink own{.key = QStringLiteral("link-1"), .name = QStringLiteral("My tool"), .associated = false,
                .program = QStringLiteral("mytool"), .options = QStringLiteral("--host {ip}"), .inTerminal = false,
                .services = {}, .types = {QStringLiteral("generic")}};
    {
        SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
        const std::shared_ptr<AppLinksDraft> draft = AppLinksDraft::shared(*m_settings);
        AppLinks links = draft->links();
        links.links.append(own);
        draft->setLinks(links);
        window.reject();
    }
    QVERIFY(readAppLinks(*m_settings).link(QStringLiteral("link-1")) == nullptr);
    {
        SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
        const std::shared_ptr<AppLinksDraft> draft = AppLinksDraft::shared(*m_settings);
        QVERIFY(draft->links().link(QStringLiteral("link-1")) == nullptr);
        AppLinks links = draft->links();
        links.links.append(own);
        draft->setLinks(links);
        window.accept();
    }
    QCOMPARE(*readAppLinks(*m_settings).link(QStringLiteral("link-1")), own);
}

void TestAppLinksSettings::edit_service_lists_only_the_links_that_open_it()
{
    const ScanSetup setup = defaultSetup();
    AppLinks links = readyMadeLinks();
    links.links.append({.key = QStringLiteral("link-1"), .name = QStringLiteral("Alpha"), .associated = false,
                        .program = QStringLiteral("alpha"), .options = {}, .inTerminal = false,
                        .services = {QStringLiteral("ftp")}, .types = {}});
    links.setDefault(QStringLiteral("ftp"), QStringLiteral("ftp"));
    {
        ServiceWindow window(*setup.services.service(QStringLiteral("ftp")), setup.services, setup.profiles, nullptr,
                             links);
        auto* choice = window.findChild<QComboBox*>(QStringLiteral("application"));
        QVERIFY(choice->isEnabled());
        QCOMPARE(choice->count(), 2);
        QCOMPARE(choice->currentData().toString(), QStringLiteral("ftp"));
        choice->setCurrentIndex(choice->findData(QStringLiteral("link-1")));
        QCOMPARE(window.chosenApplication(), QStringLiteral("link-1"));
    }
    // A service no link opens: nothing to choose.
    const ServiceEntry* other = nullptr;
    for (const ServiceEntry& entry : setup.services.services) {
        if (links.linksFor(entry.key, entry.type).isEmpty()) {
            other = &entry;
            break;
        }
    }
    QVERIFY(other != nullptr);
    ServiceWindow window(*other, setup.services, setup.profiles, nullptr, links);
    auto* choice = window.findChild<QComboBox*>(QStringLiteral("application"));
    QVERIFY(!choice->isEnabled());
    QVERIFY(window.chosenApplication().isEmpty());
}

void TestAppLinksSettings::the_default_comes_first_where_the_service_is_opened()
{
    const ScanSetup setup = defaultSetup();
    const ServiceEntry* ftp = setup.services.service(QStringLiteral("ftp"));
    AppLinks links = readyMadeLinks();
    links.links.append({.key = QStringLiteral("link-1"), .name = QStringLiteral("Alpha"), .associated = false,
                        .program = QStringLiteral("alpha"), .options = {}, .inTerminal = false,
                        .services = {ftp->key}, .types = {}});
    links.setDefault(ftp->key, QStringLiteral("ftp"));
    storeAppLinks(*m_settings, links);
    const DeviceService found{.name = ftp->name, .kind = DeviceService::Kind::Ftp, .port = 21};
    const QList<AppLink> offered = appLinksFor(found, *m_settings);
    QCOMPARE(offered.size(), 2);
    QCOMPARE(offered.first().key, QStringLiteral("ftp"));
    QCOMPARE(identify(found, readScanSetup(*m_settings).services).key, ftp->key);
    Device device;
    device.address = QHostAddress(QStringLiteral("192.0.2.10"));
    const DeviceService web{.name = QStringLiteral("HTTP"), .kind = DeviceService::Kind::Http, .port = 8080};
    QCOMPARE(appValues(device, web).value(QStringLiteral("url")), QStringLiteral("http://192.0.2.10:8080/"));
    QCOMPARE(appValues(device, web).value(QStringLiteral("port")), QStringLiteral("8080"));
}


void TestAppLinksSettings::a_double_click_on_a_card_edits_it()
{
    SettingsWindow window({.settings = *m_settings, .appearance = *m_appearance});
    SettingsSection* apps = window.section(settings_sections::apps);
    const std::shared_ptr<AppLinksDraft> draft = AppLinksDraft::shared(*m_settings);
    // The editor opens with the card's own link; a new name and OK change it.
    QString shownName;
    auto* timer = new QTimer;
    QObject::connect(timer, &QTimer::timeout, timer, [timer, &shownName] {
        for (QWidget* each : QApplication::topLevelWidgets()) {
            auto* editor = qobject_cast<AppLinkWindow*>(each);
            if (editor != nullptr && editor->isVisible()) {
                timer->stop();
                timer->deleteLater();
                auto* name = editor->findChild<QLineEdit*>(QStringLiteral("name"));
                shownName = name->text();
                name->setText(QStringLiteral("Telnet 2"));
                editor->accept();
                return;
            }
        }
    });
    timer->start(10);
    // On the card's text, which hands the double-click to its card.
    QTest::mouseDClick(apps->findChild<QLabel*>(QStringLiteral("command-telnet")), Qt::LeftButton);
    QCOMPARE(shownName, QStringLiteral("Telnet"));
    QCOMPARE(draft->links().link(QStringLiteral("telnet"))->name, QStringLiteral("Telnet 2"));
}

QTEST_MAIN(TestAppLinksSettings)
#include "test_app_links_settings.moc"
