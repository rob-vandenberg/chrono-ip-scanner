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
// device_filter_model.h 1.2.103

// --- Version history ----------------------------------------------------
// v1.2.103: The layered Only ticks: a level filters once a tick right under it is on
// v1.2.102: Only listening covers the rows without a fingerprint only: the four Only ticks never overlap
// v1.2.100: The Only ticks side by side, each adding its own rows: listening, recognized, unrecognized, silent
// v1.2.99: Only recognized and Only unrecognized also hide the fingerprint rows of the unticked kind
// v1.2.97: Show alive back on top; Only listening (Only recognized, Only unrecognized) and Only silent narrow it
// v1.2.96: Show listening (recognized, unrecognized), Show silent, Show dead, Show unknown; every row shown
// v1.2.90: View > Show unrecognized
// v0.0.5: Initial release

namespace chrono_ip_scanner {

// What the list shows of its devices (B3.4): View > Show alive, narrowed by the Only ticks side by side under it, each
// adding its own rows (Only listening, Only recognized, Only unrecognized, Only silent); Show dead and Show unknown;
// and the text in the Search box (B5.6). Sorts by the column clicked, the IP column by number (B6.3).
class DeviceFilterModel : public QSortFilterProxyModel
{
    Q_OBJECT

public:
    explicit DeviceFilterModel(QObject* parent = nullptr);

    // The View ticks. Alive shows every device that answered. The Only ticks narrow it, each adding its own:
    // Listening the rows without a fingerprint, Recognized and Unrecognized the fingerprint rows that did or did not match,
    // Silent the devices whose ports were asked and none answered (Quick: not asked, neither); none on: every alive
    // device. A device shows while one of its rows is shown.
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
    // Only listening or Only silent: the ports filter.
    bool portsFiltered() const;
    // Only recognized or Only unrecognized: the fingerprints filter.
    bool fingerprintsFiltered() const;
    // Whether the Only ticks show this row of a device; a shared folder has no fingerprint.
    bool rowShown(const DeviceService& service) const;
    bool shareShown() const;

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
