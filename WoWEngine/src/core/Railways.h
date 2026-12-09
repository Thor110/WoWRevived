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

#include <array>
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
}
