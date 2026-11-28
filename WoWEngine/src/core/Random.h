// The game's random numbers, as its C runtime made them: MSVC's rand() (x = x * 214013 + 2531011, 15 bits out),
// seeded with srand(timeGetTime()) at start-up (WinMain 0x401AE8) and srand(1) whenever the war map is built
// (0x417DA3), so a campaign's war map draws the same numbers each time. At start-up the game also fills a table
// of 1024 rand() values (0x402780 into dword_4D14A8) that Random(n) (0x4025F0) goes through in turn, giving
// table[i++ & 1023] % (n + 1): 0 to n, both included. Vehicles, puppets and the ISO library use the table; the
// war map (pods 0x41A360, music 0x41B17C, 0x422738, 0x42B34B) and the battle map set-up call rand() directly.
#pragma once
#include <array>
#include <cstdint>

namespace wow::random
{
    inline uint32_t& State() { static uint32_t state = 1; return state; }
    inline void Seed(uint32_t seed) { State() = seed; }                 // srand
    inline int Rand()                                                    // rand: 0-32767
    {
        State() = State() * 214013u + 2531011u;
        return int((State() >> 16) & 0x7FFF);
    }

    struct Table
    {
        std::array<int, 1024> values{};
        uint32_t next = 0;                // dword_4D2580
    };
    inline Table& GameTable() { static Table t; return t; }
    // MODERN FIX (update 279, the network game, docs/NETWORK.md N0.2): a second stream for what's only seen or heard
    // and may be skipped by a local setting or the local view (smoke, emitters, water glints, the counters' blink,
    // the ground's dither, sounds), so the game's own stream above is drawn alike on every machine whatever their
    // settings. The game took these from rand() and the table too; the numbers drawn here are the same kind.
    inline uint32_t& ViewState() { static uint32_t state = 1; return state; }
    inline int ViewRand()                                                // 0-32767
    {
        ViewState() = ViewState() * 214013u + 2531011u;
        return int((ViewState() >> 16) & 0x7FFF);
    }
    inline int ViewRandom(int n) { return n != -1 ? ViewRand() % (n + 1) : 0; }   // 0 to n, as Random(n)
    // (update 283) the game's stream and table as they stand, and put back: a network match's paused look at a
    // sector's battle map is one player's alone, so what it draws comes from a stream of its own
    struct Saved { uint32_t state = 1; Table table; };
    inline Saved Save() { return { State(), GameTable() }; }
    inline void Restore(const Saved& s) { State() = s.state; GameTable() = s.table; }
    // Fills the table from rand() (WGame 0x402630).
    inline void FillTable()
    {
        Table& t = GameTable();
        for (int& v : t.values) v = Rand();
        t.next = 0;
    }
    // A match's start (docs/NETWORK.md N0.3): the stream and the table made from a seed both machines share, in
    // place of the start-up clock
    inline void StartMatch(uint32_t seed) { Seed(seed); FillTable(); }
    // 0x4025F0: the next table value, 0 to n.
    inline int Random(int n)
    {
        Table& t = GameTable();
        int v = t.values[t.next++ & 1023];
        // idiv by n + 1: the remainder keeps the value's sign (never negative) for n under -1 too; n = -1 divides
        // by 0 in the game, 0 here
        return n != -1 ? v % (n + 1) : 0;
    }
}
