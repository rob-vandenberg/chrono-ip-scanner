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

#include "single_instance.h"

#include <QCryptographicHash>
#include <QLocalSocket>
#include <QStandardPaths>

// --- Version ------------------------------------------------------------
// single_instance.cpp 0.0.2

// --- Version history ----------------------------------------------------
// v0.0.2: Initial release, adapted from Chrono Vault; the activation token travels with the request

namespace chrono_ip_scanner {

namespace {

const QByteArray showWord = QByteArrayLiteral("show");
constexpr int waitMilliseconds = 1000;

} // namespace

SingleInstance::SingleInstance(const QString& name, QObject* parent)
    : QObject(parent)
    , m_name(name)
    , m_server(new QLocalServer(this))
{
    connect(m_server, &QLocalServer::newConnection, this, [this] {
        while (QLocalSocket* socket = m_server->nextPendingConnection()) {
            connect(socket, &QLocalSocket::readyRead, this, [this, socket] {
                if (!socket->canReadLine()) {
                    return;
                }
                const QByteArray line = socket->readLine().trimmed();
                if (line.startsWith(showWord)) {
                    emit showRequested(line.mid(showWord.size()).trimmed());
                }
                // Hanging up tells the later start the message arrived.
                socket->disconnectFromServer();
            });
            connect(socket, &QLocalSocket::disconnected, socket, &QObject::deleteLater);
        }
    });
}

QString SingleInstance::defaultName()
{
    // The person's own: built from the home folder, so two people on one computer each have their own.
    const QByteArray home = QStandardPaths::writableLocation(QStandardPaths::HomeLocation).toUtf8();
    return QStringLiteral("chrono-ip-scanner-")
           + QString::fromLatin1(QCryptographicHash::hash(home, QCryptographicHash::Sha256).toHex().left(16));
}

bool SingleInstance::becomeTheOnlyOne(const QByteArray& activationToken)
{
    QLocalSocket other;
    other.connectToServer(m_name);
    if (other.waitForConnected(waitMilliseconds)) {
        other.write(showWord + ' ' + activationToken + '\n');
        other.waitForBytesWritten(waitMilliseconds);
        // The running one hangs up once it has read the message; only then does this start end.
        if (other.state() == QLocalSocket::ConnectedState) {
            other.waitForDisconnected(waitMilliseconds);
        }
        return false;
    }
    // Nobody answered: a name left behind by one that crashed is cleared, so it never blocks a start.
    QLocalServer::removeServer(m_name);
    m_server->setSocketOptions(QLocalServer::UserAccessOption);
    // If listening fails all the same, this start still goes on: a second window is better than none.
    m_server->listen(m_name);
    return true;
}

} // namespace chrono_ip_scanner
