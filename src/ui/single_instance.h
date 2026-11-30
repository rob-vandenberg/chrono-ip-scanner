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

#include <QByteArray>
#include <QLocalServer>
#include <QObject>
#include <QString>

// --- Version ------------------------------------------------------------
// single_instance.h 0.0.2

// --- Version history ----------------------------------------------------
// v0.0.2: Initial release, adapted from Chrono Vault

namespace chrono_ip_scanner {

// One Chrono IP Scanner per person (REQUIREMENTS.md, Part A section 1): the first start listens on a local connection
// only that person can use; a later start finds it, asks it to come to the front, and ends itself.
class SingleInstance : public QObject
{
    Q_OBJECT

public:
    explicit SingleInstance(const QString& name = defaultName(), QObject* parent = nullptr);

    // True when this is the only one running: it then listens for later starts. False when another one runs: it has
    // been asked to come to the front, handed this start's activation token, and this start should end.
    [[nodiscard]] bool becomeTheOnlyOne(const QByteArray& activationToken = {});

    [[nodiscard]] static QString defaultName();

signals:
    // A later start asked this one to come to the front. The token, when there is one, lets Wayland allow it.
    void showRequested(const QByteArray& activationToken);

private:
    QString m_name;
    QLocalServer* m_server = nullptr;
};

} // namespace chrono_ip_scanner
