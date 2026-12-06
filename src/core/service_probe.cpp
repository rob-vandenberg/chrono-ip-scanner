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

#include "service_probe.h"

#include "conversation.h"
#include "port_list.h"
#include "resource_probe.h"
#include "service_type.h"

#include <QElapsedTimer>
#include <QSettings>

#ifdef Q_OS_WIN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <arpa/inet.h>
#include <netinet/in.h>
#include <poll.h>
#include <sys/resource.h>
#include <sys/socket.h>
#include <unistd.h>
#endif

#include <algorithm>
#include <cerrno>
#include <functional>
#include <optional>
#include <vector>

// --- Version ------------------------------------------------------------
// service_probe.cpp 1.3.120

// --- Version history ----------------------------------------------------
// v1.3.120: A recognized row gets what the SHOW steps found
// v1.2.105: Windows (D-017): the socket calls in one place each for Linux and Windows
// v1.2.104: One row per port for the fingerprints: the match, or one "not recognized" row
// v1.2.80: A conversation switched off is not held
// v1.2.74: A conversation that does not match leaves the service's name on its row, "not recognized"; no conversation on UDP
// v1.2.73: A service with a conversation is asked as a fingerprint, by its own name (D-016)
// v1.1.69: A fingerprint's row shows its port's type as soon as the port is open, the fingerprint added when recognized
// v1.1.60: Fingerprints: a port recognized by its conversation stands in for its HTTP or HTTPS row
// v1.0.36: chosenServices is gone: the profiles choose (scan_profiles.h)
// v1.0.34: requestsOf: a service asked by its service type on any port
// v1.0.32: Initial release

