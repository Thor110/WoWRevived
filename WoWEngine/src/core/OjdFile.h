// (round 491, V034-PLAN.md 1.7j, docs/MODERN.md "OJD editor") The four .ojd files as one kind of document.
//
// TEXT.ojd, AI.ojd, OBJ.ojd and SFX.ojd share one record form: 0xFF, a u16 line number (the game skips it), an i16
// opcode, then the opcode's body. What differs is the opcodes and their bodies (this file's schemas, from each
// loader: TEXT 0x414410, AI 0x441580, OBJ 0x437750, SFX 0x463D10), how records group (a text by its id, a sound from
// its opcode 1, a unit type from its opcode 15, a graphics id from its opcode 0, a side's sector's sites) and the
// limits the original's tables set. Every record is kept as its bytes, so an untouched file writes back the same;
// an edited record is written again from its fields.
#pragma once
#include <cstdint>
#include <span>
#include <string>
#include <vector>

namespace wow
{
    struct OjdFile
    {
        enum Kind { Text = 0, Ai = 1, Obj = 2, Sfx = 3 };
        static constexpr int Kinds = 4;
        static const char* FileName(Kind kind);          // "TEXT.ojd" ...

        struct Record
        {
            uint16_t line = 0;
            int16_t op = 0;
            std::vector<uint8_t> body;
        };
        Kind kind = Text;
        std::vector<Record> records;
        std::vector<uint8_t> tail;                       // anything after the last whole record (kept as it is)

        // Throws FormatError on an opcode the kind's loader doesn't know or a record past the end.
        static OjdFile Parse(Kind kind, std::span<const uint8_t> data);
        std::vector<uint8_t> Write() const;
        std::string Bytes(size_t record, size_t most = 40) const;   // "FF 0D 00 / 00 00 / 01 00 ..."

        // An opcode's fields: 'h' i16, 'H' u16, 'b' u8, 'f' f32, 'S' a string with its u16 length (the NUL counted)
        struct Field { char type; const char* label; };
        struct OpInfo
        {
            const char* name = nullptr;      // nullptr: an opcode the loader doesn't know
            const char* about = "";
            std::vector<Field> fields;
            // what a field's number points at in another file (-1 none): 'T' a text id, 'S' a sound id, 'U' a unit type
            int refField = -1;
            char refKind = 0;
        };
        static const OpInfo& Info(Kind kind, int op);
        static int MaxOp(Kind kind);

        // A record's fields as text (numbers, strings with bytes below 0x20 as \xNN), and written back from text.
        std::vector<std::string> Values(size_t record) const;
        // Sets a field from typed text; false (and nothing changed) if the text isn't that field's kind of value.
        bool SetValue(size_t record, size_t field, const std::string& text);
        int Number(size_t record, size_t field) const;      // a number field's value (a float's as an int)

        // Groups: what a record belongs to (a text's id, a sound, a unit type, a graphics id, a sector ...)
        enum GroupKind { None = 0, TextId, Sound, Unit, GraphicsId, Sector, DayTime, Arrow, AiType, AiSites, Setting };
        struct Group { GroupKind kind = None; int key = 0; };
        std::vector<Group> GroupsOf() const;              // one a record
        std::vector<size_t> RecordsOf(GroupKind kind, int key) const;
        std::vector<int> Keys(GroupKind kind) const;       // each key once, in order

        // A new record of an opcode (its fields zero, strings empty) after `after` (records.size(): at the end);
        // returns its index.
        size_t Insert(size_t after, int op);
        void Remove(size_t record);
        size_t Copy(size_t record);                          // a copy right after it

        // What's past the original's tables (original) or the engine's (else): a line each.
        std::vector<std::string> Problems(bool original) const;
        // one record's (what needs no other record: an id, a value past its table); empty when it's within them
        std::string ProblemOf(size_t record, bool original) const;
    };
}
