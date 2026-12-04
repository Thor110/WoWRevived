#include "core/OriginalLimits.h"
#include "core/OjdFile.h"
#include "core/AiOjd.h"
#include "core/Bytes.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <algorithm>
#include <map>

namespace wow
{
    namespace
    {
        using F = OjdFile::Field;
        using Op = OjdFile::OpInfo;
        const Op Unknown{};

        // TEXT.ojd (0x414410)
        const std::vector<Op>& TextOps()
        {
            static const std::vector<Op> ops = {
                { "text, Martian games", "A text shown only when the Martians are played (the game loads one side's).", { { 'H', "id" }, { 'S', "text" } } },
                { "text, Human games", "A text shown only when the Humans are played.", { { 'H', "id" }, { 'S', "text" } } },
                { "text", "A text both sides show. \\n in it is a new line, \\t a tab.", { { 'H', "id" }, { 'S', "text" } } },
                { "same as", "Text id is a copy of another text (as it's loaded so far).", { { 'H', "id" }, { 'H', "copy of id" } }, 1, 'T' },
                { "speech", "When the text is shown, this SFX.ojd sound is spoken with it (0x414700).", { { 'H', "id" }, { 'H', "SFX.ojd sound" } }, 1, 'S' },
            };
            return ops;
        }
        // AI.ojd (0x441580)
        const std::vector<Op>& AiOps()
        {
            static const std::vector<Op> ops = {
                { "type", "A unit type's entry starts (the AI table at 0x518B10).", { { 'h', "unit type" } }, 0, 'U' },
                { "class", "What the computer does with the type: 1 combat, 2 constructor, 3 command building, 4 factory, 5 other building, 6 resource facility, 7 defence.", { { 'h', "class" } } },
                { "strength", "What one counts for when the computer weighs forces (times 1.0 in Human games, 2.0 in Martian ones).", { { 'h', "strength" } } },
                { "side", "The sites after it are this side's: 0 the Humans, 1 the Martians.", { { 'h', "side" } } },
                { "sector", "The sites after it are this sector's.", { { 'h', "sector" } } },
                { "site", "Where a building of this type goes on the sector's battle map.", { { 'h', "type" }, { 'h', "x" }, { 'h', "y" } }, 0, 'U' },
                { "site, two points", "A fence's run, from one point to the other.", { { 'h', "type" }, { 'h', "x" }, { 'h', "y" }, { 'h', "x2" }, { 'h', "y2" } }, 0, 'U' },
            };
            return ops;
        }
        // OBJ.ojd (0x437750; the payloads from its switch at 0x43785F)
        const std::vector<Op>& ObjOps()
        {
            static const std::vector<Op> ops = {
                /* 0*/ { "graphics id", "The id the records after it describe: the files registered for it (1-5, 7) and its effect tables (6, 10, 11).", { { 'h', "id" } } },
                /* 1*/ { "graphics class", "The id's class (what kind of picture it is).", { { 'H', "class" } } },
                /* 2*/ { "file", "A picture file registered for the id in both sides' games, with its palette slot.", { { 'S', "file" }, { 'H', "palette slot" } } },
                /* 3*/ { "file, Human games", "The same, only in Human games.", { { 'S', "file" }, { 'H', "palette slot" } } },
                /* 4*/ { "file, Martian games", "The same, only in Martian games.", { { 'S', "file" }, { 'H', "palette slot" } } },
                /* 5*/ { "hotspot", "The point of the next file's pictures that is their place on the map.", { { 'h', "x" }, { 'h', "y" } } },
                /* 6*/ { "effect", "The id's effect entry (0x437A52).", { { 'f', "a" }, { 'f', "b" }, { 'h', "c" }, { 'H', "d" } } },
                /* 7*/ { "load at once", "Not 0: the next file is loaded when the game starts; 0: when it's first used.", { { 'H', "at once" } } },
                /* 8*/ { "sector", "A war map sector: its battle map, four numbers the game skips, and its deposits of the six resources.", { { 'h', "sector" }, { 'S', "battle map" }, { 'h', "skipped" }, { 'h', "skipped" }, { 'h', "skipped" }, { 'h', "skipped" }, { 'h', "deposit 1" }, { 'h', "deposit 2" }, { 'h', "deposit 3" }, { 'h', "deposit 4" }, { 'h', "deposit 5" }, { 'h', "deposit 6" } } },
                /* 9*/ { "time of day", "A time of day's light: its sun's angle and three sets of a name and four numbers.", { { 'h', "index" }, { 'h', "angle" }, { 'S', "set 1" }, { 'f', "1a" }, { 'f', "1b" }, { 'f', "1c" }, { 'f', "1d" }, { 'S', "set 2" }, { 'f', "2a" }, { 'f', "2b" }, { 'f', "2c" }, { 'f', "2d" }, { 'S', "set 3" }, { 'f', "3a" }, { 'f', "3b" }, { 'f', "3c" }, { 'f', "3d" } } },
                /*10*/ { "table ten", "The id's entry in the table at 0x437BB8 (17 numbers).", { { 'h', "1" }, { 'h', "2" }, { 'h', "3" }, { 'h', "4" }, { 'h', "5" }, { 'h', "6" }, { 'h', "7" }, { 'h', "8" }, { 'h', "9" }, { 'h', "10" }, { 'h', "11" }, { 'h', "12" }, { 'h', "13" }, { 'h', "14" }, { 'h', "15" }, { 'h', "16" }, { 'h', "17" } } },
                /*11*/ { "table eleven", "The id's entry in the table at 0x437BE6.", { { 'h', "a" }, { 'f', "b" } } },
                /*12*/ { "unit table twelve", "The unit type's entry in the table at 0x437C87 (8 numbers).", { { 'h', "1" }, { 'h', "2" }, { 'h', "3" }, { 'h', "4" }, { 'h', "5" }, { 'h', "6" }, { 'h', "7" }, { 'h', "8" } } },
                /*13*/ { "unit table thirteen", "The unit type's entry in the table at 0x437D19.", { { 'f', "f" }, { 'h', "a" }, { 'h', "b" }, { 'h', "c" } } },
                /*14*/ { "arrow type", "A kind of arrow the battle map draws: its graphics id and numbers.", { { 'h', "arrow" }, { 'h', "graphics id" }, { 'h', "a" }, { 'h', "b" }, { 'h', "c" }, { 'h', "d" }, { 'f', "f" } } },
                /*15*/ { "unit type", "A unit type's entry starts (the unit table at 0x51A0F0, 1009 entries); the records after it fill it in.", { { 'h', "unit type" } } },
                /*16*/ { "code", "Data whose last four characters are the type's code.", { { 'S', "data" } } },
                /*17*/ { "category", "The category the unit types after it take: 1 vehicles, 2 and up buildings.", { { 'h', "category" } } },
                /*18*/ { "template", "The whole entry copied from another type, then changed by what follows.", { { 'h', "from type" } }, 0, 'U' },
                /*19*/ { "upgrade", "What the type is upgraded to, and a second number.", { { 'h', "upgrade to" }, { 'h', "b" } }, 0, 'U' },
                /*20*/ { "upgrade", "What the type is upgraded to.", { { 'h', "upgrade to" } }, 0, 'U' },
                /*21*/ { "name", "The TEXT.ojd text of the type's name.", { { 'h', "text" } }, 0, 'T' },
                /*22*/ { "info page", "The type's page in the information screens.", { { 'h', "page" } } },
                /*23*/ { "counter frame", "Its frame in the war map counter pictures.", { { 'h', "frame" } } },
                /*24*/ { "+0x28", "A number at +0x28 of the entry.", { { 'h', "value" } } },
                /*25*/ { "scale", "The type's scale: hit points, sizes and parts after it are multiplied by it.", { { 'f', "scale" } } },
                /*26*/ { "faction", "0 Human, 1 Martian, 2 neither (scenery).", { { 'h', "faction" } } },
                /*27*/ { "box", "The box the next part is given.", { { 'h', "x1" }, { 'h', "y1" }, { 'h', "x2" }, { 'h', "y2" } } },
                /*28*/ { "part", "A part of the type's picture (a turret, a leg ...), its last number times the scale.", { { 'h', "a" }, { 'H', "b" }, { 'H', "c" }, { 'H', "d" }, { 'f', "f" } } },
                /*29*/ { "emitter", "A point smoke, fire or shots come from.", { { 'h', "a" }, { 'H', "b" }, { 'H', "c" }, { 'f', "1" }, { 'f', "2" }, { 'f', "3" }, { 'f', "4" } } },
                /*30*/ { "hit points", "Hit points and two sizes, each times the scale.", { { 'H', "hit points" }, { 'H', "size" }, { 'H', "size 2" } } },
                /*31*/ { "current hit points", "The hit points it starts with, times the scale.", { { 'H', "hit points" } } },
                /*32*/ { "vision", "How far it sees.", { { 'H', "vision" } } },
                /*33*/ { "+0x50", "A number at +0x50.", { { 'h', "value" } } },
                /*34*/ { "armour", "Its armour.", { { 'h', "armour" } } },
                /*35*/ { "armour multiplier", "One of the armour's multipliers.", { { 'f', "times" } } },
                /*36*/ { "move class", "The war map links it can take: 0-2 land, 3 sea, 4 any.", { { 'h', "class" } } },
                /*37*/ { "speeds", "A number, its war map speed (a route covers speed x 0.01 map pixels an hour) and another.", { { 'h', "+0x52" }, { 'h', "war map speed" }, { 'h', "+0x56" } } },
                /*38*/ { "speed scales", "Multiply the war map speed and +0x56.", { { 'f', "speed times" }, { 'f', "+0x56 times" } } },
                /*39*/ { "research days", "Days to research it.", { { 'h', "days" } } },
                /*40*/ { "research name", "The TEXT.ojd text of its name in research.", { { 'h', "text" } }, 0, 'T' },
                /*41*/ { "researching text", "The TEXT.ojd text research shows while it's researched.", { { 'h', "text" } }, 0, 'T' },
                /*42*/ { "researched text", "The TEXT.ojd text research shows once it's done.", { { 'h', "text" } }, 0, 'T' },
                /*43*/ { "build days", "Days to build it.", { { 'f', "days" } } },
                /*44*/ { "build days scale", "Multiplies the build days so far.", { { 'f', "times" } } },
                /*45*/ { "upkeep", "What it takes of the three resources each hour.", { { 'f', "1" }, { 'f', "2" }, { 'f', "3" } } },
                /*46*/ { "upkeep scale", "Multiplies the upkeep.", { { 'f', "times" } } },
                /*47*/ { "activity", "What it takes more while it works.", { { 'f', "1" }, { 'f', "2" }, { 'f', "3" } } },
                /*48*/ { "activity scale", "Multiplies the activity.", { { 'f', "times" } } },
                /*49*/ { "builder", "The type that builds it.", { { 'h', "builder" } }, 0, 'U' },
                /*50*/ { "builders", "The two types that build it.", { { 'h', "builder" }, { 'h', "builder 2" } }, 0, 'U' },
                /*51*/ { "builders", "The three types that build it.", { { 'h', "builder" }, { 'h', "builder 2" }, { 'h', "builder 3" } }, 0, 'U' },
                /*52*/ { "most a sector", "How many of it a sector can have.", { { 'H', "most" } } },
                /*53*/ { "+0x92", "A number at +0x92.", { { 'h', "value" } } },
                /*54*/ { "prerequisite", "What must be had before it.", { { 'h', "type" } }, 0, 'U' },
                /*55*/ { "battle units", "How many units one war map unit is in battle.", { { 'h', "units" } } },
                /*56*/ { "+0x43", "A byte at +0x43.", { { 'b', "value" } } },
                /*57*/ { "+0x4C", "A number at +0x4C.", { { 'h', "value" } } },
                /*58*/ { "+0xA2", "A number at +0xA2.", { { 'h', "value" } } },
                /*59*/ { "+0xA4", "A number at +0xA4.", { { 'h', "value" } } },
                /*60*/ { "+0x98", "A number at +0x98.", { { 'h', "value" } } },
                /*61*/ { "+0xA0", "A byte at +0xA0, stored less one.", { { 'H', "value" } } },
                /*62*/ { "+0xA1", "A byte at +0xA1.", { { 'b', "value" } } },
                /*63*/ { "opcode 63", "Four numbers the engine doesn't read yet.", { { 'h', "1" }, { 'h', "2" }, { 'h', "3" }, { 'h', "4" } } },
                /*64*/ { "opcode 64", "Four numbers the engine doesn't read yet.", { { 'h', "1" }, { 'h', "2" }, { 'h', "3" }, { 'h', "4" } } },
            };
            return ops;
        }
        // SFX.ojd (0x463D10)
        const std::vector<Op>& SfxOps()
        {
            static const std::vector<Op> ops = {
                /* 0*/ { "sound type", "The type of the sounds after it (its volume setting): 0 ambient, 1 engine, 2 explosions, 3 weapons, 4 special, 5 speech and music; the volume back to 1.0.", { { 'H', "type" } } },
                /* 1*/ { "sound", "A sound starts: the records after it describe it.", { { 'H', "sound" } } },
                /* 2*/ { "sample", "A sample of it, by name in SFX\\SFX.WoW (VOX\\HUMAN.WoW or VOX\\MARTIAN.WoW for speech).", { { 'S', "sample" } } },
                /* 3*/ { "sample, Martian games", "A sample only in Martian games.", { { 'S', "sample" } } },
                /* 4*/ { "sample, Human games", "A sample only in Human games.", { { 'S', "sample" } } },
                /* 5*/ { "volume", "Multiplies the sound's volume.", { { 'f', "times" } } },
                /* 6*/ { "flag", "A flag at +0x6C (with speech).", {} },
                /* 7*/ { "loops", "It plays until it's stopped.", {} },
                /* 8*/ { "+0x58", "A number at +0x58 (the game doesn't read it).", { { 'h', "value" } } },
                /* 9*/ { "+0x5C", "A number at +0x5C (the game doesn't read it).", { { 'h', "value" } } },
                /*10*/ { "+0x64", "A number at +0x64 (the game doesn't read it).", { { 'h', "value" } } },
                /*11*/ { "rate", "Its samples' rate: 11 is 11025, 22 is 22050, else as given.", { { 'h', "rate" } } },
                /*12*/ {},
                /*13*/ { "copy of", "Another sound's entry copied over this one.", { { 'h', "sound" } }, 0, 'S' },
                /*14*/ { "volume after", "The volume of the sounds after it.", { { 'f', "volume" } } },
                /*15*/ { "stereo", "Its samples are stereo.", {} },
                /*16*/ { "ignored", "The game ignores it.", {} },
                /*17*/ { "group", "The samples after it are variation group 1, 2 or 3 (up to 5 each); one is picked.", { { 'H', "group" } } },
                /*18*/ { "on screen only", "Plays only when its place on the map is on screen.", {} },
            };
            return ops;
        }
        const std::vector<Op>& OpsOf(OjdFile::Kind kind)
        {
            switch (kind)
            {
            case OjdFile::Text: return TextOps();
            case OjdFile::Ai: return AiOps();
            case OjdFile::Obj: return ObjOps();
            default: return SfxOps();
            }
        }
        int FieldSize(char type) { return type == 'b' ? 1 : type == 'f' ? 4 : 2; }
        int U16At(std::span<const uint8_t> d, size_t at) { return at + 1 < d.size() ? d[at] | d[at + 1] << 8 : -1; }
        // the body's size at `at`, -1 if it runs past the end
        int BodySize(const Op& op, std::span<const uint8_t> d, size_t at)
        {
            size_t p = at;
            for (const F& f : op.fields)
            {
                if (f.type == 'S')
                {
                    const int n = U16At(d, p);
                    if (n < 0) return -1;
                    p += 2 + size_t(n);
                }
                else p += size_t(FieldSize(f.type));
                if (p > d.size()) return -1;
            }
            return int(p - at);
        }
        std::string Shown(const uint8_t* b, size_t n)
        {
            std::string s;
            char x[8];
            for (size_t i = 0; i < n; i++)
            {
                if (b[i] < 0x20 || b[i] == 0x7F) { std::snprintf(x, sizeof x, "\\x%02X", b[i]); s += x; }
                else s += char(b[i]);
            }
            return s;
        }
        bool Hex(char c, int& v)
        {
            if (c >= '0' && c <= '9') v = c - '0';
            else if (c >= 'a' && c <= 'f') v = c - 'a' + 10;
            else if (c >= 'A' && c <= 'F') v = c - 'A' + 10;
            else return false;
            return true;
        }
        std::string Unshown(const std::string& s)
        {
            std::string out;
            for (size_t i = 0; i < s.size(); i++)
            {
                int hi, lo;
                if (s[i] == '\\' && i + 3 < s.size() + 0 && s[i + 1] == 'x' && Hex(s[i + 2], hi) && Hex(s[i + 3], lo)) { out += char(hi * 16 + lo); i += 3; }
                else out += s[i];
            }
            return out;
        }
    }

