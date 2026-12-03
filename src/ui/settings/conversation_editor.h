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

#include "fingerprint.h"

#include <QList>
#include <QWidget>

// --- Version ------------------------------------------------------------
// conversation_editor.h 1.2.85

// --- Version history ----------------------------------------------------
// v1.2.85: No steps shows one empty step with "Choose…"
// v1.2.83: From 9 steps on the steps scroll, the area as high as 8
// v1.2.73: The conversation of a service (D-016): the steps editor of the former fingerprint window
// v1.1.69: Service type: the language the conversation speaks
// v1.1.61: Initial release (fingerprint_window.h)

class QScrollArea;
class QVBoxLayout;

namespace chrono_ip_scanner {

// A service's conversation, one step per line (REQUIREMENTS.md, B10.6): the command, its text (WAIT a number of
// seconds, AND and OR none) and buttons to move the step up or down, add a step below it and remove it.
class ConversationEditor : public QWidget
{
    Q_OBJECT

public:
    explicit ConversationEditor(QWidget* parent = nullptr);

    // The steps to show; none shows one empty step to start from, "Choose…" in its command box.
    void setSteps(const QList<FingerprintStep>& steps);
    // The steps; none while only the empty step stands there (no conversation).
    QList<FingerprintStep> steps() const;
    // The fields in the order Tab goes through them.
    QList<QWidget*> fields() const { return m_stepFields; }

signals:
    // The person changed the steps; `rebuilt` when the lines were made anew (the tab order then changes).
    void changed(bool rebuilt);

private:
    void buildSteps(int focusLine = -1);
    void addStep(int after);
    void removeStep(int at);
    void moveStep(int at, int by);
    void setCommand(int at, FingerprintStep::Command command);

    // As high as its steps up to 8; from 9 on as high as 8, and it scrolls (the owner, 3 December 2026).
    void fitHeight();

    QList<FingerprintStep> m_steps;
    QList<QWidget*> m_stepFields;
    QScrollArea* m_scroll;
    QVBoxLayout* m_lines;
    int m_rowHeight = 0;
};

} // namespace chrono_ip_scanner
