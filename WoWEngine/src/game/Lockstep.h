// The lockstep (docs/NETWORK.md Phase 2): both machines run the whole game and exchange only the players'
// commands, a packet a tick each way. What a player orders during tick k is sent for tick k + delay; tick T is run
// only when both players' packets for T are in, and then both machines carry out the same commands, the host's
// first (MODERN FIX: the original paired the two machines' ticks one apart and ran each machine's own records
// first, docs/network/ORIGINAL-NETWORK.md). Each packet carries the sender's state checksum after its last tick,
// so the two machines are compared as they go.
//
// The scheduler knows nothing of the maps or the connection: the caller gives it the local commands and the
// checksum each tick, sends the packets it hands back, and passes on the packets that arrive.
#pragma once
#include "game/Command.h"

#include <cstdint>
#include <map>
#include <optional>
#include <span>
#include <vector>

namespace wow::game
{
    struct Packet
    {
        uint32_t tick = 0;              // the tick the commands are for
        uint8_t player = 0;             // 0 the host, 1 the other
        uint32_t checkedTick = 0;       // the tick the checksum is after (0 with none yet)
        uint64_t checksum = 0;
        std::vector<Command> commands;

        void Write(std::vector<uint8_t>& out) const;
        static std::optional<Packet> Read(std::span<const uint8_t> data);
    };

    class Lockstep
    {
    public:
        // delay: ticks between ordering and carrying out (2 or more covers a round trip of delay x 33 ms)
        Lockstep(int localPlayer, int delay);

        int LocalPlayer() const { return local; }
        int Delay() const { return delay; }
        uint32_t Tick() const { return next; }          // the next tick to run

        // The local player's commands for this tick (sent for Tick() + delay, marked as theirs) and the checksum
        // after the last tick run; the packet to send. Once a tick: called again before the tick runs, it returns
        // nothing new.
        std::optional<Packet> Submit(std::vector<Command> local, uint64_t checksum);
        // A packet from the other machine
        void Receive(Packet p);
        // Both players' commands for the next tick, the host's first, and the tick counted run; nothing while
        // the other's packet isn't in (the wait)
        std::optional<std::vector<Command>> Next();

        // the first tick whose checksums differed (out of step), or nothing
        std::optional<uint32_t> Desync() const { return desync; }

    private:
        int local, delay;
        uint32_t next = 1;                              // ticks are counted from 1
        uint32_t submitted = 0;                         // the last tick a local packet was made for
        std::map<uint32_t, std::vector<Command>> mine, theirs;
        std::map<uint32_t, uint64_t> myChecks, theirChecks;
        std::optional<uint32_t> desync;
        void Compare(uint32_t tick);
    };
}