    const char* OjdFile::FileName(Kind kind)
    {
        static const char* names[Kinds] = { "TEXT.ojd", "AI.ojd", "OBJ.ojd", "SFX.ojd" };
        return names[kind];
    }

    const OjdFile::OpInfo& OjdFile::Info(Kind kind, int op)
    {
        const auto& ops = OpsOf(kind);
        return op >= 0 && size_t(op) < ops.size() ? ops[size_t(op)] : Unknown;
    }

    int OjdFile::MaxOp(Kind kind) { return int(OpsOf(kind).size()) - 1; }

    OjdFile OjdFile::Parse(Kind kind, std::span<const uint8_t> data)
    {
        OjdFile doc;
        doc.kind = kind;
        size_t pos = 0;
        const std::string name = FileName(kind);
        while (pos + 5 <= data.size())
        {
            if (data[pos] != 0xFF) break;          // (what's left kept as the tail)
            Record r;
            r.line = uint16_t(data[pos + 1] | data[pos + 2] << 8);
            r.op = int16_t(data[pos + 3] | data[pos + 4] << 8);
            const Op& info = Info(kind, r.op);
            if (!info.name) throw FormatError(name + ": opcode " + std::to_string(r.op) + " the game doesn't know");
            const int size = BodySize(info, data, pos + 5);
            if (size < 0) throw FormatError(name + ": a record runs past the end of the file");
            r.body.assign(data.begin() + std::ptrdiff_t(pos + 5), data.begin() + std::ptrdiff_t(pos + 5 + size_t(size)));
            doc.records.push_back(std::move(r));
            pos += 5 + size_t(size);
        }
        doc.tail.assign(data.begin() + std::ptrdiff_t(pos), data.end());
        return doc;
    }

