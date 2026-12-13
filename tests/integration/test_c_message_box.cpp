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
#include <QPointer>
#include <QTimer>
#include <QtTest>

#include <algorithm>
#include <cstdlib>
#include <functional>

// --- Version ------------------------------------------------------------
// test_c_message_box.cpp 1.5.151

// --- Version history ----------------------------------------------------
// v1.5.151: Qt's own boxes: 24 pixels above their buttons, wrapped or not (changelist DI)
// v1.5.147: The gaps at QMessageBox's nearest multiple of 6: 18, 24 without an icon, 12 around the informative text
//           (changelist DE)
// v1.5.146: Every gap by the spacing standard (master 2.6); beside QMessageBox the behaviour only, not Qt's gaps
//           (changelist DD)
// v1.5.145: Side by side with QMessageBox through one template: sizes, places, buttons, defaults, codes, signals,
//           Esc, details, about; setTextWidth (changelist DC)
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

// What a box looks like and does, written so that a QMessageBox and a CMessageBox can be compared.
struct Seen
{
    QStringList buttons; // every button: its words, role, default, focus, width
    QString told;        // accepted, rejected and finished as the box closed
    int code = -100;     // what exec gave
    QString clicked;     // the words of clickedButton
    QPixmap icon;
    int aboveButtons = -1; // between the lowest of the contents and the first button

    bool operator==(const Seen& other) const = default;
};

template<class Box>
QStringList buttonsOf(const Box& box)
{
    QStringList buttons;
    for (QAbstractButton* button : box.buttons()) {
        const auto* push = qobject_cast<QPushButton*>(button);
        buttons << QStringLiteral("%1 role %2%3%4 width %5")
                       .arg(button->text())
                       .arg(int(box.buttonRole(button)))
                       .arg(push != nullptr && push->isDefault() ? QStringLiteral(" default") : QString())
                       .arg(button->hasFocus() ? QStringLiteral(" focus") : QString())
                       .arg(button->width());
    }
    return buttons;
}

// Sets the box up, shows it, does `act` to it once shown, and tells what was seen.
template<class Box>
Seen seen(const std::function<void(Box&)>& setUp, const std::function<void(Box&)>& act)
{
    Seen result;
    Box box;
    setUp(box);
    QObject::connect(&box, &QDialog::accepted, &box, [&result] { result.told += QStringLiteral(" accepted"); });
    QObject::connect(&box, &QDialog::rejected, &box, [&result] { result.told += QStringLiteral(" rejected"); });
    QObject::connect(&box, &QDialog::finished, &box,
                     [&result](int code) { result.told += QStringLiteral(" finished %1").arg(code); });
    QTimer::singleShot(0, &box, [&] {
        QApplication::processEvents();
        result.buttons = buttonsOf(box);
        result.icon = box.iconPixmap();
        int lowest = -1;
        const QAbstractButton* first = box.buttons().constFirst();
        const int buttonsTop = first->mapTo(&box, QPoint(0, 0)).y();
        for (const QWidget* part : box.template findChildren<QWidget*>(Qt::FindDirectChildrenOnly)) {
            if (part->isVisible() && qobject_cast<const QDialogButtonBox*>(part) == nullptr
                && part->geometry().bottom() < buttonsTop) {
                lowest = std::max(lowest, part->geometry().bottom() - part->contentsMargins().bottom());
            }
        }
        result.aboveButtons = buttonsTop - lowest - 1;
        act(box);
    });
    result.code = box.exec();
    result.clicked = box.clickedButton() != nullptr ? box.clickedButton()->text() : QStringLiteral("none");
    return result;
}

// Qt wraps at half this small test screen, 400 pixels; CMessageBox is told the same (setTextWidth, its own).
void wrapsAsQtHere(QMessageBox&) {}
void wrapsAsQtHere(CMessageBox& box)
{
    box.setTextWidth(400);
}

template<class Box>
QAbstractButton* withWords(Box& box, const QString& words)
{
    for (QAbstractButton* button : box.buttons()) {
        if (button->text() == words) {
            return button;
        }
    }
    return nullptr;
}

} // namespace

