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

#include "device.h"

#include <QSortFilterProxyModel>

// --- Version ------------------------------------------------------------
// device_filter_model.h 1.2.96

// --- Version history ----------------------------------------------------
// v1.2.96: Show listening (recognized, unrecognized), Show silent, Show dead, Show unknown; every row shown
// v1.2.90: View > Show unrecognized
// v0.0.5: Initial release

namespace chrono_ip_scanner {

// What the list shows of its devices (B3.4): View > Show listening, with Show recognized and Show unrecognized under it
// narrowing it, Show silent, Show dead and Show unknown; and the text in the Search box (B5.6). A device that is shown
// shows all its rows. Sorts by the column clicked, the IP column by number (B6.3).
class DeviceFilterModel : public QSortFilterProxyModel
{
    Q_OBJECT

public:
    explicit DeviceFilterModel(QObject* parent = nullptr);

    // The kinds of device the View menu shows or hides. An alive device with a scanned port open (a row under it) is
    // listening, one without is silent. Recognized and Unrecognized narrow the listening devices to those with such a
    // service; neither on: every listening device.
    enum class Kind { Listening, Recognized, Unrecognized, Silent, Dead, Unknown };
    void setShown(Kind kind, bool shown);
    bool isShown(Kind kind) const;
    void setSearchText(const QString& text);

protected:
    bool filterAcceptsRow(int sourceRow, const QModelIndex& sourceParent) const override;
    bool lessThan(const QModelIndex& left, const QModelIndex& right) const override;

private:
    bool shows(const Device& device) const;

    bool m_showListening = true;
    bool m_showRecognized = false;
    bool m_showUnrecognized = false;
    bool m_showSilent = true;
    bool m_showDead = true;
    bool m_showUnknown = false;
    QString m_search;
};

} // namespace chrono_ip_scanner