    std::vector<uint8_t> OjdFile::Write() const
    {
        std::vector<uint8_t> out;
        for (const Record& r : records)
        {
            out.push_back(0xFF);
            out.push_back(uint8_t(r.line & 0xFF));
            out.push_back(uint8_t(r.line >> 8));
            out.push_back(uint8_t(uint16_t(r.op) & 0xFF));
            out.push_back(uint8_t(uint16_t(r.op) >> 8));
            out.insert(out.end(), r.body.begin(), r.body.end());
        }
        out.insert(out.end(), tail.begin(), tail.end());
        return out;
    }

    std::string OjdFile::Bytes(size_t record, size_t most) const
    {
        if (record >= records.size()) return {};
        const Record& r = records[record];
        char b[8];
        std::string s = "FF";
        auto byte = [&](int v) { std::snprintf(b, sizeof b, " %02X", v & 0xFF); s += b; };
        byte(r.line); byte(r.line >> 8);
        s += " /"; byte(r.op); byte(uint16_t(r.op) >> 8);
        if (!r.body.empty()) s += " /";
        for (size_t i = 0; i < r.body.size(); i++)
        {
            if (i == most) { s += " ... (" + std::to_string(r.body.size()) + " bytes)"; break; }
            byte(r.body[i]);
        }
        return s;
    }

