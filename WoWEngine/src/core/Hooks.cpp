#include "core/Hooks.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstring>
#include <sstream>

#include "core/Campaign.h"
#include "core/Hash.h"
#include "core/SaveFile.h"

namespace wow::hooks
{
    // ---------------------------------------------------------------- the manifest

    std::string Manifest::Get(const std::string& key) const
    {
        for (const auto& [k, v] : fields) if (k == key) return v;
        return {};
    }

    std::string Manifest::Text() const
    {
        std::string out = "manifest 1\n";
        for (const auto& [k, v] : fields) out += k + " " + v + "\n";
        return out;
    }

    std::optional<Manifest> Manifest::Parse(const std::string& text)
    {
        std::istringstream in(text);
        std::string line;
        if (!std::getline(in, line)) return std::nullopt;
        while (!line.empty() && (line.back() == '\r' || line.back() == ' ')) line.pop_back();
        if (line != "manifest 1") return std::nullopt;
        Manifest m;
        while (std::getline(in, line))
        {
            while (!line.empty() && (line.back() == '\r' || line.back() == ' ')) line.pop_back();
            if (line.empty() || line[0] == '#') continue;
            const size_t sp = line.find(' ');
            m.fields.push_back({ line.substr(0, sp), sp == std::string::npos ? std::string() : line.substr(sp + 1) });
        }
        return m;
    }

    Manifest CurrentManifest(const std::string& version, int update)
    {
        Manifest m;
        m.fields = {
            { "game", "wowengine " + version },
            { "update", std::to_string(update) },
            { "hooks", "1" },
            { "record", "game-record 1" },
            { "settings-line", "1" },
            { "view", "640x480..1920x1080" },
            { "hud-scale", "50..300" },
            { "tick-hz", "30" },
            { "sectors", "30" },
            { "generations", "3" },
            { "units-per-object", "1..4294967295" },     // the save's BMOL count (32 bits); the original made 1-5
            { "skirmish-units-per-object", "1..256" },
            { "save-slots", "1..999" },
            { "original-save-slots", "1..5" },
            { "rules-fingerprint", "fnv1a64-8hex" },
            { "padmap", "1" },
        };
        return m;
    }

    namespace
    {
        // "a..b" (or one number) to its two ends
        // (update 324, wave 1) one end of a range: a whole number, or a size such as 1920x1080 (each part kept), read
        // to its end: anything left over, a fraction or an overflow is not a number
        bool Parts(const std::string& s, std::vector<uint64_t>& out)
        {
            out.clear();
            size_t at = 0;
            while (true)
            {
                if (at >= s.size() || s[at] < '0' || s[at] > '9') return false;
                uint64_t v = 0;
                while (at < s.size() && s[at] >= '0' && s[at] <= '9')
                {
                    const uint64_t d = uint64_t(s[at++] - '0');
                    if (v > (UINT64_MAX - d) / 10) return false;
                    v = v * 10 + d;
                }
                out.push_back(v);
                if (at == s.size()) return true;
                if (s[at] != 'x') return false;
                at++;
            }
        }
        bool Range(const std::string& s, std::vector<uint64_t>& lo, std::vector<uint64_t>& hi)
        {
            const size_t dots = s.find("..");
            if (!Parts(dots == std::string::npos ? s : s.substr(0, dots), lo)) return false;
            if (dots == std::string::npos) { hi = lo; return true; }
            return Parts(s.substr(dots + 2), hi) && hi.size() == lo.size();
        }
        int Number(const std::string& s) { try { return std::stoi(s); } catch (...) { return -1; } }
        // a slot number as the original writes it (%03d): three digits and nothing else
        int Slot(const std::string& s)
        {
            if (s.size() != 3) return -1;
            for (char c : s) if (c < '0' || c > '9') return -1;
            return std::atoi(s.c_str());
        }
    }

