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

#include "conversation.h"

#include "resource_probe.h"

#include <QElapsedTimer>
#include <QHostAddress>
#include <QSslSocket>
#include <QThread>

#include <memory>

// --- Version ------------------------------------------------------------
// conversation.cpp 1.3.120

// --- Version history ----------------------------------------------------
// v1.3.120: POST sends a page its body; SHOW takes a value from the reply
// v1.1.60: Initial release

namespace chrono_ip_scanner {

namespace {

using Command = FingerprintStep::Command;

constexpr int quietMilliseconds = 500; // a reply has ended when nothing more came for this long
constexpr qsizetype longestReply = 1024 * 1024;
constexpr int sleepSlice = 100; // milliseconds between two looks at Stop during a WAIT
constexpr int greetingMilliseconds = 300; // how long a new connection is given to greet before the first SEND

class Talk
{
public:
    Talk(quint32 address, quint16 port, int milliseconds, const std::atomic<bool>& stopped)
        : m_address(address)
        , m_port(port)
        , m_milliseconds(milliseconds)
        , m_stopped(stopped)
    {
    }

    // HTTPS when the port answers that way, else plain; false when it answers neither.
    bool open()
    {
        m_secure = true;
        if (connect()) {
            return true;
        }
        m_secure = false;
        return connect();
    }

    bool secure() const { return m_secure; }

    bool send(const QByteArray& line)
    {
        if ((!m_socket || m_socket->state() != QAbstractSocket::ConnectedState) && !connect()) {
            return false;
        }
        // What the server said before (its greeting) belongs to no SEND: the reply is the answer to this one.
        int setAside = m_used ? 0 : greetingMilliseconds;
        while (m_socket->waitForReadyRead(setAside)) {
            m_socket->readAll();
            setAside = 0;
        }
        m_socket->readAll();
        m_reply.clear();
        m_untilClosed = false;
        m_fresh = true;
        m_used = true;
        m_socket->write(line + "\r\n");
        return m_socket->waitForBytesWritten(m_milliseconds);
    }

    // Every GET and POST on a connection of its own, which the server closes after its answer; the first takes the
    // connection that found out how the port talks, as long as nothing was said on it yet. A POST without a body is
    // a GET.
    bool web(const QString& page, const QByteArray& body = {})
    {
        const bool unused = m_socket && !m_used && m_socket->state() == QAbstractSocket::ConnectedState;
        if (!unused && !connect()) {
            return false;
        }
        m_used = true;
        QByteArray host = QHostAddress(m_address).toString().toLatin1();
        if (m_port != (m_secure ? 443 : 80)) {
            host += ':' + QByteArray::number(m_port);
        }
        m_reply.clear();
        m_untilClosed = true;
        m_fresh = true;
        QByteArray request = (body.isEmpty() ? "GET " : "POST ") + page.trimmed().toUtf8() + " HTTP/1.1\r\nHost: "
                             + host + "\r\nUser-Agent: Chrono-IP-Scanner\r\nAccept: */*\r\n";
        if (!body.isEmpty()) {
            request += "Content-Type: " + contentType(body) + "\r\nContent-Length: " + QByteArray::number(body.size())
                       + "\r\n";
        }
        m_socket->write(request + "Connection: close\r\n\r\n" + body);
        return m_socket->waitForBytesWritten(m_milliseconds);
    }

    void wait(int seconds)
    {
        QElapsedTimer clock;
        clock.start();
        while (clock.elapsed() < seconds * 1000LL && !m_stopped.load()) {
            QThread::msleep(sleepSlice);
        }
    }

