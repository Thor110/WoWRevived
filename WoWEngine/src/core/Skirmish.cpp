#include "core/Skirmish.h"
#include "core/ProcMap.h"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <sstream>

namespace wow::skirmish
{
    namespace
    {
        // The names' hash: FNV-1a's prime with the offset basis 1469598103934665603, one digit short of the standard
        // 14695981039346656037 (core/Hash.h's). A slip in update 309, kept: it is part of the format, and every seed
        // made since draws through it (changing it would change what each seed makes). Not core/Hash.h for that reason.
        uint64_t Fnv(const char* s)
        {
            uint64_t h = 1469598103934665603ull;
            for (; *s; s++) { h ^= uint8_t(*s); h *= 1099511628211ull; }
            return h;
        }
        uint64_t Mix(uint64_t z)
        {
            z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
            z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
            return z ^ (z >> 31);
        }
        constexpr const char* Digits = "0123456789ABCDEFGHJKMNPQRSTVWXYZ";
    }

    Stream::Stream(uint64_t seed, const char* name) : state(Mix(seed ^ Fnv(name))) {}

    uint64_t Stream::Next()
    {
        state += 0x9E3779B97F4A7C15ull;
        return Mix(state);
    }

    int Stream::Below(int n)
    {
        if (n <= 1) return 0;
        // (the remainder's slight bias is part of the format: the same seed must draw the same everywhere)
        return int(Next() % uint64_t(n));
    }

    std::string Code(uint64_t seed)
    {
        // 13 digits of 5 bits (65 bits: the top digit holds 4), most significant first, in groups of 4-4-4-1
        std::string digits;
        for (int i = 12; i >= 0; i--) digits += Digits[(seed >> (5 * i)) & 31];
        return digits.substr(0, 4) + "-" + digits.substr(4, 4) + "-" + digits.substr(8, 4) + "-" + digits.substr(12);
    }

    std::optional<uint64_t> ParseCode(const std::string& text)
    {
        uint64_t v = 0;
        int n = 0, first = 0;
        for (char c : text)
        {
            if (c == '-' || c == ' ') continue;
            if (c >= 'a' && c <= 'z') c = char(c - 32);
            if (c == 'O') c = '0';
            if (c == 'I' || c == 'L') c = '1';
            int d = -1;
            for (int i = 0; i < 32; i++) if (Digits[i] == c) d = i;
            if (d < 0 || ++n > 13) return std::nullopt;
            if (n == 1) first = d;
            v = (v << 5) | uint64_t(d);
        }
        if (n == 0) return std::nullopt;
        // (update 310, the review) 13 digits hold 65 bits: the first may be at most 15, so each seed has one code
        // (update 324, wave 1: the check read the value after its top bit had been shifted out; now the digit itself)
        if (n == 13 && first > 15) return std::nullopt;
        return v;
    }

    uint64_t FreshSeed()
    {
        static uint64_t count = 0;
        const uint64_t t = uint64_t(std::chrono::steady_clock::now().time_since_epoch().count()) ^
                           uint64_t(std::chrono::system_clock::now().time_since_epoch().count());
        return Mix(t + 0x9E3779B97F4A7C15ull * ++count);
    }

    std::map<int, int> ParseLeans(const std::string& text)
    {
        std::map<int, int> out;
        size_t at = 0;
        while (at < text.size())
        {
            size_t end = text.find(',', at);
            if (end == std::string::npos) end = text.size();
            const std::string piece = text.substr(at, end - at);
            const size_t colon = piece.find(':');
            if (colon != std::string::npos)
            {
                const int sector = std::atoi(piece.substr(0, colon).c_str()), v = std::atoi(piece.c_str() + colon + 1);
                if (sector >= 1 && sector <= MaxSectors) out[sector] = std::clamp(v, -100, 100);
            }
            at = end + 1;
        }
        return out;
    }

