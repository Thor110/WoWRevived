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
#include <cmath>
#include <cstdint>
#include <functional>
#include <span>
#include <utility>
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
        // (round 640, docs/PROCEDURAL-MAPS.md phase 1) each pixel's cell's ground class (the ATM's low nibble), 0x80
        // added where the cell's eight neighbours are all of its class (the class's own inside, not a border)
        std::vector<uint8_t> cls;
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
    // (round 561, V034-PLAN.md 5.6, TASKLIST A6b, the owner: "a road drawing and train track drawing brush ... so that
    // people can freely draw roads and tracks in a modular manner") a strip of the original's own painting (a straight
    // stretch of its road or railway, from s0 to s1 in the picture) laid along the path d0 to d1, turned to it: each
    // point of the path's band `width` across takes the source's texel as far along the strip (from `phase`, round
    // again past its end, so a short stretch repeats) and as far to the side; its ends rounded, so the pieces of a path
    // join. Turned in the land's own plane (the picture's y over `rowScale`, the rows' step over the cell), so a road
    // keeps its width whichever way it runs. Read from `source` (the map's ground before any stroke), drawn on `ground`.
    // (round 612) inner: pixels nearer the path's middle than this left as they are (a railway's two tracks laid alone)
    struct StripStroke { int s0x = 0, s0y = 0, s1x = 0, s1y = 0, d0x = 0, d0y = 0, d1x = 0, d1y = 0, width = 16, phase = 0, inner = 0; };
    void LayStrip(Ground& ground, const Ground& source, const StripStroke& stroke, double rowScale);
    double StripLength(const StripStroke& stroke, double rowScale);     // the path's length, in the land's plane
    // (round 535, V034-PLAN.md 3.4, the ground painted to follow the hills) the same, `original`'s painting draped over
    // the new heights: each pixel the texel the original drew at the same place on the ground (its column and row,
    // through the original's own heights to its picture), wherever the made cell is water or land as the original's
    // there; elsewhere (new lakes, causeways) as WriteCls. So the original's fields, roads and river banks lie where
    // they were, over the new hills, with no blocks.
    // (round 539) `shifts` (TownShifts) each cell's painting taken from another cell's place: the towns moved
    std::vector<uint8_t> WriteClsDraped(const Land& land, const Ground& ground, const Terrain& original, uint64_t seed,
                                        const std::vector<int16_t>* shifts = nullptr);
    // (round 640, docs/PROCEDURAL-MAPS.md phase 9) the patches painted by a rule, not from a picture: each pixel's
    // texel `paint` gives for its place on the ground (u its column, v its row, in cells, as fractions; h its height
    // there), so a painting can follow the ground's own classes and not the heights it's drawn over. Patches the same
    // bytes written once, as WriteCls's.
    using Painter = std::function<uint8_t(double u, double v, double h)>;
    std::vector<uint8_t> WriteClsPainted(const Land& land, const Painter& paint, const Terrain* keepHeader = nullptr);
    // (round 650, docs/PROCEDURAL-MAPS.md phase 14) how many threads WriteCls (and so every Write*Cls) makes its rows'
    // patches on: 0 (the default) as many as the machine has, at most 16; 1 on the calling thread alone. The file is
    // the same whatever the number
    void SetWriteThreads(int threads);
    // the projected top of a map's ground (GroundImage's y = 0)
    int GroundTop(const Terrain& cls);
    // (round 619) the CLS's own patches repainted: every texel of every half cell passed through `repaint` (its x and
    // y in GroundImage's picture, and the texel), a patch that changes written again at the end of the patch data
    // (its offset moved there, its old bytes left unused), the rest of the file as it was: the heights, the patch
    // map and every other patch byte for byte. A patch more than one half cell draws is left alone (`shared` counts
    // them), `changed` the patches written again.
    std::vector<uint8_t> RepaintCls(const std::vector<uint8_t>& cls, const Terrain& t, const std::function<uint8_t(int, int, uint8_t)>& repaint,
                                    int* changed = nullptr, int* shared = nullptr);
    // the ATM bytes: the land's own
    inline std::vector<uint8_t> WriteAtm(const Land& land) { return land.atm; }
    // the slope part of a cell's ATM byte from its corners' heights, as the original's maps have it (round 537, measured
    // over all 30: it follows the cell's rise in world units, the heights times the map's `heightScale` (header 0x2C),
    // about one step a doubling: under 1 is 0, 1 is 1, 2-3 2, 4-7 3, 8-20 4, 21-40 5 (as far as vehicles climb), 41-74
    // 6, 75-139 7, then one a doubling to 15). Before round 537 the raw heights' range, 3 + a quarter of it, whatever
    // the map's scale: on a map of a small scale its own gentle hills read as cliffs.
    uint8_t SlopeNibble(int h0, int h1, int h2, int h3, int32_t heightScale = 69070);
    // the most a cell may rise, in raw heights, and stay within slope 5 on a map of this scale (40 world units)
    int ClimbableRise(int32_t heightScale);
    // A land from a seed: rolling hills from noise, `water` percent of it under the sea's level (heights 0, ATM 1), the
    // rest land (ATM 4 or 5 by a second noise), each cell's slope from its corners
    Land MakeLand(uint64_t seed, int width, int height, int water, int32_t heightScale = 69070);
    // (round 438) every piece of dry land made one for the ground units: pieces under 40 cells put under the water,
    // larger ones joined to the largest by a causeway three cells wide across the shortest water (MakeLand does it);
    // the number joined
    int JoinLand(Land& land);
    // (round 535, V034-PLAN.md 3.4, "the cliffs smoothed") the land lowered near the water so its banks slope down to
    // it: no vertex higher than `base` + `rise` for each vertex's distance from the nearest water vertex (height 0;
    // 8-way, diagonals 1.4), so a bank climbs at most about `rise` a cell. The water and the land's shape farther off
    // are untouched; the cells' slopes aren't redone (JoinLand does). The number of vertices lowered.
    int EaseShores(Land& land, int base = 3, int rise = 5);
    // (round 536, V034-PLAN.md 3.4, "everything laid out as the original's") the original's own ground given back
    // round its built places: within `inner` cells of every building, lamp, wall or fence and each bridge's ends the
    // made heights become the original's, blending back into the made hills by `outer` cells; so its towns, streets
    // and bridges stand on the ground they were built on. `original` the borrowed map (its heights); the vertices
    // changed.
    // `fixed` (if given, a vertex each) marks the vertices within `inner`, the original's ground kept as it is.
    int RestoreBuiltGround(Land& land, const Terrain& original, const std::vector<SceneryObject>& scenery, int inner = 3, int outer = 8,
                           std::vector<uint8_t>* fixed = nullptr);
    // (round 536) the made land no steeper than the original's gentle ground: no vertex more than `rise` above or
    // below a neighbour (8-way), peaks lowered and the ground round fixed high places raised as needed, the water and
    // the `fixed` vertices (if given) left as they are; so a cell climbs at most 2 x `rise` corner to corner (`rise` 0:
    // half of ClimbableRise for the land's height scale, so a cell stays within the ATM's slope 5, as far as vehicles
    // climb; round 537, before a fixed 4). Exact: the lower envelope of the heights and the upper one of the
    // fixed vertices, each a pass forward and back. The vertices changed.
    int LimitSlopes(Land& land, const std::vector<uint8_t>* fixed = nullptr, int rise = 0);
    // (round 541) every cell drawable: no cell spanning more than `maxRows` rows on screen (a half cell over 127 is left
    // undrawn, a black hole), its highest corner lowered as needed (fixed or not: where kept grounds meet, the original's
    // high ground by a lake the made map has at the sea's level); the vertices lowered
    int FitDrawable(Land& land, int32_t heightScale, int32_t rowStep, int maxRows = 120);
    // (round 540, the owner: "should the white not be mountains in the top left") the original's high ground kept: the
    // vertices among its highest `percent` of dry ground (and `inner` round them) take the original's heights, blending
    // back into the made hills by `outer`, so the crags and pale rock the original painted on its ridges stand on a
    // ridge again (the painting is draped where the original drew it). `fixed` (sized to the vertices) marks those
    // kept as they are, as RestoreBuiltGround's. The vertices changed.
    int KeepHighlands(Land& land, const Terrain& original, int percent = 12, int inner = 2, int outer = 10, std::vector<uint8_t>* fixed = nullptr);
    // (round 536) the made land's heights given the original's spread: each dry vertex's height by its rank among the
    // made land's dry vertices becomes the original's dry height at the same rank, so the made map has the original's
    // lowlands and hills (as many, as high) in new places; the water untouched
    void MatchHeights(Land& land, const Terrain& original);
    // (round 536) the scenery types that draw nothing and stand in no one's way: the ambient sound markers (the sea,
    // the mountains, fields, factories, the city, docks, wind, forest, a river, a brook: 686-693, 994-996) and the
    // weed's (940)
    inline bool UnseenScenery(int type) { return (type >= 686 && type <= 693) || type == 940 || (type >= 994 && type <= 996); }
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
    // (round 536) the unseen markers (UnseenScenery) always; anything else (houses, lamps, fences, walls) where its own
    // cell is dry, never moved (RestoreBuiltGround has given it the original's ground); a bridge unless an end is in
    // the water. The list's order is kept (the game's rand() goes by it).
    // `made` the made map (its ATM and cell size); how many were kept, moved and left out given back. (Round 537) with
    // `original` (the borrowed map, the same size) a solid thing standing in water is kept where the original's cell is
    // water too: the original's water is the made map's, so it stands as the original has it (a watermill, a jetty).
    struct SceneryKept { int kept = 0, moved = 0, dropped = 0; std::vector<uint8_t> each; };   // each: 0 kept, 1 moved, 2 left out, in the list's order
    std::vector<SceneryObject> KeepScenery(const Terrain& made, const std::vector<SceneryObject>& original, SceneryKept* counts = nullptr,
                                           const Terrain* borrowed = nullptr);
    // the same from a made Land (the pack for the original game, core/Package, keeps its scenery this way too)
    std::vector<SceneryObject> KeepScenery(const Land& made, const std::vector<SceneryObject>& original, SceneryKept* counts = nullptr,
                                           const Terrain* borrowed = nullptr);

    // (round 539, V034-PLAN.md 3.4, lands=3, "roads, houses and lamps from the seed", first step) the original's towns
    // moved by the seed: each group of built things (houses, lamps, fences, walls within 6 cells of each other) and
    // `margin` cells round it, its painted streets and its own ground with it, swapped with an empty stretch of the same
    // size elsewhere (its fields and trees go to the town's old place). Each place dry (no water or impassable cell),
    // clear of every other town (2 cells), of the bridges' ends and of `keepClear` (world places: the bases' build
    // sites, the entry points; 6 cells); a city (a third of the map or more), a town with water or a bridge in it, and
    // one with no room left stay where they are. The largest first; the seed picks among the places that fit.
    // the cells [x0, x1) x [y0, y1), moved by dx, dy; (round 541) `copy`: a new village, the square copied there and
    // the original's left where it is
    struct TownMove { int x0 = 0, y0 = 0, x1 = 0, y1 = 0, dx = 0, dy = 0; bool copy = false; };
    std::vector<TownMove> PlanTownMoves(uint64_t seed, const Terrain& original, const std::vector<SceneryObject>& scenery,
                                        const std::vector<std::pair<int, int>>& keepClear = {}, int margin = 4,
                                        bool moveTowns = true, int newTowns = 0);
    // (round 541, lands=4, "houses along roads and street lamps from the seed") with `newTowns`, new villages too: copies
    // of the original's own (its villages of two built things or more first), `newTowns` percent as many as could move,
    // each a free square as a moved town's; its scenery added after the list's own, what stood there given room
    // each cell's shift (dx, dy, for (width - 1) x (height - 1) cells) to the cell whose painting it takes
    std::vector<int16_t> TownShifts(const std::vector<TownMove>& moves, int cellsW, int cellsH);
    // the original with its heights and ground types swapped as the moves say (the towns' own ground where they go)
    Terrain MovedOriginal(const Terrain& original, const std::vector<TownMove>& moves);

    // (round 570, V034-PLAN.md 5.5 / 5.9) a borrowed map made larger, `width` x `height` vertices (each at least the
    // original's): its heights spread over the new grid (between its own, the water's edge kept where it was), each
    // cell's ground the original's cell under it, its header's sizes and world width made the new ones. Only what the
    // made land reads of it (MakeSector's matching, its kept water, built ground and highlands): not its painted
    // patches, which stay the original's size (the made map is painted from GroundImage of the original)
    Terrain Enlarged(const Terrain& original, int width, int height);
    // a world position (x or y) on the original's map, on the map made `scale` times larger, and back: rounded, so
    // a place taken there and back is the same place (scale 1 or more)
    inline int ScaleWorld(double v, double scale) { return int(std::lround(v * scale)); }
    // scenery moved out with its map: each object's place and a bridge's two ends
    std::vector<SceneryObject> ScaledScenery(const std::vector<SceneryObject>& list, double sx, double sy);
    // the scenery moved with them (a town's things to its new place, the open ground's to the town's old one; bridges
    // stay); the list's order kept
    std::vector<SceneryObject> MoveScenery(const std::vector<SceneryObject>& scenery, const std::vector<TownMove>& moves, const Terrain& original);
}
