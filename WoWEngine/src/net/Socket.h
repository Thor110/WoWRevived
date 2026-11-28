// Plain sockets for the network game (docs/NETWORK.md Phase 3): TCP for the game itself (in order and reliable,
// as the lockstep needs), UDP broadcast to find games on a LAN. Non-blocking throughout: everything is driven by
// Pump(), called once an update, so the game never waits on the network. Windows (Winsock) and POSIX (Linux,
// macOS) in one file; no library beyond the system's.
#pragma once
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace wow::net
{
    // Winsock's start (WSAStartup) on Windows, nothing elsewhere; safe to call more than once
    bool Startup();
    // This machine's address on its network, as others there reach it (the way out to the internet's: a UDP
    // socket pointed at a public address, nothing sent); empty if there's no network
    std::string LocalAddress();

    class TcpSocket
    {
    public:
        ~TcpSocket();
        TcpSocket(const TcpSocket&) = delete;
        TcpSocket& operator=(const TcpSocket&) = delete;

        // Starts connecting to host:port (a name, an IPv4 or IPv6 address); nothing, with a reason, if the name
        // can't be found or a socket can't be made. Connected() says when the connection is made.
        static std::unique_ptr<TcpSocket> Connect(const std::string& host, uint16_t port, std::string& error);

        // The connection's state, read each Pump: still connecting, open, or closed (with a reason)
        bool Connecting() const { return connecting; }
        bool Open() const { return fd >= 0 && !connecting && !closed; }
        bool Closed() const { return closed; }
        const std::string& Error() const { return error; }

        // Queues bytes to send (sent as the connection takes them)
        void Send(const uint8_t* data, size_t size);
        // Sends what's queued and reads what's come, without waiting
        void Pump();
        // What's come so far (the caller takes what it uses with Consume)
        const std::vector<uint8_t>& Received() const { return in; }
        void Consume(size_t n);
        std::string PeerAddress() const;

    private:
        friend class TcpListener;
        explicit TcpSocket(intptr_t s, bool connecting);
        intptr_t fd = -1;
        bool connecting = false, closed = false;
        std::string error;
        std::vector<uint8_t> out, in;
        void Fail(const std::string& why);
    };

    class TcpListener
    {
    public:
        ~TcpListener();
        // Listens on the port, every address (IPv6 with IPv4 too where the system allows, else IPv4)
        static std::unique_ptr<TcpListener> Listen(uint16_t port, std::string& error);
        // A connection that's come in, or nothing
        std::unique_ptr<TcpSocket> Accept();
        uint16_t Port() const { return port; }

    private:
        intptr_t fd = -1;
        uint16_t port = 0;
    };

    // UDP on the LAN: a host's game announced by broadcast, the joining player listening for it
    class UdpSocket
    {
    public:
        ~UdpSocket();
        // bound to the port to hear broadcasts (port 0: any, to send)
        static std::unique_ptr<UdpSocket> Open(uint16_t port, std::string& error);
        void Broadcast(uint16_t port, const std::vector<uint8_t>& data);
        struct Datagram { std::string from; std::vector<uint8_t> data; };
        std::optional<Datagram> Receive();

    private:
        intptr_t fd = -1;
    };
}
