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

#include "settings/fingerprint_window.h"
#include "window_spacing.h"

#include "port_list.h"
#include "service_type.h"
#include "settings/program_scale.h"

#include <QComboBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QScrollArea>
#include <QSpinBox>
#include <QToolButton>
#include <QVBoxLayout>

#include <algorithm>

// --- Version ------------------------------------------------------------
// fingerprint_window.cpp 1.1.69

// --- Version history ----------------------------------------------------
// v1.1.69: Service type: the language the conversation speaks
// v1.1.66: The spacing standard; steps off their frame, 6 apart; keeps its size and place (from its section)
// v1.1.65: Default ports (as a service's lines); square buttons; Tab from the name through ports and steps
// v1.1.61: Initial release

namespace chrono_ip_scanner {

namespace {

using Command = FingerprintStep::Command;

constexpr Command commands[] = {Command::Send, Command::Get, Command::Accept, Command::Reject,
                                Command::And,  Command::Or,  Command::Wait};
constexpr int indentLetters = 3; // a check of an AND or OR group stands this many letters in
constexpr int stepRoom = 6;      // pixels at 100%: around the steps in their frame, and between steps and buttons

bool isCheck(Command command)
{
    return command == Command::Accept || command == Command::Reject;
}

QToolButton* lineButton(const QString& text, const QString& tip, const QString& name)
{
    QToolButton* button = squareButton(text, tip);
    button->setObjectName(name);
    return button;
}

} // namespace

FingerprintWindow::FingerprintWindow(const Fingerprint& fingerprint, const QStringList& takenNames, QWidget* parent)
    : QDialog(parent)
    , m_fingerprint(fingerprint)
    , m_taken(takenNames)
    , m_name(new QLineEdit)
    , m_type(new QComboBox)
    , m_ports(new PortLinesEditor)
    , m_steps(new QWidget)
    , m_lines(new QVBoxLayout(m_steps))
{
    setWindowTitle(fingerprint.key.isEmpty() ? tr("New fingerprint") : tr("Edit fingerprint"));
    if (m_fingerprint.steps.isEmpty()) {
        m_fingerprint.steps = {{.command = Command::Accept, .text = {}}};
    }
    m_name->setObjectName(QStringLiteral("name"));
    m_name->setText(m_fingerprint.name);
    connect(m_name, &QLineEdit::textEdited, this, [this](const QString& text) { m_fingerprint.name = text; });
    // The ports a service of this fingerprint starts with (the owner, 2 December 2026).
    // The language the conversation speaks: SMTP for a mail server, HTTPS for a web page (the owner).
    m_type->setObjectName(QStringLiteral("type"));
    for (const ServiceType& type : serviceTypes()) {
        m_type->addItem(type.name, type.key);
    }
    m_type->setCurrentIndex(std::max(m_type->findData(serviceType(m_fingerprint.type).key), 0));
    connect(m_type, &QComboBox::activated, this, [this] { m_fingerprint.type = m_type->currentData().toString(); });
    m_ports->setLines(m_fingerprint.ports);
    const auto takePorts = [this] { m_fingerprint.ports = m_ports->lines(); };
    connect(m_ports, &PortLinesEditor::portsTyped, this, takePorts);
    connect(m_ports, &PortLinesEditor::protocolPicked, this, takePorts);
    connect(m_ports, &PortLinesEditor::linesChanged, this, [this, takePorts] {
        takePorts();
        orderTabs();
    });
    auto* form = new QFormLayout;
    form->addRow(tr("Name:"), m_name);
    form->addRow(tr("Service type:"), m_type);
    form->addRow(tr("Default ports:"), m_ports);
    auto* explanation = new QLabel(
        tr("The conversation with the port, from top to bottom; every step must succeed. ACCEPT and REJECT check the "
           "last reply, all of them unless an OR line comes first; SEND and GET start a new reply."));
    explanation->setWordWrap(true);
    // The steps stand off the conversation's frame, 6 pixels apart (the owner, 2 December 2026).
    whenScaled(m_steps, [this] {
        const int room = scaledSize(stepRoom);
        m_lines->setContentsMargins(room, room, room, room);
        m_lines->setSpacing(room);
    });
    auto* area = new QScrollArea;
    area->setWidgetResizable(true);
    area->setWidget(m_steps);
    area->setMinimumHeight(fontMetrics().height() * 12);
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    m_buttons = buttons;
    auto* layout = new QVBoxLayout(this);
    layout->addLayout(form);
    layout->addWidget(new QLabel(tr("Conversation:")));
    layout->addWidget(explanation);
    layout->addWidget(area, 1);
    layout->addWidget(buttons);
    // 12 pixels around, 24 above the buttons (APPLICATION-REQUIREMENTS.md, section 2.5).
    applySpacingStandard(layout);
    connect(buttons, &QDialogButtonBox::accepted, this, &FingerprintWindow::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    resize(fontMetrics().averageCharWidth() * 80, sizeHint().height());
    buildSteps();
    m_name->setFocus();
}

Fingerprint FingerprintWindow::fingerprint() const
{
    Fingerprint fingerprint = m_fingerprint;
    fingerprint.name = fingerprint.name.trimmed();
    // An empty line of ports is no default port.
    fingerprint.ports.removeIf([](const PortLine& line) { return line.ports.trimmed().isEmpty(); });
    for (PortLine& line : fingerprint.ports) {
        line.ports = line.ports.trimmed();
    }
    return fingerprint;
}

void FingerprintWindow::orderTabs()
{
    // The steps and the lines of ports are made anew after a change, which puts them last for Tab: the name, the
    // service type, the default ports, the steps from top to bottom, then OK and Cancel.
    QList<QWidget*> order{m_name, m_type};
    order += m_ports->fields();
    order += m_stepFields;
    if (m_buttons != nullptr) {
        for (QAbstractButton* each : m_buttons->buttons()) {
            order.append(each);
        }
    }
    for (int at = 1; at < order.size(); ++at) {
        setTabOrder(order.at(at - 1), order.at(at));
    }
}

void FingerprintWindow::accept()
{
    const Fingerprint shown = fingerprint();
    QString problem = shown.problem();
    for (const PortLine& line : shown.ports) {
        if (const PortList list = readPortList(line.ports); problem.isEmpty() && !list.isValid()) {
            problem = tr("Default ports: %1").arg(list.error);
        }
    }
    if (problem.isEmpty() && std::any_of(m_taken.cbegin(), m_taken.cend(), [&shown](const QString& name) {
            return name.compare(shown.name, Qt::CaseInsensitive) == 0;
        })) {
        problem = tr("Another fingerprint is called \"%1\" already.").arg(shown.name);
    }
    if (!problem.isEmpty()) {
        QMessageBox::warning(this, windowTitle(), problem);
        return;
    }
    QDialog::accept();
}

void FingerprintWindow::buildSteps(int focusLine)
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
    for (int at = 0; at < m_fingerprint.steps.size(); ++at) {
        const FingerprintStep& step = m_fingerprint.steps.at(at);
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
        command->setCurrentIndex(command->findData(static_cast<int>(step.command)));
        connect(command, &QComboBox::activated, this, [this, at, command] {
            setCommand(at, static_cast<Command>(command->currentData().toInt()));
        });
        row->addWidget(command);
        QWidget* field = nullptr;
        if (step.command == Command::Wait) {
            auto* seconds = new QSpinBox;
            seconds->setRange(1, longestWait);
            seconds->setSuffix(tr(" s"));
            seconds->setValue(std::clamp(step.text.toInt(), 1, longestWait));
            m_fingerprint.steps[at].text = QString::number(seconds->value());
            connect(seconds, &QSpinBox::valueChanged, this,
                    [this, at](int value) { m_fingerprint.steps[at].text = QString::number(value); });
            field = seconds;
        } else if (step.command != Command::And && step.command != Command::Or) {
            auto* text = new QLineEdit(step.text);
            text->setPlaceholderText(step.command == Command::Get      ? tr("/page, for example /status.php")
                                     : step.command == Command::Accept ? tr("text the reply must contain")
                                     : step.command == Command::Reject ? tr("text the reply must not contain")
                                                                       : tr("the line to send"));
            connect(text, &QLineEdit::textEdited, this, [this, at](const QString& value) { m_fingerprint.steps[at].text = value; });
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
        down->setEnabled(at + 1 < m_fingerprint.steps.size());
        remove->setEnabled(m_fingerprint.steps.size() > 1);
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
        m_lines->addWidget(line);
        if (at == focusLine) {
            (field != nullptr ? field : command)->setFocus();
        }
    }
    m_lines->addStretch(1);
    orderTabs();
}

void FingerprintWindow::addStep(int after)
{
    // A new step checks the reply, the most common next step.
    m_fingerprint.steps.insert(after + 1, {.command = Command::Accept, .text = {}});
    buildSteps(after + 1);
}

void FingerprintWindow::removeStep(int at)
{
    m_fingerprint.steps.removeAt(at);
    buildSteps(std::min(at, static_cast<int>(m_fingerprint.steps.size()) - 1));
}

void FingerprintWindow::moveStep(int at, int by)
{
    m_fingerprint.steps.move(at, at + by);
    buildSteps(at + by);
}

void FingerprintWindow::setCommand(int at, Command command)
{
    FingerprintStep& step = m_fingerprint.steps[at];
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
