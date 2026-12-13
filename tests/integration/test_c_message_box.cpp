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
#include <QCheckBox>
#include <QClipboard>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QScreen>
#include <QTextEdit>
#include <QTimer>
#include <QtTest>

#include <cstdlib>
#include <functional>

// --- Version ------------------------------------------------------------
// test_c_message_box.cpp 1.5.143

// --- Version history ----------------------------------------------------
// v1.5.143: CMessageBox as a whole: QMessageBox's look at 100%, scaling, every call, Esc, Ctrl+C, details, check box,
//           open (changelist DA)
// v1.5.142: Initial release: CMessageBox scales up and down and answers as QMessageBox (changelist CZ)

namespace {

const QString longText = QStringLiteral("Every profile, template and setting will be deleted. Backup your data first "
                                        "if you want to keep them. A factory reset cannot be undone.");

// Told by open() which button was clicked, or that the box closed.
class Receiver : public QObject
{
    Q_OBJECT

public slots:
    void clicked(QAbstractButton* button) { clickedButton = button; }
    void closed(int result) { closedWith = result; }

public:
    QAbstractButton* clickedButton = nullptr;
    int closedWith = -100;
};

// The next box that opens, once it shows: handed to the check, which closes it.
void inNextBox(const std::function<void(CMessageBox*)>& check)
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

QRect placeOf(const QWidget* box, const char* name)
{
    const auto* part = box->findChild<QWidget*>(QLatin1String(name));
    return part != nullptr && part->isVisible() ? part->geometry() : QRect();
}

} // namespace

class TestCMessageBox : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void cleanup();
    void at_100_it_looks_as_qmessagebox();
    void it_wraps_at_500_at_100_scaled_up_and_down_within_the_screen();
    void the_static_calls_return_the_button_clicked();
    void a_button_of_ones_own_gives_its_place();
    void escape_and_the_close_button_stand_for_the_escape_button();
    void the_default_button_is_the_one_given();
    void a_box_without_buttons_gets_ok();
    void about_qt_is_a_cmessagebox_in_qts_words();
    void ctrl_c_copies_the_whole_box();
    void show_details_unfolds_the_detailed_text_and_keeps_the_box_open();
    void the_check_box_is_kept_by_the_box();
    void open_tells_the_receiver();
    void buttons_can_be_removed_and_read();
};

void TestCMessageBox::initTestCase()
{
    chrono_ip_scanner::setUpApplication();
}

void TestCMessageBox::cleanup()
{
    chrono_ip_scanner::setProgramScale(100);
}

void TestCMessageBox::at_100_it_looks_as_qmessagebox()
{
    // The same box both ways: the same size and every part in the same place (Qt wraps at half this small test
    // screen, so the texts are short enough for one line).
    for (const bool extras : {false, true}) {
        QMessageBox theirs(QMessageBox::Warning, QStringLiteral("Factory reset"), QStringLiteral("Short text."),
                           QMessageBox::Cancel);
        theirs.addButton(QStringLiteral("Reset"), QMessageBox::ResetRole);
        CMessageBox ours(CMessageBox::Warning, QStringLiteral("Factory reset"), QStringLiteral("Short text."),
                         CMessageBox::Cancel);
        ours.addButton(QStringLiteral("Reset"), CMessageBox::ResetRole);
        if (extras) {
            theirs.setInformativeText(QStringLiteral("Informative."));
            theirs.setCheckBox(new QCheckBox(QStringLiteral("Do not ask again")));
            ours.setInformativeText(QStringLiteral("Informative."));
            ours.setCheckBox(new QCheckBox(QStringLiteral("Do not ask again")));
        }
        theirs.show();
        ours.show();
        QApplication::processEvents();
        QCOMPARE(ours.size(), theirs.size());
        for (const char* part : {"qt_msgboxex_icon_label", "qt_msgbox_label", "qt_msgbox_informativelabel"}) {
            QCOMPARE(placeOf(&ours, part), placeOf(&theirs, part));
        }
        if (extras) {
            QCOMPARE(ours.checkBox()->geometry(), theirs.checkBox()->geometry());
        }
        // The buttons stand where Qt's stand (Qt's button box is a little taller above them).
        const auto* button = ours.button(CMessageBox::Cancel);
        const auto* theirButton = theirs.button(QMessageBox::Cancel);
        QCOMPARE(button->mapTo(&ours, QPoint(0, 0)), theirButton->mapTo(&theirs, QPoint(0, 0)));
    }
}

