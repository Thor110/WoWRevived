#pragma once
// (round 524, V034-PLAN.md Phase 3, 3.1a) A made earth's war map picture painted from its own relief: one continuous
// picture, no blocks of the British Isles and no bands. The owner (round 453): "use the map topology to generate the
// warmap sector shading and topology colours ... make sure it flows better, much better"; (round 524) "the overall
// goal is to make map drawing more realistic looking, functional and lead to a real world map level being made to the
// same scale as the original games warmap".
//
// The war map's picture is a picture of palette indices: the game lights each sector afterwards through the map's
// 89-level table (WARMAP.md "Pictures and colours"), so the painting keeps to the indices the side's own map uses for
// its land and its sea (MeasureColours, from HWM / MWM over HWMHI / MWMHI), and every tint, highlight and frontier
// works on it as on the original. Within those, each pixel's colour is worked out as a colour first (by its height,
// lit from the north west by the slope of the relief, the sea by its depth) and then the nearest of the side's
// indices taken, an ordered dither between them so the shading runs smooth. No screen, no SDL: the earth editor, the
// drawing, the war map and wowdump --earth-picture call it alike.
#include <array>
#include <optional>
#include <string>
#include <cstdint>
#include <vector>

#include "core/Sprite.h"
#include "warmap/Graticule.h"

namespace wow::warmap
{
    struct Geography;

    // a side's map's own colours: the indices its land and its sea are painted with (the commonest, darkest first),
    // and the 256 colours of the normal level (the map's table at 11) that say what each index looks like
    struct EarthColours
    {
        std::vector<uint8_t> land, sea;
        std::array<uint32_t, 256> rgb{};
        std::vector<uint64_t> landCount, seaCount;      // how often each of land / sea is used on the original
        // (round 526, 3.3a) the look's four key colours (0xRRGGBB), worked out from the measuring unless a colours
        // file sets them: the plains (low land), the hill country (high land), the shallows, the deeps
        std::optional<uint32_t> plains, hills, shallow, deep;
    };

    // (round 526, 3.3a) a side's colours as text, a file a player edits or a mod ships (Multiverse\Colours\Humans.txt,
    // Martians.txt): lines "land 10 11 12", "sea 20 21" (the indices the painting may use, darkest first or not:
    // they're sorted), "plains #407030", "hills #305020", "shallow #203060", "deep #102040"; "#" begins a remark.
    // Anything left out keeps the measured; returns what it couldn't read, one line each
    std::string ApplyColoursText(EarthColours& c, const std::string& text);
    // the side's colours as that text, the measured ones written out in full with the key colours worked out
    std::string ColoursText(const EarthColours& c);
    // the four key colours as the painter works them out (a file's, else from the measured colours)
    struct KeyColours { uint32_t plains = 0, hills = 0, shallow = 0, deep = 0; };
    KeyColours KeysOf(const EarthColours& c);
    // measured from the side's map (HWM / MWM) over its sector map (HWMHI / MWMHI): land the sectors 1-30, sea 0;
    // an index is kept when it covers at least 1 / `rare` of its part, the `most` commonest of those
    EarthColours MeasureColours(const IndexedImage& map, const IndexedImage& sectors, const uint32_t* normal,
                                size_t mostLand = 32, size_t mostSea = 12, uint64_t rare = 2000);