class TestCMessageBox : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void cleanup();
    void every_gap_follows_the_spacing_standard();
    void qts_own_boxes_get_24_above_their_buttons_wrapped_or_not();
    void side_by_side_with_qmessagebox_data();
    void side_by_side_with_qmessagebox();
    void the_static_calls_choose_the_default_as_qmessagebox();
    void about_shows_the_programs_icon_as_qmessagebox();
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

void TestCMessageBox::every_gap_follows_the_spacing_standard()
{
    // QMessageBox's gaps at the nearest multiple of 6 (master 2.6), at 100%: 12 at the edges, 18 between the icon and
    // the text, 24 left of the text without an icon, 12 above and below the informative text, 6 between the text and
    // a check box without it, 24 above the buttons.
    const auto textOf = [](const QWidget* label) { return label->geometry().marginsRemoved(label->contentsMargins()); };
    for (const bool withIcon : {true, false}) {
        for (const bool withInformative : {true, false}) {
            CMessageBox box(withIcon ? CMessageBox::Warning : CMessageBox::NoIcon, QStringLiteral("Factory reset"),
                            QStringLiteral("Short text."), CMessageBox::Cancel);
            box.addButton(QStringLiteral("Reset"), CMessageBox::ResetRole);
            if (withInformative) {
                box.setInformativeText(QStringLiteral("Informative."));
            }
            box.setCheckBox(new QCheckBox(QStringLiteral("Do not ask again")));
            box.show();
            QApplication::processEvents();
            const QRect text = placeOf(&box, "qt_msgbox_label");
            const QRect check = box.checkBox()->geometry();
            int lowest = check.bottom();
            if (withIcon) {
                const QRect icon = placeOf(&box, "qt_msgboxex_icon_label");
                QCOMPARE(icon.topLeft(), QPoint(12, 12));
                QCOMPARE(text.left() - icon.right() - 1, 18);
                lowest = std::max(lowest, icon.bottom());
            } else {
                QCOMPARE(text.left(), 12 + 24);
            }
            QCOMPARE(text.top(), 12);
            if (withInformative) {
                const QRect informative = textOf(box.findChild<QLabel*>(QStringLiteral("qt_msgbox_informativelabel")));
                QCOMPARE(informative.top() - text.bottom() - 1, 12);
                QCOMPARE(check.top() - informative.bottom() - 1, 12);
            } else {
                QCOMPARE(check.top() - text.bottom() - 1, 6);
            }
            const QAbstractButton* reset = box.buttons().constFirst();
            const QRect buttons(reset->mapTo(&box, QPoint(0, 0)), reset->size());
            QCOMPARE(buttons.top() - lowest - 1, 24);
            QCOMPARE(box.height() - buttons.bottom() - 1, 12);
            const QAbstractButton* last = box.buttons().constLast();
            const int right = std::max(reset->mapTo(&box, QPoint(reset->width(), 0)).x(),
                                       last->mapTo(&box, QPoint(last->width(), 0)).x());
            QCOMPARE(box.width() - right, 12);
        }
    }
}

// One set-up, written once for both classes: what compiles for QMessageBox compiles for CMessageBox.
#define BOTH(body) \
    QVariant::fromValue(std::pair<std::function<void(QMessageBox&)>, std::function<void(CMessageBox&)>>( \
        []([[maybe_unused]] QMessageBox& box) { using Box [[maybe_unused]] = QMessageBox; body }, []([[maybe_unused]] CMessageBox& box) { using Box [[maybe_unused]] = CMessageBox; body }))

using SetUps = std::pair<std::function<void(QMessageBox&)>, std::function<void(CMessageBox&)>>;
Q_DECLARE_METATYPE(SetUps)

void TestCMessageBox::qts_own_boxes_get_24_above_their_buttons_wrapped_or_not()
{
    // A message box Qt shows itself (inside its file and print dialogs) has 24 pixels above its buttons, also when its
    // text wraps: measured after Qt has wrapped it (application-requirements.md, section 2.6; changelist DI).
    const QString longText = QStringLiteral("This text is long enough to be wrapped over several lines by the message "
                                            "box, as the overwrite question of a file dialog with a long file name and "
                                            "folder can be, so the box grows taller than one line of text.");
    for (const QString& text : {QStringLiteral("Short."), longText}) {
        const Seen qt = seen<QMessageBox>(
            [&text](QMessageBox& box) {
                box.setText(text);
                box.setStandardButtons(QMessageBox::Yes | QMessageBox::No);
            },
            [](QMessageBox& box) { box.reject(); });
        QCOMPARE(qt.aboveButtons, chrono_ip_scanner::scaledSize(24));
    }
}

