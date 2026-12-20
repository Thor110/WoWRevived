// (round 376, docs/MULTIVERSE.md "For the original game") A Multiverse earth's battle maps packed for the original
// game: each of its 30 sectors' battle map made from the earth's seed (as WoW Engine makes them, landmaker), on the
// sector's own map's size and ground, and written into a MAPS.WoW the original reads (its loose map files it never
// reads: docs/MODERN.md "Loose map files"), with the side's mini-maps made to match. Everything else in MAPS.WoW is
// copied as it was. The war map's shape can't go: its tables are in WoW.exe (ENGINE_LIMITS.md "War map").
#pragma once
#include "core/ProcMap.h"
#include <cstdint>
#include <functional>
#include <map>
#include <optional>
#include <span>
#include <string>
#include <vector>

#include "core/LandMaker.h"
#include "core/Models.h"
#include "core/Sprite.h"

namespace wow::package
{
    // the made seed of a sector's battle map (the earth's seed and the sector, as BuildBattleMap makes it)
    inline uint64_t SectorSeed(uint64_t earthSeed, int sector) { return earthSeed ^ (uint64_t(uint32_t(sector)) * 0x9E3779B97F4A7C15ull); }
    // the water a made map has: more on a coast
    inline int WaterFor(bool landlocked) { return landlocked ? 6 : 22; }

    struct Made
    {
        landmaker::Land land;
        std::vector<uint8_t> cls, atm;          // unpacked
    };
    // the sector's battle map from the seed, on `src`'s size, light and ground
    // (round 536) with `scenery` (the original's dat\<sector>.nsb), the original's ground given back round its built places
    // (round 539, lands=3) with `towns` (landmaker::PlanTownMoves), the towns moved: their own ground restored where they go
    // and their painting with them
    // (round 570, V034-PLAN.md 5.5 / 5.9) `width` x `height` past the borrowed map's: a larger map, its heights and
    // water from the borrowed map spread over it (landmaker::Enlarged), `scenery` already moved out to scale
    // (landmaker::ScaledScenery), its ground painted from the borrowed map's (not draped: the towns aren't moved)
    Made MakeSector(uint64_t seed, const Terrain& src, int water, const std::vector<SceneryObject>* scenery = nullptr,
                    const std::vector<landmaker::TownMove>* towns = nullptr, int width = 0, int height = 0,
                    bool levelRails = true);     // (round 614, [Modern] "Level made railways") the railway bed graded

    // the original's limits for a battle map (ENGINE_LIMITS.md "Terrain Format"): a note for each one it's beyond,
    // empty when the original reads it as it reads its own
    std::vector<std::string> BeyondTheOriginal(const Terrain& made, const Terrain& original);

    struct Result
    {
        std::vector<uint8_t> maps;              // the new MAPS.WoW
        std::map<int, std::vector<uint8_t>> scenery;    // sector to its dat\<sector>.nsb, kept off the new water
        int sectors = 0;                        // battle maps made
        std::vector<std::string> notes;         // anything past the original's limits, and what was left as it was
    };
    // MAPS.WoW's entries (name to stored bytes, in the archive's order) rebuilt with sectors 1-30's made maps: their
    // LANDnn.CLS / .ATM and both sides' mini-maps (HMINnn / MMINnn.SPR), packed as the game's are. `mapOf` gives a
    // sector's map file (OBJ.ojd's, "land04.cls"); `landlocked` whether the original's sector has no coast.
    // `scenery` gives a sector's dat\<sector>.nsb (if any): it comes back without its bridges and without what
    // stands in the made map's water. `progress` (if given) is told each sector as it's done.
    // (round 649, docs/PROCEDURAL-MAPS.md phase 13) with `procedural`, each sector's map made wholly from the seed
    // (procmap::Make, as a lands=5 line's battles are on an earth with no war map earth under them): the original's
    // size, its entry points kept dry and joined by roads, both sides' bases' sites (AI.ojd's lists for the sector)
    // kept level and clear; the line's generator (mapgen=, 0 the current one) and sub-seeds (sectorseed=). Its scenery
    // is the made map's own (dat\<sector>.nsb written for every sector made)
    struct Procedural
    {
        int version = 0;
        std::string sectorSeeds;
        std::vector<uint8_t> aiOjd;             // AI.ojd's bytes (empty: no sites kept)
    };
    Result PackMaps(const std::vector<std::pair<std::string, std::vector<uint8_t>>>& entries, uint64_t earthSeed,
                    const std::function<std::string(int)>& mapOf, const std::function<bool(int)>& landlocked,
                    const std::function<std::optional<std::vector<uint8_t>>(int)>& scenery = {},
                    const std::function<void(int)>& progress = {}, const Procedural* procedural = nullptr);
    // (round 649) the procedural map's request for one of the original's sectors, as PackMaps makes it (also for the
    // tests): src the original sector's map
    procmap::Request ProceduralRequest(uint64_t earthSeed, int sector, const Terrain& src, bool landlocked, const Procedural& p);
    // the scenery kept on a made map (round 534: landmaker::KeepScenery's rule; before, everything not on water but the bridges)
    std::vector<uint8_t> KeepScenery(std::span<const uint8_t> nsb, const landmaker::Land& land);
}