    std::string LeansText(const std::map<int, int>& leans)
    {
        std::string out;
        for (const auto& [sector, v] : leans) out += (out.empty() ? "" : ",") + std::to_string(sector) + ":" + std::to_string(v);
        return out;
    }

    std::map<int, int> ParseSectorSeeds(const std::string& text)
    {
        std::map<int, int> out;
        size_t at = 0;
        while (at < text.size())
        {
            size_t end = text.find(',', at);
            if (end == std::string::npos) end = text.size();
            const std::string piece = text.substr(at, end - at);
            const size_t colon = piece.find(':');
            if (colon != std::string::npos)
            {
                const int sector = std::atoi(piece.substr(0, colon).c_str()), v = std::atoi(piece.c_str() + colon + 1);
                if (sector >= 1 && sector <= MaxSectors)
                {
                    if (v >= 1 && v <= 999) out[sector] = v;
                    else out.erase(sector);
                }
            }
            at = end + 1;
        }
        return out;
    }

    std::string SectorSeedsText(const std::map<int, int>& seeds)
    {
        std::string out;
        for (const auto& [sector, v] : seeds)
            if (v >= 1 && v <= 999) out += (out.empty() ? "" : ",") + std::to_string(sector) + ":" + std::to_string(v);
        return out;
    }

    int SectorSubSeed(const Settings& s, int sector)
    {
        if (s.sectorSeeds.empty()) return 0;
        const std::map<int, int> m = ParseSectorSeeds(s.sectorSeeds);
        const auto it = m.find(sector);
        return it == m.end() ? 0 : it->second;
    }

    uint64_t WithSubSeed(uint64_t sectorSeed, int sub)
    {
        if (sub <= 0) return sectorSeed;
        return Mix(sectorSeed ^ (0xD1B54A32D192ED03ull * uint64_t(sub)));
    }

    uint32_t GameSeed(uint64_t seed) { return uint32_t(Stream(seed, "game").Next() & 0xFFFFFFFFu); }