void TestCMessageBox::side_by_side_with_qmessagebox_data()
{
    // Qt wraps at half this small test screen, 400 pixels: CMessageBox is told the same, so both wrap alike.
    QTest::addColumn<QVariant>("setUp");
    QTest::addColumn<QVariant>("act");

    const auto escape = BOTH(QTest::keyClick(&box, Qt::Key_Escape););
    QTest::newRow("short, Ok, Esc") << BOTH(box.setText(QStringLiteral("Short text.")); box.setIcon(Box::Warning);
                                            box.setStandardButtons(Box::Ok); wrapsAsQtHere(box);)
                                    << escape;
    QTest::newRow("no icon") << BOTH(box.setText(QStringLiteral("Short text.")); wrapsAsQtHere(box);
                                     box.setStandardButtons(Box::Ok);)
                             << escape;
    QTest::newRow("long text wraps")
        << BOTH(box.setIcon(Box::Critical); wrapsAsQtHere(box); box.setText(QStringLiteral(
                    "Every profile, template and setting will be deleted. Backup your data first if you want to "
                    "keep them. A factory reset cannot be undone."));
                box.setStandardButtons(Box::Cancel); box.addButton(QStringLiteral("Reset"), Box::ResetRole);)
        << escape;
    QTest::newRow("long informative text") << BOTH(
        box.setIcon(Box::Warning); wrapsAsQtHere(box); box.setText(QStringLiteral("Short."));
        box.setInformativeText(QStringLiteral("A rather long informative text that goes on and on and on and on and "
                                              "on and on and on and on."));
        box.setStandardButtons(Box::Ok);) << escape;
    QTest::newRow("rich text, long title") << BOTH(
        box.setIcon(Box::Information); wrapsAsQtHere(box); box.setText(QStringLiteral("<b>Rich</b> short."));
        box.setWindowTitle(QStringLiteral("A very very long window title that is wider than the text"));
        box.setStandardButtons(Box::Ok);) << escape;
    QTest::newRow("informative, check box, no icon")
        << BOTH(wrapsAsQtHere(box); box.setText(QStringLiteral("Short.")); box.setInformativeText(QStringLiteral("Info."));
                box.setCheckBox(new QCheckBox(QStringLiteral("Check"))); box.setStandardButtons(Box::Ok);)
        << escape;
    QTest::newRow("everything") << BOTH(box.setIcon(Box::Question); wrapsAsQtHere(box);
                                        box.setText(QStringLiteral("Short.")); box.setInformativeText(QStringLiteral("Info."));
                                        box.setDetailedText(QStringLiteral("line 1\nline 2"));
                                        box.setCheckBox(new QCheckBox(QStringLiteral("Check")));
                                        box.setStandardButtons(Box::Ok | Box::Cancel);)
                                << escape;
    QTest::newRow("details shown, Esc")
        << BOTH(box.setIcon(Box::Warning); wrapsAsQtHere(box); box.setText(QStringLiteral("Short."));
                box.setDetailedText(QStringLiteral("line 1\nline 2"));)
        << BOTH(withWords(box, QStringLiteral("Show Details..."))->click(); QApplication::processEvents();
                QCOMPARE(box.width(), box.minimumWidth()); QTest::keyClick(&box, Qt::Key_Escape););
    QTest::newRow("no buttons, details: Ok") << BOTH(box.setText(QStringLiteral("Short.")); wrapsAsQtHere(box);
                                                     box.setDetailedText(QStringLiteral("d"));)
                                             << escape;
    QTest::newRow("own buttons by role") << BOTH(
        box.setText(QStringLiteral("Which?")); wrapsAsQtHere(box);
        box.addButton(QStringLiteral("Mine accepts"), Box::AcceptRole);
        box.addButton(QStringLiteral("Mine acts"), Box::ActionRole); box.addButton(Box::Cancel);)
        << BOTH(withWords(box, QStringLiteral("Mine accepts"))->click(););
    QTest::newRow("own button that acts") << BOTH(
        box.setText(QStringLiteral("Which?")); wrapsAsQtHere(box);
        box.addButton(QStringLiteral("Mine accepts"), Box::AcceptRole);
        box.addButton(QStringLiteral("Mine acts"), Box::ActionRole); box.addButton(Box::Cancel);)
        << BOTH(withWords(box, QStringLiteral("Mine acts"))->click(););
    QTest::newRow("Cancel clicked") << BOTH(box.setText(QStringLiteral("Which?")); wrapsAsQtHere(box);
                                            box.setStandardButtons(Box::Ok | Box::Cancel);)
                                    << BOTH(box.button(Box::Cancel)->click(););
    QTest::newRow("close button") << BOTH(box.setText(QStringLiteral("Which?")); wrapsAsQtHere(box);
                                          box.setStandardButtons(Box::Save | Box::Discard | Box::Cancel);)
                                  << BOTH(box.close(););
    QTest::newRow("Yes and No, Esc is No") << BOTH(box.setText(QStringLiteral("Delete?")); wrapsAsQtHere(box);
                                                   box.setStandardButtons(Box::Yes | Box::No);)
                                           << escape;
    QTest::newRow("accept() from code") << BOTH(box.setText(QStringLiteral("Which?")); wrapsAsQtHere(box);
                                                box.setStandardButtons(Box::Ok | Box::Cancel);)
                                        << BOTH(box.accept(););
    QTest::newRow("buttons without words") << BOTH(
        box.setText(QStringLiteral("Which?")); wrapsAsQtHere(box); box.addButton(QString(), Box::AcceptRole);
        box.addButton(QString(), Box::RejectRole); box.addButton(QString(), Box::DestructiveRole);
        box.addButton(QString(), Box::YesRole); box.addButton(QString(), Box::NoRole);
        box.addButton(QString(), Box::ApplyRole); box.addButton(QString(), Box::ResetRole);
        box.addButton(QString(), Box::HelpRole); delete box.addButton(QString(), Box::ActionRole);)
        << escape;
    QTest::newRow("Return clicks the default") << BOTH(box.setText(QStringLiteral("Save?")); wrapsAsQtHere(box);
                                                       box.setStandardButtons(Box::Save | Box::Discard | Box::Cancel);
                                                       box.setDefaultButton(Box::Discard);)
                                               << BOTH(QTest::keyClick(QApplication::focusWidget(), Qt::Key_Return););
}

