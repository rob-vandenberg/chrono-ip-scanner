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
#include "settings/port_lines_editor.h"

#include <QDialog>
#include <QStringList>

// --- Version ------------------------------------------------------------
// fingerprint_window.h 1.1.69

// --- Version history ----------------------------------------------------
// v1.1.69: Service type
// v1.1.65: Default ports; square buttons; the tab order
// v1.1.61: Initial release

class QComboBox;
class QDialogButtonBox;
class QLineEdit;
class QVBoxLayout;

namespace chrono_ip_scanner {

// New... and Edit... of Settings > Fingerprints (REQUIREMENTS.md, B10.6): the name and the conversation, one step per
// line. OK keeps it only when it can be held; otherwise it says why.
class FingerprintWindow : public QDialog
{
    Q_OBJECT

public:
    // `takenNames`: the names of the other fingerprints, which this one may not have.
    FingerprintWindow(const Fingerprint& fingerprint, const QStringList& takenNames, QWidget* parent = nullptr);

    Fingerprint fingerprint() const;

    void accept() override;

private:
    void buildSteps(int focusLine = -1);
    void addStep(int after);
    void removeStep(int at);
    void moveStep(int at, int by);
    void setCommand(int at, FingerprintStep::Command command);
    void orderTabs();

    Fingerprint m_fingerprint;
    QStringList m_taken;
    QLineEdit* m_name;
    QComboBox* m_type; // the service type its conversation speaks
    PortLinesEditor* m_ports;
    QDialogButtonBox* m_buttons = nullptr;
    QList<QWidget*> m_stepFields; // the steps' fields in the order Tab goes through them
    QWidget* m_steps;
    QVBoxLayout* m_lines;
};

} // namespace chrono_ip_scanner