    std::string Describe(const Settings& s, bool all)
    {
        char buf[512];
        const bool old = s.OldForces();
        std::snprintf(buf, sizeof buf,
                      "v%d seed=%s kind=%s faction=%d civil=%d defends=%d sector=%d from=%d hour=%d size=%d base=%d gen=%d,%d per=%d balance=%d",
                      s.Multiverse() ? 3 : old ? std::min(s.version, 1) : std::clamp(s.version, 2, 2), Code(s.seed).c_str(),
                      s.kind == Kind::Battle ? "battle" : s.Multiverse() ? "multiverse" : "warmap",
                      s.faction, s.civilWar, s.defends, s.sector, s.from, s.hour, s.size, s.base, s.generation[0], s.generation[1],
                      s.perObject, s.balance);
        std::string out = buf;
        if (!old || all) out += " attack=" + std::to_string(s.attack) + " garrison=" + std::to_string(s.garrison);
        if (s.kind == Kind::Battle && (s.lands || all)) out += " lands=" + std::to_string(s.lands);
        if (s.kind == Kind::Battle && s.lands && s.mapGrow != 100) out += " mapgrow=" + std::to_string(s.mapGrow);     // (round 570)
        // (round 640) the generator with a procedural map; (round 655) the menu's line always, so a line kept from before
        // the default became procedural (none) is told from one where the remixed maps were chosen since
        if (s.kind == Kind::Battle && (s.lands == ProceduralLands || all)) out += " mapgen=" + std::to_string(s.mapGen ? s.mapGen : procmap::Version);
        if (s.kind == Kind::Battle && (s.carryFliers || s.carryBoats))     // (round 574)
            out += " carry=" + std::to_string(s.carryFliers) + ":" + std::to_string(s.carryBoats);
        if (s.kind == Kind::Battle && s.sides != 2) out += " sides=" + std::to_string(s.sides);    // (round 552)
        if (s.kind == Kind::Battle && s.bases >= 2) out += " bases=" + std::to_string(s.bases);    // (round 554)
        if (s.kind == Kind::Battle && s.bots) out += " bots=own";      // (round 556)
        if (s.kind == Kind::Battle && !s.roads.empty()) out += " roads=" + s.roads;                // (round 561)
        if (s.kind == Kind::Battle && !s.teams.empty()) out += " teams=" + s.teams;                // (round 553)    // (round 438) a battle on made land
        // (round 478) only what isn't as before, so every older line, record and seed reads and plays as it did
        if (s.builders != OldBuilders || all) out += " builders=" + std::to_string(s.builders);
        if (!s.attackUnits.empty()) out += " attackunits=" + s.attackUnits;
        if (!s.defendUnits.empty()) out += " defendunits=" + s.defendUnits;
        if (s.kind == Kind::WarMap && s.neutral >= 0) out += " neutral=" + std::to_string(s.neutral);   // (round 509)
        if (s.kind == Kind::WarMap && s.pods >= 0) out += " pods=" + std::to_string(s.pods);           // (round 588)
        if (s.kind == Kind::WarMap && s.podHours >= 1) out += " podhours=" + std::to_string(s.podHours);
        if (s.kind == Kind::WarMap && !s.leans.empty()) out += " leans=" + s.leans;      // (round 563)
        if (s.kind == Kind::WarMap && (s.homeStrength[0] != 100 || s.homeStrength[1] != 100))      // (round 569)
            out += " homestrength=" + std::to_string(s.homeStrength[0]) + ":" + std::to_string(s.homeStrength[1]);
        if (s.kind == Kind::WarMap && s.opening)        // (round 562)
            out += " opening=" + (s.opening == -1 ? std::string("home") : s.opening == -2 ? std::string("front") : std::to_string(s.opening));
        // (round 511, V034-PLAN.md 2.17) the original's earth with its homes moved (a made earth's are written below)
        if (s.kind == Kind::WarMap && !s.Multiverse() && (s.humanHome || s.martianHome))
            out += " homes=" + std::to_string(s.humanHome) + ":" + std::to_string(s.martianHome);
        if (s.Multiverse())
        {
            out += " sectors=" + std::to_string(s.sectors);
            // (round 371) the earth's shape, only what isn't its default
            if (s.width) out += " width=" + std::to_string(s.width);
            if (s.height) out += " height=" + std::to_string(s.height);
            if (s.land) out += " land=" + std::to_string(s.land);
            if (s.islands) out += " islands=" + std::to_string(s.islands);
            if (s.rough) out += " rough=" + std::to_string(s.rough);
            if (s.lands || all) out += " lands=" + std::to_string(s.lands);     // (round 613: the menu's line always has it)
            if (s.lands && s.mapGrow != 100) out += " mapgrow=" + std::to_string(s.mapGrow);       // (round 570)
            if (s.lands == ProceduralLands)     // (round 640)
            {
                if (s.landMatch != 1 || all) out += " landmatch=" + std::to_string(s.landMatch);
                out += " mapgen=" + std::to_string(s.mapGen ? s.mapGen : procmap::Version);
                if (!s.sectorSeeds.empty()) out += " sectorseed=" + s.sectorSeeds;     // (round 648)
            }
            else if (all) out += " mapgen=" + std::to_string(s.mapGen ? s.mapGen : procmap::Version);     // (round 655, as above)
            if (s.rails) out += " rails=" + std::to_string(s.rails);       // (round 611)
            if (!s.moves.empty()) out += " moves=" + s.moves;
            if (!s.cut.empty()) out += " cut=" + s.cut;
            if (!s.grow.empty()) out += " grow=" + s.grow;
            if (s.landPull) out += " landpull=" + std::to_string(s.landPull);
            if (s.shape == 1) out += " shape=original";
            if (!s.paint.empty()) out += " paint=" + s.paint;
            if (!s.tint.empty()) out += " tint=" + s.tint;
            if (!s.drawn.empty()) out += " drawn=" + s.drawn;
            if (!s.real.empty()) out += " real=" + s.real;
            if (!s.realAt.empty()) out += " realat=" + s.realAt;
            if (s.realScale > 0) out += " realscale=" + std::to_string(s.realScale);
            if (s.mapScale) out += " mapscale=1";
            if (s.humanHome || s.martianHome) out += " homes=" + std::to_string(s.humanHome) + ":" + std::to_string(s.martianHome);
            if (!s.edges.empty()) out += " edges=" + s.edges;
            if (!s.fractal.empty())
            {
                out += " fractal=" + s.fractal;
                if (s.fractalPower) out += " fpower=" + std::to_string(s.fractalPower);
                if (s.fractalUse) out += " fuse=" + std::to_string(s.fractalUse);
            }
        }
        return out;
    }

