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
// device_filter_model.h 1.2.99

// --- Version history ----------------------------------------------------
// v1.2.99: Only recognized and Only unrecognized also hide the fingerprint rows of the unticked kind
// v1.2.97: Show alive back on top; Only listening (Only recognized, Only unrecognized) and Only silent narrow it
// v1.2.96: Show listening (recognized, unrecognized), Show silent, Show dead, Show unknown; every row shown
// v1.2.90: View > Show unrecognized
// v0.0.5: Initial release

namespace chrono_ip_scanner {

// What the list shows of its devices (B3.4): View > Show alive, narrowed by Only listening (itself narrowed by Only
// recognized and Only unrecognized) and Only silent; Show dead and Show unknown; and the text in the Search box
// (B5.6). Only recognized and Only unrecognized also hide a kept device's fingerprint rows of the unticked kind; its
// plain rows and shares stay. Sorts by the column clicked, the IP column by number (B6.3).
class DeviceFilterModel : public QSortFilterProxyModel
{
    Q_OBJECT

public:
    explicit DeviceFilterModel(QObject* parent = nullptr);

    // The View ticks. Alive shows every device that answered. An alive device with a row under it is listening; one
    // whose ports were asked without a row is silent; one whose ports were not asked (Quick) is neither. Listening
    // and Silent narrow Alive to those devices (both on: both kinds); neither on: every alive device. Recognized and
    // Unrecognized narrow Listening to the devices with such a service; neither on: every listening device.
    enum class Kind { Alive, Listening, Recognized, Unrecognized, Silent, Dead, Unknown };
    void setShown(Kind kind, bool shown);
    bool isShown(Kind kind) const;
    void setSearchText(const QString& text);

protected:
    bool filterAcceptsRow(int sourceRow, const QModelIndex& sourceParent) const override;
    bool lessThan(const QModelIndex& left, const QModelIndex& right) const override;

private:
    bool* tick(Kind kind);
    bool shows(const Device& device) const;

    bool m_showAlive = true;
    bool m_onlyListening = false;
    bool m_onlyRecognized = false;
    bool m_onlyUnrecognized = false;
    bool m_onlySilent = false;
    bool m_showDead = true;
    bool m_showUnknown = false;
    QString m_search;
};

} // namespace chrono_ip_scanner
