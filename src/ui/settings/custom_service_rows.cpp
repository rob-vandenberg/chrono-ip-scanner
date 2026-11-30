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

#include "settings/custom_service_rows.h"

#include <QCheckBox>
#include <QComboBox>
#include <QGridLayout>
#include <QLabel>
#include <QLineEdit>
#include <QTimer>
#include <QToolButton>
#include <QVBoxLayout>

// --- Version ------------------------------------------------------------
// custom_service_rows.cpp 1.0.32

// --- Version history ----------------------------------------------------
// v1.0.32: Initial release

namespace chrono_ip_scanner {

namespace {

enum Column { OnColumn, NameColumn, GroupColumn, PortsColumn, ProtocolColumn, AddColumn, RemoveColumn, Columns };

constexpr ServiceProtocol protocols[] = {ServiceProtocol::Tcp, ServiceProtocol::Udp, ServiceProtocol::TcpAndUdp};

// A service just added and not typed in yet: it shows no problem, and OK leaves it out.
bool isUntouched(const CustomService& service)
{
    if (!service.name.trimmed().isEmpty() || !service.group.trimmed().isEmpty()) {
        return false;
    }
    return std::all_of(service.lines.cbegin(), service.lines.cend(),
                       [](const CustomPortLine& line) { return line.ports.trimmed().isEmpty(); });
}

QToolButton* smallButton(const QString& text, const QString& tip)
{
    auto* button = new QToolButton;
    button->setText(text);
    button->setToolTip(tip);
    button->setAutoRaise(true);
    return button;
}

} // namespace

CustomServiceRows::CustomServiceRows(QWidget* parent)
    : QWidget(parent)
    , m_outer(new QVBoxLayout(this))
{
    m_outer->setContentsMargins(0, 0, 0, 0);
    build();
}

void CustomServiceRows::setServices(const QList<CustomService>& services)
{
    m_services = services;
    build();
}

void CustomServiceRows::addService()
{
    m_services.append({.name = {}, .group = {}, .on = true, .lines = {{.ports = {}, .protocol = ServiceProtocol::Tcp}}});
    build(static_cast<int>(m_services.size()) - 1, 0, Focus::Name);
    emit changed();
}

QStringList CustomServiceRows::groups() const
{
    QStringList names;
    for (const ServiceGroup& group : serviceCatalog()) {
        names.append(group.name);
    }
    for (const CustomService& service : m_services) {
        if (!service.group.trimmed().isEmpty() && !names.contains(service.group.trimmed(), Qt::CaseInsensitive)) {
            names.append(service.group.trimmed());
        }
    }
    names.sort(Qt::CaseInsensitive);
    names.prepend(QString());
    return names;
}

void CustomServiceRows::showProblem(int service)
{
    const CustomService& own = m_services.at(service);
    const QString problem = isUntouched(own) ? QString() : own.problem();
    m_problems.at(service)->setText(problem);
    m_problems.at(service)->setVisible(!problem.isEmpty());
}

void CustomServiceRows::build(int focusService, int focusLine, Focus focus)
{
    if (m_body != nullptr) {
        m_outer->removeWidget(m_body);
        m_body->hide();
        m_body->deleteLater();
    }
    m_body = new QWidget;
    m_problems.clear();
    auto* grid = new QGridLayout(m_body);
    grid->setContentsMargins(0, 0, 0, 0);
    grid->setColumnStretch(NameColumn, 3);
    grid->setColumnStretch(GroupColumn, 2);
    grid->setColumnStretch(PortsColumn, 3);
    int row = 0;
    const QString headings[] = {tr("On"), tr("Name"), tr("Group"), tr("Ports"), tr("Protocol")};
    for (int column = 0; column < 5; ++column) {
        grid->addWidget(new QLabel(headings[column]), row, column);
    }
    ++row;
    if (m_services.isEmpty()) {
        auto* none = new QLabel(tr("No services of your own yet. \"Add a service\" adds one."));
        none->setEnabled(false);
        grid->addWidget(none, row, 0, 1, Columns);
    }
    QWidget* focused = nullptr;
    const QStringList groupNames = groups();
    for (int at = 0; at < m_services.size(); ++at) {
        const CustomService& service = m_services.at(at);
        auto* on = new QCheckBox;
        on->setToolTip(tr("Asked for in every scan while ticked"));
        on->setChecked(service.on);
        connect(on, &QCheckBox::toggled, this, [this, at](bool ticked) {
            m_services[at].on = ticked;
            emit changed();
        });
        auto* name = new QLineEdit(service.name);
        name->setPlaceholderText(tr("Name"));
        connect(name, &QLineEdit::textEdited, this, [this, at](const QString& text) {
            m_services[at].name = text;
            showProblem(at);
            emit changed();
        });
        auto* group = new QComboBox;
        group->setEditable(true);
        group->addItems(groupNames);
        group->setCurrentIndex(-1);
        group->setEditText(service.group);
        connect(group, &QComboBox::currentTextChanged, this, [this, at](const QString& text) {
            m_services[at].group = text.trimmed();
            emit changed();
        });
        grid->addWidget(on, row, OnColumn, Qt::AlignCenter);
        grid->addWidget(name, row, NameColumn);
        grid->addWidget(group, row, GroupColumn);
        if (focusService == at && focus == Focus::Name) {
            focused = name;
        }
        for (int line = 0; line < service.lines.size(); ++line) {
            auto* ports = new QLineEdit(service.lines.at(line).ports);
            ports->setPlaceholderText(QStringLiteral("22, 25, 8876-8889"));
            connect(ports, &QLineEdit::textEdited, this, [this, at, line](const QString& text) {
                m_services[at].lines[line].ports = text;
                showProblem(at);
                emit changed();
            });
            auto* protocol = new QComboBox;
            for (const ServiceProtocol each : protocols) {
                protocol->addItem(protocolName(each));
            }
            protocol->setCurrentText(protocolName(service.lines.at(line).protocol));
            connect(protocol, &QComboBox::currentIndexChanged, this, [this, at, line](int index) {
                if (index >= 0) {
                    m_services[at].lines[line].protocol = protocols[index];
                    emit changed();
                }
            });
            grid->addWidget(ports, row, PortsColumn);
            grid->addWidget(protocol, row, ProtocolColumn);
            if (line == 0) {
                QToolButton* more = smallButton(QStringLiteral("+"), tr("Add a line of ports"));
                connect(more, &QToolButton::clicked, this, [this, at] {
                    m_services[at].lines.append({.ports = {}, .protocol = ServiceProtocol::Tcp});
                    // After this click is done: the button is part of what is built again.
                    QTimer::singleShot(0, this, [this, at] {
                        build(at, static_cast<int>(m_services.at(at).lines.size()) - 1, Focus::Ports);
                    });
                    emit changed();
                });
                grid->addWidget(more, row, AddColumn);
            }
            const bool last = service.lines.size() == 1;
            QToolButton* remove = smallButton(QStringLiteral("×"), last ? tr("Remove this service")
                                                                         : tr("Remove this line of ports"));
            connect(remove, &QToolButton::clicked, this, [this, at, line] {
                if (m_services.at(at).lines.size() > 1) {
                    m_services[at].lines.removeAt(line);
                } else {
                    m_services.removeAt(at);
                }
                QTimer::singleShot(0, this, [this] { build(); });
                emit changed();
            });
            grid->addWidget(remove, row, RemoveColumn);
            if (focusService == at && focusLine == line && focus == Focus::Ports) {
                focused = ports;
            }
            ++row;
        }
        auto* problem = new QLabel;
        problem->setWordWrap(true);
        QPalette red = problem->palette();
        red.setColor(QPalette::WindowText, QColor(0xd3, 0x2f, 0x2f));
        problem->setPalette(red);
        grid->addWidget(problem, row, NameColumn, 1, Columns - NameColumn);
        m_problems.append(problem);
        showProblem(at);
        ++row;
    }
    m_outer->addWidget(m_body);
    // Shown at once, not after the next turn of events: the cursor can only go to a field that is shown.
    if (isVisible()) {
        m_body->show();
    }
    if (focused != nullptr) {
        focused->setFocus();
    }
}

} // namespace chrono_ip_scanner
