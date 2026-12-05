// MODERN (round 547, V034-PLAN.md Phase 4): a building's IOB as a 3D mesh, for the 3D views (Walk about).
//
// An IOB is pre-drawn: its picture is patches, each drawn at its own offset from the building's point. Its points
// (header 0x02, int16 x / y / z, y the model's height, up negative) are a real 3D mesh, and each patch is one triangle
// of it: the three indices the game lights the patch by (its "normals") name its corners too. One affine map of the
// points lands every patch where it's drawn (fitted here to each patch's pixel box, a few rounds of least squares),
// and that map is the battle map's own view (screen x = x, y = 0.707 y - 0.691 height) after a rotation and a scale.
// From the picture alone a model can't be told from its mirror along the view; the model's y axis is its height,
// which picks the upright one. So each patch becomes a triangle standing in the world, textured by its own pixels
// (the corners' places in the picture are the fit's), and seen from the game's angle it is the picture again.
// The faces the game's camera never saw have no patch, so a building turned round shows no back (yet). See
// docs/WALKABOUT.md and DECISIONS.md ("After round 546", round 547); tools/iob_fit.py is the same in Python.
#pragma once
#include "core/Models.h"
#include "core/WofMesh.h"
#include <string>
#include "core/Sprite.h"
#include <array>
#include <vector>

namespace wow
{
    struct IobMesh
    {
        bool ok = false;            // fitted well enough to stand for the picture
        double rms = 0;             // how far the patches' boxes are from the fitted triangles', in pixels
        double scale = 0;           // world units for one of the model's own
        // the picture the faces sample: every patch drawn, 0 see-through, each see-through pixel beside a drawn one
        // filled from it (twice), so the fit's pixel or two of slack never opens a crack
        IndexedImage picture;
        // one face for each patch with three known points (patch: which), each corner a world offset from the
        // ground point under the building's screen point (x east, y south, z up) and its place in the picture
        struct Corner { double x = 0, y = 0, z = 0, u = 0, v = 0; };
        // patch -1: a face of a replacement model (IobMeshFromPieces), lit from its own slope rather than a patch's
        // kind (round 548, CloseIobMesh): 0 the picture's own, 1 one mirrored front to back, 2 a wall closing an open edge
        struct Face { int patch = 0; std::array<Corner, 3> c; int kind = 0; };
        std::vector<Face> faces;
    };

    // halfWidth and offsetY: where the game draws the patches from the object's screen point (IsoObject::HalfWidth,
    // OffsetY): the picture's patch (0, 0) at (x - halfWidth, y + offsetY)
    IobMesh BuildIobMesh(const IobModel& m, int halfWidth, int offsetY);

    // (round 548, V034-PLAN.md 4.5) the sides the game never drew, closed: the game's camera looks up the map (north),
    // so a picture holds the faces turned south and up. how 1: each of those mirrored front to back about the
    // building's middle (y' = 2 middle - y), so the back is the front again (right for the symmetric buildings most
    // are); how 2: that, and each open edge whose outside faces away from the game's camera (north, east or west,
    // never toward it, so nothing new stands in front of what the game drew) dropped to the ground as a wall, its
    // colours the edge's, which closes the sides the camera saw edge-on (a box's east and west walls). New faces are
    // kind 1 and 2; drawn behind the picture's own where they meet (the 3D view's depth bias). Fitted meshes only (a
    // texture pack's model is the modeller's, closed or not).
    void CloseIobMesh(IobMesh& mesh, int how);

    // Replacement models (round 547, the owner: "if we make overridding IOBS with OBJS easy as the OBJ format is
    // already supported for WOF replacements it should be simple"; docs/MODELS.md). The OBJ is in world units from
    // the ground point under the building's screen point, its y up (x east, y up, z south: OBJ's own way, so a 3D
    // tool shows it standing), its texture places across the IOB's picture (the texture pack's PNG for it, which
    // wowdump --textures writes): ExportIobObj writes a fitted mesh so, one point for each of the model's points.
    bool ExportIobObj(const IobModel& m, const IobMesh& mesh, const std::string& mtlName, const std::string& texture,
                      std::string& obj, std::string& mtl);
    // every triangle of every piece read (ParseObj / ParseGltf) as a face over the IOB's picture; not ok if there's
    // none (why in warnings)
    IobMesh IobMeshFromPieces(const IobModel& m, const std::vector<MeshPiece>& pieces, std::vector<std::string>& warnings);
}