    std::vector<std::string> OjdFile::Values(size_t record) const
    {
        std::vector<std::string> out;
        if (record >= records.size()) return out;
        const Record& r = records[record];
        const auto& d = r.body;
        size_t p = 0;
        char b[32];
        for (const F& f : Info(kind, r.op).fields)
        {
            switch (f.type)
            {
            case 'h': out.push_back(std::to_string(int16_t(d[p] | d[p + 1] << 8))); p += 2; break;
            case 'H': out.push_back(std::to_string(d[p] | d[p + 1] << 8)); p += 2; break;
            case 'b': out.push_back(std::to_string(d[p])); p += 1; break;
            case 'f':
            {
                uint32_t u = uint32_t(d[p]) | uint32_t(d[p + 1]) << 8 | uint32_t(d[p + 2]) << 16 | uint32_t(d[p + 3]) << 24;
                float v;
                std::memcpy(&v, &u, 4);
                std::snprintf(b, sizeof b, "%.9g", double(v));
                out.push_back(b);
                p += 4;
                break;
            }
            case 'S':
            {
                const size_t n = size_t(d[p] | d[p + 1] << 8);
                p += 2;
                // shown up to the NUL that ends it (the bytes after, if any, as \xNN)
                size_t shown = n;
                if (n > 0 && d[p + n - 1] == 0) shown = n - 1;
                out.push_back(Shown(&d[p], shown));
                p += n;
                break;
            }
            }
        }
        return out;
    }

