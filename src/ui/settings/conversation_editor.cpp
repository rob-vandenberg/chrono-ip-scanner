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

#include "settings/conversation_editor.h"
#include "settings/port_lines_editor.h"
#include "window_spacing.h"

#include "settings/program_scale.h"

#include <QComboBox>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QScrollArea>
#include <QScrollBar>
#include <QTimer>
#include <QSpinBox>
#include <QToolButton>
#include <QVBoxLayout>

#include <algorithm>

// --- Version ------------------------------------------------------------
// conversation_editor.cpp 1.3.120

// --- Version history ----------------------------------------------------
// v1.3.120: POST and SHOW in the command list, with their hint texts; a SHOW stands in its group like a check
// v1.2.85: No steps shows one empty step, "Choose…" in its command box, its field and buttons greyed (Q101); [×] on
//          the last step gives that empty step back
// v1.2.83: From 9 steps on the steps scroll, the area as high as 8; a step in focus is scrolled into view
// v1.2.81: A new step shows at once, so the window measures it
// v1.2.80: [×] greyed on the last step
// v1.2.77: A step's fields as high as its buttons
// v1.2.76: No margins of its own: the frame gives them
// v1.2.73: The conversation of a service (D-016): only the steps editor of the former fingerprint window
// v1.1.69: Service type: the language the conversation speaks
// v1.1.66: The spacing standard; steps off their frame, 6 apart; keeps its size and place (from its section)
// v1.1.65: Default ports (as a service's lines); square buttons; Tab from the name through ports and steps
// v1.1.61: Initial release

