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

#include "settings/service_editor.h"

#include "port_list.h"
#include "service_type.h"

#include <QComboBox>
#include <QFormLayout>
#include <QFrame>
#include <QPushButton>
#include <QGridLayout>
#include <QLabel>
#include <QLineEdit>
#include <QTimer>
#include <QToolButton>
#include <QVBoxLayout>

// --- Version ------------------------------------------------------------
// service_editor.cpp 1.2.75

// --- Version history ----------------------------------------------------
// v1.2.75: "Fingerprint >>>" and "<<<"; the window grows only by what the conversation needs beside the profiles
// v1.2.74: Only UDP lines: "Fingerprint" greyed, "A conversation requires TCP" beside it, the steps kept
// v1.2.73: A fingerprint is a service with a conversation (D-016): "Fingerprint >>" below the ports opens it in a
//          frame; Service type lists the types only
// v1.1.65: Group, Name, Service type, Ports; a type fills its default ports; the tab order; the port lines shared
// v1.1.61: Service type lists the fingerprints after the types
// v1.0.48: No red line for an empty Ports field: the window's OK waits
// v1.0.35: Initial release

namespace chrono_ip_scanner {

namespace {

bool noPorts(const QList<PortLine>& lines)
{
    return std::all_of(lines.cbegin(), lines.cend(), [](const PortLine& line) { return line.ports.trimmed().isEmpty(); });
}

} // namespace

ServiceEditor::ServiceEditor(QWidget* parent)
    : QWidget(parent)
    , m_name(new QLineEdit)
    , m_group(new QComboBox)
    , m_type(new QComboBox)
    , m_ports(new PortLinesEditor)
    , m_problem(new QLabel)
    , m_fold(new QPushButton)
    , m_steps(new QLabel)
    , m_frame(new QFrame)
    , m_conversation(new ConversationEditor)
{
    m_name->setObjectName(QStringLiteral("name"));
    m_group->setObjectName(QStringLiteral("group"));
    m_type->setObjectName(QStringLiteral("type"));
    m_problem->setObjectName(QStringLiteral("problem"));
    m_type->setToolTip(tr("How the service is asked, on whatever port: Generic only checks whether something "
                          "answers"));
    m_problem->setWordWrap(true);
    QPalette red = m_problem->palette();
    red.setColor(QPalette::WindowText, QColor(0xd3, 0x2f, 0x2f));
    m_problem->setPalette(red);

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    auto* form = new QFormLayout;
    form->setContentsMargins(0, 0, 0, 0);
    layout->addLayout(form);
    // Top to bottom as Tab goes (the owner, 2 December 2026): the type before the ports it fills.
    form->addRow(tr("Group:"), m_group);
    form->addRow(tr("Name:"), m_name);
    form->addRow(tr("Service type:"), m_type);
    form->addRow(tr("Ports:"), m_ports);
    form->addRow(QString(), m_problem);
    // The conversation (the owner, 3 December 2026, Q87-Q92): out of the way behind a button of its own line, "3
    // steps" beside it when there is one; opened, in a frame right below the button, which stays where it is.
    m_fold->setObjectName(QStringLiteral("fingerprint"));
    m_steps->setObjectName(QStringLiteral("steps"));
    m_steps->setForegroundRole(QPalette::PlaceholderText);
    m_frame->setObjectName(QStringLiteral("conversation"));
    m_frame->setFrameShape(QFrame::StyledPanel);
    auto* explanation = new QLabel(
        tr("The conversation with the port, from top to bottom; every step must succeed. ACCEPT and REJECT check the "
           "last reply, all of them unless an OR line comes first; SEND and GET start a new reply. When it succeeds, the "
           "service's name shows after its port."));
    explanation->setWordWrap(true);
    auto* inside = new QVBoxLayout(m_frame);
    inside->addWidget(explanation);
    inside->addWidget(m_conversation);
    auto* foldLine = new QHBoxLayout;
    foldLine->setContentsMargins(0, 0, 0, 0);
    foldLine->addWidget(m_fold);
    foldLine->addWidget(m_steps);
    foldLine->addStretch(1);
    layout->addSpacing(fontMetrics().height() / 2);
    layout->addLayout(foldLine);
    layout->addWidget(m_frame);
    connect(m_fold, &QPushButton::clicked, this, [this] { showConversation(m_frame->isHidden()); });
    connect(m_conversation, &ConversationEditor::changed, this, [this](bool rebuilt) {
        m_service.steps = m_conversation->steps();
        showSteps();
        if (rebuilt) {
            orderTabs();
        }
        changed();
    });
    showConversation(false);

    connect(m_name, &QLineEdit::textEdited, this, [this](const QString& text) {
        m_service.name = text;
        changed();
    });
    connect(m_group, &QComboBox::activated, this, [this] {
        m_service.group = m_group->currentData().toString();
        changed();
    });
    connect(m_type, &QComboBox::activated, this, [this] {
        m_typeChosen = true;
        setType(m_type->currentData().toString());
        changed();
    });
    connect(m_ports, &PortLinesEditor::portsTyped, this, [this](int line) {
        takeLines();
        if (line == 0) {
            portsTyped();
        }
        changed();
    });
    connect(m_ports, &PortLinesEditor::protocolPicked, this, [this](int line) {
        takeLines();
        m_protocolChosen = m_protocolChosen || line == 0;
        changed();
    });
    connect(m_ports, &PortLinesEditor::linesChanged, this, [this] {
        takeLines();
        orderTabs();
        changed();
    });
}

void ServiceEditor::takeLines()
{
    m_service.lines = m_ports->lines();
    followProtocols();
}

void ServiceEditor::followProtocols()
{
    // A line turned to UDP or back to TCP, by the person or by a type, greys or frees the conversation's button.
    if (m_fold->isEnabled() != onTcp()) {
        showConversation(m_frame->isVisible());
    }
}

void ServiceEditor::setTabAfter(QWidget* next)
{
    m_after = next;
    orderTabs();
}

void ServiceEditor::orderTabs()
{
    // The lines are made anew after + and ×, which puts them last for Tab: Group, Name, Service type, each line's
    // ports, protocol and button, then what follows the editor.
    QList<QWidget*> order{m_group, m_name, m_type};
    order += m_ports->fields();
    order.append(m_fold);
    if (!m_frame->isHidden()) {
        order += m_conversation->fields();
    }
    if (m_after != nullptr) {
        order.append(m_after);
    }
    for (int at = 1; at < order.size(); ++at) {
        setTabOrder(order.at(at - 1), order.at(at));
    }
}

void ServiceEditor::fillGroups(const ServiceList& list)
{
    m_group->clear();
    m_group->addItem(tr("(No group)"), QString());
    for (const ServiceGroupEntry& group : list.sortedGroups()) {
        m_group->addItem(group.name, group.key);
    }
}

void ServiceEditor::fillTypes()
{
    m_type->clear();
    m_defaultPorts.clear();
    for (const ServiceType& type : serviceTypes()) {
        m_type->addItem(type.name, type.key);
        if (type.port != 0) {
            m_defaultPorts.insert(type.key, {{.ports = QString::number(type.port), .protocol = type.protocol}});
        }
    }
}

void ServiceEditor::foldConversation()
{
    showConversation(false);
}

bool ServiceEditor::onTcp() const
{
    // No lines yet counts as TCP: a new service starts on TCP.
    return m_service.lines.isEmpty()
           || std::any_of(m_service.lines.cbegin(), m_service.lines.cend(),
                          [](const PortLine& line) { return line.protocol != ServiceProtocol::Udp; });
}

void ServiceEditor::showConversation(bool open)
{
    // Only UDP lines: no conversation; the button greyed, why beside it, the steps kept (the owner, 3 December 2026).
    const bool tcp = onTcp();
    open = open && tcp;
    const bool was = m_frame->isVisible();
    QWidget* top = window();
    const int before = top->height();
    m_frame->setVisible(open);
    m_fold->setEnabled(tcp);
    m_fold->setText(!tcp ? tr("Fingerprint") : open ? tr("Fingerprint <<<") : tr("Fingerprint >>>"));
    showSteps();
    orderTabs();
    // The window grows only by what the conversation needs beyond the room beside the profiles, and gives that back.
    if (top != this && top->isVisible() && open != was) {
        if (open) {
            top->layout()->activate();
            const int needed = top->layout()->totalHeightForWidth(top->width());
            // Qt may already have grown the window for the frame: all of it, measured from before, is given back.
            top->resize(top->width(), std::max(top->height(), needed > 0 ? needed : top->sizeHint().height()));
            m_grown = std::max(0, top->height() - before);
        } else {
            // Qt's layout keeps the window at least as high as its content needs.
            top->resize(top->width(), top->height() - m_grown);
            m_grown = 0;
        }
    }
}

void ServiceEditor::showSteps()
{
    if (!onTcp()) {
        m_steps->setText(tr("A conversation requires TCP"));
        return;
    }
    const qsizetype count = m_service.steps.size();
    m_steps->setText(count == 0 ? QString() : count == 1 ? tr("1 step") : tr("%1 steps").arg(count));
}

void ServiceEditor::showService(const ServiceEntry& service, const ServiceList& list)
{
    m_service = service;
    m_filled.clear();
    if (m_service.lines.isEmpty()) {
        m_service.lines.append({.ports = {}, .protocol = ServiceProtocol::Tcp});
    }
    m_typeChosen = m_service.type != QLatin1String("generic");
    m_protocolChosen = !m_service.lines.first().ports.isEmpty();
    fillGroups(list);
    fillTypes();
    m_group->setCurrentIndex(std::max(m_group->findData(m_service.group), 0));
    m_name->setText(m_service.name);
    m_type->setCurrentIndex(std::max(m_type->findData(serviceType(m_service.type).key), 0));
    // Closed at first, also with a conversation: "3 steps" beside the button says it is there.
    m_conversation->setSteps(m_service.steps);
    showSteps();
    showConversation(false);
    setEnabled(true);
    buildLines();
    showProblem();
}

void ServiceEditor::showNothing(const ServiceList& list)
{
    m_service = {};
    m_filled.clear();
    fillGroups(list);
    fillTypes();
    m_conversation->setSteps({});
    showSteps();
    showConversation(false);
    m_name->clear();
    m_type->setCurrentIndex(0);
    m_service.lines = {{.ports = {}, .protocol = ServiceProtocol::Tcp}};
    buildLines();
    m_problem->clear();
    m_problem->hide();
    setEnabled(false);
}

void ServiceEditor::focusName()
{
    m_name->setFocus();
}

void ServiceEditor::changed()
{
    showProblem();
    emit edited();
}

void ServiceEditor::showProblem()
{
    // A service just begun shows no problem until something is typed in it.
    const bool begun = !m_service.name.trimmed().isEmpty()
                       || std::any_of(m_service.lines.cbegin(), m_service.lines.cend(),
                                      [](const PortLine& line) { return !line.ports.trimmed().isEmpty(); });
    // An empty Ports field needs no words: OK of the service's window stays greyed until ports are typed (the owner,
    // 2 December 2026). A wrong port still says what is wrong, on whichever line it is.
    QString problem;
    if (begun && m_service.name.trimmed().isEmpty()) {
        problem = m_service.problem();
    }
    for (const PortLine& line : m_service.lines) {
        if (!begun || !problem.isEmpty() || line.ports.trimmed().isEmpty()) {
            continue;
        }
        if (const PortList list = readPortList(line.ports); !list.isValid()) {
            problem = list.error;
        }
    }
    // A conversation that cannot be held says why, as a wrong port does.
    if (problem.isEmpty() && !m_service.steps.isEmpty()) {
        problem = m_service.conversation().problem();
    }
    m_problem->setText(problem);
    m_problem->setVisible(!problem.isEmpty());
}

void ServiceEditor::setType(const QString& key)
{
    m_service.type = key;
    m_type->setCurrentIndex(std::max(m_type->findData(key), 0));
    // The type's default ports, while the person has typed none: what the program filled in may be replaced, what
    // the person typed never (the owner, 2 December 2026).
    const QList<PortLine> defaults = m_defaultPorts.value(key);
    if (!defaults.isEmpty() && (noPorts(m_service.lines) || m_service.lines == m_filled)) {
        m_service.lines = defaults;
        // A protocol the person chose for the first line stays theirs.
        if (m_protocolChosen && !m_ports->lines().isEmpty()) {
            m_service.lines.first().protocol = m_ports->lines().first().protocol;
        }
        m_filled = m_service.lines;
        buildLines();
        return;
    }
    // A type without default ports takes back what the program filled in for the type before.
    if (defaults.isEmpty() && !m_filled.isEmpty() && m_service.lines == m_filled) {
        m_service.lines = {PortLine{}};
        m_filled.clear();
        buildLines();
    }
    const ServiceType& type = serviceType(key);
    // A type comes with its usual protocol, unless the person chose the protocol.
    if (type.port != 0 && !m_protocolChosen && !m_service.lines.isEmpty()) {
        m_service.lines.first().protocol = type.protocol;
        m_ports->setProtocol(0, type.protocol);
        followProtocols();
    }
}

void ServiceEditor::portsTyped()
{
    if (m_typeChosen || m_service.lines.isEmpty()) {
        return;
    }
    // The first port typed proposes its type: 25 gives SMTP; another port gives Generic again.
    const PortList list = readPortList(m_service.lines.first().ports);
    const quint16 first = list.isValid() ? list.ranges.first().first : 0;
    const QString proposed = typeForPort(first).key;
    if (proposed != m_service.type) {
        m_service.type = proposed;
        m_type->setCurrentIndex(std::max(m_type->findData(proposed), 0));
        const ServiceType& type = serviceType(proposed);
        if (!m_protocolChosen && type.port != 0 && m_service.lines.first().protocol != type.protocol) {
            m_service.lines.first().protocol = type.protocol;
            // Only the protocol changes: the field being typed in keeps the cursor.
            m_ports->setProtocol(0, type.protocol);
            followProtocols();
        }
    }
}

void ServiceEditor::buildLines(int focusLine)
{
    m_ports->setLines(m_service.lines, focusLine);
    followProtocols();
    orderTabs();
}

} // namespace chrono_ip_scanner