    int OjdFile::Number(size_t record, size_t field) const
    {
        const auto v = Values(record);
        return field < v.size() ? int(std::strtod(v[field].c_str(), nullptr)) : 0;
    }

    bool OjdFile::SetValue(size_t record, size_t field, const std::string& text)
    {
        if (record >= records.size()) return false;
        Record& r = records[record];
        const auto& fields = Info(kind, r.op).fields;
        if (field >= fields.size()) return false;
        std::vector<std::string> values = Values(record);
        // the field checked first
        const char type = fields[field].type;
        if (type != 'S')
        {
            char* end = nullptr;
            const double v = std::strtod(text.c_str(), &end);
            if (text.empty() || !end || *end) return false;
            if (type == 'h' && (v < -32768 || v > 32767 || v != double(long(v)))) return false;
            if (type == 'H' && (v < 0 || v > 65535 || v != double(long(v)))) return false;
            if (type == 'b' && (v < 0 || v > 255 || v != double(long(v)))) return false;
        }
        values[field] = text;
        // the body written again from the values, a string's NUL kept as it was
        std::vector<uint8_t> body;
        size_t p = 0;
        auto put16 = [&](int v) { body.push_back(uint8_t(v & 0xFF)); body.push_back(uint8_t((v >> 8) & 0xFF)); };
        for (size_t i = 0; i < fields.size(); i++)
        {
            const std::string& t = values[i];
            switch (fields[i].type)
            {
            case 'h': case 'H': put16(int(std::strtol(t.c_str(), nullptr, 10))); p += 2; break;
            case 'b': body.push_back(uint8_t(std::strtol(t.c_str(), nullptr, 10))); p += 1; break;
            case 'f':
            {
                // an unchanged float kept bit for bit
                if (i != field) { body.insert(body.end(), r.body.begin() + std::ptrdiff_t(p), r.body.begin() + std::ptrdiff_t(p + 4)); p += 4; break; }
                const float v = float(std::strtod(t.c_str(), nullptr));
                uint32_t u;
                std::memcpy(&u, &v, 4);
                for (int k = 0; k < 4; k++) body.push_back(uint8_t(u >> (8 * k)));
                p += 4;
                break;
            }
            case 'S':
            {
                const size_t n = size_t(r.body[p] | r.body[p + 1] << 8);
                if (i != field) { body.insert(body.end(), r.body.begin() + std::ptrdiff_t(p), r.body.begin() + std::ptrdiff_t(p + 2 + n)); p += 2 + n; break; }
                std::string bytes = Unshown(t);
                bytes += '\0';
                if (bytes.size() > 0xFFFF) return false;
                put16(int(bytes.size()));
                body.insert(body.end(), bytes.begin(), bytes.end());
                p += 2 + n;
                break;
            }
            }
        }
        r.body = std::move(body);
        return true;
    }