    // how the relief is drawn (each a setting of its own later, 3.3a)
    struct ReliefLook
    {
        double light = 1.0;         // the strength of the hills' light and shadow (0 flat)
        double heightTint = 1.0;    // how far high ground moves from the land's commonest colour to its darker ones
        double dither = 1.0;        // the ordered dither between two indices (0 none)
        double shallows = 90.0;     // (round 526) how far from the coast the sea deepens, in the relief's depth (0-255)
        bool borders = true;        // the sector map's border lines painted darkest (as the layered look paints them)
        // (round 525, 3.1b) rivers: where more than this many pixels of land drain through a pixel, it's a river
        // (0 none); four times as many, two pixels wide, sixteen times, three. (Round 644) -1: the battle maps' own
        // (BattleRiverArea), for an earth whose procedural battle maps carry its rivers
        int riverArea = 0;
        bool capitalRiver = false;      // (round 656, mapgen=12) the Humans' home's river marked as the battle maps carve it
        // (round 645) the earth's towns and roads (TownsOf) drawn: the roads a shade darker than the land, the towns
        // dots of its darkest colour
        bool towns = false;
        // (round 646) the earth's land cover (CoverOf) tinting the land: fields lighter, woods and heath darker, rock
        // paler
        bool cover = false;
        // (round 647) the earth's railways (RailwaysOf with this seed and percent; 0 none) drawn: a line of its darkest
        // colour, every fourth pixel left out (the sleepers' look at this scale)
        int railPercent = 0;
        uint64_t railSeed = 0;
        // (round 527, 3.3b) colours painted by hand: each disc moves its pixels' colour towards its own, fading to
        // nothing at its edge (land and sea alike), before the nearest of the side's colours is taken
        struct Tint { int x = 0, y = 0, r = 0; uint32_t rgb = 0; };
        std::vector<Tint> tints;
        // (round 529, 3.2b) the Human map's grid of latitude and longitude over the sea, at the original's scale and
        // angle (warmap/Graticule), each line with a fold of its own; and the original's paper rows (every other row
        // of the sea a little lighter)
        bool grid = false;
        GridLook gridLook;
        bool paperRows = false;
        // (round 531, 3.2c) the Martian map's weather: swirling cloud over the sea (wisps over the land) and an orange
        // haze, as the original's picture has them painted in (MWM), made from the seed; 0 none, 1 as the original's
        double weather = 0;
        uint32_t weatherSeed = 0;
        std::string coloursText;    // (round 526) a colours file's text, applied over the measured (ApplyColoursText)
    };

    // (round 525) where each pixel of land drains: every pixel's count of the land that flows through it (itself
    // included) down to the sea, over a height field (w x h; 0 for the sea in `land`). The hollows are filled first
    // (a priority flood from the coast), so every pixel of land reaches the sea and a river never stops in a pit
    // (round 644) and, given `downstream`, each pixel's next pixel down (-1 for the sea and the edge's own)
    std::vector<uint32_t> Drainage(const std::vector<float>& height, const std::vector<uint8_t>& land, int w, int h,
                                   std::vector<int32_t>* downstream = nullptr);

    // the relief blurred (two box passes of 5 pixels each way), as the painting lights the land by
    std::vector<float> BroadRelief(const Geography& g);
    // (round 644, docs/PROCEDURAL-MAPS.md phase 2) an earth's rivers as a layer both views draw from: each land
    // pixel's flow (0 none; 1 more than `riverArea` pixels of land drain through it, 2 four times as many, 3 sixteen)
    // and, for a river's pixel, the pixel it runs on to (a river's last pixel runs into the sea's). The war map paints
    // them (ReliefLook::riverArea); the procedural battle maps (mapgen=5, landmatch=1) carve them where their frame
    // has them, at BattleRiverArea whatever the war map shows, so a seed line's battle maps don't hang on a setting
    struct RiverLayer { std::vector<uint8_t> flow; std::vector<int32_t> down; };
    // (round 656, mapgen=12) capitalSector (the Humans' home): its main stream marked flow 4, the capital's river: from
    // the pixel of the sector most land drains through, down to the sea and up its largest branch for twice the
    // sector's breadth, so it runs through the home and over its neighbours; the earth's own
    // drainage, so each earth's runs its own way
    RiverLayer RiverFlow(const Geography& g, int riverArea, const std::vector<float>* broad = nullptr, int capitalSector = 0);
    // the area the battle maps' rivers need: a sixth of a sector's land on the average (the earth's land pixels over
    // its sectors), so a battle map has a river or two whatever the earth's size, as the originals have
    int BattleRiverArea(const Geography& g);

