#include "core/Package.h"
#include "core/Archive.h"
#include "core/Ffuh.h"
#include "core/Scenery.h"
#include "core/AiTable.h"
#include "core/Deployment.h"
#include "core/Skirmish.h"
#include "core/Sprite.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cctype>
#include <cstdio>
#include <span>

namespace wow::package
{
    constexpr int RailGradePasses = 3000;     // (round 614) the railway bed's smoothing, measured to the original's flatness

    Made MakeSector(uint64_t seed, const Terrain& borrowed, int water, const std::vector<SceneryObject>* scenery,
                    const std::vector<landmaker::TownMove>* towns, int width, int height, bool levelRails)
    {
        Made m;
        // (round 570) a larger map: the borrowed map spread over its size, for what the made land reads of it
        const bool larger = (width > borrowed.width || height > borrowed.height);
        const Terrain enlarged = larger ? landmaker::Enlarged(borrowed, width, height) : Terrain{};
        const Terrain& src = larger ? enlarged : borrowed;
        if (larger) towns = nullptr;
        // (round 539, lands=3) the towns moved: their own ground and scenery where they go
        const bool moving = towns && !towns->empty() && scenery;
        const Terrain movedSrc = moving ? landmaker::MovedOriginal(src, *towns) : Terrain{};
        const std::vector<SceneryObject> movedScenery = moving ? landmaker::MoveScenery(*scenery, *towns, src) : std::vector<SceneryObject>{};
        const Terrain& builtOn = moving ? movedSrc : src;
        const std::vector<SceneryObject>* builtList = moving ? &movedScenery : scenery;
        const landmaker::Ground ground = landmaker::GroundImage(borrowed);     // (the painting: the borrowed map's own)
        // (round 408) a coastal sector's with room for its boats (landmaker::MakeSeaLand)
        // (round 535, 3.4) the borrowed map's sea, rivers and lakes are kept (round 439), so a sector has its coast and
        // its room for boats already: the made land is new hills and no water of its own (before, a fifth of it more
        // sea on a coast and lakes inland, laid over the original's land, its towns and the bases' sites, and drawn
        // flat, as the original painted no water there)
        (void)water;
        // (round 537: at the original's own height scale, so its slopes are measured as the original's are)
        m.land = landmaker::MakeLand(seed, src.width, src.height, 0, int32_t(src.header[11] ? src.header[11] : 69070));
        // (round 536) its hills as many and as high as the original's (the original's lowlands and peaks, elsewhere)
        landmaker::MatchHeights(m.land, src);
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
            // (round 535, 3.4) the banks of the kept water eased down to it, not a cliff of the made land's height
            landmaker::EaseShores(m.land);
            // (round 536) its towns, streets and bridges on the ground they were built on
            std::vector<uint8_t> fixed;
            if (builtList) landmaker::RestoreBuiltGround(m.land, builtOn, *builtList, 3, 12, &fixed);
            // (round 540) and its high ground (the crags it painted there kept on a ridge); with the towns moved, the
            // ground as moved (a town's square brings its own heights)
            if (fixed.empty()) fixed.assign(m.land.heights.size(), 0);
            landmaker::KeepHighlands(m.land, builtOn, 12, 2, 10, &fixed);
            // (round 614, the owner: "we should also flatten railway tracks a little or entirely, gauge how they are done
            // across the original maps as I just loaded up a map and tracks across bumpy terrain look terrible") the
            // railway bed graded as the original's is: measured on its 27 maps with railways, a bed cell's corners lie
            // within 0.1-1.5 height units of each other on average against 2-7 for the grass beside it, where the made
            // hills had them 2-9 apart. The bed's corners smoothed among themselves (each the mean of itself and its
            // neighbours on the bed, many times over: level across the bed, gentle along it), then held while the
            // ground round them eases to them
            if (!larger && levelRails)
            {
                const int W = m.land.width, H = m.land.height;
                std::vector<uint8_t> bed(size_t(W) * size_t(H), 0);
                for (int y = 0; y < ch; y++)
                    for (int x = 0; x < cw; x++)
                        if ((builtOn.tiles[size_t(y) * size_t(cw) + size_t(x)] & 15) == 11)
                            for (int vy = y; vy <= y + 1; vy++)
                                for (int vx = x; vx <= x + 1; vx++) bed[size_t(vy) * size_t(W) + size_t(vx)] = 1;
                // (a corner the bed shares with the water beside it is graded with the bed too: zeroed with the water, it
                // dipped the rails into the river, where the original keeps them level along the bank)
                // (the bed's corners and each one's neighbours on the bed, listed once, so many passes stay quick)
                std::vector<size_t> at;
                std::vector<std::array<int, 4>> nb;
                std::vector<int> index(bed.size(), -1);
                for (size_t i = 0; i < bed.size(); i++) if (bed[i]) { index[i] = int(at.size()); at.push_back(i); }
                for (size_t i : at)
                {
                    const int x = int(i % size_t(W)), y = int(i / size_t(W));
                    std::array<int, 4> n{ -1, -1, -1, -1 };
                    if (x > 0) n[0] = index[i - 1];
                    if (x + 1 < W) n[1] = index[i + 1];
                    if (y > 0) n[2] = index[i - size_t(W)];
                    if (y + 1 < H) n[3] = index[i + size_t(W)];
                    nb.push_back(n);
                }
                std::vector<double> h(at.size()), next(at.size());
                for (size_t k = 0; k < at.size(); k++) h[k] = m.land.heights[at[k]];
                for (int pass = 0; pass < RailGradePasses; pass++)
                {
                    for (size_t k = 0; k < at.size(); k++)
                    {
                        double sum = h[k];
                        int n = 1;
                        for (int j : nb[k]) if (j >= 0) { sum += h[size_t(j)]; n++; }
                        next[k] = sum / n;
                    }
                    std::swap(h, next);
                }
                for (size_t k = 0; k < at.size(); k++) m.land.heights[at[k]] = uint8_t(std::clamp(int(std::lround(h[k])), 1, 255));
                for (size_t i : at) fixed[i] = 1;
            }
            // (round 536) no steeper than the original's own gentle ground (its peaks lowered, slopes up to its towns)
            landmaker::LimitSlopes(m.land, &fixed);
            // (round 541) and none too steep to draw
            landmaker::FitDrawable(m.land, int32_t(src.header[11] ? src.header[11] : 69070), int32_t(src.header[10] ? src.header[10] : 927004));
            landmaker::JoinLand(m.land);
            // (round 537) a cell the original has as land, all four corners on its water's edge (a narrow bank in a river's
            // bend), stays land as the original's: its corners at the water's level made it water, drawn as a dark block
            // and closed to vehicles where the original drew its bank and let them by
            for (int y = 0; y < ch; y++)
                for (int x = 0; x < cw; x++)
                {
                    const size_t ci = size_t(y) * size_t(cw) + size_t(x);
                    const int was = builtOn.tiles[ci] & 15, now = m.land.atm[ci] & 15;
                    if ((was < 1 || was > 3) && now >= 1 && now <= 3) m.land.atm[ci] = uint8_t(was);
                }
            // (round 613, docs/MAPGEN.md plan step 1) the original's ground class kept wherever its painting is kept:
            // land stays the original's land class (roads, railway bed, fields, rock, impassable crags) and water its
            // depth (shallow, mid, deep), not every land cell grass and every water cell deep; so a road is cheap to cross
            // and closed to building as drawn, the shallows fordable as the original's, and the railways traced again.
            // Only where the painting is draped cell for cell (not a larger map's, painted in blocks)
            if (!larger)
                for (int y = 0; y < ch; y++)
                    for (int x = 0; x < cw; x++)
                    {
                        const size_t ci = size_t(y) * size_t(cw) + size_t(x);
                        const int was = builtOn.tiles[ci] & 15, now = m.land.atm[ci] & 15;
                        if (was < 1 || was > 15 || now < 1) continue;
                        const bool wasWater = was <= 3, nowWater = now <= 3;
                        if (wasWater == nowWater) m.land.atm[ci] = uint8_t((m.land.atm[ci] & ~15) | was);
                    }
        }
        m.land.cell = int32_t(src.header[9]);
        m.land.rowStep = int32_t(src.header[10]);
        std::vector<int16_t> shifts;
        if (moving) shifts = landmaker::TownShifts(*towns, src.width - 1, src.height - 1);
        // (round 535: draped, not at an offset; round 570: a larger map's painted from the borrowed map's ground in blocks,
        // as draping takes the original's patches at its own size)
        m.cls = larger ? landmaker::WriteCls(m.land, ground, seed) : landmaker::WriteClsDraped(m.land, ground, src, seed, moving ? &shifts : nullptr);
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
        // the patch numbers are 16 bits (the per-half-cell map is u16, 0xFFFF none). (Round 569: counted from the
        // offset table, header 0x3C to the patch data at 0x40, 4 bytes each; before, header 0x08 was read, which is the
        // vertex count, so a 301 x 301 map was flagged though it numbers far fewer patches)
        const uint32_t patches = made.header[16] > made.header[15] ? (made.header[16] - made.header[15]) / 4u : 0u;
        if (patches > 65535u)
        {
            std::snprintf(line, sizeof line, "%u ground patches, past the 65,535 a map can number", patches);
            notes.push_back(line);
        }
        return notes;
    }

    std::vector<uint8_t> KeepScenery(std::span<const uint8_t> nsb, const landmaker::Land& land)
    {
        // (round 534) landmaker::KeepScenery's rule, the battle maps' lands=2 too
        return WriteScenery(landmaker::KeepScenery(land, LoadScenery(nsb)));
    }

    namespace
    {
        std::string Upper(std::string s)
        {
            for (char& c : s) c = char(std::toupper(static_cast<unsigned char>(c)));
            return s;
        }
    }

    procmap::Request ProceduralRequest(uint64_t earthSeed, int sector, const Terrain& src, bool landlocked, const Procedural& p)
    {
        procmap::Request q;
        q.seed = SectorSeed(earthSeed, sector);
        if (!p.sectorSeeds.empty())
        {
            const std::map<int, int> subs = skirmish::ParseSectorSeeds(p.sectorSeeds);
            if (auto it = subs.find(sector); it != subs.end()) q.seed = skirmish::WithSubSeed(q.seed, it->second);
        }
        q.width = src.width;
        q.height = src.height;
        if (src.header[9]) q.cell = int32_t(src.header[9]);
        if (src.header[10]) q.rowStep = int32_t(src.header[10]);
        if (src.header[11]) q.heightScale = int32_t(src.header[11]);
        q.coastal = !landlocked;
        if (p.version) q.version = std::clamp(p.version, 1, procmap::Version);
        // the ways in: the original's entry points (FrontEnd's, where no war map earth gives them), then the sites
        for (int previous = 1; previous <= 99; previous++)
            for (int moveClass : { 0, 5 })
            {
                int x = 0, y = 0;
                deploy::EntryPoint(previous, sector, moveClass, x, y);
                if (!x && !y) continue;
                if (moveClass == 5) { if (q.coastal) q.boatEntries.push_back({ x, y }); }
                else { q.keepDry.push_back({ x, y, 6 }); q.roadEnds.push_back({ x, y }); }
            }
        if (!p.aiOjd.empty())
        {
            AiTable table;
            try { table = AiTable::Load(p.aiOjd); } catch (const std::exception&) {}
            for (int f = 0; f < 2; f++)
            {
                auto it = table.rules[f].find(sector);
                if (it == table.rules[f].end()) continue;
                for (const AiRule& r : it->second)
                {
                    const int x = int16_t(r.words[0]), y = int16_t(r.words[1]), type = int16_t(r.words[2]);
                    q.keepDry.push_back({ x, y, 4 });
                    q.sites.push_back({ x, y, type });
                }
                if (!it->second.empty()) q.roadEnds.push_back({ int(int16_t(it->second.front().words[0])), int(int16_t(it->second.front().words[1])) });
            }
        }
        return q;
    }

    Result PackMaps(const std::vector<std::pair<std::string, std::vector<uint8_t>>>& entries, uint64_t earthSeed,
                    const std::function<std::string(int)>& mapOf, const std::function<bool(int)>& landlocked,
                    const std::function<std::optional<std::vector<uint8_t>>(int)>& scenery,
                    const std::function<void(int)>& progress, const Procedural* procedural)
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
                if (procedural)
                {
                    // (round 649) the map made wholly from the seed, its own scenery and mini-maps
                    procmap::Made pm = procmap::Make(ProceduralRequest(earthSeed, sector, src, landlocked(sector), *procedural));
                    if (pm.cls.empty()) throw std::runtime_error("nothing made");
                    const Terrain made = Terrain::Load(pm.cls, pm.atm);
                    for (const std::string& b : BeyondTheOriginal(made, src))
                    {
                        std::snprintf(note, sizeof note, "sector %d: %s", sector, b.c_str());
                        r.notes.push_back(note);
                    }
                    char mini[32];
                    for (const char* side : { "HMIN", "MMIN" })
                    {
                        std::snprintf(mini, sizeof mini, "%s%02d.SPR", side, sector);
                        if (const std::vector<uint8_t>* spr = find(mini))
                        {
                            const IndexedImage original = Sprite(ffuh::Decompress(*spr)).Decode();
                            replaced[mini] = EncodeSprite(procmap::MiniMap(pm.land, src, original));
                        }
                    }
                    r.scenery[sector] = WriteScenery(pm.scenery);
                    replaced[base + ".CLS"] = std::move(pm.cls);
                    replaced[base + ".ATM"] = std::move(pm.atm);
                    r.sectors++;
                    if (progress) progress(sector);
                    continue;
                }
                // (round 536) the scenery first, so the made land keeps the original's ground round its built places
                std::optional<std::vector<uint8_t>> nsb = scenery ? scenery(sector) : std::nullopt;
                std::vector<SceneryObject> list;
                if (nsb) { try { list = LoadScenery(*nsb); } catch (const std::exception&) { nsb.reset(); } }
                Made m = MakeSector(SectorSeed(earthSeed, sector), src, WaterFor(landlocked(sector)), nsb ? &list : nullptr);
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
                if (nsb) r.scenery[sector] = WriteScenery(landmaker::KeepScenery(m.land, list, nullptr, &src));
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