namespace chrono_ip_scanner {

namespace {

constexpr int pollSlice = 100;       // milliseconds between two looks at Stop
constexpr int filesKeptFree = 256;   // for everything else the program has open
constexpr int mostPortsAtOnce = 512;
#ifdef Q_OS_WIN
// Windows has no open-files limit to raise; what runs out first is its range of ports for outgoing connections,
// 16384 by default (D-017).
constexpr qint64 windowsPorts = 16384;
#else
constexpr rlim_t mostFiles = 65536;
#endif

// The few calls the sockets need, the same on Linux and Windows (D-017): a socket is a qintptr, -1 when there is none.
#ifdef Q_OS_WIN
using PollEntry = WSAPOLLFD;

qintptr openSocket(int type)
{
    static const bool started = [] {
        WSADATA data{};
        return ::WSAStartup(MAKEWORD(2, 2), &data) == 0;
    }();
    if (!started) {
        return -1;
    }
    const SOCKET made = ::socket(AF_INET, type, 0);
    if (made == INVALID_SOCKET) {
        return -1;
    }
    u_long nonBlocking = 1;
    ::ioctlsocket(made, FIONBIO, &nonBlocking);
    return static_cast<qintptr>(made);
}

void closeSocket(qintptr socket)
{
    ::closesocket(static_cast<SOCKET>(socket));
}

bool connectIsUnderWay()
{
    return ::WSAGetLastError() == WSAEWOULDBLOCK;
}

bool nothingYet()
{
    return ::WSAGetLastError() == WSAEWOULDBLOCK;
}

int pollSockets(std::vector<PollEntry>& entries, int milliseconds)
{
    return ::WSAPoll(entries.data(), static_cast<ULONG>(entries.size()), milliseconds);
}

PollEntry pollEntry(qintptr socket, short events)
{
    return {.fd = static_cast<SOCKET>(socket), .events = events, .revents = 0};
}

qint64 receive(qintptr socket, char* buffer, qint64 size)
{
    return ::recv(static_cast<SOCKET>(socket), buffer, static_cast<int>(size), 0);
}

qint64 sendAll(qintptr socket, const char* data, qint64 size)
{
    return ::send(static_cast<SOCKET>(socket), data, static_cast<int>(size), 0);
}

int connectTo(qintptr socket, const sockaddr_in& to)
{
    return ::connect(static_cast<SOCKET>(socket), reinterpret_cast<const sockaddr*>(&to), sizeof to);
}

int pendingError(qintptr socket)
{
    int error = 0;
    int size = sizeof error;
    ::getsockopt(static_cast<SOCKET>(socket), SOL_SOCKET, SO_ERROR, reinterpret_cast<char*>(&error), &size);
    return error;
}
#else
using PollEntry = pollfd;

qintptr openSocket(int type)
{
    return ::socket(AF_INET, type | SOCK_NONBLOCK | SOCK_CLOEXEC, 0);
}

void closeSocket(qintptr socket)
{
    ::close(static_cast<int>(socket));
}

bool connectIsUnderWay()
{
    return errno == EINPROGRESS;
}

bool nothingYet()
{
    return errno == EAGAIN || errno == EINTR;
}

int pollSockets(std::vector<PollEntry>& entries, int milliseconds)
{
    const int result = ::poll(entries.data(), entries.size(), milliseconds);
    return result < 0 && errno == EINTR ? 0 : result;
}

PollEntry pollEntry(qintptr socket, short events)
{
    return {.fd = static_cast<int>(socket), .events = events, .revents = 0};
}

qint64 receive(qintptr socket, char* buffer, qint64 size)
{
    return ::recv(static_cast<int>(socket), buffer, static_cast<size_t>(size), 0);
}

qint64 sendAll(qintptr socket, const char* data, qint64 size)
{
    return ::send(static_cast<int>(socket), data, static_cast<size_t>(size), 0);
}

int connectTo(qintptr socket, const sockaddr_in& to)
{
    return ::connect(static_cast<int>(socket), reinterpret_cast<const sockaddr*>(&to), sizeof to);
}

int pendingError(qintptr socket)
{
    int error = 0;
    socklen_t size = sizeof error;
    ::getsockopt(static_cast<int>(socket), SOL_SOCKET, SO_ERROR, &error, &size);
    return error;
}
#endif

// The system description's object, 1.3.6.1.2.1.1.1.0, as it stands in an SNMP message.
const QByteArray sysDescrOid = QByteArray::fromHex("06082b06010201010100");

bool isUdpAsk(ServiceAsk ask)
{
    switch (ask) {
    case ServiceAsk::Connect:
    case ServiceAsk::Greeting:
    case ServiceAsk::Http:
    case ServiceAsk::Https:
        return false;
    case ServiceAsk::Dns:
    case ServiceAsk::Ntp:
    case ServiceAsk::Snmp:
    case ServiceAsk::Mdns:
    case ServiceAsk::Upnp:
    case ServiceAsk::Empty:
        break;
    case ServiceAsk::Fingerprint:
        return false;
    }
    return true;
}

// A socket that is closed however the probe ends.
class Descriptor
{
public:
    Descriptor() = default;
    explicit Descriptor(qintptr descriptor)
        : m_descriptor(descriptor)
    {
    }
    ~Descriptor() { close(); }
    Descriptor(const Descriptor&) = delete;
    Descriptor& operator=(const Descriptor&) = delete;
    Descriptor(Descriptor&& other) noexcept
        : m_descriptor(other.m_descriptor)
    {
        other.m_descriptor = -1;
    }
    Descriptor& operator=(Descriptor&& other) noexcept
    {
        if (this != &other) {
            close();
            m_descriptor = other.m_descriptor;
            other.m_descriptor = -1;
        }
        return *this;
    }
    qintptr get() const { return m_descriptor; }
    void close()
    {
        if (m_descriptor >= 0) {
            closeSocket(m_descriptor);
            m_descriptor = -1;
        }
    }

private:
    qintptr m_descriptor = -1;
};

sockaddr_in target(quint32 address, quint16 port)
{
    sockaddr_in to{};
    to.sin_family = AF_INET;
    to.sin_port = htons(port);
    to.sin_addr.s_addr = htonl(address);
    return to;
}

// Waits for `events` on the open sockets that are not done yet, until each has them, the time is up, or Stop;
// `onEvent` handles a socket that has them and says whether it is done with it.
template <typename OnEvent>
void waitFor(const std::vector<Descriptor>& sockets, std::vector<bool> done, short events, int milliseconds,
             const std::atomic<bool>& stopped, OnEvent onEvent)
{
    QElapsedTimer clock;
    clock.start();
    for (size_t at = 0; at < sockets.size(); ++at) {
        done[at] = done[at] || sockets[at].get() < 0;
    }
    while (clock.elapsed() < milliseconds && !stopped.load()) {
        std::vector<PollEntry> waiting;
        std::vector<size_t> which;
        for (size_t at = 0; at < sockets.size(); ++at) {
            if (!done[at]) {
                waiting.push_back(pollEntry(sockets[at].get(), events));
                which.push_back(at);
            }
        }
        if (waiting.empty()) {
            return;
        }
        const int left = static_cast<int>(milliseconds - clock.elapsed());
        if (pollSockets(waiting, std::clamp(left, 1, pollSlice)) < 0) {
            return;
        }
        for (size_t at = 0; at < waiting.size(); ++at) {
            if (waiting[at].revents != 0) {
                done[which[at]] = onEvent(which[at], waiting[at].revents);
            }
        }
    }
}

// The row of a fingerprint's port before its conversation: the port's own type names it ("SMTPS (465)"); a port
// without one takes the fingerprint's type ("HTTPS (2222)").
DeviceService fingerprintRow(const ServiceRequest& request)
{
    const ServiceType& own = typeForPort(request.port);
    const ServiceType& shown = own.key != QLatin1String("generic") ? own : serviceType(request.fingerprint.type);
    return {.name = shown.name, .kind = shown.kind, .port = request.port, .protocol = DeviceService::Protocol::Tcp,
            .banner = {}, .recognized = {}};
}

// The TCP ports of one batch: connects to all of them at once, then reads the greetings of those that have one, then
// holds the conversations of the fingerprints; `opened` is called when the open ports are known, before those.
void askTcp(quint32 address, const QList<ServiceRequest>& requests, const std::vector<int>& batch, int milliseconds,
            const std::atomic<bool>& stopped, std::vector<std::optional<DeviceService>>& found,
            const std::function<void()>& opened)
{
    std::vector<Descriptor> sockets(batch.size());
    std::vector<bool> connected(batch.size(), false);
    for (size_t at = 0; at < batch.size(); ++at) {
        const ServiceRequest& request = requests.at(batch[at]);
        Descriptor socket(openSocket(SOCK_STREAM));
        if (socket.get() < 0) {
            continue;
        }
        const sockaddr_in to = target(address, request.port);
        if (connectTo(socket.get(), to) == 0) {
            connected[at] = true;
        } else if (!connectIsUnderWay()) {
            continue;
        }
        sockets[at] = std::move(socket);
    }
    // Sockets already connected need no wait.
    waitFor(sockets, connected, POLLOUT, milliseconds, stopped, [&](size_t at, short) {
        connected[at] = pendingError(sockets[at].get()) == 0;
        return true;
    });

    std::vector<Descriptor> greeting(batch.size());
    std::vector<QByteArray> greetings(batch.size());
    bool anyFingerprint = false;
    for (size_t at = 0; at < batch.size(); ++at) {
        if (!connected[at]) {
            continue;
        }
        const ServiceRequest& request = requests.at(batch[at]);
        DeviceService service{.name = request.name,
                              .kind = request.kind,
                              .port = request.port,
                              .protocol = DeviceService::Protocol::Tcp,
                              .banner = {}};
        if (request.ask == ServiceAsk::Greeting) {
            greeting[at] = std::move(sockets[at]);
        } else {
            sockets[at].close();
        }
        if (request.ask == ServiceAsk::Fingerprint) {
            // The port is open: its row shows now; the conversation, below, adds the fingerprint to it (B10.6).
            service = fingerprintRow(request);
            anyFingerprint = true;
        }
        if (request.ask == ServiceAsk::Http || request.ask == ServiceAsk::Https) {
            // The server's own name from its answer to a HEAD request, as before 1.0.32.
            const std::optional<DeviceService> web =
                webService(address, request.port, request.ask == ServiceAsk::Https, milliseconds);
            if (!web) {
                continue;
            }
            service.banner = web->banner;
        }
        found[static_cast<size_t>(batch[at])] = service;
    }
    waitFor(greeting, std::vector<bool>(batch.size(), false), POLLIN, milliseconds, stopped, [&](size_t at, short) {
        char buffer[512];
        const qint64 received = receive(greeting[at].get(), buffer, sizeof buffer);
        if (received > 0) {
            greetings[at].append(buffer, received);
        }
        // A greeting ends with its first line; a closed or failed connection has said all it will.
        return received <= 0 || greetings[at].contains('\n');
    });
    for (size_t at = 0; at < batch.size(); ++at) {
        if (greeting[at].get() >= 0) {
            found[static_cast<size_t>(batch[at])]->banner = greetingText(greetings[at]);
        }
    }
    if (!anyFingerprint) {
        return;
    }
    if (opened) {
        opened();
    }
    // The conversations, one port after the other: a port that holds one to the end gets the service's name on its
    // row; one that does not keeps the name with "not recognized": "HTTPS (8096) Emby, not recognized" (the owner).
    for (size_t at = 0; at < batch.size() && !stopped.load(); ++at) {
        const ServiceRequest& request = requests.at(batch[at]);
        std::optional<DeviceService>& row = found[static_cast<size_t>(batch[at])];
        if (request.ask != ServiceAsk::Fingerprint || !row) {
            continue;
        }
        const std::optional<Recognition> recognized =
            converse(address, request.port, request.fingerprint, milliseconds, stopped);
        if (!recognized) {
            // The port answered, the conversation did not match: the row says so (the owner, 3 December 2026).
            if (!stopped.load()) {
                row->unrecognized = request.fingerprint.name;
            }
            continue;
        }
        row->recognized = request.fingerprint.name;
        row->shown = recognized->shown;
        row->banner = recognized->banner;
        if (recognized->web) {
            // A web page opens the way it was talked to.
            const QString webKey = recognized->secure ? QStringLiteral("https") : QStringLiteral("http");
            const ServiceType& web = serviceType(webKey);
            row->name = web.name;
            row->kind = web.kind;
        }
    }
}

} // namespace

QList<DeviceService> answered(const QList<ServiceRequest>& requests,
                              const std::vector<std::optional<DeviceService>>& found)
{
    const auto isFingerprint = [&](size_t at) {
        return found[at] && at < static_cast<size_t>(requests.size())
               && requests.at(static_cast<qsizetype>(at)).ask == ServiceAsk::Fingerprint;
    };
    const auto samePort = [](const DeviceService& one, const DeviceService& other) {
        return one.port == other.port && one.protocol == other.protocol;
    };
    QList<DeviceService> services;
    std::vector<bool> merged(found.size(), false);
    for (size_t at = 0; at < found.size(); ++at) {
        if (!found[at] || merged[at]) {
            continue;
        }
        if (!isFingerprint(at)) {
            services.append(*found[at]);
            continue;
        }
        // The fingerprints of one port make one row: the ones that matched, or one "not recognized" row once every
        // conversation on it failed (the owner, 5 December 2026).
        QList<DeviceService> matched;
        bool allFailed = true;
        for (size_t other = at; other < found.size(); ++other) {
            if (!isFingerprint(other) || !samePort(*found[other], *found[at])) {
                continue;
            }
            merged[other] = true;
            if (!found[other]->recognized.isEmpty()) {
                matched.append(*found[other]);
            }
            allFailed = allFailed && !found[other]->unrecognized.isEmpty();
        }
        if (!matched.isEmpty()) {
            services.append(matched);
            continue;
        }
        DeviceService row = *found[at];
        if (!allFailed) {
            row.unrecognized.clear();
        }
        services.append(row);
    }
    return services;
}

namespace {

QString bannerOf(ServiceAsk ask, const QByteArray& answer)
{
    switch (ask) {
    case ServiceAsk::Snmp:
        return snmpDescription(answer);
    case ServiceAsk::Upnp:
        return serverHeader(answer);
    default:
        break;
    }
    return {};
}

// The UDP ports of one batch: sends every question at once; a port that answers is there.
void askUdp(quint32 address, const QList<ServiceRequest>& requests, const std::vector<int>& batch, int milliseconds,
            const std::atomic<bool>& stopped, std::vector<std::optional<DeviceService>>& found)
{
    std::vector<Descriptor> sockets(batch.size());
    for (size_t at = 0; at < batch.size(); ++at) {
        const ServiceRequest& request = requests.at(batch[at]);
        Descriptor socket(openSocket(SOCK_DGRAM));
        if (socket.get() < 0) {
            continue;
        }
        const sockaddr_in to = target(address, request.port);
        if (connectTo(socket.get(), to) != 0) {
            continue;
        }
        const ServiceAsk ask = isUdpAsk(request.ask) ? request.ask : ServiceAsk::Empty;
        const QByteArray question = udpQuestion(ask);
        if (sendAll(socket.get(), question.constData(), question.size()) < 0) {
            continue;
        }
        sockets[at] = std::move(socket);
    }
    waitFor(sockets, std::vector<bool>(batch.size(), false), POLLIN, milliseconds, stopped, [&](size_t at, short) {
        QByteArray answer(4096, Qt::Uninitialized);
        const qint64 received = receive(sockets[at].get(), answer.data(), answer.size());
        // A port nobody listens on answers with an error (ICMP "port unreachable"): it is not there.
        if (received < 0) {
            return !nothingYet();
        }
        answer.truncate(received);
        const ServiceRequest& request = requests.at(batch[at]);
        auto& slot = found[static_cast<size_t>(batch[at])];
        // A port that also answered on TCP is already there, as one service.
        if (!slot) {
            slot = DeviceService{.name = request.name,
                                 .kind = request.kind,
                                 .port = request.port,
                                 .protocol = DeviceService::Protocol::Udp,
                                 .banner = bannerOf(request.ask, answer)};
        }
        return true;
    });
}

} // namespace

QList<ServiceRequest> requestsOf(const ServiceEntry& service)
{
    QList<ServiceRequest> requests;
    if (!service.problem().isEmpty()) {
        return requests;
    }
    const ServiceType& type = serviceType(service.type);
    ServiceRequest each{.name = service.name.trimmed(), .kind = type.kind, .ask = type.ask};
    // A service with a conversation is a fingerprint (D-016): the conversation recognizes it, by its own name.
    if (service.converses()) {
        each.ask = ServiceAsk::Fingerprint;
        each.fingerprint = service.conversation();
    }
    for (const PortLine& line : service.lines) {
        // A conversation runs only on TCP (B10.6): a UDP line is asked as its service type says.
        ServiceRequest asked = each;
        if (line.protocol == ServiceProtocol::Udp && asked.ask == ServiceAsk::Fingerprint) {
            asked.ask = type.ask;
            asked.fingerprint = {};
        }
        for (const quint16 port : readPortList(line.ports).ports()) {
            asked.port = port;
            asked.protocol = line.protocol;
            requests.append(asked);
        }
    }
    return requests;
}

QList<DeviceService> askServices(quint32 address, const QList<ServiceRequest>& requests, int milliseconds, int atOnce,
                                 const std::atomic<bool>& stopped,
                                 const std::function<void(const QList<DeviceService>&)>& opened)
{
    std::vector<std::optional<DeviceService>> found(static_cast<size_t>(requests.size()));
    std::vector<int> tcp;
    std::vector<int> udp;
    for (int at = 0; at < requests.size(); ++at) {
        if (requests.at(at).protocol != ServiceProtocol::Udp) {
            tcp.push_back(at);
        }
        if (requests.at(at).protocol != ServiceProtocol::Tcp) {
            udp.push_back(at);
        }
    }
    const size_t step = static_cast<size_t>(std::max(atOnce, 1));
    for (size_t from = 0; from < tcp.size() && !stopped.load(); from += step) {
        const std::vector<int> batch(tcp.begin() + static_cast<long>(from),
                                     tcp.begin() + static_cast<long>(std::min(from + step, tcp.size())));
        askTcp(address, requests, batch, milliseconds, stopped, found, [&requests, &found, &opened] {
            if (opened) {
                opened(answered(requests, found));
            }
        });
    }
    for (size_t from = 0; from < udp.size() && !stopped.load(); from += step) {
        const std::vector<int> batch(udp.begin() + static_cast<long>(from),
                                     udp.begin() + static_cast<long>(std::min(from + step, udp.size())));
        askUdp(address, requests, batch, milliseconds, stopped, found);
    }
    return answered(requests, found);
}

int portsAtOnce(int devices)
{
#ifdef Q_OS_WIN
    const qint64 room = windowsPorts - filesKeptFree;
    return static_cast<int>(std::clamp<qint64>(room / std::max(devices, 1), 1, mostPortsAtOnce));
#else
    rlimit limit{};
    if (::getrlimit(RLIMIT_NOFILE, &limit) != 0) {
        return 1;
    }
    if (limit.rlim_cur != RLIM_INFINITY && limit.rlim_cur < limit.rlim_max && limit.rlim_cur < mostFiles) {
        rlimit raised = limit;
        raised.rlim_cur = limit.rlim_max == RLIM_INFINITY ? mostFiles : std::min(limit.rlim_max, mostFiles);
        if (::setrlimit(RLIMIT_NOFILE, &raised) == 0) {
            limit = raised;
        }
    }
    const rlim_t files = limit.rlim_cur == RLIM_INFINITY ? mostFiles : std::min(limit.rlim_cur, mostFiles);
    const rlim_t room = files > static_cast<rlim_t>(filesKeptFree) ? files - filesKeptFree : 0;
    const rlim_t each = room / static_cast<rlim_t>(std::max(devices, 1));
    return static_cast<int>(std::clamp<rlim_t>(each, 1, mostPortsAtOnce));
#endif
}

QString greetingText(const QByteArray& greeting)
{
    QByteArray line = greeting.split('\n').value(0).trimmed();
    if (line.startsWith("SSH-")) {
        return QString::fromLatin1(line);
    }
    if (line.size() >= 3 && std::all_of(line.cbegin(), line.cbegin() + 3, [](char c) { return c >= '0' && c <= '9'; })) {
        // "220 mail.example.com ESMTP"; "220-" starts a greeting of more lines.
        line.remove(0, 3);
        if (line.startsWith('-')) {
            line.remove(0, 1);
        }
    } else if (line.startsWith("+OK")) {
        line.remove(0, 3);
    } else if (line.startsWith("* OK")) {
        line.remove(0, 4);
        line = line.trimmed();
        // "[CAPABILITY IMAP4rev1 ...]" lists what the server can do, which is not its name.
        if (line.startsWith('[') && line.contains(']')) {
            line.remove(0, line.indexOf(']') + 1);
        }
    }
    return QString::fromLatin1(line).trimmed();
}

QString snmpDescription(const QByteArray& answer)
{
    const qsizetype oid = answer.indexOf(sysDescrOid);
    qsizetype at = oid + sysDescrOid.size();
    if (oid < 0 || at + 2 > answer.size() || static_cast<unsigned char>(answer.at(at)) != 0x04) {
        return {};
    }
    ++at;
    qsizetype length = static_cast<unsigned char>(answer.at(at++));
    if (length & 0x80) {
        const int bytes = static_cast<int>(length & 0x7f);
        if (bytes < 1 || bytes > 2 || at + bytes > answer.size()) {
            return {};
        }
        length = 0;
        for (int byte = 0; byte < bytes; ++byte) {
            length = (length << 8) | static_cast<unsigned char>(answer.at(at++));
        }
    }
    if (at + length > answer.size()) {
        return {};
    }
    const QByteArray text = answer.mid(at, length);
    return QString::fromUtf8(text.split('\n').value(0)).trimmed();
}

QByteArray udpQuestion(ServiceAsk ask)
{
    switch (ask) {
    case ServiceAsk::Dns:
        // Who are the name servers of the root: any name server answers it, even with a refusal.
        return QByteArray::fromHex("434901000001000000000000" "00" "0002" "0001");
    case ServiceAsk::Ntp: {
        // A client's time request: version 4, mode 3.
        QByteArray request(48, '\0');
        request[0] = 0x23;
        return request;
    }
    case ServiceAsk::Snmp:
        // GetRequest for 1.3.6.1.2.1.1.1.0 (the system description), SNMP version 1, community "public".
        return QByteArray::fromHex("302602010004067075626c6963a019020101020100020100300e300c" "06082b06010201010100" "0500");
    case ServiceAsk::Mdns:
        // Which services do you announce: asked from another port than 5353, the device answers this port alone.
        return QByteArray::fromHex("435000000001000000000000"
                                   "095f7365727669636573" "075f646e732d7364" "045f756470" "056c6f63616c" "00"
                                   "000c" "0001");
    case ServiceAsk::Upnp:
        return QByteArrayLiteral("M-SEARCH * HTTP/1.1\r\nHOST: 239.255.255.250:1900\r\nMAN: \"ssdp:discover\"\r\n"
                                 "MX: 1\r\nST: ssdp:all\r\n\r\n");
    case ServiceAsk::Connect:
    case ServiceAsk::Greeting:
    case ServiceAsk::Http:
    case ServiceAsk::Https:
    case ServiceAsk::Empty:
    case ServiceAsk::Fingerprint:
        break;
    }
    return {};
}

} // namespace chrono_ip_scanner
