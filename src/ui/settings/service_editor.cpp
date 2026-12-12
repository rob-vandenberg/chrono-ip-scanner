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

#include "fingerprint.h"
#include "port_list.h"
#include "service_list.h"
#include "service_type.h"
#include "settings/program_scale.h"
#include "settings/theme.h"

#include <QCheckBox>
#include <QComboBox>
#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QPushButton>
#include <QResizeEvent>
#include <QScreen>
#include <QGridLayout>
#include <QLabel>
#include <QLineEdit>
#include <QTimer>
#include <QToolButton>
#include <QVBoxLayout>

// --- Version ------------------------------------------------------------
// service_editor.cpp 1.5.131

// --- Version history ----------------------------------------------------
// v1.5.131: The red of a problem is the theme file's danger colour (changelist CO)
// v1.3.114: "Application:" below Ports (the owner's mockup, changelist BZ)
// v1.3.111: The service types by typeName, in the language in use (changelist BW)
// v1.3.109: Every shown text translatable, in one sentence with %1 where it was joined, counts with %n (changelist BT)
// v1.2.85: The conversation's message below its frame, shown exactly while no step is ACCEPT or REJECT (Q101);
//          every inner layout measured before the height is set
// v1.2.84: The height is read before the smallest height grows: a window without spare room grows one row, not two
// v1.2.81: [+] and [×] make the open window a row taller or shorter; the spare room below the frame is kept
// v1.2.80: The Fingerprint checkbox shows and switches the conversation, in place of the button
// v1.2.79: 640 wide: the fields take the extra width, the profiles keep theirs; the Fingerprint button 4 lower
// v1.2.78: The frame keeps its content's height; more room goes below it
// v1.2.77: Opens with the conversation; the window's height measured for its width; the steps stay at the top
// v1.2.76: The owner's layout: the window's part beside the fields; the Fingerprint line and the conversation below over the full width, the conversation the one part that grows; closed, the window's height is its content's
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
    , m_application(new QComboBox)
    , m_problem(new QLabel)
    , m_stepsProblem(new QLabel(this))
    , m_fold(new QCheckBox(tr("Fingerprint")))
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
    // The theme file's red, the same in both themes (application-requirements.md, section 9.2 item 4).
    red.setColor(QPalette::WindowText, themeColour(ThemeColour::Danger));
    m_problem->setPalette(red);
    // The conversation's message: red, a size smaller, one line in the room below the frame (the owner's mockup).
    m_stepsProblem->setObjectName(QStringLiteral("conversation-problem"));
    m_stepsProblem->setPalette(red);
    m_stepsProblem->hide();

    // The owner's layout (3 December 2026): the fields, with what the window puts beside them (setBeside); below them
    // over the whole width the Fingerprint line and the conversation, the one part that grows in height.
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    m_top = new QHBoxLayout;
    auto* form = new QFormLayout;
    form->setContentsMargins(0, 0, 0, 0);
    m_top->addLayout(form, 1);
    layout->addLayout(m_top);
    // Top to bottom as Tab goes (the owner, 2 December 2026): the type before the ports it fills.
    form->addRow(tr("Group:"), m_group);
    form->addRow(tr("Name:"), m_name);
    form->addRow(tr("Service type:"), m_type);
    form->addRow(tr("Ports:"), m_ports);
    // The app link a double-click on this service opens (the owner's mockup, topic Q195).
    m_application->setObjectName(QStringLiteral("application"));
    form->addRow(tr("Application:"), m_application);
    form->addRow(QString(), m_problem);
    // The conversation (the owner, 3 December 2026, Q87-Q92): out of the way behind a button of its own line, "3
    // steps" beside it when there is one; opened, in a frame right below the button, which stays where it is.
    m_fold->setObjectName(QStringLiteral("fingerprint"));
    m_fold->setToolTip(tr("Run this conversation in a scan"));
    m_steps->setObjectName(QStringLiteral("steps"));
    m_steps->setForegroundRole(QPalette::PlaceholderText);
    m_frame->setObjectName(QStringLiteral("conversation"));
    m_frame->installEventFilter(this);
    m_frame->setFrameShape(QFrame::StyledPanel);
    auto* explanation = new QLabel(
        tr("The conversation with the port, from top to bottom; every step must succeed. ACCEPT and REJECT check the "
           "last reply, all of them unless an OR line comes first; SEND and GET start a new reply. When it succeeds, the "
           "service's name shows after its port."));
    explanation->setWordWrap(true);
    auto* inside = new QVBoxLayout(m_frame);
    inside->addWidget(explanation);
    inside->addWidget(m_conversation);
    m_conversation->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    auto* foldLine = new QHBoxLayout;
    foldLine->setContentsMargins(0, 0, 0, 0);
    foldLine->addWidget(m_fold);
    foldLine->addWidget(m_steps);
    foldLine->addStretch(1);
    // The button 4 lower than the parts' 12 apart, the frame where it was: 16 above the button, 8 below it (the owner).
    auto* aboveFold = new QSpacerItem(0, 0, QSizePolicy::Minimum, QSizePolicy::Fixed);
    auto* belowFold = new QSpacerItem(0, 0, QSizePolicy::Minimum, QSizePolicy::Fixed);
    layout->addItem(aboveFold);
    layout->addLayout(foldLine);
    layout->addItem(belowFold);
    layout->addWidget(m_frame);
    // The frame keeps its content's height; more room goes below it, above OK and Cancel (the owner, 3 December 2026).
    layout->addStretch(1);
    // The spacing standard (APPLICATION-REQUIREMENTS.md, section 2.5): 12 inside the frame, 18 between the columns, 6
    // between rows that belong together; around the Fingerprint line 16 and 8 (the owner); all scaled.
    whenScaled(this, [this, layout, form, inside, aboveFold, belowFold, foldLine] {
        layout->setSpacing(0);
        foldLine->setSpacing(scaledSize(12));
        aboveFold->changeSize(0, scaledSize(16), QSizePolicy::Minimum, QSizePolicy::Fixed);
        belowFold->changeSize(0, scaledSize(8), QSizePolicy::Minimum, QSizePolicy::Fixed);
        layout->invalidate();
        m_top->setSpacing(scaledSize(18));
        form->setVerticalSpacing(scaledSize(6));
        inside->setContentsMargins(scaledSize(12), scaledSize(12), scaledSize(12), scaledSize(12));
        inside->setSpacing(scaledSize(12));
        QFont smaller = font();
        if (smaller.pointSizeF() > 0) {
            smaller.setPointSizeF(smaller.pointSizeF() * 0.85);
        }
        m_stepsProblem->setFont(smaller);
        placeStepsProblem();
    });
    // Ticked: the conversation shows and runs; not ticked: folded away, its steps kept (the owner, Q96).
    connect(m_fold, &QCheckBox::toggled, this, [this](bool on) {
        m_service.fingerprintOn = on;
        showConversation(on);
        changed();
    });
    connect(m_conversation, &ConversationEditor::changed, this, [this](bool rebuilt) {
        m_service.steps = m_conversation->steps();
        m_stepsChanged = true;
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
        showConversation(m_fold->isChecked());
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
        m_type->addItem(typeName(type.key), type.key);
        if (type.port != 0) {
            m_defaultPorts.insert(type.key, {{.ports = QString::number(type.port), .protocol = type.protocol}});
        }
    }
}