    // The reply so far: after a SEND or GET it waits for the first of it, then reads until the server goes quiet (a
    // GET: until it closes); later, only what arrived since.
    const QByteArray& reply()
    {
        if (!m_socket) {
            return m_reply;
        }
        QElapsedTimer clock;
        clock.start();
        int waitFor = m_fresh && m_socket->bytesAvailable() == 0 ? m_milliseconds : quietMilliseconds;
        while (!m_stopped.load() && m_reply.size() < longestReply && clock.elapsed() < m_milliseconds) {
            if (m_socket->bytesAvailable() == 0) {
                if (m_socket->state() != QAbstractSocket::ConnectedState
                    || !m_socket->waitForReadyRead(m_untilClosed ? static_cast<int>(m_milliseconds - clock.elapsed())
                                                                 : waitFor)) {
                    break;
                }
            }
            m_reply.append(m_socket->readAll());
            waitFor = quietMilliseconds;
        }
        m_fresh = false;
        return m_reply;
    }

private:
    // What the body is, from its first sign: XML, JSON, else a form.
    static QByteArray contentType(const QByteArray& body)
    {
        const QByteArray start = body.trimmed().left(1);
        if (start == "<") {
            return "text/xml; charset=utf-8";
        }
        if (start == "{" || start == "[") {
            return "application/json";
        }
        return "application/x-www-form-urlencoded";
    }

    bool connect()
    {
        m_used = false;
        m_socket = std::make_unique<QSslSocket>();
        // Only what the server says is read: a certificate nobody vouches for does not keep it from saying it.
        m_socket->setPeerVerifyMode(QSslSocket::VerifyNone);
        if (m_secure) {
            m_socket->connectToHostEncrypted(QHostAddress(m_address).toString(), m_port);
            return m_socket->waitForEncrypted(m_milliseconds);
        }
        m_socket->connectToHost(QHostAddress(m_address), m_port);
        return m_socket->waitForConnected(m_milliseconds);
    }

    quint32 m_address;
    quint16 m_port;
    int m_milliseconds;
    const std::atomic<bool>& m_stopped;
    std::unique_ptr<QSslSocket> m_socket;
    QByteArray m_reply;
    bool m_secure = false;
    bool m_untilClosed = false;
    bool m_fresh = true; // nothing of the reply read yet: wait for its first part
    bool m_used = false; // something was sent on the connection
};

} // namespace

std::optional<Recognition> converse(quint32 address, quint16 port, const Fingerprint& fingerprint, int milliseconds,
                                    const std::atomic<bool>& stopped)
{
    if (!fingerprint.problem().isEmpty()) {
        return std::nullopt;
    }
    Talk talk(address, port, milliseconds, stopped);
    if (!talk.open()) {
        return std::nullopt;
    }
    Recognition recognition{.secure = talk.secure(), .banner = {}, .shown = {}};
    bool lastWasGet = false; // the last request was a GET or a POST
    // The checks after a reply, judged together once it has been read; WAIT inside them only lets more arrive.
    QList<FingerprintStep> block;
    const auto blockPasses = [&] {
        if (block.isEmpty()) {
            return true;
        }
        const QByteArray& reply = talk.reply();
        if (lastWasGet) {
            recognition.banner = serverHeader(reply);
        }
        const QString text = QString::fromUtf8(reply);
        const bool passes = inspectionPasses(block, text);
        // A SHOW that finds nothing shows nothing; it never ends the conversation (the owner, Q227).
        for (const FingerprintStep& each : block) {
            if (each.command == Command::Show) {
                const QString value = shownValue(text, each.text);
                if (!value.isEmpty()) {
                    recognition.shown += (recognition.shown.isEmpty() ? QString() : QStringLiteral(" ")) + value;
                }
            }
        }
        block.clear();
        return passes;
    };
    for (const FingerprintStep& step : fingerprint.steps) {
        if (stopped.load()) {
            return std::nullopt;
        }
        switch (step.command) {
        case Command::Send:
        case Command::Get:
        case Command::Post: {
            if (!blockPasses()) {
                return std::nullopt;
            }
            lastWasGet = step.command != Command::Send;
            recognition.web = recognition.web || lastWasGet;
            const PostRequest post = postRequest(step.text);
            const bool sent = step.command == Command::Send  ? talk.send(step.text.toUtf8())
                              : step.command == Command::Get ? talk.web(step.text)
                                                             : talk.web(post.page, post.body.toUtf8());
            if (!sent) {
                return std::nullopt;
            }
            break;
        }
        case Command::Wait:
            talk.wait(step.text.trimmed().toInt());
            break;
        case Command::Accept:
        case Command::Reject:
        case Command::Show:
        case Command::And:
        case Command::Or:
            block.append(step);
            break;
        }
    }
    if (!blockPasses() || stopped.load()) {
        return std::nullopt;
    }
    return recognition;
}

} // namespace chrono_ip_scanner