void TestCMessageBox::side_by_side_with_qmessagebox()
{
    QFETCH(QVariant, setUp);
    QFETCH(QVariant, act);
    const auto setUps = setUp.value<SetUps>();
    const auto acts = act.value<SetUps>();
    const Seen theirs = seen<QMessageBox>(setUps.first, acts.first);
    const Seen ours = seen<CMessageBox>(setUps.second, acts.second);
    QCOMPARE(ours.aboveButtons, 24);
    QCOMPARE(ours.buttons, theirs.buttons);
    QCOMPARE(ours.told, theirs.told);
    QCOMPARE(ours.code, theirs.code);
    QCOMPARE(ours.clicked, theirs.clicked);
    QCOMPARE(ours.icon.isNull(), theirs.icon.isNull());
}

void TestCMessageBox::the_static_calls_choose_the_default_as_qmessagebox()
{
    // The default and the focus of question with each set of buttons, the same both ways.
    const QList<CMessageBox::StandardButtons> sets = {CMessageBox::Yes | CMessageBox::No,
                                                      CMessageBox::Ok | CMessageBox::Cancel,
                                                      CMessageBox::Save | CMessageBox::Discard | CMessageBox::Cancel,
                                                      CMessageBox::Retry | CMessageBox::Ignore | CMessageBox::Abort};
    for (const CMessageBox::StandardButtons buttons : sets) {
        QStringList theirs;
        QStringList ours;
        QTimer::singleShot(0, [&theirs] {
            auto* box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
            QApplication::processEvents();
            theirs = buttonsOf(*box);
            box->buttons().constFirst()->click();
        });
        QMessageBox::question(nullptr, QStringLiteral("T"), QStringLiteral("Which?"),
                              QMessageBox::StandardButtons(int(buttons)));
        QTimer::singleShot(0, [&ours] {
            auto* box = qobject_cast<CMessageBox*>(QApplication::activeModalWidget());
            QApplication::processEvents();
            ours = buttonsOf(*box);
            box->buttons().constFirst()->click();
        });
        CMessageBox::question(nullptr, QStringLiteral("T"), QStringLiteral("Which?"), buttons);
        QCOMPARE(ours, theirs);
    }
    // QMessageBox's form with two buttons: the first is the box's button, the second only names the default; an
    // int back.
    inNextBox([](CMessageBox* box) {
        QCOMPARE(box->standardButtons(), CMessageBox::StandardButtons(CMessageBox::Ok));
        box->button(CMessageBox::Ok)->click();
    });
    const int answer = CMessageBox::warning(nullptr, QStringLiteral("T"), QStringLiteral("Sure?"), CMessageBox::Ok,
                                            CMessageBox::Cancel);
    QCOMPARE(answer, int(CMessageBox::Ok));
}

