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
#include "settings/program_scale.h"

#include <QAbstractButton>
#include <QLabel>
#include <QPushButton>
#include <QTimer>
#include <QtTest>

#include <cstdlib>
#include <functional>

// --- Version ------------------------------------------------------------
// test_c_message_box.cpp 1.5.142

// --- Version history ----------------------------------------------------
// v1.5.142: Initial release: CMessageBox scales up and down and answers as QMessageBox (changelist CZ)

class TestCMessageBox : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void cleanup();
    void the_box_is_half_as_wide_at_50_and_twice_as_wide_at_200();
    void the_static_calls_return_the_button_clicked();
    void escape_presses_the_button_that_cancels();
    void the_default_button_is_the_one_given();

private:
    // The next box that opens, once it shows: handed to the check, which closes it.
    static void inNextBox(std::function<void(CMessageBox*)> check);
};

void TestCMessageBox::inNextBox(std::function<void(CMessageBox*)> check)
{
    QTimer::singleShot(0, [check] {
        auto* box = qobject_cast<CMessageBox*>(QApplication::activeModalWidget());
        if (box == nullptr) {
            inNextBox(check);
            return;
        }
        check(box);
    });
}

void TestCMessageBox::initTestCase()
{
    chrono_ip_scanner::setUpApplication();
}

void TestCMessageBox::cleanup()
{
    chrono_ip_scanner::setProgramScale(100);
}

void TestCMessageBox::the_box_is_half_as_wide_at_50_and_twice_as_wide_at_200()
{
    // A text that wraps at every scale, so the box is as wide as the wrap width, the icon and the margins.
    const QString text = QStringLiteral("Every profile, template and setting will be deleted. Backup your data first "
                                        "if you want to keep them. A factory reset cannot be undone.");
    const auto widthAt = [&text](int scale) {
        chrono_ip_scanner::setProgramScale(scale);
        CMessageBox box(CMessageBox::Warning, QStringLiteral("Factory reset"), text, CMessageBox::Cancel);
        box.show();
        const int width = box.width();
        box.hide();
        return width;
    };
    const int full = widthAt(100);
    QCOMPARE(full, 12 + 32 + 12 + CMessageBox::defaultTextWidth + 12);
    QVERIFY2(std::abs(widthAt(50) * 2 - full) <= 2, qPrintable(QString::number(widthAt(50))));
    QVERIFY2(std::abs(widthAt(200) - full * 2) <= 2, qPrintable(QString::number(widthAt(200))));
}

void TestCMessageBox::the_static_calls_return_the_button_clicked()
{
    inNextBox([](CMessageBox* box) { box->button(CMessageBox::Yes)->click(); });
    QCOMPARE(CMessageBox::question(nullptr, QStringLiteral("Delete"), QStringLiteral("Delete it?")), CMessageBox::Yes);
    inNextBox([](CMessageBox* box) { box->button(CMessageBox::No)->click(); });
    QCOMPARE(CMessageBox::question(nullptr, QStringLiteral("Delete"), QStringLiteral("Delete it?")), CMessageBox::No);
    inNextBox([](CMessageBox* box) {
        QCOMPARE(box->icon(), CMessageBox::Warning);
        box->button(CMessageBox::Ok)->click();
    });
    QCOMPARE(CMessageBox::warning(nullptr, QStringLiteral("Save"), QStringLiteral("Could not be written.")),
             CMessageBox::Ok);
    // A button of one's own: exec gives -1, clickedButton names it.
    CMessageBox box(CMessageBox::Warning, QStringLiteral("Restore defaults"), QStringLiteral("Restore?"),
                    CMessageBox::Cancel);
    QPushButton* restore = box.addButton(QStringLiteral("Restore Defaults"), CMessageBox::AcceptRole);
    inNextBox([restore](CMessageBox*) { restore->click(); });
    QCOMPARE(box.exec(), -1);
    QCOMPARE(box.clickedButton(), restore);
}

void TestCMessageBox::escape_presses_the_button_that_cancels()
{
    inNextBox([](CMessageBox* box) { QTest::keyClick(box, Qt::Key_Escape); });
    QCOMPARE(CMessageBox::question(nullptr, QStringLiteral("Delete"), QStringLiteral("Delete it?"),
                                   CMessageBox::Yes | CMessageBox::No),
             CMessageBox::No);
    // The escape button given goes first; the title bar's close button is Esc.
    CMessageBox box(CMessageBox::Warning, QStringLiteral("Unsaved changes"), QStringLiteral("Save?"),
                    CMessageBox::Save | CMessageBox::Cancel);
    QPushButton* discard = box.addButton(QStringLiteral("Discard"), CMessageBox::ResetRole);
    box.setEscapeButton(CMessageBox::Cancel);
    inNextBox([](CMessageBox* shown) { shown->close(); });
    box.exec();
    QCOMPARE(box.clickedButton(), box.button(CMessageBox::Cancel));
    QVERIFY(box.clickedButton() != discard);
}

void TestCMessageBox::the_default_button_is_the_one_given()
{
    inNextBox([](CMessageBox* box) {
        QVERIFY(box->button(CMessageBox::No)->isDefault());
        QVERIFY(!box->button(CMessageBox::Yes)->isDefault());
        QTest::keyClick(box->focusWidget(), Qt::Key_Return);
    });
    QCOMPARE(CMessageBox::question(nullptr, QStringLiteral("Delete"), QStringLiteral("Delete it?"),
                                   CMessageBox::Yes | CMessageBox::No, CMessageBox::No),
             CMessageBox::No);
}

QTEST_MAIN(TestCMessageBox)
#include "test_c_message_box.moc"
