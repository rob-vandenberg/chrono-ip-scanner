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

#include "app_links.h"
#include "service_list.h"

#include <QDialog>

// --- Version ------------------------------------------------------------
// app_link_window.h 1.3.114

// --- Version history ----------------------------------------------------
// v1.3.114: Initial release: the window that adds or edits an app link (changelist BZ, topic Q195)

class QCheckBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QRadioButton;
class QTreeWidget;
class QWidget;

namespace chrono_ip_scanner {

// "Add application" or "Edit application" (B10.5): the name, the program or the desktop's own program, the options
// with their values, and the named services it opens, under their service types.
class AppLinkWindow : public QDialog
{
    Q_OBJECT

public:
    // link: with an empty key, a new one.
    AppLinkWindow(const AppLink& link, const ServiceList& services, QWidget* parent = nullptr);

    // The link as the fields hold it.
    AppLink link() const;

private:
    void buildTree(const AppLink& link);
    // The ticked types and services, in the tree's order.
    void readTicks(QStringList& types, QStringList& services) const;
    // The desktop's own program is offered only while every ticked service has an address it opens (the owner, Q202).
    void showChoice();
    void showExample();
    void showOk();

    AppLink m_link;
    ServiceList m_services;
    QLineEdit* m_name;
    QRadioButton* m_ownProgram;
    QRadioButton* m_associated;
    QWidget* m_programRows; // the program, the options, the value buttons and "Run in a terminal"
    QLineEdit* m_program;
    QLineEdit* m_options;
    QCheckBox* m_terminal;
    QLabel* m_example;
    QTreeWidget* m_tree;
    QPushButton* m_ok;
};

} // namespace chrono_ip_scanner
