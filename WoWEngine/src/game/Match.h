// A match's rules for the clock and pausing (docs/NETWORK.md "The match options", the owner's, update 278), between
// the lockstep and the maps. Each tick's commands go through Process, on both machines alike: the war map's speed,
// time and Advance Time orders pass, are dropped, are made both players', or become requests, as the options say;
// pausing is the match's own. What it hands on is what the war map carries out. In single player there's no Match.
#pragma once
#include "game/Command.h"

#include <cstdint>
#include <optional>
#include <utility>
#include <string>
#include <vector>

namespace wow::game
{
    enum class SpeedControl : uint8_t
    {
        Original,   // the retail game: time runs when both have it on, at speed 10; the slider does nothing
        Host,       // the host's slider and switch set both games; the other player's are ignored
        Either,     // either player's change goes for both
        Agreed,     // a change is a request; it's carried out for both once the other player accepts
        // (round 361, the owner: "time progress at a prespecified rate ... an option for the host") the clock runs at
        // the host's chosen speed for the whole match: set at the start, kept on, and no player's slider, time
        // switch or Advance Time changes it; the pause rules are their own
        Constant,
    };
    enum class PauseControl : uint8_t
    {
        Off,        // a network game isn't paused (the menus don't stop it)
        Either,     // either player pauses both, either resumes
        Agreed,     // pausing and resuming are requests the other player answers
    };

    struct MatchOptions
    {
        SpeedControl speed = SpeedControl::Agreed;     // (the default since update 290, the owner)
        PauseControl pause = PauseControl::Agreed;
        bool skipBriefings = false;
        int constantSpeed = 5;      // (Constant) the clock's speed, 1-10 (the war map's slider steps)
        // (round 609) the sides' modifiers ([Multiplayer] "Sides"): 0 as the original, the host's faction's units
        // built, researched and armoured by the [Tweak] Friend modifiers and the other's by the Enemy ones (the
        // computer player's help: the joining player's side built 15% faster); 1 even, both by the Friend ones; 2 and
        // up, even with an edge for one faction (game::SideEdge). Kept in the start message's briefings byte (bit 0
        // the briefings, bits 1-4 this), so a match saved before it reads as 0 and plays on as it was.
        int sides = 0;
        // written into the start message (Phase 3) and the multiplayer save
        void Write(std::vector<uint8_t>& out) const;
        static std::optional<MatchOptions> Read(const std::vector<uint8_t>& data, size_t& pos);
    };

    // (round 609) a Sides value's edge: which faction (0 the Humans, 1 the Martians, -1 none) and how much (0.1 =
    // 10%: its build and research times divided by 1.1, its armour times 1.1)
    struct SideEdge { int faction = -1; double amount = 0; };
    SideEdge EdgeOf(int sides);
    constexpr int SidesCount = 7;     // 0-6

    class Match
    {
    public:
        // (Return and Resolve: a battle's Return to Warmap and Auto Resolve Battle, always asked, update 282)
        enum Kind : int32_t { Speed = 1, Time = 2, Advance = 3, Pause = 4, Return = 5, Resolve = 6 };
        // A request waiting for an answer: who asked, what, and since which tick
        struct Request { int from = -1; int kind = 0; int value = 0; uint32_t since = 0; };
        // What happened that a player is told of: a request lapsed or declined, or accepted
        // (update 299) busy: not asked, the other player's question waiting for an answer; asked: put to the other player
        struct Notice { int to = -1; int kind = 0; int value = 0; bool accepted = false; bool lapsed = false; bool blocked = false;
                        bool busy = false; bool asked = false; bool ownBusy = false; };

        Match(MatchOptions options) : opts(options) {}
        const MatchOptions& Options() const { return opts; }

        // The tick's commands (both players', the host's first) to what the maps carry out
        std::vector<Command> Process(const std::vector<Command>& in, uint32_t tick);

        bool Paused() const { return paused; }
        // (update 283) a player on a sector's battle map while paused: the match isn't resumed, the clock not run
        // or sped up, and no battle begun until both are back on the war map
        bool Visiting(int player) const { return player == 0 || player == 1 ? visiting[player] : false; }
        bool AnyVisiting() const { return visiting[0] || visiting[1]; }
        // the request waiting for this player's answer, if any
        std::optional<Request> AskedOf(int player) const;
        std::vector<Notice> TakeNotices() { return std::exchange(notices, {}); }

        // ticks a request waits before it lapses (30 seconds)
        static constexpr uint32_t RequestTicks = 30 * 30;

    private:
        MatchOptions opts;
        bool paused = false;
        bool timeOn = false;
        bool visiting[2] = { false, false };
        bool constantSet = false;           // (Constant) the speed set once at least                // (the Original, Host and Either rules' shared switch)
        std::optional<Request> pending;     // one request at a time: a new one replaces it
        std::vector<Notice> notices;
        void Carry(int kind, int value, std::vector<Command>& out);   // a change made for both players
    };
}
