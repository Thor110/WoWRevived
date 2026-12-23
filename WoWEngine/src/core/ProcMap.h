// (round 640, docs/PROCEDURAL-MAPS.md) Procedural battle maps: lands=5. A battle map made wholly from numbers, its
// ground painted from its own ground classes (the ATM) by the rules measured on the original's 30 maps, so nothing of
// an original map's picture is laid on it.
//
// The measuring (phase 1): every original map's ground drawn unlit (landmaker::GroundImage) and each pixel counted by
// its cell's class, inside a class's own ground (all eight neighbours of its class) apart from its borders. A class's
// look on a map is the texels its inside is painted with and how often each is (the 16 commonest; MeasureLook).
// `wowdump --mapgen-survey <game> <out.inc>` measures all 30 and writes the table the engine is built with
// (src/core/ProcLooks.inc): numbers only, no picture.
//
// The painting (phase 9, first part): each pixel takes the class of the cell at its place on the ground, that place
// shaken by up to a cell and a third near a class's border (so two classes meet in a speckled band about three cells
// wide, as the original's do: MAPGEN.md section 0), then a texel by its class's look, picked by a hash of the pixel's
// place in its cell and one of four variants of the cell; so the inside of a class repeats among four patterns and
// flat cells share their patches, as the original's do.
#pragma once
#include <array>
#include <functional>
#include <cstdint>
#include <span>
#include <string>
#include <vector>

#include "core/LandMaker.h"
#include "core/Scenery.h"

namespace wow::procmap
{
    // the version of the generator's rules (the seed line's mapgen=): a change that makes another map from the same
    // line raises it, and a line keeps the number it was played with (docs/PROCEDURAL-MAPS.md phase 15)
    constexpr int Version = 12;     // (round 641: 2, the settlements and landmarks; round 642: 3, the ways in joined broadly, the railways, the docks;
                                   // round 643: 4, the build sites clear of roads, the woods as dense as the originals';
                                   // round 644: 5, the earth's own rivers where the war map has them;
                                   // round 645: 6, the earth's towns and roads; round 646: 7, the earth's land cover; round 647: 8, the earth's railways;
                                   // round 652: 9, fields each in a colour of its own and larger, the land cover in broader
                                   // patches, crags raised where the earth is rock, headlands ragged, necks that wander;
                                   // round 653: 10, the classes tidied: no specks of rock, brown or meadow, fields in farmlands;
                                   // round 654: 11, the homes as the capitals (London's river, the Grampians' stepped ring),
                                   // a few big steep hills, and cliffs on the coasts;
                                   // round 656: 12, the earth's capital river (the Thames) carried over every map it crosses)

    // a ground class's look: up to 16 texels and each one's share in 65,536ths (the commonest first; the shares add
    // up to 65,536 when count isn't 0)
    struct Look
    {
        uint8_t count = 0;
        uint8_t texel[16] = {};
        uint16_t share[16] = {};
    };
    using Looks = std::array<Look, 16>;     // by class (the ATM's low nibble)

    // a map's looks from its ground (landmaker::GroundImage): each class's inside, or every pixel of the class where its
    // inside has fewer than `least` pixels
    Looks MeasureLooks(const landmaker::Ground& ground, int least = 400);
    // the table the engine is built with (ProcLooks.inc): the 30 original maps' looks, in OBJ.ojd's map order
    // (land01 to land30); a map's look set is picked by the seed (phase 9: by the earth's region)
    std::span<const Looks> OriginalLooks();
    // the looks written as C++ for ProcLooks.inc
    std::string LooksSource(const std::vector<Looks>& maps, const std::vector<std::string>& names);
    // a class's look with every class it hasn't got filled from the nearest that has (water from water, land from
    // land): a map without a class (no railway on it) still paints one
    Looks Completed(const Looks& looks);

    // the painter for a land: its ground classes (land.atm's low nibble) painted with `looks`
    // (round 652, mapgen=9) `tone`, one byte a cell (empty: none): a field's (classes 6 and 14) own colour, 1-255, so each
    // field is painted mostly in one of its look's texels (picked by their shares) as the originals' fields are, not
    // in the whole mix; 0 the mix as before
    landmaker::Painter PainterFor(const landmaker::Land& land, const Looks& looks, uint64_t seed, std::span<const uint8_t> tone = {});