void TestCMessageBox::it_wraps_at_500_at_100_scaled_up_and_down_within_the_screen()
{
    const auto widthAt = [](int scale) {
        chrono_ip_scanner::setProgramScale(scale);
        CMessageBox box(CMessageBox::Warning, QStringLiteral("Factory reset"), longText, CMessageBox::Cancel);
        box.show();
        const int width = box.width();
        box.hide();
        return width;
    };
    QCOMPARE(widthAt(100), 500);
    QCOMPARE(widthAt(50), 250);
    // At 200% it would be 1000: never wider than 90% of the screen.
    CMessageBox probe;
    const int largest = int(probe.screen()->availableGeometry().width() * 0.9);
    QCOMPARE(widthAt(200), std::min(1000, largest));
    QCOMPARE(widthAt(150), std::min(750, largest));
}

void TestCMessageBox::the_static_calls_return_the_button_clicked()
{
    inNextBox([](CMessageBox* box) {
        QCOMPARE(box->icon(), CMessageBox::Question);
        box->button(CMessageBox::Yes)->click();
    });
    QCOMPARE(CMessageBox::question(nullptr, QStringLiteral("Delete"), QStringLiteral("Delete it?")), CMessageBox::Yes);
    inNextBox([](CMessageBox* box) { box->button(CMessageBox::No)->click(); });
    QCOMPARE(CMessageBox::question(nullptr, QStringLiteral("Delete"), QStringLiteral("Delete it?")), CMessageBox::No);
    for (const auto& [call, icon] :
         {std::pair{&CMessageBox::information, CMessageBox::Information}, std::pair{&CMessageBox::warning, CMessageBox::Warning},
          std::pair{&CMessageBox::critical, CMessageBox::Critical}}) {
        inNextBox([icon](CMessageBox* box) {
            QCOMPARE(box->icon(), icon);
            QCOMPARE(box->standardButtons(), CMessageBox::StandardButtons(CMessageBox::Ok));
            box->button(CMessageBox::Ok)->click();
        });
        QCOMPARE(call(nullptr, QStringLiteral("Title"), QStringLiteral("Text."), CMessageBox::Ok, CMessageBox::NoButton),
                 CMessageBox::Ok);
    }
}

void TestCMessageBox::a_button_of_ones_own_gives_its_place()
{
    // As QMessageBox: exec gives a standard button's value, and for a button of one's own its place among them.
    CMessageBox box(CMessageBox::Question, QStringLiteral("Load profile"), QStringLiteral("Replace?"),
                    CMessageBox::Cancel);
    QPushButton* keep = box.addButton(QStringLiteral("Keep"), CMessageBox::ActionRole);
    QPushButton* replace = box.addButton(QStringLiteral("Replace"), CMessageBox::AcceptRole);
    QAbstractButton* told = nullptr;
    connect(&box, &CMessageBox::buttonClicked, &box, [&told](QAbstractButton* button) { told = button; });
    inNextBox([replace](CMessageBox*) { replace->click(); });
    QCOMPARE(box.exec(), 1);
    QCOMPARE(box.clickedButton(), replace);
    QCOMPARE(told, replace);
    inNextBox([keep](CMessageBox*) { keep->click(); });
    QCOMPARE(box.exec(), 0);
    inNextBox([](CMessageBox* shown) { shown->button(CMessageBox::Cancel)->click(); });
    QCOMPARE(box.exec(), int(CMessageBox::Cancel));
}

void TestCMessageBox::escape_and_the_close_button_stand_for_the_escape_button()
{
    // Yes and No: No says no, so Esc is No.
    inNextBox([](CMessageBox* box) { QTest::keyClick(box, Qt::Key_Escape); });
    QCOMPARE(CMessageBox::question(nullptr, QStringLiteral("Delete"), QStringLiteral("Delete it?")), CMessageBox::No);
    // Cancel goes first; the close button stands for it without a click.
    CMessageBox box(CMessageBox::Warning, QStringLiteral("Unsaved changes"), QStringLiteral("Save?"),
                    CMessageBox::Save | CMessageBox::Cancel);
    box.addButton(QStringLiteral("Discard"), CMessageBox::ResetRole);
    QAbstractButton* told = nullptr;
    connect(&box, &CMessageBox::buttonClicked, &box, [&told](QAbstractButton* button) { told = button; });
    inNextBox([](CMessageBox* shown) { shown->close(); });
    QCOMPARE(box.exec(), int(CMessageBox::Cancel));
    QCOMPARE(box.clickedButton(), box.button(CMessageBox::Cancel));
    QCOMPARE(told, nullptr);
    // The escape button given goes before Cancel.
    box.setEscapeButton(CMessageBox::Save);
    QCOMPARE(box.escapeButton(), box.button(CMessageBox::Save));
    inNextBox([](CMessageBox* shown) { QTest::keyClick(shown, Qt::Key_Escape); });
    QCOMPARE(box.exec(), int(CMessageBox::Save));
    // Two buttons that neither cancel nor say no: Esc and the close button do nothing.
    CMessageBox stuck(CMessageBox::Question, QStringLiteral("Choose"), QStringLiteral("Which?"));
    stuck.addButton(QStringLiteral("One"), CMessageBox::AcceptRole);
    QPushButton* two = stuck.addButton(QStringLiteral("Two"), CMessageBox::AcceptRole);
    inNextBox([two](CMessageBox* shown) {
        QTest::keyClick(shown, Qt::Key_Escape);
        shown->close();
        QVERIFY(shown->isVisible());
        two->click();
    });
    QCOMPARE(stuck.exec(), 1);
}

