#include "core/OriginalLimits.h"
#include "core/AiOjd.h"
#include "core/Bytes.h"

#include <cstdio>

namespace wow
{
    int AiOjd::WordsFor(int op)
    {
        switch (op)
        {
        case 0: case 1: case 2: case 3: case 4: return 1;
        case 5: return 3;
        case 6: return 5;
        default: return -1;
        }
    }

    AiOjd AiOjd::Parse(std::span<const uint8_t> data)
    {
        AiOjd doc;
        size_t pos = 0;
        while (pos < data.size())
        {
            if (pos + 5 > data.size()) throw FormatError("AI.ojd: a record runs past the end of the file");
            if (data[pos] != 0xFF) throw FormatError("AI.ojd: a record doesn't start with 0xFF");
            Record r;
            r.line = uint16_t(data[pos + 1] | data[pos + 2] << 8);
            r.op = int16_t(data[pos + 3] | data[pos + 4] << 8);
            pos += 5;
            const int words = WordsFor(r.op);
            if (words < 0) throw FormatError("AI.ojd: an opcode the game doesn't know");
            if (pos + size_t(words) * 2 > data.size()) throw FormatError("AI.ojd: a record runs past the end of the file");
            for (int i = 0; i < words; i++, pos += 2) r.words.push_back(int16_t(data[pos] | data[pos + 1] << 8));
            doc.records.push_back(std::move(r));
        }
        return doc;
    }

    std::vector<uint8_t> AiOjd::Write() const
    {
        std::vector<uint8_t> out;
        auto u16 = [&](int v) { out.push_back(uint8_t(v & 0xFF)); out.push_back(uint8_t((v >> 8) & 0xFF)); };
        for (const Record& r : records)
        {
            out.push_back(0xFF);
            u16(r.line);
            u16(r.op);
            for (int16_t w : r.words) u16(w);
        }
        return out;
    }

    std::string AiOjd::Bytes(size_t record) const
    {
        if (record >= records.size()) return {};
        const Record& r = records[record];
        char b[16];
        std::string s = "FF";
        auto word = [&](int v, bool bar) {
            std::snprintf(b, sizeof b, "%s %02X %02X", bar ? " |" : "", v & 0xFF, (v >> 8) & 0xFF);
            s += b;
        };
        word(r.line, false);
        word(r.op, true);
        for (int16_t w : r.words) word(w, true);
        return s;
    }

    std::vector<AiOjd::TypeEntry> AiOjd::Types() const
    {
        std::vector<TypeEntry> types;
        for (size_t i = 0; i < records.size(); i++)
        {
            const Record& r = records[i];
            if (r.op == 0) types.push_back({ r.words[0], i, -1, -1 });
            else if (r.op == 1 && !types.empty()) types.back().classRecord = int(i);
            else if (r.op == 2 && !types.empty()) types.back().strengthRecord = int(i);
        }
        return types;
    }

    std::vector<size_t> AiOjd::Sites(int side, int sector) const
    {
        std::vector<size_t> sites;
        int s = 0, sec = 0;
        for (size_t i = 0; i < records.size(); i++)
        {
            const Record& r = records[i];
            if (r.op == 3) s = r.words[0] == 1 ? 1 : 0;      // (the loader: 1 the Martians, anything else the Humans)
            else if (r.op == 4) sec = r.words[0];
            else if ((r.op == 5 || r.op == 6) && s == side && sec == sector) sites.push_back(i);
        }
        return sites;
    }

    int AiOjd::SiteCount(int side) const
    {
        int count = 0, s = 0;
        for (const Record& r : records)
        {
            if (r.op == 3) s = r.words[0] == 1 ? 1 : 0;
            else if ((r.op == 5 || r.op == 6) && s == side) count++;
        }
        return count;
    }