    // (phase 3) a sector's frame on its earth: the war map's pixels a battle map covers (its sector's own pixels and
    // a margin round them, widened to the battle map's shape and centred), each pixel's land (1) or sea (0) and its
    // relief (0-255: the land's height, the sea's depth), the battle map's top the war map's north. Empty (width 0):
    // nothing to match (landmatch=0).
    struct Frame
    {
        int x0 = 0, y0 = 0, width = 0, height = 0;  // the war map pixels it covers
        std::vector<uint8_t> land, relief, ours;    // width x height (ours: the sector's own pixel)
        // (round 644, phase 2) the earth's rivers under it (AddRivers): each pixel's flow (0 none, 1-3 wider
        // downstream) and the way it runs on, 1-8 the neighbour (x + RiverDx[d-1], y + RiverDy[d-1]), 0 none
        std::vector<uint8_t> river, riverWay;
        // (round 645, phase 2) the earth's towns and roads on it (AddTowns), in the frame's pixels (a pixel's middle at
        // x + 0.5): each place and its kind (0 a farm, 1 a village, 2 a town), each road's run of points
        struct Place { double x = 0, y = 0; int kind = 0; };
        std::vector<Place> places;
        std::vector<std::vector<std::pair<double, double>>> roads;
        // (round 646, phase 2) the earth's land cover under it (AddCover): each pixel's kind (warmap::CoverKind: 0 the
        // sea, 1 grass, 2 fields, 3 heath, 4 rock, 5 woods, 6 meadow); empty: none
        std::vector<uint8_t> cover;
        // (round 647, phase 2) the earth's railways over it (AddRails): each line's runs of points in the frame's pixels
        // (a pixel's middle at x + 0.5), as far as two pixels past its edge
        std::vector<std::vector<std::pair<double, double>>> rails;
        bool Empty() const { return width < 2 || height < 2; }
        bool HasRivers() const;
    };
    inline constexpr int RiverDx[8] = { 1, 1, 0, -1, -1, -1, 0, 1 }, RiverDy[8] = { 0, 1, 1, 1, 0, -1, -1, -1 };
    // (round 644) the earth's river layer (warmap::RiverFlow, w x h: flow and each pixel's next pixel down, its index
    // in the earth) cut out for a frame
    void AddRivers(Frame& frame, std::span<const uint8_t> flow, std::span<const int32_t> down, int w, int h);
    // (round 645) the earth's towns (x, y, kind on an earth w pixels wide) and roads (runs of pixel indices) cut out for
    // a frame: the places on it, each road's runs on it (and a pixel past its edge, so a road runs off the map)
    void AddTowns(Frame& frame, const std::vector<std::array<int, 3>>& places, const std::vector<std::vector<int32_t>>& roads, int w, int h);
    // (round 646) the earth's land cover (w x h, warmap::LandCover's) cut out for a frame
    void AddCover(Frame& frame, std::span<const uint8_t> cover, int w, int h);
    // (round 647) the earth's railways (each a line of points in the earth's pixels, warmap::EarthRailways') cut out for
    // a frame
    void AddRails(Frame& frame, const std::vector<std::vector<std::array<double, 2>>>& lines);
    // the frame's railways on a battle map of width x height vertices (cell: 16.16 world units a cell), world units:
    // each run cut at the map's edges (8 world units in) and its points every 30 world units, as railways::Plan's are.
    // A battle map matching the war map (mapgen=8) lays these (BattleMap::Setup::madeRailLines) and is made knowing
    // them (Request::rails)
    std::vector<std::vector<std::pair<double, double>>> FrameRailsWorld(const Frame& frame, int width, int height, int32_t cell);
    // the frame of `sector` on an earth of w x h pixels (labels: each pixel's sector, 0 the sea; relief as Geography's),
    // for a battle map `aspect` times as wide as it's high; the pixels off the canvas are sea
    Frame FrameOf(std::span<const uint8_t> labels, std::span<const uint8_t> relief, int w, int h, int sector, double aspect, double margin = 1.15);

    // (phase 3) the ways in on a frame: for each neighbour, where its units come onto the battle map, on the edge
    // that faces it on the war map (the way from the sector's middle to the neighbour's, from the map's middle to
    // its edge), at the nearest land of the earth on that edge for the land units and the nearest sea for boats
    // (`boat` false: no sea on the frame's edges). World units, 6 cells in from the edge.
    struct Way { int neighbour = 0, landX = 0, landY = 0, boatX = 0, boatY = 0; bool boat = false; };
    std::vector<Way> WaysIn(std::span<const uint8_t> labels, int w, int h, const Frame& frame, int sector, std::span<const int> neighbours,
                            int width, int height, int32_t cell);

    // What a procedural battle map is made from
    struct Request
    {
        uint64_t seed = 0;
        int width = 201, height = 201;              // vertices
        int32_t cell = 1310982, rowStep = 927004, heightScale = 69070;  // 16.16, the CLS header's
        bool coastal = true;                        // the sector has a coast (its war map sector isn't landlocked)
        Frame frame;                                // (landmatch=1) the earth under it
        // world places kept dry and gentle, each with its radius in cells (the entry points, the bases' build sites)
        struct Keep { int x = 0, y = 0, radius = 6; };
        std::vector<Keep> keepDry;
        std::vector<std::pair<int, int>> boatEntries;   // world places a boat comes in at: kept as sea, joined to the edge
        std::vector<std::pair<int, int>> roadEnds;      // world places the roads join (the entry points, the bases)
        int looksIndex = -1;                        // the look set (OriginalLooks' index); -1 picked by the seed
        int version = Version;                      // the generator (mapgen=): 1 the land, roads and woods; 2 its settlements too
        // (round 642, mapgen=3) the railways the battle map lays on it (railways::Plan, world units): kept clear of
        // buildings and woods, carried over water on a railway bridge or an embankment
        std::vector<std::vector<std::pair<double, double>>> rails;
        // (round 643, mapgen=4) the computer player's build sites (world x, y and the building's type): a land site's
        // ground is never road or paving (Landscape::CanBuildAt refuses those), so a road ends beside a base
        std::vector<std::array<int, 3>> sites;
        // (round 654, mapgen=11) the sector is a side's home: 1 the Humans' (as London: a broad river past the capital,
        // its base on one bank), 2 the Martians' (as the Grampians: the base on a level ring stepped down to the land
        // round it); 0 neither. capitalX, capitalY the HQ's site and capitalReach how far its base's sites go from it
        // (world units)
        int capital = 0, capitalX = 0, capitalY = 0, capitalReach = 0;
    };

