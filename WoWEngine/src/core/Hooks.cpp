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
        bool Range(const std::string& s, uint64_t& lo, uint64_t& hi)
        {
            const size_t dots = s.find("..");
            try
            {
                lo = std::stoull(dots == std::string::npos ? s : s.substr(0, dots));
                hi = dots == std::string::npos ? lo : std::stoull(s.substr(dots + 2));
            }
            catch (...) { return false; }
            return true;
        }
        int Number(const std::string& s) { try { return std::stoi(s); } catch (...) { return -1; } }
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
            uint64_t tl, th, ol, oh;
            if (o.empty() || !Range(v, tl, th) || !Range(o, ol, oh)) continue;
            if (k == "update" || k == "hooks" || k == "settings-line" || k == "tick-hz") continue;
            if (th > oh || tl < ol) why.push_back(k + " " + v + " is outside this build's " + o);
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
        const int slot = dot == std::string::npos ? -1 : Number(lower.substr(dot + 1));
        const bool tagged = bytes.size() >= EngineSaveHeader && std::memcmp(bytes.data(), EngineSaveTag, 4) == 0;
        // the original's layout under it
        std::span<const uint8_t> body = tagged ? bytes.subspan(EngineSaveHeader) : bytes;
        std::optional<SaveFile> save;
        try { save = SaveFile::Parse(body); } catch (...) {}
        if (!save) { c.verdict = Verdict::NotASave; c.reason = "the bytes aren't a War of the Worlds save the engine can read"; return c; }
        if (tagged)
        {
            c.verdict = Verdict::EngineOnly;
            c.reason = "it starts with the engine's header (a civil war or a tagged custom campaign: both sides can be one faction, "
                       "which the original has no way to hold)";
            return c;
        }
        // battle objects past the original's own counts (it made 1-5 to an object): the BMOL count is read whole, but
        // the original was never seen with more
        size_t most = 0;
        for (int s = 1; s <= 30; s++)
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
        if (human || martian) c.reason = "the original's layout, in a slot past the five the original lists";
        else if (stem == "custom") c.reason = "a custom campaign's save in the original's layout: renamed Human.00n or Martian.00n by its side";
        else if (stem == "network") c.reason = "a network match's save (the host's side) in the original's layout";
        else c.reason = "the original's layout under a name the original doesn't list";
        if (!human && !martian) c.renameTo = "Human.00n or Martian.00n (its side)";
        return c;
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
        char head[160];
        std::snprintf(head, sizeof head, "padmap 1\nfile %s size %zu fnv1a64 %016llX\n", file.c_str(), size, static_cast<unsigned long long>(hash));
        std::string out = head;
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
            std::istringstream f(line);
            std::string w, sizeWord, hashWord, hex;
            if (!(f >> w >> m.file >> sizeWord >> m.size >> hashWord >> hex) || w != "file") return std::nullopt;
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