    std::vector<OjdFile::Group> OjdFile::GroupsOf() const
    {
        std::vector<Group> out(records.size());
        int sound = -1, unit = -1, gid = -1, side = 0, sector = 0, aiType = -1;
        for (size_t i = 0; i < records.size(); i++)
        {
            const Record& r = records[i];
            const int op = r.op;
            auto first = [&]() { return Number(i, 0); };
            Group& g = out[i];
            switch (kind)
            {
            case Text: g = { TextId, first() }; break;
            case Sfx:
                if (op == 1) sound = first();
                if (op == 0 || op == 14) g = { Setting, 0 };
                else if (sound >= 0) g = { Sound, sound };
                break;
            case Ai:
                if (op == 0) aiType = first();
                else if (op == 3) side = first() == 1 ? 1 : 0;
                else if (op == 4) sector = first();
                if (op <= 2) { if (aiType >= 0) g = { AiType, aiType }; }
                else g = { AiSites, side * 256 + sector };
                break;
            case Obj:
                if (op == 0) gid = first();
                if (op == 15) unit = first();
                if (op == 8) g = { Sector, first() };
                else if (op == 9) g = { DayTime, first() };
                else if (op == 14) g = { Arrow, first() };
                else if (op == 17) g = { Setting, 0 };
                else if (op <= 7 || op == 10 || op == 11) { if (gid >= 0) g = { GraphicsId, gid }; }
                else if (unit >= 0) g = { Unit, unit };
                break;
            }
        }
        return out;
    }