    std::vector<std::string> Beyond(const Manifest& theirs, const Manifest& ours)
    {
        std::vector<std::string> why;
        // a file of a later hooks or record version than this build reads
        for (const char* key : { "hooks", "settings-line" })
        {
            const int t = Number(theirs.Get(key)), o = Number(ours.Get(key));
            if (t > o && o >= 0) why.push_back(std::string(key) + " " + theirs.Get(key) + " is newer than this build's " + ours.Get(key));
        }
        if (const std::string t = theirs.Get("record"), o = ours.Get("record"); !t.empty() && t != o)
            why.push_back("record format \"" + t + "\" isn't this build's \"" + o + "\"");
        // a count past this build's range
        for (const auto& [k, v] : theirs.fields)
        {
            const std::string o = ours.Get(k);
            std::vector<uint64_t> tl, th, ol, oh;
            if (o.empty() || k == "update" || k == "hooks" || k == "settings-line") continue;
            if (!Range(o, ol, oh)) continue;       // (a field of ours that isn't a number: compared below, if at all)
            if (!Range(v, tl, th) || tl.size() != ol.size()) { why.push_back(k + " " + v + " can't be read as this build's " + o); continue; }
            bool outside = false;
            for (size_t i = 0; i < tl.size(); i++) if (th[i] > oh[i] || tl[i] < ol[i]) outside = true;
            // (a record of another tick rate can't be replayed at this one's)
            if (k == "tick-hz" && tl != ol) outside = true;
            if (outside) why.push_back(k + " " + v + " is outside this build's " + o);
        }
        if (const std::string g = theirs.Get("game"); !g.empty() && g.rfind("wowengine", 0) != 0)
            why.push_back("made by another game (" + g + ")");
        return why;
    }

    // ---------------------------------------------------------------- the save check

    const char* VerdictName(Verdict v)
    {
        switch (v)
        {
        case Verdict::Original: return "loads in the original game as it is";
        case Verdict::Renamed: return "loads in the original game once renamed";
        case Verdict::EngineOnly: return "loads in WoWEngine only";
        default: return "not a save the engine can read";
        }
    }

    SaveCheck CheckSave(const std::string& fileName, std::span<const uint8_t> bytes)
    {
        SaveCheck c;
        std::string name = fileName.substr(fileName.find_last_of("/\\") == std::string::npos ? 0 : fileName.find_last_of("/\\") + 1);
        std::string lower = name;
        for (char& ch : lower) ch = char(std::tolower(static_cast<unsigned char>(ch)));
        const size_t dot = lower.rfind('.');
        const std::string stem = dot == std::string::npos ? lower : lower.substr(0, dot);
        const int slot = dot == std::string::npos ? -1 : Slot(lower.substr(dot + 1));      // (update 324: three digits)
        const bool tagged = bytes.size() >= EngineSaveHeader && std::memcmp(bytes.data(), EngineSaveTag, 4) == 0;
        // the original's layout under it
        std::span<const uint8_t> body = tagged ? bytes.subspan(EngineSaveHeader) : bytes;
        std::optional<SaveFile> save;
        try { save = SaveFile::Parse(body); } catch (...) {}
        if (!save) { c.verdict = Verdict::NotASave; c.reason = "the bytes aren't a War of the Worlds save the engine can read"; return c; }
        if (tagged)
        {
            // (update 324, wave 1) the header read as the engine reads it: a version or campaign it can't hold refused
            bool loads = false;
            try { (void)SaveFile::Parse(bytes); loads = true; } catch (...) {}
            if (!loads) { c.verdict = Verdict::NotASave; c.reason = "the engine's header names a version or campaign this build can't load"; return c; }
            c.verdict = Verdict::EngineOnly;
            c.reason = "it starts with the engine's header (a civil war or a tagged custom campaign: both sides can be one faction, "
                       "which the original has no way to hold)";
            return c;
        }
        // battle objects past the original's own counts (it made 1-5 to an object): the BMOL count is read whole, but
        // the original was never seen with more
        size_t most = 0;
        for (int s = 1; s <= save->SectorCount(); s++)
            for (const auto& list : save->Sector(s).lists)
                for (const SaveObject& o : list) most = std::max(most, o.BattleUnitCount());
        if (most > 5) c.cautions.push_back("an object has " + std::to_string(most) + " battle units; the original made at most 5, and more is untried there");
        const bool human = stem == "human", martian = stem == "martian";
        if ((human || martian) && slot == 0)
        {
            c.verdict = Verdict::Original;
            c.reason = "the start file the original begins its new campaigns from (Human.000 / Martian.000)";
            return c;
        }
        if ((human || martian) && slot >= 1 && slot <= 5)
        {
            c.verdict = Verdict::Original;
            c.reason = "the original's own layout, in a slot the original lists (1-5)";
            return c;
        }
        c.verdict = Verdict::Renamed;
        char to[32];
        std::snprintf(to, sizeof to, "%s.%03d", martian ? "Martian" : "Human", slot >= 1 && slot <= 5 ? slot : 1);
        c.renameTo = to;
        if ((human || martian) && slot < 0) c.reason = "the original's layout under a name without the original's slot number (.000 to .005)";
        else if (human || martian) c.reason = "the original's layout, in a slot past the five the original lists";
        else if (stem == "custom") c.reason = "a custom campaign's save in the original's layout: renamed Human.00n or Martian.00n by its side";
        else if (stem == "network") c.reason = "a network match's save (the host's side) in the original's layout";
        else c.reason = "the original's layout under a name the original doesn't list";
        if (!human && !martian) c.renameTo = "Human.00n or Martian.00n (its side)";
        return c;
    }

