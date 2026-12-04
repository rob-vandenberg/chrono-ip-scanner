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

#include "probe.h"

#include <QElapsedTimer>
#include <QHostAddress>
#include <QTcpSocket>

#ifdef Q_OS_WIN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <iphlpapi.h>
#include <icmpapi.h>
#else
#include <arpa/inet.h>
#include <netinet/in.h>
#include <netinet/ip_icmp.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>
#endif

#include <algorithm>
#include <array>
#include <atomic>
#include <cstring>

// --- Version ------------------------------------------------------------
// probe.cpp 1.2.105

// --- Version history ----------------------------------------------------
// v1.2.105: Windows (D-017): the system's own ping
// v0.0.6: Initial release

namespace chrono_ip_scanner {

#ifdef Q_OS_WIN

// Windows (D-017): the system's own ping, which needs no administrator, as the unprivileged ping on Linux.
bool answersPing(quint32 address, int milliseconds)
{
    const HANDLE icmp = ::IcmpCreateFile();
    if (icmp == INVALID_HANDLE_VALUE) {
        return false;
    }
    char request[32] = "chrono-ip-scanner";
    std::array<unsigned char, sizeof(ICMP_ECHO_REPLY) + sizeof request + 8> reply{};
    const DWORD answers = ::IcmpSendEcho(icmp, htonl(address), request, sizeof request, nullptr, reply.data(),
                                         static_cast<DWORD>(reply.size()), static_cast<DWORD>(std::max(milliseconds, 1)));
    bool answered = false;
    if (answers > 0) {
        ICMP_ECHO_REPLY echo{};
        std::memcpy(&echo, reply.data(), sizeof echo);
        answered = echo.Status == IP_SUCCESS;
    }
    ::IcmpCloseHandle(icmp);
    return answered;
}

#else

namespace {

std::atomic<quint16> nextSequence{1};

// Closes the socket however the probe ends.
class Socket
{
public:
    explicit Socket(int descriptor)
        : m_descriptor(descriptor)
    {
    }
    ~Socket()
    {
        if (m_descriptor >= 0) {
            ::close(m_descriptor);
        }
    }
    Socket(const Socket&) = delete;
    Socket& operator=(const Socket&) = delete;
    int get() const { return m_descriptor; }

private:
    int m_descriptor;
};

} // namespace

bool answersPing(quint32 address, int milliseconds)
{
    const Socket socket(::socket(AF_INET, SOCK_DGRAM | SOCK_CLOEXEC, IPPROTO_ICMP));
    if (socket.get() < 0) {
        return false;
    }
    sockaddr_in target{};
    target.sin_family = AF_INET;
    target.sin_addr.s_addr = htonl(address);
    if (::connect(socket.get(), reinterpret_cast<const sockaddr*>(&target), sizeof target) != 0) {
        return false;
    }
    icmphdr request{};
    request.type = ICMP_ECHO;
    const quint16 sequence = nextSequence.fetch_add(1);
    request.un.echo.sequence = htons(sequence);
    // The kernel fills in the identifier and the checksum of an unprivileged ping.
    if (::send(socket.get(), &request, sizeof request, 0) != static_cast<ssize_t>(sizeof request)) {
        return false;
    }
    QElapsedTimer clock;
    clock.start();
    while (clock.elapsed() < milliseconds) {
        pollfd wait{.fd = socket.get(), .events = POLLIN, .revents = 0};
        const int left = static_cast<int>(milliseconds - clock.elapsed());
        if (::poll(&wait, 1, std::max(left, 1)) <= 0) {
            return false;
        }
        unsigned char reply[256];
        const ssize_t received = ::recv(socket.get(), reply, sizeof reply, 0);
        if (received >= static_cast<ssize_t>(sizeof(icmphdr))) {
            icmphdr answer{};
            std::memcpy(&answer, reply, sizeof answer);
            if (answer.type == ICMP_ECHOREPLY && ntohs(answer.un.echo.sequence) == sequence) {
                return true;
            }
        }
    }
    return false;
}

#endif

bool answersTcp(quint32 address, quint16 port, int milliseconds)
{
    QTcpSocket socket;
    socket.connectToHost(QHostAddress(address), port);
    if (socket.waitForConnected(milliseconds)) {
        socket.abort();
        return true;
    }
    return socket.error() == QAbstractSocket::ConnectionRefusedError;
}

} // namespace chrono_ip_scanner