    std::vector<size_t> OjdFile::RecordsOf(GroupKind k, int key) const
    {
        std::vector<size_t> out;
        const auto groups = GroupsOf();
        for (size_t i = 0; i < groups.size(); i++)
            if (groups[i].kind == k && groups[i].key == key) out.push_back(i);
        return out;
    }

    std::vector<int> OjdFile::Keys(GroupKind k) const
    {
        std::vector<int> out;
        std::map<int, bool> seen;
        for (const Group& g : GroupsOf())
            if (g.kind == k && !seen[g.key]) { seen[g.key] = true; out.push_back(g.key); }
        if (k != Setting && k != AiSites) std::sort(out.begin(), out.end());
        return out;
    }

    size_t OjdFile::Insert(size_t after, int op)
    {
        Record r;
        r.op = int16_t(op);
        for (const F& f : Info(kind, op).fields)
        {
            if (f.type == 'S') { r.body.push_back(1); r.body.push_back(0); r.body.push_back(0); }
            else r.body.insert(r.body.end(), size_t(FieldSize(f.type)), uint8_t(0));
        }
        const size_t at = after >= records.size() ? records.size() : after + 1;
        r.line = at > 0 ? uint16_t(records[at - 1].line + 1) : 1;
        records.insert(records.begin() + std::ptrdiff_t(at), std::move(r));
        return at;
    }

    void OjdFile::Remove(size_t record)
    {
        if (record < records.size()) records.erase(records.begin() + std::ptrdiff_t(record));
    }

    size_t OjdFile::Copy(size_t record)
    {
        if (record >= records.size()) return record;
        Record r = records[record];
        r.line = uint16_t(r.line + 1);
        records.insert(records.begin() + std::ptrdiff_t(record + 1), std::move(r));
        return record + 1;
    }