    // ---------------------------------------------------------------- the save bridge (update 327)

    int SplitLargeGroups(SaveFile& save, int most)
    {
        if (most < 1) return 0;
        std::vector<bool> used = save.UsedIds();
        int split = 0;
        for (int s = 1; s <= save.SectorCount(); s++)
            for (int l = 0; l < 2; l++)         // (the units' lists, HUNI and AUNI: a building has one battle object)
            {
                auto& list = save.Sector(s).lists[size_t(l)];
                std::vector<SaveObject> added;
                for (SaveObject& o : list)
                {
                    const size_t n = o.BattleUnitCount();
                    if (n <= size_t(most)) continue;
                    // the first `most` stay with it; each further `most` a copy with only its own, new ids
                    for (size_t from = size_t(most); from < n; from += size_t(most))
                    {
                        SaveObject copy = o;
                        const size_t to = std::min(n, from + size_t(most));
                        for (size_t k = n; k-- > to;) copy.RemoveBattleUnit(k);
                        for (size_t k = from; k-- > 0;) copy.RemoveBattleUnit(k);
                        copy.Renumber(used);
                        added.push_back(std::move(copy));
                    }
                    for (size_t k = n; k-- > size_t(most);) o.RemoveBattleUnit(k);
                    split++;
                }
                for (SaveObject& a : added) list.push_back(std::move(a));
            }
        return split;
    }

