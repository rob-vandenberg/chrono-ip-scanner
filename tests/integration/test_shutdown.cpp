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
#include "remote_shutdown.h"
#include "settings/appearance.h"
#include "shutdown_dialog.h"

#include <QCheckBox>
#include <QLineEdit>
#include <QSettings>
#include <QSpinBox>
#include <QTemporaryDir>
#include <QtTest>

// --- Version ------------------------------------------------------------
// test_shutdown.cpp 0.0.10

// --- Version history ----------------------------------------------------
// v0.0.10: Initial release

using namespace chrono_ip_scanner;

class TestShutdown : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase() { setUpApplication(); }

    void shutdown_asks_net_rpc_with_every_option()
    {
        const ToolCommand command = shutdownCommand({.address = QStringLiteral("192.0.2.20"),
                                                     .authenticate = true,
                                                     .user = QStringLiteral("admin"),
                                                     .password = QStringLiteral("secret"),
                                                     .timeoutSeconds = 30,
                                                     .message = QStringLiteral("Going down"),
                                                     .forced = true,
                                                     .reboot = true});
        QCOMPARE(command.program, QStringLiteral("net"));
        QCOMPARE(command.arguments,
                 QStringList({"rpc", "shutdown", "-I", "192.0.2.20", "-t", "30", "-C", "Going down", "-f", "-r", "-U",
                              "admin"}));
    }

    void the_password_never_stands_on_the_command_line()
    {
        const ToolCommand command = shutdownCommand({.address = QStringLiteral("192.0.2.20"),
                                                     .authenticate = true,
                                                     .user = QStringLiteral("admin"),
                                                     .password = QStringLiteral("secret")});
        QVERIFY(!command.arguments.join(QLatin1Char(' ')).contains(QStringLiteral("secret")));
        QCOMPARE(command.environment.value(QStringLiteral("PASSWD")), QStringLiteral("secret"));
    }

    void without_authentication_it_goes_as_a_guest()
    {
        const ToolCommand command = shutdownCommand({.address = QStringLiteral("192.0.2.20"), .user = QStringLiteral("admin")});
        QVERIFY(command.arguments.contains(QStringLiteral("-N")));
        QVERIFY(!command.arguments.contains(QStringLiteral("-U")));
        QCOMPARE(abortShutdownCommand(QStringLiteral("192.0.2.20")).arguments,
                 QStringList({"rpc", "abortshutdown", "-I", "192.0.2.20", "-N"}));
    }

    void the_dialog_box_starts_as_the_reference_programs_and_scales()
    {
        QTemporaryDir folder;
        QSettings settings(folder.filePath(QStringLiteral("test.conf")), QSettings::IniFormat);
        Appearance appearance(settings);
        ShutdownDialog dialog;
        dialog.show();
        QVERIFY(QTest::qWaitForWindowExposed(&dialog));
        QCOMPARE(dialog.windowTitle(), QStringLiteral("Shutdown options"));
        QCOMPARE(dialog.findChild<QSpinBox*>()->value(), 60);
        QVERIFY(!dialog.userField()->isEnabled());
        QVERIFY(!dialog.passwordField()->isEnabled());
        dialog.authentication()->setChecked(true);
        QVERIFY(dialog.userField()->isEnabled());
        QCOMPARE(dialog.passwordField()->echoMode(), QLineEdit::Password);
        QVERIFY(!(dialog.windowFlags() & Qt::WindowMaximizeButtonHint));
        QCOMPARE(dialog.minimumSize(), dialog.maximumSize());
        const QSize atFullSize = dialog.size();
        appearance.setScale(150);
        QTRY_VERIFY(dialog.width() > atFullSize.width() && dialog.height() > atFullSize.height());
        appearance.setScale(75);
        QTRY_VERIFY(dialog.width() < atFullSize.width() && dialog.height() < atFullSize.height());
        appearance.setScale(100);
        dialog.reject();
    }
};

QTEST_MAIN(TestShutdown)
#include "test_shutdown.moc"