    std::string OjdFile::ProblemOf(size_t i, bool original) const
    {
        if (i >= records.size() || kind == Ai) return {};
        const int op = records[i].op;
        const auto& info = Info(kind, op);
        auto n = [&](size_t f) { return Number(i, f); };
        // the original's tables: TEXT 1333 ids (0x414410), sounds SoundDef[450], units 1009 (0x51A0F0), sectors 0-30
        const int maxText = original ? wow::original::MaxTextId : 2047, maxSound = original ? wow::original::MaxSoundId : 32767;
        const int maxUnit = original ? wow::original::MaxUnitType : 32767, maxSector = original ? wow::original::MaxSector : 255;
        if (kind == Text)
        {
            if (n(0) > maxText) return original ? "a text id past the game's table (0-1332)" : "a text id past 2047";
            if (op == 3 && n(1) > maxText) return "a copy of a text id past the table";
            if (op == 4 && (n(1) < 1 || n(1) > maxSound)) return original ? "a sound past SFX.ojd's table (1-449)" : "a sound out of range";
        }
        else if (kind == Sfx)
        {
            if (op == 0 && (n(0) < 0 || n(0) > 5)) return "a sound type that isn't 0-5";
            if (op == 1 && (n(0) < 1 || n(0) > maxSound)) return original ? "a sound past the game's table (1-449)" : "a sound out of range";
            if (op == 13 && (n(0) < 1 || n(0) > maxSound)) return "a copy of a sound past the table";
            if (op == 17 && (n(0) < 1 || n(0) > 3)) return "a group that isn't 1, 2 or 3";
            if (op >= 2 && op <= 4 && Values(i)[0].empty()) return "a sample with no name";
            if (op == 11 && n(0) <= 0) return "a rate below 1";
        }
        else if (kind == Obj)
        {
            if ((op == 15 || op == 18) && (n(0) < 0 || n(0) > maxUnit)) return original ? "a unit type past the game's table (0-1008)" : "a unit type out of range";
            if (op == 19 || op == 20 || op == 54 || (op >= 49 && op <= 51))
                for (size_t f = 0; f < info.fields.size(); f++)
                    if ((op != 19 || f == 0) && (n(f) < -1 || n(f) > maxUnit)) return "a unit type past the game's table (0-1008)";
            if (op == 8 && (n(0) < 0 || n(0) > maxSector)) return original ? "a sector past 0-30" : "a sector out of range";
            if ((op == 21 || (op >= 40 && op <= 42)) && (n(0) < 0 || n(0) > maxText)) return "a text id past TEXT.ojd's table (0-1332)";
            if (op == 26 && (n(0) < 0 || n(0) > 2)) return "a faction that isn't 0, 1 or 2";
            if (op == 61 && n(0) < 1) return "below 1 (it's stored less one, as a byte)";
        }
        return {};
    }

    std::vector<std::string> OjdFile::Problems(bool original) const
    {
        if (kind == Ai)
        {
            try { return AiOjd::Parse(Write()).Problems(original); }
            catch (const std::exception& e) { return { e.what() }; }
        }
        std::vector<std::string> out;
        char b[240];
        auto say = [&](size_t i, const std::string& what) {
            std::snprintf(b, sizeof b, "line %u (opcode %d, %s): %s", unsigned(records[i].line), int(records[i].op), Info(kind, records[i].op).name, what.c_str());
            out.push_back(b);
        };
        std::map<int, int> perGroup[2];          // a sound's samples a group, the Martians' and the Humans'
        int group = 0;
        for (size_t i = 0; i < records.size(); i++)
        {
            if (std::string p = ProblemOf(i, original); !p.empty()) say(i, p);
            if (kind != Sfx) continue;
            const int op = records[i].op;
            if (op == 1) { group = 0; perGroup[0].clear(); perGroup[1].clear(); }
            if (op == 17) group = std::clamp(Number(i, 0) - 1, 0, 2);
            if (op >= 2 && op <= 4)
            {
                if (op != 4) perGroup[0][group]++;
                if (op != 3) perGroup[1][group]++;
                if (original && (perGroup[0][group] == 6 || perGroup[1][group] == 6)) say(i, "a sixth sample in a group (5 at most)");
            }
        }
        return out;
    }
}
