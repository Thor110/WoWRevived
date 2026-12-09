// MODERN (round 606, the owner: "create the railway station and see if you can make it look good in the world";
// docs/MODELS.md "Made buildings"): an IOB made from a 3D model, so a building the game never had can stand in the
// battle map as the game's own do, pre-drawn, and in Walk about as a mesh.
//
// The model is flat, convex faces, each painted by a function of its own surface (s along it, t up it, in world
// units) that gives a colour of the scenery palette (slot 1), 0 for a hole. The picture is drawn as the game's view
// draws (screen x = x, y = 0.707 y - 0.691 z; x east, y south, z up, from the building's point on the ground), one
// pixel a world unit across, every pixel the nearest face's. Each face seen becomes one patch or more (a patch is at
// most 127 pixels wide and 255 high), lit flat by the face's own normal (header 0x0A clear) as the game lights a
// patch; a patch's pixels that are another face's are see-through (kind 1, texel 0), so the patches never fight over
// a pixel and their order doesn't matter. The header's width, 0x12 and 0x16 put the picture where the game draws it
// (IsoObject::HalfWidth, OffsetY) and 0x16 sorts it against the units as far forward as the model reaches.
//
// For Walk about every face, the ones the game's view doesn't see too, is laid out in a texture of its own, two
// texels a world unit, and is a face of the mesh lit by its own slope (IobMesh, patch -1).
#pragma once
#include "core/IobMesh.h"
#include "core/Models.h"

#include <array>
#include <cstdint>
#include <functional>
#include <vector>

namespace wow
{
    struct MadeFace
    {
        // its corners in order round it (either way), world units from the building's point: x east, y south, z up
        std::vector<std::array<double, 3>> corners;
        // a point inside the solid it bounds: the normal is turned away from it
        std::array<double, 3> inside{};
        // the colour at s along the first edge (corner 0 to 1) and t across it towards the rest of the face
        std::function<uint8_t(double s, double t)> paint;
    };

    struct MadeIob
    {
        std::vector<uint8_t> bytes;     // the IOB file
        IobModel model;                 // the same, read back
        IobMesh mesh;                   // every face, for Walk about
    };

    // depthSouth: how far south of its point the building reaches (the view's sort, header 0x16); < 0 works it out
    MadeIob MakeIob(const std::vector<MadeFace>& faces, double depthSouth = -1);
}
