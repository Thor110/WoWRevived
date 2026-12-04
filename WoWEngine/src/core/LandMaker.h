// (round 372, docs/MULTIVERSE.md "Battle maps") A battle map made from numbers: a grid of heights and each cell's
// ground written out as the game's own map files, a CLS (its header, the heights, and the ground's pre-drawn patch
// for every half cell) and an ATM (each cell's ground byte), so the battle map, its lighting, its routes and the
// building checks read it as they read the original's (docs/BATTLEMAP.md "The landscape", "Drawing the ground").
//
// A cell's two halves are the triangles either side of its top-left to bottom-right diagonal (the original's
// commonest). Each half's patch is its rows on screen, from its corners' projected heights, with the light running
// between those corners as the renderer (TerrainView) does; its texels come from the ground of an original map
// (GroundImage: the original's patches drawn unlit), land from its land and water from its water. Patches the same
// shape with the same texels are written once (the file holds up to 65,535), as the original's are, the heights the
// patches line up on rounded to 8 (header 0x34) as theirs are.
#pragma once
#include <cstdint>
#include <span>
#include <vector>

#include "core/Models.h"
#include "core/Scenery.h"
#include "core/Sprite.h"

namespace wow::landmaker
{
    // the ground of an original map, unlit: each pixel the texel its patches draw there, and whether that pixel's
    // cell is water; drawn with the map's top at y = 0
    struct Ground
    {
        int width = 0, height = 0;
        std::vector<uint8_t> texels;    // 0 where nothing is drawn
        std::vector<uint8_t> water;     // 1 where the cell is water (ATM types 1-3)
    };
    Ground GroundImage(const Terrain& cls);

    struct Land
    {
        int width = 0, height = 0;              // vertices (the cells one fewer each way)
        std::vector<uint8_t> heights;           // width x height, 0-255 (0 is the water's level)
        std::vector<uint8_t> atm;               // (width - 1) x (height - 1): the cell's ground (1 water, 8 impassable,
                                                // 10 no building, others land) in the low nibble, the slope less 1 above
        int32_t cell = 1310982;                 // 16.16, as the original's (20.0)
        int32_t rowStep = 927004;               // 16.16 (14.14: the cell x sqrt 1/2)
        int32_t heightScale = 69070;            // 16.16
    };

    // The CLS bytes of the land, its patches' texels taken from `ground` (blocks of its land for land cells, of its
    // water for water); `variants` texture blocks for each kind, picked by the cell's place, so neighbours differ.
    std::vector<uint8_t> WriteCls(const Land& land, const Ground& ground, uint64_t seed, int variants = 6);
    // (round 373, the battle map editor) the same, its ground taken from `ground` at the same places (a map edited:
    // its own ground, drawn with its top at `groundTop`), so the ground not changed looks as it did
    std::vector<uint8_t> WriteClsAligned(const Land& land, const Ground& ground, int groundTop, const Terrain* keepHeader = nullptr);
    // (round 409, TASKLIST A6, the clone brush) a disc of the picture (its texels and water) copied from one place to another, the undrawn left as they were;
    // the ground the original painted (its roads, fields, towns) carried to where it's wanted
    void CloneGround(Ground& ground, int fromX, int fromY, int toX, int toY, int radius);
    // (round 535, V034-PLAN.md 3.4, the ground painted to follow the hills) the same, `original`'s painting draped over
    // the new heights: each pixel the texel the original drew at the same place on the ground (its column and row,
    // through the original's own heights to its picture), wherever the made cell is water or land as the original's
    // there; elsewhere (new lakes, causeways) as WriteCls. So the original's fields, roads and river banks lie where
    // they were, over the new hills, with no blocks.
    std::vector<uint8_t> WriteClsDraped(const Land& land, const Ground& ground, const Terrain& original, uint64_t seed);
    // the projected top of a map's ground (GroundImage's y = 0)
    int GroundTop(const Terrain& cls);
    // the ATM bytes: the land's own
    inline std::vector<uint8_t> WriteAtm(const Land& land) { return land.atm; }
    // the slope part of a cell's ATM byte from its corners' heights (the original's: the steepest rise over a cell, in
    // eighths of the height range, less 1, kept to 0-15)
    uint8_t SlopeNibble(int h0, int h1, int h2, int h3);
    // A land from a seed: rolling hills from noise, `water` percent of it under the sea's level (heights 0, ATM 1), the
    // rest land (ATM 4 or 5 by a second noise), each cell's slope from its corners
    Land MakeLand(uint64_t seed, int width, int height, int water);
    // (round 438) every piece of dry land made one for the ground units: pieces under 40 cells put under the water,
    // larger ones joined to the largest by a causeway three cells wide across the shortest water (MakeLand does it);
    // the number joined
    int JoinLand(Land& land);
    // (round 535, V034-PLAN.md 3.4, "the cliffs smoothed") the land lowered near the water so its banks slope down to
    // it: no vertex higher than `base` + `rise` for each vertex's distance from the nearest water vertex (height 0;
    // 8-way, diagonals 1.4), so a bank climbs at most about `rise` a cell. The water and the land's shape farther off
    // are untouched; the cells' slopes aren't redone (JoinLand does). The number of vertices lowered.
    int EaseShores(Land& land, int base = 3, int rise = 5);
    // (round 408, the owner: "ironclad or boat vessels spawning on land ... be strict about checking against that")
    // the side of the largest square of water cells, the room a boat is deployed into
    int LargestSeaSquare(const Land& land);
    // the room an Ironclad needs (its +0x46, 251 world units at most, over the 20 of a cell, rounded up)
    constexpr int ShipRoom = 13;
    // MakeLand for a coastal sector: one whose noise left no stretch of sea an Ironclad fits in (about 4 seeds in 100)
    // is made again from the same seed with more sea, two in a hundred at a time (to 60), until one does; every
    // other map is MakeLand's as it was
    Land MakeSeaLand(uint64_t seed, int width, int height, int water);
    // (round 373) the land's mini-map (maps\hmin / mmin), the original's size and colours: its water the original's
    // commonest water colour, its land the original's own picture where that is land too, else its commonest land's
    IndexedImage MakeMiniMap(const Land& land, const Terrain& original, const IndexedImage& originalMini);

    // (round 534, V034-PLAN.md 3.4, lands=2) the borrowed map's own scenery on a made land, wherever the new ground
    // lets it stand: a tree (a lone one or a circle's centre) where its cell is dry and gentle (ATM not water or
    // impassable, slope no steeper than 5), else moved to the nearest such cell within 4 cells, else left out;
    // anything else (houses, lamps, fences, walls, the ambient sounds) only where every cell within 2 of it is dry
    // and its own no steeper than 3, never moved (a town stays together, and nothing narrows a causeway); a bridge
    // where its middle is water and both ends dry. The list's order is kept (the game's rand() goes by it).
    // `made` the made map (its ATM and cell size); how many were kept, moved and left out given back.
    struct SceneryKept { int kept = 0, moved = 0, dropped = 0; };
    std::vector<SceneryObject> KeepScenery(const Terrain& made, const std::vector<SceneryObject>& original, SceneryKept* counts = nullptr);
    // the same from a made Land (the pack for the original game, core/Package, keeps its scenery this way too)
    std::vector<SceneryObject> KeepScenery(const Land& made, const std::vector<SceneryObject>& original, SceneryKept* counts = nullptr);
}