void ServiceEditor::fitClosedHeight()
{
    // The window's height for its own width, wrapped text counted (Qt's minimum alone leaves it out): closed, exactly
    // that, so it changes only in width; opened, at least that, the conversation taking what is more. Measured again
    // whenever the content or the width changes.
    QWidget* top = window();
    if (top == this) {
        return;
    }
    // Every inner layout measures again: one that kept its last height (a message just gone, a wrapped line) would
    // leave room above OK (the owner's screenshots of 1.2.84).
    for (QLayout* each : findChildren<QLayout*>()) {
        each->invalidate();
    }
    layout()->invalidate();
    updateGeometry();
    QLayout* whole = top->layout();
    if (whole != nullptr) {
        whole->invalidate();
        whole->activate();
    }
    const int forWidth = whole != nullptr ? whole->totalHeightForWidth(top->width()) : -1;
    const int needed = std::max(top->minimumSizeHint().height(), forWidth);
    if (m_frame->isHidden()) {
        top->setMinimumHeight(needed);
        top->setMaximumHeight(needed);
        m_openNeeded = 0;
        m_heldBack = 0;
    } else {
        // Read first: a larger smallest height grows a window that has no spare room at once (the owner's screenshots
        // of 1.2.83), and that growth would be counted twice.
        const int before = top->height();
        top->setMaximumHeight(QWIDGETSIZE_MAX);
        top->setMinimumHeight(needed);
        // Open, a step added or taken away makes the window that much taller or shorter, so the spare room the person
        // left below the frame stays (the owner, 3 December 2026); never past the bottom of the screen's free area.
        // Only a step does that: a width dragged changes the wrapping, not the person's spare room (a reviewer).
        if (m_stepsChanged && m_openNeeded > 0 && needed != m_openNeeded && top->isVisible()) {
            // A height the person dragged to since then is theirs: nothing is held back any more.
            if (before != m_heightSet) {
                m_heldBack = 0;
            }
            int wanted = before + needed - m_openNeeded;
            if (needed > m_openNeeded) {
                if (QScreen* screen = top->screen()) {
                    const int decoration = top->frameGeometry().height() - top->height();
                    const int room = screen->availableGeometry().bottom() + 1 - top->frameGeometry().top() - decoration;
                    const int allowed = std::min(wanted, std::max(room, before));
                    m_heldBack += wanted - allowed;
                    wanted = allowed;
                }
            } else {
                // Taken away: first what the screen held back, so [+] then [×] gives the height the person had.
                const int given = std::min(m_heldBack, m_openNeeded - needed);
                m_heldBack -= given;
                wanted += given;
            }
            m_heightSet = std::max(wanted, needed);
            top->resize(top->width(), m_heightSet);
        }
        m_openNeeded = needed;
    }
    m_stepsChanged = false;
    if (top->height() < needed || (m_frame->isHidden() && top->height() != needed)) {
        top->resize(top->width(), needed);
    }
}

