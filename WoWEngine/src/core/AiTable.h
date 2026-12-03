// AI.ojd (loader 0x441580). The same record stream as SFX.ojd and OBJ.ojd: 0xFF, a u16 line number, a u16
// opcode, then its arguments.
//   0  u16 id         starts entry id (the table at 0x518B10, 8 bytes an entry)
//   1  s16            the entry's value (+4)
//   2  s16            the entry's weight; the game scales it by a per-side factor (+0x14 of 0x5187F8 in Human
//                     games, 0x51A0D0 in Martian ones) and keeps a running total
//   3  u16 side       0 Human, 1 Martian: whose the rules that follow are
//   4  u16 list       which list the rules that follow go in
//   5  u16 a, b, c    adds a rule {a, b, c}
//   6  u16 a, b, c, d, e   adds a rule with two more words
// Rules for the side being played go in the lists at 0x518994, the other side's in those at 0x518814 (12 bytes
// a list). What the lists and words mean is for the AI to work out; this only reads them. (Round 431, the formats
// audit: what the words turned out to be, docs/survey/part06.md: "value" is the entry's class (1 combat, 7
// defence), "weight" its strength (times the side's [Tweak] multiplier, 1.0 or 2.0), and "list" the sector whose
// build-site lists the rules go in; the names below are kept as they were.)
#pragma once
#include <cstdint>
#include <map>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace wow
{
    struct AiRule
    {
        uint16_t words[5] = {};
        int count = 3;   // 3 (opcode 5) or 5 (opcode 6)
    };

    struct AiEntry
    {
        int value = 0;
        int weight = 0;  // as stored, before the game's per-side scaling
    };

    struct AiTable
    {
        std::map<int, AiEntry> entries;
        // [side][list]: side 0 Human, 1 Martian
        std::map<int, std::vector<AiRule>> rules[2];

        // Throws FormatError on a malformed file.
        static AiTable Load(std::span<const uint8_t> data);
    };

    // (round 488, V034-PLAN.md 1.7j, docs/MODERN.md "AI tables") the battle map editor's AI tables, and a mod's ai.txt:
    //   tweak <the [Tweak] key> = <value>    a war map AI tweak ("tweak AI Eff Threshold = 0.6")
    //   weight <type> <value>                the strength the computer counts a type at (after the side's multiplier)
    // ';' begins a note; anything else is passed over
    struct AiEdits
    {
        std::map<std::string, double> tweaks;
        std::map<int, int> weights;
        bool Empty() const { return tweaks.empty() && weights.empty(); }
    };
    AiEdits ParseAiEdits(std::string_view text);
    std::string AiEditsText(const AiEdits& edits);
}