    Conversion ConvertForOriginal(const std::string& fileName, std::span<const uint8_t> bytes, int slot, int most)
    {
        Conversion out;
        const SaveCheck c = CheckSave(fileName, bytes);
        out.cautions = c.cautions;
        if (c.verdict == Verdict::NotASave) { out.reason = c.reason; return out; }
        const bool tagged = bytes.size() >= EngineSaveHeader && std::memcmp(bytes.data(), EngineSaveTag, 4) == 0;
        std::span<const uint8_t> body = tagged ? bytes.subspan(EngineSaveHeader) : bytes;
        bool human = true;
        if (tagged)
        {
            const uint32_t word = uint32_t(bytes[8]) | uint32_t(bytes[9]) << 8 | uint32_t(bytes[10]) << 16 | uint32_t(bytes[11]) << 24;
            const Campaign kind = Campaign(word & CampaignFlags::KindMask);
            if (IsCivilWar(kind))
            {
                out.reason = "a civil war: both sides are one faction, which the original has no way to hold (it stays a WoWEngine save)";
                return out;
            }
            human = !(word & CampaignFlags::Martian);
        }
        else
        {
            // the side from the name the original gives it, else from the objects (as the custom campaigns' list does)
            std::string lower = fileName.substr(fileName.find_last_of("/\\") == std::string::npos ? 0 : fileName.find_last_of("/\\") + 1);
            for (char& ch : lower) ch = char(std::tolower(static_cast<unsigned char>(ch)));
            if (lower.rfind("martian", 0) == 0) human = false;
            else if (lower.rfind("human", 0) != 0)
            {
                std::optional<bool> guess;
                try { guess = PlayerHumanIn(SaveFile::Parse(body)); } catch (...) {}
                if (!guess) { out.reason = "its side can't be told (no name of the original's, and no player's objects to tell it by)"; return out; }
                human = *guess;
            }
        }
        if (slot < 1 || slot > 5)
        {
            const size_t dot = fileName.rfind('.');
            const std::string digits = dot == std::string::npos ? "" : fileName.substr(dot + 1);
            const int had = digits.size() == 3 && std::all_of(digits.begin(), digits.end(), [](char ch) { return ch >= '0' && ch <= '9'; }) ? std::atoi(digits.c_str()) : 0;
            slot = had >= 1 && had <= 5 && !tagged && c.verdict == Verdict::Original ? had : 1;
        }
        char name[32];
        std::snprintf(name, sizeof name, "%s.%03d", human ? "Human" : "Martian", slot);
        out.ok = true;
        out.bytes.assign(body.begin(), body.end());
        out.name = name;
        out.reason = tagged ? "the engine's header taken off: the original's layout under it, as the original writes it"
                            : c.verdict == Verdict::Original ? "already the original's: the same bytes" : "the original's layout: the same bytes, under the original's name";
        // (round 493) a made earth of more than 30 sectors (round 492): the original's 30 kept, the engine's block for
        // 31 on left out with what stands there, the tag taken off
        if (tagged)
            try
            {
                SaveFile whole = SaveFile::Parse(bytes);
                const bool made = (whole.campaignFlags & CampaignFlags::Multiverse) != 0;
                if (whole.SectorCount() > 30)
                {
                    size_t dropped = 0;
                    for (int s = 31; s <= whole.SectorCount(); s++) for (const auto& list : whole.Sector(s).lists) dropped += list.size();
                    out.changes.push_back("sectors 31-" + std::to_string(whole.SectorCount()) + " left out (the original holds 30)" +
                                          (dropped ? ", with the " + std::to_string(dropped) + " units and buildings in them" : std::string()));
                    whole.SetSectorCount(30);
                    whole.campaign = Campaign::Regular;
                    whole.campaignFlags = 0;
                    out.bytes = whole.Write();
                }
                if (made)
                    out.changes.push_back("a made earth's game: the original plays it on its own British Isles, sector by sector number");
            }
            catch (...) {}
        // (round 386) groups larger than the original made, split into ones it knows
        if (most > 0)
        {
            try
            {
                SaveFile save = SaveFile::Parse(out.bytes);
                if (const int n = SplitLargeGroups(save, most))
                {
                    out.bytes = save.Write();
                    out.reason += "; " + std::to_string(n) + (n == 1 ? " group" : " groups") + " of more than " + std::to_string(most) +
                                  " units split into groups of " + std::to_string(most) + " (the forces kept)";
                    out.changes.push_back(std::to_string(n) + (n == 1 ? " group" : " groups") + " of more than " + std::to_string(most) +
                                          " units split into groups of " + std::to_string(most) + ", every unit kept");
                    out.cautions.erase(std::remove_if(out.cautions.begin(), out.cautions.end(), [](const std::string& t) { return t.find("battle units") != std::string::npos; }), out.cautions.end());
                }
            }
            catch (...) {}
        }
        return out;
    }