void TestCMessageBox::about_shows_the_programs_icon_as_qmessagebox()
{
    QSize theirs;
    QSize ours;
    int theirButtons = 0;
    int ourButtons = 0;
    QTimer::singleShot(0, [&] {
        auto* box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
        theirs = box->iconPixmap().deviceIndependentSize().toSize();
        theirButtons = int(box->buttons().size());
        box->buttons().constFirst()->click();
    });
    QMessageBox::about(nullptr, QStringLiteral("About"), QStringLiteral("Text"));
    inNextBox([&](CMessageBox* box) {
        QCOMPARE(box->icon(), CMessageBox::NoIcon);
        ours = box->iconPixmap().deviceIndependentSize().toSize();
        ourButtons = int(box->buttons().size());
        box->buttons().constFirst()->click();
    });
    CMessageBox::about(nullptr, QStringLiteral("About"), QStringLiteral("Text"));
    QCOMPARE(ours, theirs);
    QCOMPARE(ourButtons, theirButtons);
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
    using Call = CMessageBox::StandardButton (*)(QWidget*, const QString&, const QString&, CMessageBox::StandardButtons,
                                                 CMessageBox::StandardButton);
    for (const auto& [call, icon] : {std::pair<Call, CMessageBox::Icon>{&CMessageBox::information, CMessageBox::Information},
                                     std::pair<Call, CMessageBox::Icon>{&CMessageBox::warning, CMessageBox::Warning},
                                     std::pair<Call, CMessageBox::Icon>{&CMessageBox::critical, CMessageBox::Critical}}) {
        inNextBox([icon](CMessageBox* box) {
            QCOMPARE(box->icon(), icon);
            QCOMPARE(box->standardButtons(), CMessageBox::StandardButtons(CMessageBox::Ok));
            box->button(CMessageBox::Ok)->click();
        });
        QCOMPARE(call(nullptr, QStringLiteral("Title"), QStringLiteral("Text."), CMessageBox::StandardButtons(CMessageBox::Ok),
                      CMessageBox::NoButton),
                 CMessageBox::Ok);
    }
}

void TestCMessageBox::a_button_of_ones_own_gives_its_place()
{
    // As QMessageBox: exec gives a standard button's value, and for a button of one's own its place among them and 2.
    CMessageBox box(CMessageBox::Question, QStringLiteral("Load profile"), QStringLiteral("Replace?"),
                    CMessageBox::Cancel);
    QPushButton* keep = box.addButton(QStringLiteral("Keep"), CMessageBox::ActionRole);
    QPushButton* replace = box.addButton(QStringLiteral("Replace"), CMessageBox::AcceptRole);
    QAbstractButton* told = nullptr;
    connect(&box, &CMessageBox::buttonClicked, &box, [&told](QAbstractButton* button) { told = button; });
    inNextBox([replace](CMessageBox*) { replace->click(); });
    QCOMPARE(box.exec(), 3);
    QCOMPARE(box.clickedButton(), replace);
    QCOMPARE(told, replace);
    inNextBox([keep](CMessageBox*) { keep->click(); });
    QCOMPARE(box.exec(), 2);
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
    QCOMPARE(stuck.exec(), 3);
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