    std::map<int, int> UnitChoices(const std::string& text)
    {
        std::map<int, int> out;
        size_t at = 0;
        while (at < text.size())
        {
            size_t end = text.find(',', at);
            if (end == std::string::npos) end = text.size();
            const std::string item = text.substr(at, end - at);
            const size_t colon = item.find(':');
            if (colon != std::string::npos)
            {
                const int type = std::atoi(item.substr(0, colon).c_str()), count = std::atoi(item.substr(colon + 1).c_str());
                if (type > 0 && type < 1000 && count >= 0) out[type] = std::min(count, MostOfAType);
            }
            at = end + 1;
        }
        return out;
    }

    std::string UnitChoicesText(const std::map<int, int>& choices)
    {
        std::string out;
        for (const auto& [type, count] : choices) out += (out.empty() ? "" : ",") + std::to_string(type) + ":" + std::to_string(count);
        return out;
    }

    std::optional<Settings> Parse(const std::string& line)
    {
        Settings s;
        std::istringstream in(line);
        std::string word;
        bool any = false;
        while (in >> word)
        {
            if (word.size() > 1 && word[0] == 'v' && word.find('=') == std::string::npos) { s.version = std::atoi(word.c_str() + 1); continue; }
            const size_t eq = word.find('=');
            if (eq == std::string::npos) continue;
            const std::string key = word.substr(0, eq), value = word.substr(eq + 1);
            const int n = std::atoi(value.c_str());
            any = true;
            if (key == "seed") { if (auto v = ParseCode(value)) s.seed = *v; else return std::nullopt; }
            else if (key == "kind")
            {
                std::string v = value;
                for (char& c : v) if (c >= 'A' && c <= 'Z') c = char(c + 32);
                s.kind = v == "warmap" || v == "multiverse" ? Kind::WarMap : Kind::Battle;
                if (v == "multiverse" && s.sectors == 0) s.sectors = -1;
            }
            else if (key == "faction") s.faction = n;
            else if (key == "civil") s.civilWar = n;
            else if (key == "defends") s.defends = n;
            else if (key == "sector") s.sector = n;
            else if (key == "from") s.from = n;
            else if (key == "hour") s.hour = n;
            else if (key == "size") s.size = n;
            else if (key == "base") s.base = n;
            else if (key == "gen") { s.generation[0] = n; if (auto c = value.find(','); c != std::string::npos) s.generation[1] = std::atoi(value.c_str() + c + 1); }
            else if (key == "per") s.perObject = n;
            else if (key == "balance") s.balance = n;
            else if (key == "sides") s.sides = std::clamp(n, 2, 4);     // (round 552, 5.1)
            else if (key == "bases") s.bases = n <= 1 ? 0 : std::min(n, 4);     // (round 554, 5.2)
            else if (key == "bots") s.bots = value == "own" || n == 1 ? 1 : 0;     // (round 556, 5.3)
            else if (key == "teams")    // (round 553) a digit 0-3 a side, at most four
            {
                s.teams.clear();
                for (char c : value) if (c >= '0' && c <= '3' && s.teams.size() < 4) s.teams += c;
            }
            else if (key == "leans") s.leans = LeansText(ParseLeans(value));      // (round 563)
            else if (key == "homestrength")         // (round 569) "H:M", each 25-300 percent
            {
                const size_t colon = value.find(':');
                const int h = std::atoi(value.substr(0, colon).c_str()), m = colon == std::string::npos ? h : std::atoi(value.substr(colon + 1).c_str());
                s.homeStrength[0] = h ? std::clamp(h, 25, 300) : 100;
                s.homeStrength[1] = m ? std::clamp(m, 25, 300) : 100;
            }
            else if (key == "opening") s.opening = value == "home" ? -1 : value == "front" ? -2 : n >= 1 && n <= MaxSectors ? n : 0;   // (round 562)
            else if (key == "neutral") s.neutral = n < 0 ? -1 : std::min(n, 100);
            else if (key == "pods") s.pods = n < 0 ? -1 : std::min(n, 999);                 // (round 588)
            else if (key == "podhours") s.podHours = n < 1 ? -1 : std::min(n, 720);
            else if (key == "attack") s.attack = n;
            else if (key == "garrison") s.garrison = n;
            else if (key == "builders") s.builders = std::clamp(n, 0, 100);
            else if (key == "attackunits") s.attackUnits = UnitChoicesText(UnitChoices(value));
            else if (key == "defendunits") s.defendUnits = UnitChoicesText(UnitChoices(value));
            // (round 415, a sweep found: "sectors=-1", the random count a kept line writes, came back as 2, the
            // minimum, so every Multiverse earth left on random had two sectors once its line was read again)
            else if (key == "sectors") s.sectors = n == 0 ? 0 : n < 0 ? -1 : std::clamp(n, MinSectors, MaxSectors);
            else if (key == "width") s.width = n ? std::clamp(n, 600, 4096) : 0;
            else if (key == "height") s.height = n ? std::clamp(n, 600, 4096) : 0;
            else if (key == "land") s.land = n ? std::clamp(n, 10, 80) : 0;
            else if (key == "islands") s.islands = std::clamp(n, 0, 100);
            else if (key == "rough") s.rough = n ? std::clamp(n, 1, 100) : 0;
            else if (key == "mapgrow") s.mapGrow = n ? std::clamp(n, 100, 200) : 100;     // (round 570)
            else if (key == "rails") s.rails = std::clamp(n, 0, 100);     // (round 611)
            else if (key == "carry")        // (round 574) F:B, each 0-5
            {
                const size_t colon = value.find(':');
                s.carryFliers = std::clamp(std::atoi(value.substr(0, colon).c_str()), 0, 5);
                s.carryBoats = colon == std::string::npos ? 0 : std::clamp(std::atoi(value.substr(colon + 1).c_str()), 0, 5);
            }
            else if (key == "lands") s.lands = std::clamp(n, 0, MaxLands);   // (round 534: 2 with scenery; round 539: 3 its towns moved; round 541: 4 new villages; round 640: 5 procedural)
            else if (key == "landmatch") s.landMatch = std::clamp(n, 0, 1);    // (round 640)
            else if (key == "sectorseed") s.sectorSeeds = SectorSeedsText(ParseSectorSeeds(value));     // (round 648)
            else if (key == "mapgen") s.mapGen = std::clamp(n, 0, procmap::Version);     // (round 640: a later generator's number plays as this one's)
            else if (key == "moves") s.moves = value;
            else if (key == "landpull") s.landPull = std::clamp(n, 0, 100);
            else if (key == "shape") s.shape = value == "original" ? 1 : 0;
            else if (key == "homes")
            {
                // (round 453) "H:M", each 0 (the generator's) or a sector, 1-30
                const size_t colon = value.find(':');
                const int h = std::atoi(value.substr(0, colon).c_str()), m = colon == std::string::npos ? 0 : std::atoi(value.substr(colon + 1).c_str());
                s.humanHome = h >= 1 && h <= MaxSectors ? h : 0;
                s.martianHome = m >= 1 && m <= MaxSectors && m != s.humanHome ? m : 0;
            }
            else if (key == "realat") { s.realAt.clear(); for (char c : value) if ((std::isdigit(static_cast<unsigned char>(c)) || c == '-' || c == '.' || c == ':') && s.realAt.size() < 32) s.realAt += c; }
            else if (key == "mapscale") s.mapScale = std::atoi(value.c_str()) ? 1 : 0;
            else if (key == "realscale") s.realScale = std::clamp(std::atoi(value.c_str()), 0, 400);
            else if (key == "real") { s.real.clear(); for (char c : value) if ((std::isalnum(static_cast<unsigned char>(c)) || c == '-' || c == '_') && s.real.size() < 64) s.real += c; }
            else if (key == "drawn") { s.drawn.clear(); for (char c : value) if ((std::isalnum(static_cast<unsigned char>(c)) || c == '-' || c == '_') && s.drawn.size() < 64) s.drawn += c; }
            else if (key == "roads") { s.roads.clear(); for (char c : value) if (std::isdigit(static_cast<unsigned char>(c)) || c == ',' || c == ':' || c == '-') s.roads += c; }   // (round 561)
            else if (key == "tint") { s.tint.clear(); for (char c : value) if (std::isxdigit(static_cast<unsigned char>(c)) || c == ',' || c == ':') s.tint += c; }
            else if (key == "paint") { s.paint.clear(); for (char c : value) if (std::isdigit(static_cast<unsigned char>(c)) || c == ',' || c == ':') s.paint += c; }
            else if (key == "edges") { s.edges.clear(); for (char c : value) if (std::isdigit(static_cast<unsigned char>(c)) || c == ',' || c == ':') s.edges += c; }
            else if (key == "grow") { s.grow.clear(); for (char c : value) if (std::isdigit(static_cast<unsigned char>(c)) || c == ',' || c == ':') s.grow += c; }
            else if (key == "cut") { s.cut.clear(); for (char c : value) if (std::isdigit(static_cast<unsigned char>(c)) || c == ',') s.cut += c; }
            else if (key == "fractal")
            {
                // a template's name: letters, digits and dashes only
                s.fractal.clear();
                for (char c : value) if (std::isalnum(static_cast<unsigned char>(c)) || c == '-') s.fractal += char(std::tolower(static_cast<unsigned char>(c)));
            }
            else if (key == "fpower") s.fractalPower = n ? std::clamp(n, 1, 100) : 0;
            else if (key == "fuse") s.fractalUse = std::clamp(n, 0, 2);
        }
        if (!any) return std::nullopt;
        // (update 324, wave 1; HOOKS.md "Version manifests") a line of a newer format than this build's is refused
        if (s.version > Version) return std::nullopt;
        // (update 310, the review) anything out of its range (a hand-edited line) is left to the seed
        auto within = [](int& v, int lo, int hi) { if (v != -1 && (v < lo || v > hi)) v = -1; };
        within(s.faction, 0, 1); within(s.civilWar, 0, 1); within(s.defends, 0, 1); within(s.sector, 1, 30);
        within(s.from, 0, 30); within(s.hour, 0, 23); within(s.size, 0, 2); within(s.base, 0, 2);
        within(s.generation[0], 1, 3); within(s.generation[1], 1, 3); within(s.balance, 0, 3);
        if (s.perObject < 0 || s.perObject > 256) s.perObject = 0;
        s.attack = std::clamp(s.attack, 25, 1000);
        s.garrison = std::clamp(s.garrison, 0, 1000);
        if (s.kind != Kind::WarMap) s.sectors = 0;
        if (s.kind != Kind::Battle) s.bases = 0;
        if (s.kind != Kind::Battle) s.bots = 0;
        if (s.bases >= 2) s.sides = std::max(s.sides, s.bases);
        return s;
    }
}