    size_t AiOjd::AddSite(int side, int sector, int type, int x, int y, bool twoPoint, int x2, int y2)
    {
        Record site;
        site.op = int16_t(twoPoint ? 6 : 5);
        site.words = { int16_t(type), int16_t(x), int16_t(y) };
        if (twoPoint) { site.words.push_back(int16_t(x2)); site.words.push_back(int16_t(y2)); }
        // the place: after the side's sector's last record (its sites, or its sector record)
        int s = 0, sec = 0;
        size_t at = records.size();
        bool found = false;
        for (size_t i = 0; i < records.size(); i++)
        {
            const Record& r = records[i];
            if (r.op == 3) s = r.words[0] == 1 ? 1 : 0;
            else if (r.op == 4) sec = r.words[0];
            if (s == side && sec == sector && (r.op == 4 || r.op == 5 || r.op == 6)) { at = i + 1; found = true; }
        }
        if (!found)
        {
            const uint16_t line = records.empty() ? 1 : uint16_t(records.back().line + 1);
            records.push_back({ line, 3, { int16_t(side) } });
            records.push_back({ uint16_t(line + 1), 4, { int16_t(sector) } });
            at = records.size();
        }
        site.line = at > 0 ? uint16_t(records[at - 1].line + 1) : 1;
        records.insert(records.begin() + std::ptrdiff_t(at), std::move(site));
        return at;
    }

    size_t AiOjd::AddType(int type, int cls, int strength)
    {
        size_t at = records.size();
        for (size_t i = 0; i < records.size(); i++)
            if (records[i].op == 3) { at = i; break; }
        const uint16_t line = at > 0 ? uint16_t(records[at - 1].line + 1) : 1;
        records.insert(records.begin() + std::ptrdiff_t(at), {
            { line, 0, { int16_t(type) } }, { uint16_t(line + 1), 1, { int16_t(cls) } }, { uint16_t(line + 2), 2, { int16_t(strength) } } });
        return at;
    }

    void AiOjd::RemoveSite(size_t record)
    {
        if (record < records.size() && (records[record].op == 5 || records[record].op == 6))
            records.erase(records.begin() + std::ptrdiff_t(record));
    }

    void AiOjd::RemoveType(size_t typeRecord)
    {
        if (typeRecord >= records.size() || records[typeRecord].op != 0) return;
        size_t end = typeRecord + 1;
        while (end < records.size() && (records[end].op == 1 || records[end].op == 2)) end++;
        records.erase(records.begin() + std::ptrdiff_t(typeRecord), records.begin() + std::ptrdiff_t(end));
    }

    AiOjd::Limits AiOjd::LimitsFor(bool original)
    {
        if (original) return { wow::original::MaxAiType, 1, 7, 16383, wow::original::MaxSector, true };
        return { 32767, 0, 32767, 32767, 255, false };
    }

    std::vector<std::string> AiOjd::Problems(bool original) const
    {
        const Limits l = LimitsFor(original);
        std::vector<std::string> out;
        char b[160];
        int side = 0, sector = 0, cur = 0;
        for (const Record& r : records)
        {
            auto say = [&](const char* what) {
                std::snprintf(b, sizeof b, "line %u (opcode %d): %s", unsigned(r.line), int(r.op), what);
                out.push_back(b);
            };
            switch (r.op)
            {
            case 0:
                cur = r.words[0];
                if (cur < 1 || cur > l.maxType) say(original ? "a type past the game's table (1-695)" : "a type out of range");
                break;
            case 1: if (r.words[0] < l.minClass || r.words[0] > l.maxClass) say("a class the game doesn't use (1-7)"); break;
            case 2: if (r.words[0] < 0 || r.words[0] > l.maxStrength) say(original ? "a strength past 16383 (twice it, a Martian game's, leaves an i16)" : "a strength below 0"); break;
            case 3: side = r.words[0]; if (side != 0 && side != 1) say("a side that isn't 0 (Humans) or 1 (Martians)"); break;
            case 4: sector = r.words[0]; if (sector < 1 || sector > l.maxSector) say(original ? "a sector past 1-30" : "a sector out of range"); break;
            case 5: case 6:
            {
                const int type = r.words[0];
                if (type < 1) say("a site with no type");
                for (size_t i = 1; i < r.words.size(); i++)
                    if (r.words[i] < 0) { say("a site point below 0 (off the map)"); break; }
                const bool fence = type >= 451 && type <= 456;
                if (l.fencesOnlyTwoPoint && r.op == 6 && !fence) say("two points for a type that isn't a fence (451-456)");
                if (l.fencesOnlyTwoPoint && r.op == 5 && fence) say("a fence with one point (it needs its run's two ends)");
                break;
            }
            default: say("an opcode the game doesn't know"); break;
            }
        }
        (void)cur;
        return out;
    }
}