void TestCMessageBox::the_default_button_is_the_one_given()
{
    inNextBox([](CMessageBox* box) {
        QVERIFY(qobject_cast<QPushButton*>(box->button(CMessageBox::No))->isDefault());
        QVERIFY(!qobject_cast<QPushButton*>(box->button(CMessageBox::Yes))->isDefault());
        QCOMPARE(box->defaultButton(), box->button(CMessageBox::No));
        QTest::keyClick(box->focusWidget(), Qt::Key_Return);
    });
    QCOMPARE(CMessageBox::question(nullptr, QStringLiteral("Delete"), QStringLiteral("Delete it?"),
                                   CMessageBox::Yes | CMessageBox::No, CMessageBox::No),
             CMessageBox::No);
}

void TestCMessageBox::a_box_without_buttons_gets_ok()
{
    CMessageBox box(CMessageBox::Information, QStringLiteral("Done"), QStringLiteral("It is done."));
    inNextBox([](CMessageBox* shown) {
        QVERIFY(shown->button(CMessageBox::Ok) != nullptr);
        shown->button(CMessageBox::Ok)->click();
    });
    QCOMPARE(box.exec(), int(CMessageBox::Ok));
    // Also with Show Details as its only button: Ok, and Esc closes with it.
    CMessageBox detailed(CMessageBox::Critical, QStringLiteral("Error"), QStringLiteral("It failed."));
    detailed.setDetailedText(QStringLiteral("line 1"));
    inNextBox([](CMessageBox* shown) {
        QVERIFY(shown->button(CMessageBox::Ok) != nullptr);
        QTest::keyClick(shown, Qt::Key_Escape);
    });
    QCOMPARE(detailed.exec(), int(CMessageBox::Ok));
}

void TestCMessageBox::about_qt_is_a_cmessagebox_in_qts_words()
{
    inNextBox([](CMessageBox* box) {
        QCOMPARE(box->windowTitle(), QStringLiteral("About Qt"));
        QVERIFY(box->text().contains(QLatin1String(qVersion())));
        QVERIFY(box->informativeText().contains(QStringLiteral("https://qt.io/licensing/")));
        QVERIFY(!box->iconPixmap().isNull());
        box->button(CMessageBox::Ok)->click();
    });
    CMessageBox::aboutQt(nullptr);
}

void TestCMessageBox::ctrl_c_copies_the_whole_box()
{
    CMessageBox box(CMessageBox::Warning, QStringLiteral("Save"), QStringLiteral("Could not be written."),
                    CMessageBox::Ok);
    box.setInformativeText(QStringLiteral("Is the disk full?"));
    box.show();
    QVERIFY(QTest::qWaitForWindowExposed(&box));
    QApplication::clipboard()->clear();
    QTest::keySequence(&box, QKeySequence::Copy);
    const QString separator = QStringLiteral("---------------------------\n");
    QCOMPARE(QApplication::clipboard()->text(),
             separator + QStringLiteral("Save\n") + separator + QStringLiteral("Could not be written.\n") + separator
                 + QStringLiteral("Is the disk full?\n") + separator + box.button(CMessageBox::Ok)->text()
                 + QStringLiteral("   \n") + separator);
}

