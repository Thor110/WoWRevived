// MODERN (round 607, docs/BATTLEMAP.md "Railways"): a battle map's railways as lines, so a railway station can be
// set beside them (core/Station) and, later, the made maps can lay their own. The owner: "my thinking was that its
// rotation should snap to the railway track itself ... If they are placeable, detectable and we can determine their
// rotation, then snapping the model to them at a fixed distance to ensure the platform sits next to the pair of
// tracks should be easy enough."
//
// The game's maps mark their railways in the ground's types: the ATM byte's low nibble 11 is the track's bed, a band
// about 5 cells (100-120 world units) across under the two tracks, the same in every one of the 30 maps. Some
// towns' paving is 11 too (the quays in sector 30, a yard or two): those are left out by their shape, a band too
// thin (a quay, a cell or two) or too wide (a square) or too short to be a line. What's left is thinned to its middle
// and followed into lines of points, world units, along the middle of the double track.
//
// The battle map editor's railway brush (round 561) and the made maps' railways are lines already (StripPath kind 1)
// and are added to these as they are.
#pragma once
#include "core/Landscape.h"
#include "core/Scenery.h"

#include <array>
#include <cstdint>
#include <cstddef>
#include <vector>

namespace wow::railways
{
    constexpr int TrackType = 11;           // the ATM type of a railway's bed

    // one railway's middle, world units (x east, y south), in order along it
    struct Line
    {
        std::vector<std::array<double, 2>> points;
    };

    // the map's railways from its ground types
    std::vector<Line> Trace(const Landscape& land);

    // the point of the lines nearest (x, y): which line, how far along it (world units), the point and the distance
    struct Near
    {
        bool found = false;
        size_t line = 0;
        double along = 0, x = 0, y = 0, distance = 0;
    };
    Near Nearest(const std::vector<Line>& lines, double x, double y);

    double Length(const Line& line);
    // the point `along` world units from the line's start (clamped to its ends)
    std::array<double, 2> At(const Line& line, double along);

    // whether the line runs straight from along - half to along + half (both within it), no point of it further than
    // `tolerance` from the chord; its direction (the chord's, unit) then
    bool Straight(const Line& line, double along, double half, double tolerance, double& dx, double& dy);

    // (round 611, TASKLIST A6f, the owner: "generated railways will become a part of the seed, we should also ensure
    // they actually flow from battlemap to battlemap as if they were connected") a made earth's railways: rails=N in
    // its seed line, N percent of the links between two land sectors carry one, drawn for each link from the seed
    bool Linked(uint64_t seed, int a, int b, int percent);
    // where a railway leaves a battle map: its edge (0 north, y 0; 1 east; 2 south; 3 west) and how far along it, 0-1
    // (west to east, north to south)
    struct Exit { int edge = 0; double at = 0.5; };
    // the edge nearest a point of a map w x h world units, and how far along it
    Exit EdgeExit(double x, double y, double w, double h);
    // a sector's railways: the exits paired (the most nearly opposite first) into lines from one exit's point on its
    // edge (inset) through a junction the seed puts in the map's middle to the other's, bending a little on the way,
    // so railways cross there; an exit left over runs on through the junction to the edge point most nearly straight on,
    // clear of the other exits. Smooth, as points
    // about every 30 world units (round 612)
    std::vector<Line> Plan(uint64_t seed, const std::vector<Exit>& exits, double w, double h, double inset = 40);
    // (round 642) a sector's railways from the places they leave by (world units, the entry points facing the
    // neighbours they run to): each place's edge (EdgeExit), two on one edge within 8% of it one, then Plan. The
    // battle map lays these (BattleMap::LayMadeRails) and a procedural map is made knowing them (procmap::Request::rails)
    std::vector<Line> PlanFromPlaces(uint64_t seed, const std::vector<std::array<int, 2>>& places, double w, double h);
    // (round 647, the owner: "I found a building on the railway") a made earth's railways are laid over any map, an
    // original or a remixed one with its own buildings and woods: the scenery standing on a line is taken out of the
    // list, each building (types 230-279) within `bed` world units of a line's middle plus its own half width (three
    // cells), each tree circle (0xCF-0xD4) within `bed` plus a cell and a half; the rest kept in order. Returns how
    // many went
    size_t ClearOfLines(std::vector<SceneryObject>& list, const std::vector<Line>& lines, double bed, double cell);
    // a straight stretch of `half` x 2 world units of any of the lines (nearest a line's middle), for a brush to lay
    // the track from: its two ends, false if none
    bool StraightStretch(const std::vector<Line>& lines, double half, std::array<double, 2>& a, std::array<double, 2>& b);
}
