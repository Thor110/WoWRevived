// A player's order, carried out on every machine at the same tick (docs/NETWORK.md Phase 1; the original's command
// records, 0x4460A0 and 0x438C90: docs/network/ORIGINAL-NETWORK.md). Every action a player takes that changes the
// game goes through one: in single player it's carried out at the start of the next update, in a network game at
// the tick the lockstep gives it, on both machines.
//
// MODERN (update 280): an order names the groups or objects it's for, where the original recorded the selection
// as orders of their own (codes 4, 5, 6) and then ordered "the selection": the selection is the player's own, kept
// on their machine, and nothing about it needs to travel.
#pragma once
#include <array>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace wow::game
{
    enum Code : uint16_t
    {
        None = 0,
        // the battle map (the original's codes, where it had one, in the comment)
        BattleMove = 0x10E,         // 0x0E: ids the groups; a, b the point
        BattleForceFire = 0x113,    // 0x13: the same
        BattleAttack = 0x110,       // 0x10: ids the groups; a the object's id
        BattleHalt = 0x120,         // Backspace (0x485610): ids the groups
        BattleStance = 0x121,       // 0x15 / 0x80CE 0-3: ids the groups; a the stance
        BattleRetreat = 0x122,      // 0x15 / 0x80B7: ids the groups
        BattleAbandon = 0x123,      // 0x15 / 0x8067: ids the groups
        BattleGroupMode = 0x124,    // 0x15 / 0x80F3: ids the groups; a the order (Force Fire, a special)
        BattleToMarker = 0x125,     // a reinforcement point clicked: ids the groups; a the point
        BattlePlace = 0x126,        // 0x16: a the builder's ref, b the type, c d e f the two points
        BattleKill = 0x127,         // a construction cancelled from the Build List: a the ref
        BattleReturn = 0x129,       // (a network match) Return to Warmap, both players' battle maps left together
        BattleResolve = 0x12A,
        BattleSuspend = 0x12B,      // (update 283) the popup's Suspend / Resume of a factory in a battle: a its ref      // (a network match) Auto Resolve Battle, agreed: both left, the rest settled
        BattleGroup = 0x12C,        // (update 300, a network match) ids: the units (their ids) made one group, as a
                                    // selection does at once in single player (0x4480F0)
        BattleTakeSide = 0x12D,     // (round 572) a demo battle taken over: a 0 the player's side taken, 1 the other (the
                                    // computer left the side not taken; recorded, so a replay takes it at the same tick)
        BattleUnload = 0x12E,       // (round 573) the popup's Unload (U): ids the groups, whose loaded carriers set their riders down
        BattlePlaceScenery = 0x12F, // (round 583, [Modern] "Build the map's own buildings") a the builder's ref, b the scenery
                                    // type, c d the place
        BattleBuild = 0x128,        // the Build List in a battle: a the action (BuildAction), b the factory's ref, c the type or slot
        // the war map
        MapSend = 0x208,            // 8 / 0x18: a the number of routes; ids each route's counter count, counters, path
                                    // length, path
        MapTime = 0x20A,            // 0xA / 0xB (the other's 0xC / 0xD): a 1 on, 0 off
        MapBuild = 0x216,           // 0x16 / 0x17, the Build List: a the action, b the factory's ref, c the type or slot
        MapSpeed = 0x220,           // the speed slider and the digits: a the speed, b 1 to turn time on too
        MapAdvance = 0x221,         // a click on the calendar: an hour on
        MapRetreat = 0x222,         // the popup's retreat: a the counter
        MapBusy = 0x223,            // the popup's suspend / resume: a the factory's ref, b the queue's busy flag to set
        MapBattle = 0x225,          // (a network match) the battle box's Defend / Attack: a the box's sector
        MapPlaces = 0x226,          // (update 303, a network match) the vehicles' places a look at a sector left: ids by
                                    // fours, the object's ref, the unit's slot, x and y (the floats' bits)
        MapResearch = 0x224,        // the research screen's pick (a network match; single player picks at once): a the item
        // the match (game::Match, docs/NETWORK.md "The match options"), never reaching the maps as they are
        MatchPropose = 0x301,       // a the kind (Match::Kind), b the value: a request for the other player to answer
        MatchAnswer = 0x302,        // a the kind, b 1 accepted, 0 declined
        MatchPause = 0x303,         // a 1 pause, 0 resume (the Either pause, or as the Agreed one asks)
        MatchVisit = 0x304,         // (update 283) a player on a sector's battle map while paused (a 1), or back (a 0)
    };

    struct Command
    {
        uint16_t code = None;
        uint8_t player = 0;                 // who gave it: 0 the host's side (the single player's), 1 the other's
        std::vector<int32_t> ids;           // the groups, counters or objects it's for
        std::array<int32_t, 6> args{};      // a b c d e f

        // little-endian: code u16, player u8, id count u8, args 6 x i32, ids n x i32 (at most 255 ids)
        void Write(std::vector<uint8_t>& out) const;
        // nothing when the data runs out or is malformed (pos left where it was)
        static std::optional<Command> Read(std::span<const uint8_t> data, size_t& pos);
    };
}
