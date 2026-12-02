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
#include <QGridLayout>
#include <QLabel>
#include <QLineEdit>
#include <QTimer>
#include <QToolButton>
#include <QVBoxLayout>

// --- Version ------------------------------------------------------------
// service_editor.cpp 1.1.65

// --- Version history ----------------------------------------------------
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

    auto* form = new QFormLayout(this);
    form->setContentsMargins(0, 0, 0, 0);
    // Top to bottom as Tab goes (the owner, 2 December 2026): the type before the ports it fills.
    form->addRow(tr("Group:"), m_group);
    form->addRow(tr("Name:"), m_name);
    form->addRow(tr("Service type:"), m_type);
    form->addRow(tr("Ports:"), m_ports);
    form->addRow(QString(), m_problem);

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

void ServiceEditor::fillTypes(const ServiceList& list)
{
    m_type->clear();
    m_defaultPorts.clear();
    for (const ServiceType& type : serviceTypes()) {
        m_type->addItem(type.name, type.key);
        if (type.port != 0) {
            m_defaultPorts.insert(type.key, {{.ports = QString::number(type.port), .protocol = type.protocol}});
        }
    }
    // The fingerprints (B10.6) after the types, by name; a service of one the list lost keeps it, named so.
    QList<Fingerprint> fingerprints = list.fingerprints;
    std::ranges::sort(fingerprints, [](const Fingerprint& one, const Fingerprint& other) {
        return QString::compare(one.name, other.name, Qt::CaseInsensitive) < 0;
    });
    if (!fingerprints.isEmpty()) {
        m_type->insertSeparator(m_type->count());
    }
    for (const Fingerprint& fingerprint : fingerprints) {
        m_type->addItem(fingerprint.name, fingerprintType(fingerprint.key));
        if (!noPorts(fingerprint.ports)) {
            m_defaultPorts.insert(fingerprintType(fingerprint.key), fingerprint.ports);
        }
    }
    if (!fingerprintOfType(m_service.type).isEmpty() && m_type->findData(m_service.type) < 0) {
        m_type->addItem(typeName(m_service.type, list), m_service.type);
    }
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
    fillTypes(list);
    m_group->setCurrentIndex(std::max(m_group->findData(m_service.group), 0));
    m_name->setText(m_service.name);
    const bool fingerprinted = !fingerprintOfType(m_service.type).isEmpty();
    m_type->setCurrentIndex(
        std::max(m_type->findData(fingerprinted ? m_service.type : serviceType(m_service.type).key), 0));
    setEnabled(true);
    buildLines();
    showProblem();
}

void ServiceEditor::showNothing(const ServiceList& list)
{
    m_service = {};
    m_filled.clear();
    fillGroups(list);
    fillTypes(list);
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
        }
    }
}

void ServiceEditor::buildLines(int focusLine)
{
    m_ports->setLines(m_service.lines, focusLine);
    orderTabs();
}

} // namespace chrono_ip_scanner