void TestCMessageBox::show_details_unfolds_the_detailed_text_and_keeps_the_box_open()
{
    CMessageBox box(CMessageBox::Critical, QStringLiteral("Error"), QStringLiteral("It failed."), CMessageBox::Ok);
    box.setDetailedText(QStringLiteral("line 1\nline 2"));
    QCOMPARE(box.detailedText(), QStringLiteral("line 1\nline 2"));
    box.show();
    QVERIFY(QTest::qWaitForWindowExposed(&box));
    auto* details = box.findChild<QTextEdit*>();
    QVERIFY(details != nullptr && !details->isVisible());
    QPushButton* show = nullptr;
    for (QAbstractButton* each : box.buttons()) {
        if (box.buttonRole(each) == CMessageBox::ActionRole) {
            show = qobject_cast<QPushButton*>(each);
        }
    }
    QVERIFY(show != nullptr);
    const int folded = box.height();
    show->click();
    QVERIFY(box.isVisible());
    QVERIFY(details->isVisible());
    QVERIFY(box.height() > folded);
    QCOMPARE(box.clickedButton(), nullptr);
    show->click();
    QVERIFY(!details->isVisible());
    QCOMPARE(box.height(), folded);
    // Ok and Show Details: Esc is Ok, the other one.
    QTest::keyClick(&box, Qt::Key_Escape);
    QCOMPARE(box.clickedButton(), box.button(CMessageBox::Ok));
}

void TestCMessageBox::the_check_box_is_kept_by_the_box()
{
    CMessageBox box(CMessageBox::Question, QStringLiteral("Delete"), QStringLiteral("Delete it?"),
                    CMessageBox::Yes | CMessageBox::No);
    auto* first = new QCheckBox(QStringLiteral("Do not ask again"));
    box.setCheckBox(first);
    QCOMPARE(box.checkBox(), first);
    QCOMPARE(first->parentWidget(), &box);
    QPointer<QCheckBox> gone(first);
    box.setCheckBox(new QCheckBox(QStringLiteral("Other")));
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    QVERIFY(gone.isNull());
    box.checkBox()->setChecked(true);
    inNextBox([](CMessageBox* shown) { shown->button(CMessageBox::Yes)->click(); });
    box.exec();
    QVERIFY(box.checkBox()->isChecked());
}

void TestCMessageBox::open_tells_the_receiver()
{
    Receiver receiver;
    CMessageBox box(CMessageBox::Question, QStringLiteral("Delete"), QStringLiteral("Delete it?"),
                    CMessageBox::Yes | CMessageBox::No);
    box.open(&receiver, SLOT(clicked(QAbstractButton*)));
    QVERIFY(box.isVisible());
    box.button(CMessageBox::Yes)->click();
    QCOMPARE(receiver.clickedButton, box.button(CMessageBox::Yes));
    // Disconnected as it closed: a second opening without a receiver tells it nothing.
    receiver.clickedButton = nullptr;
    box.open();
    box.button(CMessageBox::No)->click();
    QCOMPARE(receiver.clickedButton, nullptr);
    box.open(&receiver, SLOT(closed(int)));
    box.button(CMessageBox::No)->click();
    QCOMPARE(receiver.closedWith, int(CMessageBox::No));
}

void TestCMessageBox::buttons_can_be_removed_and_read()
{
    CMessageBox box;
    box.setStandardButtons(CMessageBox::Ok | CMessageBox::Cancel);
    QCOMPARE(box.standardButtons(), CMessageBox::Ok | CMessageBox::Cancel);
    auto* own = new QPushButton(QStringLiteral("Own"));
    box.addButton(own, CMessageBox::DestructiveRole);
    QCOMPARE(box.buttonRole(own), CMessageBox::DestructiveRole);
    QCOMPARE(box.buttons().size(), 3);
    box.setEscapeButton(own);
    box.removeButton(own);
    QCOMPARE(box.buttons().size(), 2);
    QCOMPARE(box.escapeButton(), nullptr);
    delete own;
    box.setText(QStringLiteral("<b>Bold</b>"));
    box.setTextFormat(Qt::PlainText);
    QCOMPARE(box.textFormat(), Qt::PlainText);
    QVERIFY(box.iconPixmap().isNull());
    box.setIcon(CMessageBox::Warning);
    QCOMPARE(box.iconPixmap().size(), QSize(48, 48));
    QPixmap picture(16, 16);
    picture.fill(Qt::red);
    box.setIcon(CMessageBox::Warning);
    box.setIconPixmap(picture);
    QCOMPARE(box.icon(), CMessageBox::NoIcon);
    QCOMPARE(box.iconPixmap().size(), QSize(16, 16));
    box.setOption(CMessageBox::Option::DontUseNativeDialog);
    QVERIFY(box.testOption(CMessageBox::Option::DontUseNativeDialog));
    QVERIFY(!CMessageBox::standardIcon(CMessageBox::Critical).isNull());
}

QTEST_MAIN(TestCMessageBox)
#include "test_c_message_box.moc"