    // (round 645, docs/PROCEDURAL-MAPS.md phase 2) an earth's towns and the roads between them, a layer both views draw
    // from: places on the flattest dry land (a river or the coast near is liked), about three a sector and spaced by
    // its size, the best of each sector a town where the sector is big enough, the rest villages and farms; each
    // sector's places joined (the shortest tree), and each pair of sectors sharing a border joined by their nearest
    // places, every road the cheapest way over the war map's pixels (round the hills, across a river where it must,
    // never the sea). The battle maps (mapgen=6, landmatch=1) lay their settlements at its places and its roads along
    // the same course; the war map draws them.
    struct EarthPlace { int x = 0, y = 0, kind = 0, sector = 0; };     // kind: 0 a farm, 1 a village, 2 a town
    struct EarthTowns
    {
        std::vector<EarthPlace> places;
        std::vector<std::vector<int32_t>> roads;     // each a run of pixel indices, one end to the other
    };
    EarthTowns TownsAndRoads(const Geography& g);
    // the same, worked out once for an earth (its line and size) and kept
    EarthTowns TownsOf(const Geography& g);

    // (round 646, docs/PROCEDURAL-MAPS.md phase 2) an earth's land cover, a layer both views draw from: each pixel's
    // kind, worked out from its height, its slope, how near water it is, how near a town or road (TownsOf) and a
    // noise of the earth's own. The shares are set by rank over the land (so a low earth and a high one alike have
    // about 5% rock, 16% fields, 10% heath, 12% woods): rock on the highest and steepest ground, fields round the
    // towns and along the roads on the low and gentle, heath on the high ground left, woods in patches, meadow on the
    // low ground by water, grass the rest. The battle maps (mapgen=7, landmatch=1) lay their fields, crags, heath and
    // woods where it says; the war map tints its land by it.
    enum CoverKind : uint8_t { CoverSea = 0, CoverGrass, CoverFields, CoverHeath, CoverRock, CoverWoods, CoverMeadow, CoverKinds };
    std::vector<uint8_t> LandCover(const Geography& g);
    // the same, worked out once for an earth and kept
    std::vector<uint8_t> CoverOf(const Geography& g);

    // (round 647, docs/PROCEDURAL-MAPS.md phase 2) an earth's railways on its own towns: for each two sectors sharing a
    // border that the seed links (railways::Linked, the line's rails= percent), a line from the one's chief place (its
    // town, else its largest) to the other's, the cheapest way over the war map's pixels with the slope far dearer than
    // for a road (a railway climbs gently), a road's course cheaper (it follows the roads' places where it can), a
    // railway laid before cheapest (so lines share their track into a town), a river crossing a bridge's cost, never the
    // sea; each smoothed (two running means of seven) into points in the earth's pixels (a pixel's middle at x + 0.5).
    // The battle maps (mapgen=8, landmatch=1) lay them along the same course; the war map draws them.
    struct EarthRailway { std::vector<std::array<double, 2>> points; int a = 0, b = 0; };
    std::vector<EarthRailway> EarthRailways(const Geography& g, uint64_t seed, int percent);
    // the same, worked out once for an earth (its line, size, seed and percent) and kept
    std::vector<EarthRailway> RailwaysOf(const Geography& g, uint64_t seed, int percent);

    // (round 527) the seed line's tint= ("x:y:r:RRGGBB,...") and back; bad pieces are skipped
    std::vector<ReliefLook::Tint> ParseTints(const std::string& text);
    std::string TintsText(const std::vector<ReliefLook::Tint>& tints);

    // the earth's war map picture, g.width x g.height, of the side's indices
    std::vector<uint8_t> PaintRelief(const Geography& g, const EarthColours& colours, const ReliefLook& look = {});
}
