// (round 490, V034-PLAN.md 1.7j, docs/MODERN.md "AI editor") AI.ojd as an editable document: every record kept as it
// is, line number and all, so writing it back gives the same bytes, and an edit changes only what it says.
//
// A record is 0xFF, a u16 line number (the game skips it: 3 bytes), an i16 opcode, then the opcode's words (i16):
//   0  type                    a unit type's entry starts (the table at 0x518B10, 696 entries of 8 bytes)
//   1  class                   the type's AI class (0x518B14): 1 combat, 2 constructor, 3 command building, 4 factory,
//                              5 other building, 6 resource facility, 7 defence
//   2  strength                the type's strength (0x518B10), times the side's [Tweak] multiplier as it's read
//   3  side                    0 Humans, 1 Martians: the build sites that follow are that side's
//   4  sector                  the sector whose build-site list they go in (1-30)
//   5  type, x, y              a build site: where a building of that type goes on the sector's battle map
//   6  type, x, y, x2, y2      a build site with a second point (a fence's or wall's run, 451-456)
// The loader is 0x441580 (docs/survey/part06.md 2.10 and 3.2); the AI's use of it, part07.md 2.1.
#pragma once
#include <cstdint>
#include <span>
#include <string>
#include <vector>

namespace wow
{
    struct AiOjd
    {
        struct Record
        {
            uint16_t line = 0;
            int16_t op = 0;
            std::vector<int16_t> words;
        };
        std::vector<Record> records;

        static int WordsFor(int op);                     // the opcode's words, -1 for one the game doesn't know
        static AiOjd Parse(std::span<const uint8_t> data);   // throws FormatError
        std::vector<uint8_t> Write() const;
        // one record's bytes as the file has them, "FF 0D 00 | 00 00 | 01 00"
        std::string Bytes(size_t record) const;

        // what the records make: each type's entry (its record and its class and strength records, -1 if missing)
        struct TypeEntry { int type = 0; size_t record = 0; int classRecord = -1, strengthRecord = -1; };
        std::vector<TypeEntry> Types() const;
        // the build sites of a side's sector, by record
        std::vector<size_t> Sites(int side, int sector) const;
        int SiteCount(int side) const;

        // A new site after the last of the side's sector (its side and sector records added at the end if it has
        // none yet); two-point for a fence's run. Its line number the one before's plus one (the game doesn't read
        // them). Returns its record.
        size_t AddSite(int side, int sector, int type, int x, int y, bool twoPoint, int x2 = 0, int y2 = 0);
        // a type's entry added at the end of the entries (before the first side record); returns its record
        size_t AddType(int type, int cls, int strength);
        void RemoveSite(size_t record);
        void RemoveType(size_t typeRecord);              // and its class and strength records

        // The limits an edit is kept to. Original: what the game's loader and tables take (ids below 696, classes 1-7,
        // a strength that stays an i16 after the Martian multiplier of 2.0, sectors 1-30, sides 0 and 1, coordinates
        // 0-32767, two points only for fences 451-456). Engine: the engine's own reading, which takes more.
        struct Limits
        {
            int maxType, minClass, maxClass, maxStrength, maxSector;
            bool fencesOnlyTwoPoint;
        };
        static Limits LimitsFor(bool original);
        // what in the document is past those limits, a line each (empty: all within them)
        std::vector<std::string> Problems(bool original) const;
    };
}
