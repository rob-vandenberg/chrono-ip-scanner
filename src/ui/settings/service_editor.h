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

#pragma once

#include "service_list.h"
#include "settings/conversation_editor.h"
#include "settings/port_lines_editor.h"

#include <QHash>
#include <QWidget>

// --- Version ------------------------------------------------------------
// service_editor.h 1.3.114

// --- Version history ----------------------------------------------------
// v1.3.114: "Application:" below Ports (the owner's mockup, changelist BZ)
// v1.2.85: The conversation's message below its frame (m_stepsProblem); isRight; every layout measured
// v1.2.81: The window grows and shrinks with the steps, its spare room kept
// v1.2.80: The Fingerprint checkbox in place of the button
// v1.2.77: showOwnConversation
// v1.2.76: setBeside
// v1.2.75: m_grown
// v1.2.74: onTcp
// v1.2.73: The conversation below the ports, behind "Fingerprint >>" (D-016); no fingerprints in Service type
// v1.1.65: Group, Name, Service type, Ports; a type fills its default ports; the tab order
// v1.1.61: The fingerprints in Service type
// v1.0.48: The fields of the service's window
// v1.0.35: Initial release

class QCheckBox;
class QComboBox;
class QFrame;
class QHBoxLayout;
class QLabel;
class QPushButton;
class QLineEdit;

namespace chrono_ip_scanner {

// The fields of the service's window (REQUIREMENTS.md, B10.4.1), field by field:
// Group, Name, the service type and its lines of ports each with a protocol. Choosing a type fills its default ports
// while the person has typed none; typing a usual port (25) proposes a built-in type (SMTP) until the person picks a
// type themselves.
class ServiceEditor : public QWidget
{
    Q_OBJECT

public:
    explicit ServiceEditor(QWidget* parent = nullptr);

    // Shows the service; nothing is edited yet.
    void showService(const ServiceEntry& service, const ServiceList& list);
    // Shows nothing, the fields greyed.
    void showNothing(const ServiceList& list);
    // The service as the fields hold it now.
    ServiceEntry service() const { return m_service; }
    // Whether OK can take the service: nothing wrong with it, and no message about its conversation.
    bool isRight() const;
    void focusName();
    // Closes the conversation and gives back the room it took: before the window goes, so its kept size is that of a
    // closed conversation.
    void foldConversation();
    // Opens the conversation when the service has one, else keeps it closed.
    void showOwnConversation();
    // What stands right of the fields, as high as they are (the window's profiles).
    void setBeside(QWidget* beside);
    // "Application:" below Ports: the app links that open the service, its default chosen; the window fills it.
    QComboBox* applicationChoice() const { return m_application; }

protected:
    void resizeEvent(QResizeEvent* event) override;
    bool eventFilter(QObject* watched, QEvent* event) override;

public:
    // What Tab goes to after the last line of ports.
    void setTabAfter(QWidget* next);

signals:
    // The person changed a field.
    void edited();

private:
    void fillGroups(const ServiceList& list);
    void fillTypes();
    // Opens or closes the conversation below the button; the window grows or shrinks with it.
    void showConversation(bool open);
    void showSteps();
    // Whether a line of ports is asked on TCP: a conversation needs one (the owner, 3 December 2026).
    bool onTcp() const;
    void followProtocols();
    // Closed, the window's height is its content's, measured again whenever the content changes.
    void fitClosedHeight();
    void buildLines(int focusLine = -1);
    void orderTabs();
    void takeLines();
    void showProblem();
    // While Fingerprint is ticked on TCP: why the steps cannot be held, the missing ACCEPT or REJECT first; empty when
    // they can.
    QString conversationProblem() const;
    // The conversation's message in the room between its frame and OK, over the window: it never changes a height.
    void placeStepsProblem();
    void changed();
    void portsTyped();
    void setType(const QString& key);

    ServiceEntry m_service;
    bool m_typeChosen = false;     // the person picked the type, or the service had one: typing a port leaves it
    bool m_protocolChosen = false; // the person picked the first line's protocol
    QLineEdit* m_name;
    QComboBox* m_group;
    QComboBox* m_type;
    PortLinesEditor* m_ports;
    QComboBox* m_application;
    QHash<QString, QList<PortLine>> m_defaultPorts; // per service type: the lines it fills in
    QList<PortLine> m_filled;                       // the lines the program filled in, which a type may replace
    QWidget* m_after = nullptr;
    QLabel* m_problem;
    QLabel* m_stepsProblem; // the conversation's message, below its frame (the owner, 3 December 2026)
    QCheckBox* m_fold; // "Fingerprint": ticked shows the conversation and runs it, not ticked folds it away (the owner, Q96)
    QLabel* m_steps;                    // "3 steps" beside it; empty for none
    QFrame* m_frame;                    // the conversation's frame, right below the button
    ConversationEditor* m_conversation;
    QHBoxLayout* m_top = nullptr; // the fields and what stands beside them
    int m_openNeeded = 0;         // the height the open window's content needed when last measured; 0 while closed
    bool m_stepsChanged = false;  // a step was added or taken away: the open window follows by that height
    int m_heldBack = 0;           // what the screen's bottom kept the open window from growing; given back first
    int m_heightSet = 0;          // the height the window was given with it; another height: the person chose it
};

} // namespace chrono_ip_scanner