void ServiceEditor::resizeEvent(QResizeEvent* event)
{
    QWidget::resizeEvent(event);
    if (event->size().width() != event->oldSize().width()) {
        QMetaObject::invokeMethod(this, &ServiceEditor::fitClosedHeight, Qt::QueuedConnection);
    }
}

void ServiceEditor::setBeside(QWidget* beside)
{
    // The profiles keep their width and only move right as the window widens; the fields take the rest (the owner).
    m_top->addWidget(beside, 0);
    whenScaled(beside, [beside] { beside->setFixedWidth(scaledSize(222)); });
}

void ServiceEditor::showOwnConversation()
{
    // A service whose conversation is on opens with it showing (the owner, 3 December 2026); on UDP only it stays folded.
    showConversation(m_fold->isChecked());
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
    // Only UDP lines: no conversation; the checkbox greyed with its state kept, why beside it (the owner).
    const bool tcp = onTcp();
    open = open && tcp;
    const bool was = m_frame->isVisible();
    QWidget* top = window();
    m_frame->setVisible(open);
    m_fold->setEnabled(tcp);
    showSteps();
    orderTabs();
    // Closed, the window is as high as its content and changes only in width; opened, the conversation is the one part
    // that grows in height (the owner, 3 December 2026). Opening adds the frame, closing takes it away.
    if (top == this) {
        return;
    }
    // The layouts forget the sizes they knew with or without the frame before the window is measured.
    layout()->invalidate();
    updateGeometry();
    if (QLayout* whole = top->layout()) {
        whole->invalidate();
    }
    if (!open) {
        fitClosedHeight();
        return;
    }
    fitClosedHeight();
    // Opened, the window shows the whole conversation at once, as its content needs.
    if (top->isVisible() && !was) {
        top->resize(top->width(), std::max(top->height(), top->minimumHeight()));
    }
}

void ServiceEditor::showSteps()
{
    if (!onTcp()) {
        m_steps->setText(tr("A conversation requires TCP"));
        return;
    }
    const qsizetype count = m_service.steps.size();
    m_steps->setText(count == 0 ? QString() : tr("%n step(s)", nullptr, static_cast<int>(count)));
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
    {
        // Ticked for a service whose conversation is on and has steps; a plain service starts unticked.
        const QSignalBlocker quiet(m_fold);
        m_fold->setChecked(m_service.converses());
    }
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
    {
        const QSignalBlocker quiet(m_fold);
        m_fold->setChecked(false);
    }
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
    fitClosedHeight();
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
    m_problem->setText(problem);
    m_problem->setVisible(!problem.isEmpty());
    // The conversation's message stands below its frame, a toggle on whether a step is ACCEPT or REJECT (the owner,
    // 3 December 2026).
    m_stepsProblem->setText(conversationProblem());
    placeStepsProblem();
}

QString ServiceEditor::conversationProblem() const
{
    // As the person sees it: the checkbox, which a plain service shows unticked whatever its stored setting.
    if (!m_fold->isChecked() || !onTcp()) {
        return {};
    }
    return stepsProblem(m_service.steps);
}

bool ServiceEditor::isRight() const
{
    // The name and the ports as the service says; the conversation only as its message on screen says, so OK is never
    // greyed without a word (on UDP only the conversation does not run: a reviewer).
    ServiceEntry plain = m_service;
    plain.fingerprintOn = false;
    return plain.problem().isEmpty() && conversationProblem().isEmpty();
}

void ServiceEditor::placeStepsProblem()
{
    QWidget* top = window();
    if (top == this) {
        m_stepsProblem->hide();
        return;
    }
    if (m_stepsProblem->parentWidget() != top) {
        m_stepsProblem->setParent(top);
    }
    const bool shown = !m_stepsProblem->text().isEmpty() && m_frame->isVisible();
    if (shown) {
        // Left on the frame's edge, in the middle of the 24 pixels above OK (the owner's mockup).
        const QPoint below = m_frame->mapTo(top, QPoint(0, m_frame->height()));
        const int height = m_stepsProblem->sizeHint().height();
        m_stepsProblem->setGeometry(below.x(), below.y() + (scaledSize(24) - height) / 2, m_frame->width(), height);
        m_stepsProblem->raise();
    }
    m_stepsProblem->setVisible(shown);
}

bool ServiceEditor::eventFilter(QObject* watched, QEvent* event)
{
    if (watched == m_frame
        && (event->type() == QEvent::Move || event->type() == QEvent::Resize || event->type() == QEvent::Show
            || event->type() == QEvent::Hide)) {
        placeStepsProblem();
    }
    return QWidget::eventFilter(watched, event);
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
    fitClosedHeight();
}

} // namespace chrono_ip_scanner