    // ---------------------------------------------------------------- padding maps

    uint64_t HashOf(std::span<const uint8_t> bytes)
    {
        Hash h;
        h.Bytes(bytes);
        return h.Value();
    }

    std::string PadMap::Text() const
    {
        // (update 324, wave 1) the name may hold spaces and be any length: it runs from "file " to the last " size "
        char tail[96];
        std::snprintf(tail, sizeof tail, " size %zu fnv1a64 %016llX\n", size, static_cast<unsigned long long>(hash));
        std::string out = "padmap 1\nfile " + file + tail;
        char line[96];
        for (const PadRange& r : ranges)
        {
            std::snprintf(line, sizeof line, "%zu %zu %s %02X\n", r.offset, r.length, r.kind.c_str(), unsigned(r.value));
            out += line;
        }
        return out;
    }

    std::optional<PadMap> PadMap::Parse(const std::string& text)
    {
        std::istringstream in(text);
        std::string line;
        if (!std::getline(in, line) || line.rfind("padmap 1", 0) != 0) return std::nullopt;
        PadMap m;
        if (!std::getline(in, line)) return std::nullopt;
        {
            if (!line.empty() && line.back() == '\r') line.pop_back();
            const size_t at = line.rfind(" size ");
            if (line.rfind("file ", 0) != 0 || at == std::string::npos || at < 5) return std::nullopt;
            m.file = line.substr(5, at - 5);
            std::istringstream f(line.substr(at));
            std::string sizeWord, hashWord, hex;
            if (!(f >> sizeWord >> m.size >> hashWord >> hex)) return std::nullopt;
            m.hash = std::strtoull(hex.c_str(), nullptr, 16);
        }
        while (std::getline(in, line))
        {
            if (line.empty() || line[0] == '\r') continue;
            std::istringstream f(line);
            PadRange r;
            std::string value;
            if (!(f >> r.offset >> r.length >> r.kind >> value)) return std::nullopt;
            r.value = uint8_t(std::strtoul(value.c_str(), nullptr, 16));
            m.ranges.push_back(r);
        }
        return m;
    }

    size_t PadMap::Padding() const
    {
        size_t n = 0;
        for (const PadRange& r : ranges) n += r.length;
        return n;
    }

    namespace
    {
        void AddRun(PadMap& m, std::span<const uint8_t> bytes, size_t from, size_t to, uint8_t value, const char* kind)
        {
            // only the bytes that are the value: a run is cut where one isn't
            size_t i = from;
            while (i < to)
            {
                while (i < to && bytes[i] != value) i++;
                size_t j = i;
                while (j < to && bytes[j] == value) j++;
                if (j > i) m.ranges.push_back({ i, j - i, kind, value });
                i = j;
            }
        }
        void Finish(PadMap& m, std::span<const uint8_t> bytes)
        {
            std::sort(m.ranges.begin(), m.ranges.end(), [](const PadRange& a, const PadRange& b) { return a.offset < b.offset; });
            // overlaps dropped (a later range starting inside an earlier one)
            std::vector<PadRange> kept;
            for (const PadRange& r : m.ranges)
                if (kept.empty() || r.offset >= kept.back().offset + kept.back().length) kept.push_back(r);
            m.ranges = std::move(kept);
            m.size = bytes.size();
            m.hash = HashOf(bytes);
        }
        uint32_t U32(std::span<const uint8_t> b, size_t at) { return uint32_t(b[at]) | uint32_t(b[at + 1]) << 8 | uint32_t(b[at + 2]) << 16 | uint32_t(b[at + 3]) << 24; }
    }

