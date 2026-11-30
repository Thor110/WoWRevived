#include "net/Socket.h"

#include <algorithm>
#include <cstring>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
using SockLen = int;
namespace
{
    constexpr intptr_t Invalid = intptr_t(INVALID_SOCKET);
    void CloseFd(intptr_t s) { closesocket(SOCKET(s)); }
    int LastError() { return WSAGetLastError(); }
    bool WouldBlock(int e) { return e == WSAEWOULDBLOCK || e == WSAEINPROGRESS || e == WSAEALREADY; }
    void SetNonBlocking(intptr_t s) { u_long on = 1; ioctlsocket(SOCKET(s), FIONBIO, &on); }
    std::string Describe(int e) { return "socket error " + std::to_string(e); }
    bool Reset(int e) { return e == WSAECONNRESET || e == WSAECONNABORTED; }
}
#else
#include <arpa/inet.h>
#include <cerrno>
#include <fcntl.h>
#include <netdb.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <unistd.h>
using SockLen = socklen_t;
namespace
{
    constexpr intptr_t Invalid = -1;
    void CloseFd(intptr_t s) { ::close(int(s)); }
    int LastError() { return errno; }
    bool WouldBlock(int e) { return e == EWOULDBLOCK || e == EAGAIN || e == EINPROGRESS; }
    void SetNonBlocking(intptr_t s) { const int f = fcntl(int(s), F_GETFL, 0); fcntl(int(s), F_SETFL, f | O_NONBLOCK); }
    std::string Describe(int e) { return std::strerror(e); }
    bool Reset(int e) { return e == ECONNRESET || e == EPIPE || e == ECONNABORTED; }
}
#endif

namespace wow::net
{
    namespace
    {
        // (SIGPIPE: a send to a closed connection mustn't end the program)
#ifdef MSG_NOSIGNAL
        constexpr int SendFlags = MSG_NOSIGNAL;
#else
        constexpr int SendFlags = 0;
#endif
    }

    bool Startup()
    {
#ifdef _WIN32
        static bool started = false;
        if (!started)
        {
            WSADATA data;
            started = WSAStartup(MAKEWORD(2, 2), &data) == 0;
        }
        return started;
#else
        return true;
#endif
    }