namespace chrono_ip_scanner {

namespace {

using Command = FingerprintStep::Command;

constexpr Command commands[] = {Command::Send,   Command::Get,  Command::Post, Command::Accept, Command::Reject,
                                Command::Show,   Command::And,  Command::Or,   Command::Wait};
constexpr int indentLetters = 3; // a check of an AND or OR group stands this many letters in
constexpr int stepRoom = 6;      // pixels at 100%: around the steps in their frame, and between steps and buttons

// A line of an inspection block that an AND or OR group indents: a check, or a SHOW that reads the same reply.
bool isCheck(Command command)
{
    return command == Command::Accept || command == Command::Reject || command == Command::Show;
}

QToolButton* lineButton(const QString& text, const QString& tip, const QString& name)
{
    QToolButton* button = squareButton(text, tip);
    button->setObjectName(name);
    return button;
}

} // namespace

ConversationEditor::ConversationEditor(QWidget* parent)
    : QWidget(parent)
    , m_scroll(new QScrollArea)
    , m_lines(nullptr)
{
    // The steps stand in a scrolling area without a frame of its own: the conversation's frame is around it.
    auto* whole = new QVBoxLayout(this);
    whole->setContentsMargins(0, 0, 0, 0);
    whole->addWidget(m_scroll);
    auto* inside = new QWidget;
    m_lines = new QVBoxLayout(inside);
    m_lines->setSizeConstraint(QLayout::SetMinAndMaxSize);
    m_scroll->setObjectName(QStringLiteral("steps-area"));
    m_scroll->setFrameShape(QFrame::NoFrame);
    m_scroll->setWidgetResizable(true);
    m_scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_scroll->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    m_scroll->setWidget(inside);
    m_scroll->setBackgroundRole(QPalette::NoRole);
    m_scroll->viewport()->setAutoFillBackground(false);
    inside->setAutoFillBackground(false);
    // The steps stand off the conversation's frame, 6 pixels apart (the owner, 2 December 2026).
    whenScaled(this, [this] {
        const int room = scaledSize(stepRoom);
        // The frame around it gives the room at its edges; the steps stand 6 apart.
        m_lines->setContentsMargins(0, 0, 0, 0);
        m_lines->setSpacing(room);
        fitHeight();
    });
    setSteps({});
}

void ConversationEditor::setSteps(const QList<FingerprintStep>& steps)
{
    m_steps = steps;
    buildSteps();
}

QList<FingerprintStep> ConversationEditor::steps() const
{
    return m_steps;
}

void ConversationEditor::buildSteps(int focusLine)
{
    // The rows go once the click that rebuilds them is done: the button or box clicked is one of them.
    while (QLayoutItem* item = m_lines->takeAt(0)) {
        if (QWidget* line = item->widget()) {
            line->hide();
            line->deleteLater();
        }
        delete item;
    }
    m_stepFields.clear();
    const int indent = fontMetrics().averageCharWidth() * indentLetters;
    bool grouped = false; // after an AND or OR line, until the next SEND or GET
    // No steps: one empty step to start from, "Choose…" in grey in its command box, its field and buttons greyed
    // until a command is picked (the owner, Q101, 3 December 2026).
    const bool blank = m_steps.isEmpty();
    for (int at = 0; at < std::max<qsizetype>(m_steps.size(), 1); ++at) {
        const FingerprintStep step = blank ? FingerprintStep{} : m_steps.at(at);
        grouped = (grouped && isCheck(step.command)) || step.command == Command::And || step.command == Command::Or
                  || (grouped && step.command == Command::Wait);
        auto* line = new QWidget;
        auto* row = new QHBoxLayout(line);
        row->setSpacing(scaledSize(stepRoom));
        row->setContentsMargins(grouped && isCheck(step.command) ? indent : 0, 0, 0, 0);
        auto* command = new QComboBox;
        command->setObjectName(QStringLiteral("command-%1").arg(at));
        for (const Command each : commands) {
            command->addItem(commandWord(each), static_cast<int>(each));
        }
        command->setPlaceholderText(tr("Choose…"));
        command->setCurrentIndex(blank ? -1 : command->findData(static_cast<int>(step.command)));
        connect(command, &QComboBox::activated, this, [this, at, command] {
            const auto chosen = static_cast<Command>(command->currentData().toInt());
            if (m_steps.isEmpty()) {
                m_steps = {{.command = chosen, .text = {}}};
                buildSteps(0);
                return;
            }
            setCommand(at, chosen);
        });
        row->addWidget(command);
        QWidget* field = nullptr;
        if (step.command == Command::Wait) {
            auto* seconds = new QSpinBox;
            seconds->setRange(1, longestWait);
            seconds->setSuffix(tr(" s"));
            seconds->setValue(std::clamp(step.text.toInt(), 1, longestWait));
            m_steps[at].text = QString::number(seconds->value());
            connect(seconds, &QSpinBox::valueChanged, this, [this, at](int value) {
                m_steps[at].text = QString::number(value);
                emit changed(false);
            });
            field = seconds;
        } else if (blank) {
            auto* text = new QLineEdit;
            text->setEnabled(false);
            field = text;
        } else if (step.command != Command::And && step.command != Command::Or) {
            auto* text = new QLineEdit(step.text);
            text->setPlaceholderText(step.command == Command::Get      ? tr("/page, for example /status.php")
                                     : step.command == Command::Post   ? tr("/page body, for example /sdk <?xml …")
                                     : step.command == Command::Accept ? tr("text the reply must contain")
                                     : step.command == Command::Reject ? tr("text the reply must not contain")
                                     : step.command == Command::Show   ? tr("the text right before the value")
                                                                       : tr("the line to send"));
            connect(text, &QLineEdit::textEdited, this, [this, at](const QString& value) {
                m_steps[at].text = value;
                emit changed(false);
            });
            field = text;
        }
        if (field != nullptr) {
            field->setObjectName(QStringLiteral("text-%1").arg(at));
            row->addWidget(field, 1);
        } else {
            row->addStretch(1);
        }
        QToolButton* up = lineButton(QStringLiteral("↑"), tr("Move up"), QStringLiteral("up-%1").arg(at));
        QToolButton* down = lineButton(QStringLiteral("↓"), tr("Move down"), QStringLiteral("down-%1").arg(at));
        QToolButton* add = lineButton(QStringLiteral("+"), tr("A new step below this one"), QStringLiteral("add-%1").arg(at));
        QToolButton* remove = lineButton(QStringLiteral("×"), tr("Remove this step"), QStringLiteral("remove-%1").arg(at));
        up->setEnabled(at > 0);
        // The last step removed gives the empty "Choose…" step back; only that one has nothing to remove (the owner,
        // 3 December 2026).
        remove->setEnabled(!blank);
        down->setEnabled(at + 1 < m_steps.size());
        // The empty step: nothing to move or add after until it has a command.
        add->setEnabled(!blank);
        connect(up, &QToolButton::clicked, this, [this, at] { moveStep(at, -1); });
        connect(down, &QToolButton::clicked, this, [this, at] { moveStep(at, 1); });
        connect(add, &QToolButton::clicked, this, [this, at] { addStep(at); });
        connect(remove, &QToolButton::clicked, this, [this, at] { removeStep(at); });
        m_stepFields.append(command);
        if (field != nullptr) {
            m_stepFields.append(field);
        }
        for (QToolButton* button : {up, down, add, remove}) {
            row->addWidget(button);
            m_stepFields.append(button);
        }
        // The fields as high as the buttons beside them: a row is never pressed flatter (the owner, 3 December 2026).
        const int height = up->sizeHint().height();
        m_rowHeight = height;
        command->setFixedHeight(height);
        if (field != nullptr) {
            field->setFixedHeight(height);
        }
        m_lines->addWidget(line);
        // Shown now, not later from Qt's queue: the window measures its height with the new step in it.
        line->show();
        if (at == focusLine) {
            QWidget* focused = field != nullptr ? field : command;
            focused->setFocus();
            // Scrolled into view once the area knows the new step's place.
            QTimer::singleShot(0, focused, [this, focused] { m_scroll->ensureWidgetVisible(focused); });
        }
    }
    fitHeight();
    emit changed(true);
}

void ConversationEditor::fitHeight()
{
    constexpr int mostShown = 8;
    const int shown = std::clamp(static_cast<int>(m_steps.size()), 1, mostShown);
    const int height = m_rowHeight > 0 ? shown * m_rowHeight + (shown - 1) * m_lines->spacing() : 0;
    if (height > 0) {
        m_scroll->setFixedHeight(height);
    }
    // The layouts around it forget the height they knew, so the window measures the new one at once.
    layout()->invalidate();
    updateGeometry();
    if (QWidget* frame = parentWidget(); frame != nullptr && frame->layout() != nullptr) {
        frame->layout()->invalidate();
        frame->updateGeometry();
    }
    // Never narrower than its steps: the scroll bar, when there, takes its width from the fields, not from the buttons.
    const bool scrolls = m_steps.size() > mostShown;
    m_scroll->setMinimumWidth(m_scroll->widget()->minimumSizeHint().width()
                              + (scrolls ? m_scroll->verticalScrollBar()->sizeHint().width() : 0));
}

void ConversationEditor::addStep(int after)
{
    // A new step checks the reply, the most common next step.
    m_steps.insert(after + 1, {.command = Command::Accept, .text = {}});
    buildSteps(after + 1);
}

void ConversationEditor::removeStep(int at)
{
    m_steps.removeAt(at);
    buildSteps(m_steps.isEmpty() ? -1 : std::min(at, static_cast<int>(m_steps.size()) - 1));
}

void ConversationEditor::moveStep(int at, int by)
{
    m_steps.move(at, at + by);
    buildSteps(at + by);
}

void ConversationEditor::setCommand(int at, Command command)
{
    FingerprintStep& step = m_steps[at];
    if (step.command == command) {
        return;
    }
    // A WAIT's number is no text to send or look for, and AND and OR have none.
    if (step.command == Command::Wait || command == Command::And || command == Command::Or) {
        step.text.clear();
    }
    step.command = command;
    buildSteps(at);
}

} // namespace chrono_ip_scanner