    struct Made
    {
        landmaker::Land land;
        std::vector<uint8_t> cls, atm;
        std::vector<SceneryObject> scenery;
        int looksIndex = 0;
        // what was made, for the log and the checks: cells by class, roads' cells, rivers' cells, trees
        std::array<int, 16> classCells{};
        int rivers = 0, roads = 0, trees = 0, joined = 0;
        int settlements = 0, buildings = 0, lamps = 0, bridges = 0;  // (round 641)
        int necks = 0, railBridges = 0, embankments = 0, docks = 0;  // (round 642)
        int capitalRings = 0, capitalRiver = 0;         // (round 654) a home's stepped rings, its river's water vertices
        std::vector<std::pair<int, int>> docksAt;       // (round 642) each docks' shore, in cells
        std::vector<std::pair<int, int>> places;        // (round 641) the settlements' middles, in cells, the largest first
        // (round 650, phase 14) how long it took, each stage's milliseconds in order and the whole; not part of the map
        std::vector<std::pair<const char*, double>> timings;
        double totalMs = 0;
    };
    Made Make(const Request& request);
    // (phase 12) its mini-map: each pixel the colour the original's own mini-map (`mini`, of `original`) shows its
    // cell's class in most, so the made map's water, fields, roads and rock show on it as the originals' do
    IndexedImage MiniMap(const landmaker::Land& land, const Terrain& original, const IndexedImage& mini);
    // (round 651, docs/PROCEDURAL-MAPS.md phase 1's "match measure", for phase 16) how well a battle map made matching
    // the war map (landmatch=1) matches its frame, the map shrunk to the frame's pixels (a pixel's cells: water where
    // most are classes 1-3):
    //   landAgree     % of the frame's pixels land or sea on both;
    //   coastDistance the coastlines' mean distance in war map pixels (the map's water opened by three cells first, so
    //                 its rivers and ponds aren't coasts; each one's coast pixels to the other's nearest,
    //                 both ways); 0 where neither has a coast, -1 where only one has (a
    //                 small coast's few pixels lost in the shrinking, or a cape the map left out), kept out of means;
    //   relief        the correlation of the frame's relief and the map's mean height over the pixels land on both
    //                 (-1 to 1; 0 where under 8 such pixels or either is flat);
    //   riverEdges / riverMet  the frame's rivers leaving it (a river pixel on its edge) and those with water on the
    //                 map's edge within two pixels' cells of the place;
    //   roadEdges / roadMet    the same for the frame's roads crossing its edge, with road (class 10) on the map
    struct MatchMeasure
    {
        double landAgree = 0, coastDistance = 0, relief = 0;
        int riverEdges = 0, riverMet = 0, roadEdges = 0, roadMet = 0;
    };
    MatchMeasure MatchFrame(const Frame& frame, const landmaker::Land& land);
    // the classes' shares of a land's cells (percent), for the checks
    std::array<double, 16> ClassShares(const landmaker::Land& land);

    // (phase 1, round 643) what --mapgen-check measures of a battle map, original or made, to set the made ones beside
    // the 30 originals' range: the ground's shares, the woods and buildings for the dry land, how much of the dry land
    // is one piece, how steep it is
    enum Measure : int
    {
        MWater,         // % of cells water (classes 1-3)
        MGrass,         // % grass, meadow and brown ground (4, 5, 7, 15)
        MFields,        // % fields and heath (6, 14)
        MRock,          // % crags and impassable rock (8, 9)
        MRoads,         // % roads and paving (10)
        MShore,         // % beach and banks (12, 13)
        MTrees,         // tree circles (0xD0-0xDF) to 1,000 dry cells
        MBuildings,     // buildings (230-279 but the lamps) to 1,000 dry cells
        MMainLand,      // % of the dry vertices in the largest piece of dry land
        MSlope,         // the dry cells' mean slope (the ATM's high nibble)
        MeasureCount
    };
    const char* MeasureName(int measure);
    std::array<double, MeasureCount> MeasureMap(const landmaker::Land& land, const std::vector<SceneryObject>& scenery);
    // an original map's (its CLS and ATM, Terrain::Load's) as a Land, for MeasureMap
    landmaker::Land LandOf(const Terrain& t);
}
