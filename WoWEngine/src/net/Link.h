// A connection between the two players (docs/NETWORK.md Phase 3): direct (a TCP connection one way or the other)
// or through a relay server, one interface either way. Messages are framed: a u32 length (of what follows), a u8
// type and the body. Types from 0xE0 are the link's and the relay's own; the rest are the session's and pass
// through a relay unchanged. A keep-alive goes each second, so a silent connection can be told from a lost one.
#pragma once
#include "net/Socket.h"

#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace wow::net
{
    struct Message { uint8_t type = 0; std::vector<uint8_t> body; };

    // The relay's messages (src/relay): asked of it, and its answers
    enum RelayType : uint8_t
    {
        RelayHost = 0xE0,       // client: host a game; body: the game's description (shown in the list)
        RelayJoin = 0xE1,       // client: join the game with this code; body: the code
        RelayList = 0xE2,       // client: the open games, please
        RelayCode = 0xE8,       // relay: your game's code; body: the code
        RelayPaired = 0xE9,     // relay: the other player is here; from now on everything goes to them
        RelayGames = 0xEA,      // relay: the list; body: count u16, each (code, description) as u16-length strings
        RelayError = 0xEB,      // relay: refused; body: why (text)
        KeepAlive = 0xF0,
    };

    constexpr uint32_t MaxMessage = 8u << 20;   // 8 MB: a start file is well under 1 MB

    // Frames written and read (the relay uses the same)
    void WriteFrame(std::vector<uint8_t>& out, uint8_t type, const std::vector<uint8_t>& body);
    // a whole frame from the front of the buffer, its bytes taken; nothing if it hasn't all come; error set for a
    // frame too large (the connection should be dropped)
    std::optional<Message> ReadFrame(std::vector<uint8_t>& buffer, bool& error);
    std::optional<Message> TakeFrame(TcpSocket& socket, bool& error);

    class Link
    {
    public:
        // A direct connection, made or accepted
        static std::unique_ptr<Link> Direct(std::unique_ptr<TcpSocket> socket);
        // Through a relay: hosting (the relay gives a code) or joining a code
        static std::unique_ptr<Link> ViaRelayHost(std::unique_ptr<TcpSocket> socket, const std::string& description);
        static std::unique_ptr<Link> ViaRelayJoin(std::unique_ptr<TcpSocket> socket, const std::string& code);

        // Each update: sends and reads; keeps the connection alive
        void Pump(uint64_t nowMs);
        // the other player's messages (the link's and the relay's own are taken here)
        std::optional<Message> Receive();
        void Send(uint8_t type, const std::vector<uint8_t>& body);

        // Ready: the other player is there (connected directly, or paired by the relay)
        bool Ready() const { return ready && !Closed(); }
        bool Closed() const { return closed || socket->Closed(); }
        std::string Error() const { return !error.empty() ? error : socket->Error(); }
        const std::string& Code() const { return code; }        // a relayed host's code
        bool Relayed() const { return relayed; }
        // milliseconds since anything came from the other end
        uint64_t Silence(uint64_t nowMs) const { return nowMs > heard ? nowMs - heard : 0; }

    private:
        std::unique_ptr<TcpSocket> socket;
        bool ready = false, closed = false, relayed = false;
        std::string error, code;
        std::vector<Message> inbox;
        uint64_t heard = 0, sentAt = 0;
        bool started = false;
        std::vector<uint8_t> pendingHello;      // the relay request, sent once connected
    };
}