    PadMap MapSave(const std::string& name, std::span<const uint8_t> bytes)
    {
        PadMap m;
        m.file = name;
        // "SELO", the id (4 bytes), then the two values the game never sets: 8 bytes of 0xCD (SaveObject::MakeUnit)
        for (size_t i = 0; i + 16 <= bytes.size(); i++)
        {
            if (std::memcmp(&bytes[i], "SELO", 4) != 0) continue;
            bool fill = true;
            for (size_t k = i + 8; k < i + 16; k++) if (bytes[k] != 0xCD) { fill = false; break; }
            if (fill) m.ranges.push_back({ i + 8, 8, "fill", 0xCD });
        }
        Finish(m, bytes);
        return m;
    }

    PadMap MapKat(const std::string& name, std::span<const uint8_t> bytes)
    {
        PadMap m;
        m.file = name;
        if (bytes.size() < 8 || std::memcmp(bytes.data(), "KAT!", 4) != 0) { Finish(m, bytes); return m; }
        const uint32_t count = U32(bytes, 4);
        for (uint32_t e = 0; e < count; e++)
        {
            const size_t at = 8 + size_t(e) * 44;
            if (at + 44 > bytes.size()) break;
            // the 12-byte name: its NUL, then 0xCD; then 20 bytes of 0xCD (or a NUL and 19)
            size_t nameEnd = at + 12;
            for (size_t k = at + 12; k < at + 24; k++) if (bytes[k] == 0) { nameEnd = k + 1; break; }
            AddRun(m, bytes, nameEnd, at + 44, 0xCD, "fill");
            // the 32 bytes before its data: its name again, padded with '*'
            const uint32_t offset = U32(bytes, at + 4);
            if (offset >= 32 && offset <= bytes.size())
            {
                size_t k = offset - 32;
                while (k < offset && bytes[k] != '*') k++;
                AddRun(m, bytes, k, offset, '*', "namepad");
            }
        }
        Finish(m, bytes);
        return m;
    }

    std::vector<uint8_t> Trim(std::span<const uint8_t> bytes, const PadMap& map)
    {
        std::vector<uint8_t> out;
        out.reserve(bytes.size());
        size_t at = 0;
        for (const PadRange& r : map.ranges)
        {
            if (r.offset > bytes.size()) break;
            out.insert(out.end(), bytes.begin() + std::ptrdiff_t(at), bytes.begin() + std::ptrdiff_t(r.offset));
            at = std::min(bytes.size(), r.offset + r.length);
        }
        out.insert(out.end(), bytes.begin() + std::ptrdiff_t(at), bytes.end());
        return out;
    }

    std::optional<std::vector<uint8_t>> Expand(std::span<const uint8_t> content, const PadMap& map)
    {
        // (update 324, wave 1) a map that can't be this content's is refused before anything is made: the ranges in
        // order, inside the file, and the content plus the padding exactly the file's size
        size_t padding = 0, end = 0;
        for (const PadRange& r : map.ranges)
        {
            if (r.offset < end || r.length > map.size || r.offset > map.size - r.length) return std::nullopt;
            end = r.offset + r.length;
            padding += r.length;
        }
        if (padding > map.size || content.size() != map.size - padding) return std::nullopt;
        std::vector<uint8_t> out;
        out.reserve(map.size);
        size_t from = 0;
        for (const PadRange& r : map.ranges)
        {
            const size_t keep = r.offset - out.size();
            if (r.offset < out.size() || from + keep > content.size()) return std::nullopt;
            out.insert(out.end(), content.begin() + std::ptrdiff_t(from), content.begin() + std::ptrdiff_t(from + keep));
            from += keep;
            out.insert(out.end(), r.length, r.value);
        }
        out.insert(out.end(), content.begin() + std::ptrdiff_t(from), content.end());
        if (out.size() != map.size || HashOf(out) != map.hash) return std::nullopt;
        return out;
    }
}
