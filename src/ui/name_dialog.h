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

#include "fixed_dialog.h"

#include <QString>

// --- Version ------------------------------------------------------------
// name_dialog.h 1.1.66

// --- Version history ----------------------------------------------------
// v1.1.66: Initial release, in place of Qt's input dialog, laid out by the spacing standard

class QLineEdit;

namespace chrono_ip_scanner {

// A small dialog box that asks for one name (New group, Rename profile, ...).
class NameDialog : public FixedDialog
{
    Q_OBJECT

public:
    NameDialog(const QString& title, const QString& question, const QString& name, QWidget* parent = nullptr);

    QString name() const;

    // Asks, and gives the name typed; `ok` says whether OK was pressed.
    static QString ask(QWidget* parent, const QString& title, const QString& question, const QString& name, bool* ok);

private:
    QLineEdit* m_name;
};

} // namespace chrono_ip_scanner