    std::string LocalAddress()
    {
        Startup();
        const intptr_t s = intptr_t(socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP));
        if (s == Invalid) return {};
        const auto ss = decltype(socket(0, 0, 0))(s);
        sockaddr_in a{};
        a.sin_family = AF_INET;
        a.sin_port = htons(53);
        inet_pton(AF_INET, "192.0.2.1", &a.sin_addr);     // (TEST-NET-1: never answers, and nothing is sent)
        std::string out;
        if (connect(ss, reinterpret_cast<sockaddr*>(&a), sizeof a) == 0)
        {
            sockaddr_in mine{};
            SockLen len = sizeof mine;
            char host[INET_ADDRSTRLEN] = {};
            if (getsockname(ss, reinterpret_cast<sockaddr*>(&mine), &len) == 0 && inet_ntop(AF_INET, &mine.sin_addr, host, sizeof host))
                out = host;
        }
        CloseFd(s);
        return out == "0.0.0.0" ? std::string() : out;
    }

    // ---- TCP ----

    TcpSocket::TcpSocket(intptr_t s, bool c) : fd(s), connecting(c) {}

    TcpSocket::~TcpSocket()
    {
        if (fd >= 0 && fd != Invalid) CloseFd(fd);
    }

    void TcpSocket::Fail(const std::string& why)
    {
        if (closed) return;
        closed = true;
        connecting = false;
        error = why;
    }

    std::unique_ptr<TcpSocket> TcpSocket::Connect(const std::string& host, uint16_t port, std::string& error)
    {
        Startup();
        addrinfo hints{};
        hints.ai_family = AF_UNSPEC;
        hints.ai_socktype = SOCK_STREAM;
        addrinfo* found = nullptr;
        const std::string service = std::to_string(port);
        if (getaddrinfo(host.c_str(), service.c_str(), &hints, &found) != 0 || !found)
        {
            error = "can't find " + host;
            return nullptr;
        }
        std::unique_ptr<TcpSocket> out;
        for (addrinfo* a = found; a && !out; a = a->ai_next)
        {
            const intptr_t s = intptr_t(socket(a->ai_family, a->ai_socktype, a->ai_protocol));
            if (s == Invalid) continue;
            SetNonBlocking(s);
            int one = 1;
            setsockopt(decltype(socket(0, 0, 0))(s), IPPROTO_TCP, TCP_NODELAY, reinterpret_cast<const char*>(&one), sizeof one);
            const int r = connect(decltype(socket(0, 0, 0))(s), a->ai_addr, SockLen(a->ai_addrlen));
            if (r == 0) out.reset(new TcpSocket(s, false));
            else if (WouldBlock(LastError())) out.reset(new TcpSocket(s, true));
            else CloseFd(s);
        }
        freeaddrinfo(found);
        if (!out) error = "can't connect to " + host + ":" + service;
        return out;
    }

    void TcpSocket::Send(const uint8_t* data, size_t size)
    {
        out.insert(out.end(), data, data + size);
    }

    void TcpSocket::Consume(size_t n)
    {
        in.erase(in.begin(), in.begin() + std::ptrdiff_t(std::min(n, in.size())));
    }

    void TcpSocket::Pump()
    {
        if (closed || fd < 0) return;
        const auto s = decltype(socket(0, 0, 0))(fd);
        if (connecting)
        {
            fd_set w, e;
            FD_ZERO(&w); FD_ZERO(&e);
            FD_SET(s, &w); FD_SET(s, &e);
            timeval none{ 0, 0 };
            if (select(int(fd + 1), nullptr, &w, &e, &none) <= 0) return;
            int err = 0;
            SockLen len = sizeof err;
            getsockopt(s, SOL_SOCKET, SO_ERROR, reinterpret_cast<char*>(&err), &len);
            if (err != 0 || FD_ISSET(s, &e)) { Fail("can't connect: " + Describe(err)); return; }
            connecting = false;
        }
        while (!out.empty())
        {
            const auto n = send(s, reinterpret_cast<const char*>(out.data()), int(std::min<size_t>(out.size(), 1 << 16)), SendFlags);
            if (n > 0) { out.erase(out.begin(), out.begin() + n); continue; }
            if (n < 0 && WouldBlock(LastError())) break;
            // (update 307) a reset is the other side's program closing its end: said so, not as the system's error
            if (const int e = LastError(); Reset(e)) Fail("the other side closed the connection");
            else Fail("the connection was lost (" + Describe(e) + ")");
            return;
        }
        uint8_t buffer[1 << 14];
        for (;;)
        {
            const auto n = recv(s, reinterpret_cast<char*>(buffer), int(sizeof buffer), 0);
            if (n > 0) { in.insert(in.end(), buffer, buffer + n); continue; }
            if (n == 0) { Fail("the other side closed the connection"); return; }
            if (WouldBlock(LastError())) break;
            // (update 307) a reset is the other side's program closing its end: said so, not as the system's error
            if (const int e = LastError(); Reset(e)) Fail("the other side closed the connection");
            else Fail("the connection was lost (" + Describe(e) + ")");
            return;
        }
    }

    std::string TcpSocket::PeerAddress() const
    {
        sockaddr_storage a{};
        SockLen len = sizeof a;
        if (getpeername(decltype(socket(0, 0, 0))(fd), reinterpret_cast<sockaddr*>(&a), &len) != 0) return {};
        char host[NI_MAXHOST] = {};
        if (getnameinfo(reinterpret_cast<sockaddr*>(&a), len, host, sizeof host, nullptr, 0, NI_NUMERICHOST) != 0) return {};
        return host;
    }

    TcpListener::~TcpListener()
    {
        if (fd >= 0 && fd != Invalid) CloseFd(fd);
    }

    std::unique_ptr<TcpListener> TcpListener::Listen(uint16_t port, std::string& error)
    {
        Startup();
        auto tryFamily = [&](int family) -> intptr_t {
            const intptr_t s = intptr_t(socket(family, SOCK_STREAM, IPPROTO_TCP));
            if (s == Invalid) return Invalid;
            const auto ss = decltype(socket(0, 0, 0))(s);
            int one = 1, zero = 0;
            setsockopt(ss, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<const char*>(&one), sizeof one);
            int r;
            if (family == AF_INET6)
            {
                setsockopt(ss, IPPROTO_IPV6, IPV6_V6ONLY, reinterpret_cast<const char*>(&zero), sizeof zero);
                sockaddr_in6 a{};
                a.sin6_family = AF_INET6;      // (the address left zero: any)
                a.sin6_port = htons(port);
                r = bind(ss, reinterpret_cast<sockaddr*>(&a), sizeof a);
            }
            else
            {
                sockaddr_in a{};
                a.sin_family = AF_INET;
                a.sin_addr.s_addr = htonl(INADDR_ANY);
                a.sin_port = htons(port);
                r = bind(ss, reinterpret_cast<sockaddr*>(&a), sizeof a);
            }
            if (r != 0 || listen(ss, 8) != 0) { CloseFd(s); return Invalid; }
            SetNonBlocking(s);
            return s;
        };
        intptr_t s = tryFamily(AF_INET6);
        if (s == Invalid) s = tryFamily(AF_INET);
        if (s == Invalid) { error = "can't listen on port " + std::to_string(port) + " (" + Describe(LastError()) + ")"; return nullptr; }
        auto out = std::unique_ptr<TcpListener>(new TcpListener());
        out->fd = s;
        out->port = port;
        return out;
    }

    std::unique_ptr<TcpSocket> TcpListener::Accept()
    {
        const auto c = accept(decltype(socket(0, 0, 0))(fd), nullptr, nullptr);
        if (intptr_t(c) == Invalid) return nullptr;
        SetNonBlocking(intptr_t(c));
        int one = 1;
        setsockopt(c, IPPROTO_TCP, TCP_NODELAY, reinterpret_cast<const char*>(&one), sizeof one);
        return std::unique_ptr<TcpSocket>(new TcpSocket(intptr_t(c), false));
    }

    // ---- UDP ----

    UdpSocket::~UdpSocket()
    {
        if (fd >= 0 && fd != Invalid) CloseFd(fd);
    }

    std::unique_ptr<UdpSocket> UdpSocket::Open(uint16_t port, std::string& error)
    {
        Startup();
        const intptr_t s = intptr_t(socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP));
        if (s == Invalid) { error = "can't make a UDP socket"; return nullptr; }
        const auto ss = decltype(socket(0, 0, 0))(s);
        int one = 1;
        setsockopt(ss, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<const char*>(&one), sizeof one);
        setsockopt(ss, SOL_SOCKET, SO_BROADCAST, reinterpret_cast<const char*>(&one), sizeof one);
        sockaddr_in a{};
        a.sin_family = AF_INET;
        a.sin_addr.s_addr = htonl(INADDR_ANY);
        a.sin_port = htons(port);
        if (bind(ss, reinterpret_cast<sockaddr*>(&a), sizeof a) != 0) { CloseFd(s); error = "can't use UDP port " + std::to_string(port); return nullptr; }
        SetNonBlocking(s);
        auto out = std::unique_ptr<UdpSocket>(new UdpSocket());
        out->fd = s;
        return out;
    }

    void UdpSocket::Broadcast(uint16_t port, const std::vector<uint8_t>& data)
    {
        sockaddr_in a{};
        a.sin_family = AF_INET;
        a.sin_addr.s_addr = htonl(INADDR_BROADCAST);
        a.sin_port = htons(port);
        sendto(decltype(socket(0, 0, 0))(fd), reinterpret_cast<const char*>(data.data()), int(data.size()), 0, reinterpret_cast<sockaddr*>(&a), sizeof a);
    }

    std::optional<UdpSocket::Datagram> UdpSocket::Receive()
    {
        uint8_t buffer[1500];
        sockaddr_in from{};
        SockLen len = sizeof from;
        const auto n = recvfrom(decltype(socket(0, 0, 0))(fd), reinterpret_cast<char*>(buffer), int(sizeof buffer), 0, reinterpret_cast<sockaddr*>(&from), &len);
        if (n <= 0) return std::nullopt;
        char host[INET_ADDRSTRLEN] = {};
        inet_ntop(AF_INET, &from.sin_addr, host, sizeof host);
        return Datagram{ host, std::vector<uint8_t>(buffer, buffer + n) };
    }
}
