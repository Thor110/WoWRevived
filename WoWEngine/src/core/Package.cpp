#include "core/Package.h"
#include "core/Archive.h"
#include "core/Ffuh.h"
#include "core/Scenery.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <span>

namespace wow::package
{
    Made MakeSector(uint64_t seed, const Terrain& src, int water)
    {
        Made m;
        const landmaker::Ground ground = landmaker::GroundImage(src);
        // (round 408) a coastal sector's with room for its boats (landmaker::MakeSeaLand)
        m.land = water >= WaterFor(false) ? landmaker::MakeSeaLand(seed, src.width, src.height, water)
                                          : landmaker::MakeLand(seed, src.width, src.height, water);
        // (round 438, the owner: the AI "can traverse the new terrain easily and properly"; an arena on made land found
        // Human vehicles deployed where the borrowed map has its sea, which the computer player's routes, sites and
        // entry points (the original sector's) know nothing of: they were never reached) the borrowed map's sea kept
        // where it is, only its land made new; then the land made one piece again
        const int cw = src.width - 1, ch = src.height - 1;
        if (src.tiles.size() >= size_t(cw) * size_t(ch) && m.land.width == src.width && m.land.height == src.height)
        {
            for (int y = 0; y < ch; y++)
                for (int x = 0; x < cw; x++)
                {
                    const int t = src.tiles[size_t(y) * size_t(cw) + size_t(x)] & 15;
                    if (t < 1 || t > 3) continue;
                    for (int vy = y; vy <= y + 1; vy++)
                        for (int vx = x; vx <= x + 1; vx++) m.land.heights[size_t(vy) * size_t(m.land.width) + size_t(vx)] = 0;
                }
            landmaker::JoinLand(m.land);
        }
        m.land.cell = int32_t(src.header[9]);
        m.land.rowStep = int32_t(src.header[10]);
        m.land.heightScale = int32_t(src.header[11]);
        m.cls = landmaker::WriteCls(m.land, ground, seed);
        m.atm = landmaker::WriteAtm(m.land);
        return m;
    }

    std::vector<std::string> BeyondTheOriginal(const Terrain& made, const Terrain& original)
    {
        std::vector<std::string> notes;
        char line[160];
        // the landscape's arrays are sized from the header (no cap), but the war map's sites, entry points and the
        // site plan are the original sector's: a map of another size puts them elsewhere
        if (made.width != original.width || made.height != original.height)
        {
            std::snprintf(line, sizeof line, "%d x %d vertices, the original sector's is %d x %d (its sites and entry points would be elsewhere)",
                          made.width, made.height, original.width, original.height);
            notes.push_back(line);
        }
        // the patch numbers are 16 bits (the per-half-cell map is u16)
        if (made.header[2] > 65535u)
        {
            std::snprintf(line, sizeof line, "%u ground patches, past the 65,535 a map can number", made.header[2]);
            notes.push_back(line);
        }
        return notes;
    }

    std::vector<uint8_t> KeepScenery(std::span<const uint8_t> nsb, const landmaker::Land& land)
    {
        const std::vector<SceneryObject> all = LoadScenery(nsb);
        std::vector<SceneryObject> kept;
        const int cell = std::max(1, land.cell >> 16), cw = land.width - 1, ch = land.height - 1;
        auto water = [&](int x, int y) {
            const int cx = std::clamp(x / cell, 0, cw - 1), cy = std::clamp(y / cell, 0, ch - 1);
            const int t = land.atm[size_t(cy) * size_t(cw) + size_t(cx)] & 15;
            return t >= 1 && t <= 3;
        };
        for (const SceneryObject& o : all)
        {
            if (o.type >= 445 && o.type <= 447) continue;
            if (water(o.x, o.y)) continue;
            kept.push_back(o);
        }
        return WriteScenery(kept);
    }

    namespace
    {
        std::string Upper(std::string s)
        {
            for (char& c : s) c = char(std::toupper(static_cast<unsigned char>(c)));
            return s;
        }
    }

    Result PackMaps(const std::vector<std::pair<std::string, std::vector<uint8_t>>>& entries, uint64_t earthSeed,
                    const std::function<std::string(int)>& mapOf, const std::function<bool(int)>& landlocked,
                    const std::function<std::optional<std::vector<uint8_t>>(int)>& scenery,
                    const std::function<void(int)>& progress)
    {
        Result r;
        std::map<std::string, size_t> at;
        for (size_t i = 0; i < entries.size(); i++) at[Upper(entries[i].first)] = i;
        auto find = [&](const std::string& name) -> const std::vector<uint8_t>* {
            auto it = at.find(Upper(name));
            return it == at.end() ? nullptr : &entries[it->second].second;
        };
        std::map<std::string, std::vector<uint8_t>> replaced;      // name (upper) to unpacked bytes
        for (int sector = 1; sector <= 30; sector++)
        {
            std::string file = mapOf(sector);
            const size_t slash = file.find_last_of("\\/");
            if (slash != std::string::npos) file = file.substr(slash + 1);
            const std::string base = Upper(file.substr(0, file.rfind('.')));
            char note[160];
            if (replaced.count(base + ".CLS")) continue;            // a map two sectors share, made once (the first's)
            const std::vector<uint8_t>* cls = find(base + ".CLS");
            const std::vector<uint8_t>* atm = find(base + ".ATM");
            if (!cls || !atm)
            {
                std::snprintf(note, sizeof note, "sector %d: %s not in MAPS.WoW, left as it was", sector, base.c_str());
                r.notes.push_back(note);
                continue;
            }
            try
            {
                const Terrain src = Terrain::Load(ffuh::Decompress(*cls), ffuh::Decompress(*atm));
                Made m = MakeSector(SectorSeed(earthSeed, sector), src, WaterFor(landlocked(sector)));
                const Terrain made = Terrain::Load(m.cls, m.atm);
                for (const std::string& b : BeyondTheOriginal(made, src))
                {
                    std::snprintf(note, sizeof note, "sector %d: %s", sector, b.c_str());
                    r.notes.push_back(note);
                }
                // both sides' mini-maps, each from its own original's colours
                char mini[32];
                for (const char* side : { "HMIN", "MMIN" })
                {
                    std::snprintf(mini, sizeof mini, "%s%02d.SPR", side, sector);
                    if (const std::vector<uint8_t>* spr = find(mini))
                    {
                        const IndexedImage original = Sprite(ffuh::Decompress(*spr)).Decode();
                        replaced[mini] = EncodeSprite(landmaker::MakeMiniMap(m.land, src, original));
                    }
                }
                if (scenery)
                    if (auto nsb = scenery(sector))
                    {
                        try { r.scenery[sector] = KeepScenery(*nsb, m.land); }
                        catch (const std::exception&) {}
                    }
                replaced[base + ".CLS"] = std::move(m.cls);
                replaced[base + ".ATM"] = std::move(m.atm);
                r.sectors++;
            }
            catch (const std::exception& e)
            {
                std::snprintf(note, sizeof note, "sector %d: not made (%s), left as it was", sector, e.what());
                r.notes.push_back(note);
            }
            if (progress) progress(sector);
        }
        std::vector<KatEntry> out;
        out.reserve(entries.size());
        for (const auto& [name, bytes] : entries)
        {
            auto it = replaced.find(Upper(name));
            if (it == replaced.end()) out.push_back({ name, bytes });
            else out.push_back({ name, ffuh::Compress(it->second) });
        }
        r.maps = WriteKat(out);
        return r;
    }
}
