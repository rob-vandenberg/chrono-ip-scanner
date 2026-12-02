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

#include "settings/port_lines_editor.h"

#include "settings/program_scale.h"

#include <QComboBox>
#include <QGridLayout>
#include <QLineEdit>
#include <QTimer>
#include <QToolButton>
#include <QVBoxLayout>

// --- Version ------------------------------------------------------------
// port_lines_editor.cpp 1.1.66

// --- Version history ----------------------------------------------------
// v1.1.66: Square buttons as tall as a field; 6 pixels between the fields and buttons
// v1.1.65: Initial release, taken from the service window

namespace chrono_ip_scanner {

namespace {

constexpr ServiceProtocol protocols[] = {ServiceProtocol::Tcp, ServiceProtocol::Udp, ServiceProtocol::TcpAndUdp};
constexpr int between = 6; // pixels at 100% between two buttons (APPLICATION-REQUIREMENTS.md, section 2.5)

} // namespace

QToolButton* squareButton(const QString& sign, const QString& tip)
{
    auto* button = new QToolButton;
    button->setText(sign);
    button->setToolTip(tip);
    // As tall as a field on its line, so every line is even (the owner, 2 December 2026); square.
    whenScaled(button, [button] {
        const int side = QLineEdit().sizeHint().height();
        button->setFixedSize(side, side);
    });
    return button;
}

PortLinesEditor::PortLinesEditor(QWidget* parent)
    : QWidget(parent)
{
    auto* holder = new QVBoxLayout(this);
    holder->setContentsMargins(0, 0, 0, 0);
    setLines({});
}

void PortLinesEditor::setProtocol(int line, ServiceProtocol protocol)
{
    if (line < 0 || line >= m_lines.size()) {
        return;
    }
    m_lines[line].protocol = protocol;
    if (auto* box = m_grid->findChild<QComboBox*>(QStringLiteral("protocol-%1").arg(line))) {
        box->setCurrentIndex(static_cast<int>(protocol));
    }
}

QList<QWidget*> PortLinesEditor::fields() const
{
    return m_fields;
}

void PortLinesEditor::setLines(const QList<PortLine>& lines, int focusLine)
{
    m_lines = lines.isEmpty() ? QList<PortLine>{PortLine{}} : lines;
    build(focusLine);
}

void PortLinesEditor::build(int focusLine)
{
    // Never built again from inside one of its own fields: [+] and [×] wait until their click is done.
    delete m_grid;
    m_grid = new QWidget(this);
    m_fields.clear();
    auto* grid = new QGridLayout(m_grid);
    grid->setContentsMargins(0, 0, 0, 0);
    grid->setHorizontalSpacing(scaledSize(between));
    grid->setVerticalSpacing(scaledSize(between));
    grid->setColumnStretch(0, 1);
    QWidget* focused = nullptr;
    for (int line = 0; line < m_lines.size(); ++line) {
        auto* ports = new QLineEdit(m_lines.at(line).ports);
        ports->setObjectName(QStringLiteral("ports-%1").arg(line));
        ports->setPlaceholderText(QStringLiteral("22, 25, 8876-8889"));
        connect(ports, &QLineEdit::textEdited, this, [this, line](const QString& text) {
            m_lines[line].ports = text;
            emit portsTyped(line);
        });
        auto* protocol = new QComboBox;
        protocol->setObjectName(QStringLiteral("protocol-%1").arg(line));
        for (const ServiceProtocol each : protocols) {
            protocol->addItem(protocolText(each));
        }
        protocol->setCurrentIndex(static_cast<int>(m_lines.at(line).protocol));
        connect(protocol, &QComboBox::activated, this, [this, line](int index) {
            m_lines[line].protocol = protocols[index];
            emit protocolPicked(line);
        });
        grid->addWidget(ports, line, 0);
        grid->addWidget(protocol, line, 1);
        m_fields << ports << protocol;
        QToolButton* button = nullptr;
        if (line == 0) {
            button = squareButton(QStringLiteral("+"), tr("Add a line of ports"));
            button->setObjectName(QStringLiteral("add-line"));
            connect(button, &QToolButton::clicked, this, [this] {
                m_lines.append(PortLine{});
                // After this click is done: the button is part of what is built again.
                QTimer::singleShot(0, this, [this] {
                    build(static_cast<int>(m_lines.size()) - 1);
                    emit linesChanged();
                });
            });
        } else {
            button = squareButton(QStringLiteral("×"), tr("Remove this line of ports"));
            button->setObjectName(QStringLiteral("remove-line-%1").arg(line));
            connect(button, &QToolButton::clicked, this, [this, line] {
                m_lines.removeAt(line);
                QTimer::singleShot(0, this, [this] {
                    build(-1);
                    emit linesChanged();
                });
            });
        }
        grid->addWidget(button, line, 2);
        m_fields << button;
        if (line == focusLine) {
            focused = ports;
        }
    }
    layout()->addWidget(m_grid);
    m_grid->show();
    if (focused != nullptr) {
        focused->setFocus();
    }
}

} // namespace chrono_ip_scanner
