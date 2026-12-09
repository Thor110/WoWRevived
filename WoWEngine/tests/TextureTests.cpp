// The texture packs (core/Png, core/TexturePack, IobModel::Repainted): the PNG reader, the colours turned into the
// game's indices, a building's picture painted back into its patches, a unit's atlas replaced.
#include "Test.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include "core/IobMesh.h"
#include "core/IobMaker.h"
#include "core/Station.h"
#include "core/Railways.h"
#include "core/Scenery.h"
#include "core/WofMesh.h"
#include "core/Models.h"
#include "core/Bytes.h"
#include "core/Png.h"
#include "core/TexturePack.h"

#include <filesystem>
#include <fstream>
#include <vector>

using namespace wow;

namespace
{
    // a 3 x 2 RGBA picture (red, green, blue / magenta, see-through, (200, 100, 50)), as PIL writes it
    const std::vector<uint8_t> RgbaPng = {
        0x89, 0x50, 0x4E, 0x47, 0x0D, 0x0A, 0x1A, 0x0A, 0x00, 0x00, 0x00, 0x0D, 0x49, 0x48, 0x44, 0x52, 0x00, 0x00, 0x00, 0x03,
        0x00, 0x00, 0x00, 0x02, 0x08, 0x06, 0x00, 0x00, 0x00, 0x9D, 0x74, 0x66, 0x1A, 0x00, 0x00, 0x00, 0x21, 0x49, 0x44, 0x41,
        0x54, 0x78, 0x9C, 0x05, 0xC1, 0x31, 0x01, 0x00, 0x20, 0x10, 0x00, 0xA1, 0xFB, 0xD9, 0xD5, 0xDD, 0x4A, 0x26, 0xB6, 0x1A,
        0x42, 0x4A, 0x52, 0x8C, 0x58, 0xFB, 0xCC, 0xBB, 0xDB, 0x07, 0x97, 0x48, 0x0B, 0x59, 0xC3, 0x26, 0xBB, 0x39, 0x00, 0x00,
        0x00, 0x00, 0x49, 0x45, 0x4E, 0x44, 0xAE, 0x42, 0x60, 0x82 };
    // a 2 x 2 two-bit palette picture, indices 0 1 / 2 3, palette magenta, (1,2,3), (4,5,6), (7,8,9)
    const std::vector<uint8_t> PalettePng = {
        0x89, 0x50, 0x4E, 0x47, 0x0D, 0x0A, 0x1A, 0x0A, 0x00, 0x00, 0x00, 0x0D, 0x49, 0x48, 0x44, 0x52, 0x00, 0x00, 0x00, 0x02,
        0x00, 0x00, 0x00, 0x02, 0x02, 0x03, 0x00, 0x00, 0x00, 0x0F, 0xD8, 0xE5, 0xB7, 0x00, 0x00, 0x00, 0x0C, 0x50, 0x4C, 0x54,
        0x45, 0xFF, 0x00, 0xFF, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x44, 0x51, 0x2E, 0xD7, 0x00, 0x00, 0x00,
        0x0C, 0x49, 0x44, 0x41, 0x54, 0x78, 0x9C, 0x63, 0x10, 0x60, 0xD8, 0x00, 0x00, 0x00, 0xE4, 0x00, 0xC1, 0x27, 0xA8, 0xE8,
        0x57, 0x00, 0x00, 0x00, 0x00, 0x49, 0x45, 0x4E, 0x44, 0xAE, 0x42, 0x60, 0x82 };

    // a palette with entries 1-3 the PalettePng's colours and the rest far grey
    std::vector<uint32_t> TestPalette()
    {
        std::vector<uint32_t> p(256, 0x808080);
        p[0] = 0xFF00FF;
        p[1] = 0x010203; p[2] = 0x040506; p[3] = 0x070809;
        p[10] = 0xFF0000; p[11] = 0x00FF00; p[12] = 0x0000FF; p[13] = 0xC86432;
        return p;
    }
}

TEST("png: an RGBA picture read")
{
    const PngImage img = DecodePng(RgbaPng);
    CHECK_EQ(img.width, 3);
    CHECK_EQ(img.height, 2);
    CHECK(!img.paletted);
    CHECK_EQ(img.rgba[0], 0xFFFF0000u);
    CHECK_EQ(img.rgba[2], 0xFF0000FFu);
    CHECK_EQ(img.rgba[4] >> 24, 0u);
    CHECK_EQ(img.rgba[5], 0xFFC86432u);
}

TEST("png: a palette picture keeps its indices")
{
    const PngImage img = DecodePng(PalettePng);
    CHECK(img.paletted);
    const std::vector<uint8_t> want = { 0, 1, 2, 3 };
    CHECK(img.indices == want);
    CHECK_EQ(img.rgba[3], 0xFF070809u);
}

TEST("png: what isn't a PNG throws")
{
    bool threw = false;
    try { DecodePng(std::vector<uint8_t>{ 1, 2, 3 }); } catch (const FormatError&) { threw = true; }
    CHECK(threw);
}

TEST("texture pack: colours to the game's indices")
{
    const std::vector<uint32_t> palette = TestPalette();
    // the export's palette: read by index, entry 0 see-through
    const std::vector<uint8_t> exact = textures::Indices(DecodePng(PalettePng), palette.data());
    const std::vector<uint8_t> want = { 0, 1, 2, 3 };
    CHECK(exact == want);
    // full colour: the nearest; magenta and alpha under 128 see-through
    const std::vector<uint8_t> nearest = textures::Indices(DecodePng(RgbaPng), palette.data());
    const std::vector<uint8_t> want2 = { 10, 11, 12, 0, 0, 13 };
    CHECK(nearest == want2);
}

TEST("texture pack: a building's picture painted back into its patches")
{
    // two patches: one of two rows (a literal row of 3 and a run of 2), one sharing nothing
    IobModel m;
    m.patches.push_back({ 0, 0, 3, 2, 0, 0, {}, 0 });
    m.patches.push_back({ 4, 1, 1, 1, 0, 0, {}, 8 });
    m.patchData = { 0, 3, 5, 6, 7,   1, 0x82, 9,   0, 1, 4, 0, 0 };
    const IndexedImage before = m.Picture();
    CHECK_EQ(before.width, 5);
    CHECK_EQ(before.height, 2);
    // painted with itself: the same picture
    const IobModel same = m.Repainted(before);
    const IndexedImage again = same.Picture();
    CHECK(again.pixels == before.pixels);
    // a pixel of the run changed, and a hole that keeps the old
    IndexedImage edit = before;
    edit.pixels[size_t(1) * 5 + 2] = 42;
    edit.pixels[0] = 0;
    const IndexedImage after = m.Repainted(edit).Picture();
    CHECK_EQ(after.pixels[size_t(1) * 5 + 2], uint8_t(42));
    CHECK_EQ(after.pixels[size_t(1) * 5 + 1], uint8_t(9));
    CHECK_EQ(after.pixels[0], uint8_t(5));
    CHECK_EQ(after.pixels[size_t(1) * 5 + 4], uint8_t(4));
}

TEST("texture pack: a unit's atlas replaced only at its size")
{
    std::vector<uint8_t> file(0x30 + 512, 7);
    auto put = [&](size_t at, uint32_t v) { for (int i = 0; i < 4; i++) file[at + size_t(i)] = uint8_t(v >> (8 * i)); };
    put(0x28, 0x30);
    put(0x2C, 0x30 + 512);
    CHECK_EQ(textures::WofAtlasHeight(file), 2);
    std::vector<uint8_t> atlas(512, 3);
    CHECK(!textures::ReplaceWofAtlas(file, std::vector<uint8_t>(256, 1), 256, 1));
    CHECK(textures::ReplaceWofAtlas(file, atlas, 256, 2));
    CHECK_EQ(file[0x30], uint8_t(3));
    CHECK_EQ(file[0x30 + 511], uint8_t(3));
    CHECK_EQ(file[0x2F], uint8_t(0));
}

TEST("texture pack: folders by the unit table, then the slot")
{
    std::map<int, GType> g;
    g[100] = { 2, 2, "dat\\tank.WOF" };
    g[101] = { 1, 4, "dat\\Base.iob" };
    g[102] = { 1, 1, "dat\\House1.iob" };
    g[103] = { 2, 2, "dat\\bridge_1.WOF" };
    g[104] = { 1, 1, "dat\\Factory.iob" };
    g[105] = { 0, 5, "dat\\cursor.spr" };
    std::map<int, ObjOjd::UnitData> u;
    ObjOjd::UnitData f; f.faction = 0; f.category = 2; f.field28 = 104;
    u[50] = f;
    const auto folders = textures::Folders(g, u);
    CHECK_EQ(folders.at(100), std::string("human/units"));
    CHECK_EQ(folders.at(101), std::string("martian/buildings"));
    CHECK_EQ(folders.at(102), std::string("scenery"));
    CHECK_EQ(folders.at(103), std::string("scenery"));
    CHECK_EQ(folders.at(104), std::string("human/buildings"));
    CHECK(folders.find(105) == folders.end());
}

TEST("texture pack: files found by folder and name, any case, the civil war's apart")
{
    namespace fs = std::filesystem;
    std::error_code ec;
    const fs::path root = fs::temp_directory_path(ec) / "wowtests-textures";
    fs::remove_all(root, ec);
    fs::create_directories(root / "Human" / "Units", ec);
    fs::create_directories(root / "civilwar" / "human" / "units", ec);
    std::ofstream(root / "Human" / "Units" / "AR_LOR_1.PNG") << "x";
    std::ofstream(root / "civilwar" / "human" / "units" / "ar_lor_1.png") << "x";
    std::ofstream(root / "Human" / "Units" / "notes.txt") << "x";
    TexturePack pack;
    REQUIRE(pack.Open(root));
    CHECK_EQ(pack.Count(), size_t(2));
    auto mine = pack.Find("human/units", "ar_lor_1", false);
    auto theirs = pack.Find("human/units", "AR_LOR_1", true);
    REQUIRE(mine && theirs);
    CHECK(*mine != *theirs);
    CHECK(!pack.Find("human/units", "ar_lor_2", false));
    CHECK(!pack.Find("martian/units", "ar_lor_1", false));
    fs::remove_all(root, ec);
}

TEST("texture pack: a picture 2, 4 or 8 times the size made the game's")
{
    // 4 x 2 at twice 2 x 1: the left block red and one see-through pixel, the right block mostly see-through
    PngImage big;
    big.width = 4;
    big.height = 2;
    big.rgba = { 0xFFFF0000u, 0xFFFF0000u, 0x00000000u, 0xFF00FF00u,
                 0xFFFF0000u, 0x00123456u, 0xFFFF00FFu, 0x00000000u };
    auto small = textures::FitTo(big, 2, 1);
    REQUIRE(small.has_value());
    CHECK_EQ(small->width, 2);
    CHECK_EQ(small->rgba[0], 0xFFFF0000u);
    CHECK_EQ(small->rgba[1] >> 24, 0u);         // three of four see-through (magenta counts)
    CHECK(textures::FitTo(big, 4, 2).has_value());              // its own size
    CHECK(!textures::FitTo(big, 3, 1).has_value());             // not a multiple
    PngImage odd = big;
    odd.width = 6; odd.height = 2; odd.rgba.assign(12, 0xFF000000u);
    CHECK(!textures::FitTo(odd, 2, 1).has_value());             // 3 x 2: not the same both ways
    PngImage three = big;
    three.width = 6; three.height = 3; three.rgba.assign(18, 0xFF000000u);
    CHECK(!textures::FitTo(three, 2, 1).has_value());           // 3 times: not a power of two
}

TEST("texture pack: a colour the table repeats keeps the game's index")
{
    std::vector<uint32_t> palette = TestPalette();
    palette[20] = 0xFF0000;                     // red twice: 10 and 20
    PngImage img;
    img.width = 2; img.height = 1;
    img.rgba = { 0xFFFF0000u, 0xFFFF0000u };
    const std::vector<uint8_t> game = { 20, 11 };
    const std::vector<uint8_t> got = textures::Indices(img, palette.data(), &game);
    CHECK_EQ(got[0], uint8_t(20));              // the game's own red
    CHECK_EQ(got[1], uint8_t(10));              // painted red over green: the first red
}

namespace
{
    // a WOF of one piece "body" (pivot 10, 20, 30), three points, one triangle in material 0, a 256 x 2 atlas, and
    // the smooth pieces' table (the piece not smooth)
    std::vector<uint8_t> TinyWof()
    {
        std::vector<uint8_t> w(0x30 + 0x61, 0);
        auto put32 = [&](size_t o, uint32_t v) { for (int i = 0; i < 4; i++) w[o + size_t(i)] = uint8_t(v >> (8 * i)); };
        auto put16 = [&](size_t o, int v) { w[o] = uint8_t(v); w[o + 1] = uint8_t(unsigned(v) >> 8); };
        put16(0, 1);
        const size_t r = 0x30;
        std::memcpy(&w[r], "body", 4);
        w[r + 0x11] = 3; w[r + 0x12] = 1;
        put16(r + 0x13, 10); put16(r + 0x15, 20); put16(r + 0x17, 30);
        for (int c = 0; c < 16; c++) put32(r + 0x21 + size_t(c) * 4, 0xFFFFFFFFu);
        const size_t base = w.size();
        put32(0x0C, uint32_t(base));
        put32(r + 0x19, 0);
        for (int v : { 0, 0, 0, 100, 0, 0, 0, 50, 0 }) { w.push_back(uint8_t(v)); w.push_back(uint8_t(unsigned(v) >> 8)); }
        put32(r + 0x1D, uint32_t(w.size()));
        for (int b : { 0, 1, 2, 0, 1, 1, 200, 1, 1, 0 }) w.push_back(uint8_t(b));
        put32(0x24, uint32_t(w.size()));
        for (int i = 0; i < 4; i++) w.push_back(0);             // material 0 at the atlas' start
        put32(0x28, uint32_t(w.size()));
        w.resize(w.size() + 512, 7);                          // the atlas
        put32(0x2C, uint32_t(w.size()));
        for (int i = 0; i < 4; i++) w.push_back(0);
        return w;
    }
}

TEST("models: a WOF to OBJ and back is the same model")
{
    const std::vector<uint8_t> wof = TinyWof();
    std::string obj, mtl;
    REQUIRE(wow::ExportObj(wof, "tiny.mtl", "tiny.png", obj, mtl));
    CHECK(obj.find("o body") != std::string::npos);
    CHECK(obj.find("v 110 -20 30") != std::string::npos);          // the root's pivot, y turned round
    CHECK(mtl.find("map_Kd tiny.png") != std::string::npos);
    std::vector<std::string> warnings;
    const auto pieces = wow::ParseObj(obj, warnings);
    CHECK(warnings.empty());
    std::vector<uint8_t> back = wof;
    CHECK(wow::ApplyMeshes(back, pieces, warnings));
    const auto a = wow::WofModel::Load(wof), b = wow::WofModel::Load(back);
    REQUIRE(b.pieces.size() == size_t(1));
    CHECK(a.pieces[0].vertices == b.pieces[0].vertices);
    REQUIRE(b.pieces[0].faces.size() == size_t(1));
    CHECK(std::memcmp(&a.pieces[0].faces[0], &b.pieces[0].faces[0], sizeof(wow::WofFace)) == 0);
    CHECK(std::equal(wof.begin(), wof.end(), back.begin()) == false);  // (the records point at the new data)
    CHECK(std::equal(wof.begin() + 0x30 + 0x61, wof.end(), back.begin() + 0x30 + 0x61));   // everything else kept
}

TEST("models: an OBJ quad is two triangles; texture places; too many points or an unknown piece say so")
{
    std::vector<std::string> warnings;
    const std::string quad =
        "o BODY\nv 10 -20 30\nv 20 -20 30\nv 20 -10 30\nv 10 -10 30\n"
        "vt 0 1\nvt 0.5 1\nvt 0.5 0\nvt 0 0\nusemtl material_0\nf 1/1 2/2 3/3 4/4\n";
    auto pieces = wow::ParseObj(quad, warnings);
    REQUIRE(pieces.size() == size_t(1));
    CHECK(pieces[0].triangles.size() == size_t(2));
    std::vector<uint8_t> w = TinyWof();
    CHECK(wow::ApplyMeshes(w, pieces, warnings));
    const auto m = wow::WofModel::Load(w);
    REQUIRE(m.pieces[0].faces.size() == size_t(2));
    CHECK(m.pieces[0].vertices[1] == (std::array<int16_t, 3>{ 10, 0, 0 }));   // less the piece's place
    CHECK(int(m.pieces[0].faces[0].uv[1][0]) == 128);                       // u 0.5 across 256
    CHECK(int(m.pieces[0].faces[0].uv[2][1]) == 1);                         // v 0: the atlas' last row
    std::string many = "o body\n";
    for (int i = 0; i < 300; i++) many += "v " + std::to_string(i) + " 0 0\n";
    many += "f 1 2 3\n";
    warnings.clear();
    std::vector<uint8_t> w2 = TinyWof();
    CHECK(!wow::ApplyMeshes(w2, wow::ParseObj(many, warnings), warnings));
    CHECK(!warnings.empty());
    warnings.clear();
    CHECK(!wow::ApplyMeshes(w2, wow::ParseObj("o turret\nv 0 0 0\nv 1 0 0\nv 0 1 0\nf 1 2 3\n", warnings), warnings));
    CHECK(warnings.size() == size_t(1));
}

TEST("models: an IOB's patches fitted as a mesh (round 547); its OBJ read back the same")
{
    // a box 40 across and 50 tall, its front, right side and top as six patches, each drawn as its triangle's box in
    // the game's own view (screen x = x, y = 0.707 south - 0.691 up; the model's y is its height, up negative)
    wow::IobModel m;
    for (int y : { 0, -50 }) for (int z : { -20, 20 }) for (int x : { -20, 20 }) m.points.push_back({ int16_t(x), int16_t(y), int16_t(z) });
    auto P = [&](int i) { const auto& p = m.points[size_t(i)]; return std::array<double, 2>{ double(p[0]), 0.7071 * p[2] + 0.6913 * p[1] }; };
    // point index: x + 2 z + 4 (top)
    const int tris[6][3] = { { 2, 3, 7 }, { 2, 7, 6 }, { 1, 3, 7 }, { 1, 7, 5 }, { 4, 5, 7 }, { 4, 7, 6 } };
    for (const auto& t : tris)
    {
        double x0 = 1e9, x1 = -1e9, y0 = 1e9, y1 = -1e9;
        for (int k : t) { auto s = P(k); x0 = std::min(x0, s[0]); x1 = std::max(x1, s[0]); y0 = std::min(y0, s[1]); y1 = std::max(y1, s[1]); }
        wow::IobPatch p;
        p.x = int(std::lround(x0)); p.y = int(std::lround(y0));
        p.width = uint8_t(std::lround(x1) - p.x + 1); p.height = uint8_t(std::lround(y1) - p.y + 1);
        for (int k = 0; k < 3; k++) p.normals[k] = uint16_t(t[k]);
        p.offset = p.seed = uint32_t(m.patchData.size());
        for (int r = 0; r < p.height; r++) { m.patchData.push_back(0); m.patchData.push_back(uint8_t(p.width | 0x80)); m.patchData.push_back(uint8_t(10 + m.patches.size())); }
        m.patchData.push_back(0); m.patchData.push_back(0);
        m.patches.push_back(p);
    }
    const wow::IobMesh mesh = wow::BuildIobMesh(m, 0, 0);
    CHECK(mesh.ok);
    CHECK(mesh.rms < 2.0);
    REQUIRE(mesh.faces.size() == size_t(6));
    double lo = 1e9, hi = -1e9;
    for (const auto& f : mesh.faces) for (const auto& c : f.c) { lo = std::min(lo, c.z); hi = std::max(hi, c.z); }
    CHECK(std::abs(lo) < 0.5);                  // standing on the ground
    CHECK(hi > 40 && hi < 60);                  // and upright, about its height
    // each face's corners in the picture make its patch's box again
    for (const auto& f : mesh.faces)
    {
        double u0 = 1e9, u1 = -1e9;
        for (const auto& c : f.c) { u0 = std::min(u0, c.u); u1 = std::max(u1, c.u); }
        CHECK(u1 - u0 > double(m.patches[size_t(f.patch)].width) - 4 && u1 - u0 < double(m.patches[size_t(f.patch)].width) + 2);
    }
    std::string obj, mtl;
    REQUIRE(wow::ExportIobObj(m, mesh, "BOX.mtl", "BOX.png", obj, mtl));
    CHECK(mtl.find("map_Kd BOX.png") != std::string::npos);
    std::vector<std::string> warnings;
    const wow::IobMesh back = wow::IobMeshFromPieces(m, wow::ParseObj(obj, warnings), warnings);
    CHECK(back.ok);
    REQUIRE(back.faces.size() == mesh.faces.size());
    double worst = 0;
    for (size_t i = 0; i < back.faces.size(); i++)
        for (int k = 0; k < 3; k++)
        {
            const auto& a = mesh.faces[i].c[size_t(k)]; const auto& b = back.faces[i].c[size_t(k)];
            worst = std::max({ worst, std::abs(a.x - b.x), std::abs(a.y - b.y), std::abs(a.z - b.z), std::abs(a.u - b.u), std::abs(a.v - b.v) });
        }
    CHECK(worst < 0.01);
}

TEST("models: an IOB made from a model (round 606): read back, drawn, a mesh; the station's headings and spots")
{
    // a 20-unit cube standing on its point, every face one colour
    auto V = [](double x, double y, double z) { return std::array<double, 3>{ x, y, z }; };
    const std::array<double, 3> mid = V(0, 0, 10);
    auto face = [&](std::vector<std::array<double, 3>> c) { wow::MadeFace f; f.corners = std::move(c); f.inside = mid; f.paint = [](double, double) { return uint8_t(5); }; return f; };
    std::vector<wow::MadeFace> cube = {
        face({ V(-10, -10, 20), V(10, -10, 20), V(10, 10, 20), V(-10, 10, 20) }),     // top
        face({ V(-10, 10, 0), V(10, 10, 0), V(10, 10, 20), V(-10, 10, 20) }),         // south (seen)
        face({ V(-10, -10, 0), V(10, -10, 0), V(10, -10, 20), V(-10, -10, 20) }),     // north (unseen)
        face({ V(10, -10, 0), V(10, 10, 0), V(10, 10, 20), V(10, -10, 20) }),         // east, side on
        face({ V(-10, -10, 0), V(-10, 10, 0), V(-10, 10, 20), V(-10, -10, 20) }),     // west, side on
        face({ V(-10, -10, 0), V(10, -10, 0), V(10, 10, 0), V(-10, 10, 0) }),         // bottom
    };
    const wow::MadeIob made = wow::MakeIob(cube, 10);
    REQUIRE(!made.bytes.empty());
    const wow::IobModel back = wow::IobModel::Load(made.bytes);
    CHECK(back.patches.size() == made.model.patches.size());
    CHECK(!back.patches.empty());
    CHECK(back.width % 2 == 1);
    const wow::IndexedImage pic = back.Picture();
    CHECK(pic.width > 20 && pic.width <= back.width);
    int lit = 0;
    for (uint8_t p : pic.pixels) lit += p != 0;
    // the top (20 x 14) and the south face (20 x 14) seen: about 560 pixels
    CHECK(lit > 480 && lit < 680);
    CHECK(made.mesh.ok);
    CHECK(made.mesh.faces.size() == size_t(12));        // six squares, two triangles each

    // the station: every heading makes, and its gtype names it again
    for (int h : { 0, 45, 135, 270 })
    {
        const wow::MadeIob st = wow::station::Make(h);
        CHECK(!st.bytes.empty());
        CHECK(st.mesh.ok);
        CHECK(wow::station::HeadingOf(wow::station::GTypeFor(h)) == h);
    }
    CHECK(wow::station::HeadingOf(wow::station::GTypeFor(37)) == 37);     // (round 607) every degree
    CHECK(wow::station::HeadingOf(0x139) == -1);
    // (round 607) a railway as data: the nearest point on it, its length, a point along it and its straightness
    std::vector<wow::railways::Line> lines(1);
    lines[0].points = { { 0, 0 }, { 400, 0 }, { 400, 300 } };
    CHECK(std::abs(wow::railways::Length(lines[0]) - 700) < 1e-6);
    const auto near = wow::railways::Nearest(lines, 150, 60);
    CHECK(near.found && near.line == 0 && std::abs(near.x - 150) < 1e-6 && std::abs(near.y) < 1e-6 && std::abs(near.distance - 60) < 1e-6);
    CHECK(std::abs(near.along - 150) < 1e-6);
    const auto at550 = wow::railways::At(lines[0], 550);
    CHECK(std::abs(at550[0] - 400) < 1e-6 && std::abs(at550[1] - 150) < 1e-6);
    double dx = 0, dy = 0;
    CHECK(wow::railways::Straight(lines[0], 150, 130, 10, dx, dy));
    CHECK(dx > 0.99 && std::abs(dy) < 1e-6);
    CHECK(!wow::railways::Straight(lines[0], 380, 130, 10, dx, dy));    // round the corner
    CHECK(!wow::railways::Straight(lines[0], 50, 130, 10, dx, dy));     // off the line's start
    // (round 608) a sector's stations counted: two facing across a line are a pair, one beside them isn't
    {
        const auto t = wow::station::Count({ { 1000, 900, 0 }, { 1000, 1100, 180 }, { 1300, 900, 0 } });
        CHECK(t.stations == 3 && t.pairs == 1);
        CHECK(wow::station::Count({ { 0, 0, 90 }, { 0, 1000, 270 } }).pairs == 0);       // too far apart
        CHECK(wow::station::Count({ { 0, 0, 90 }, { 0, 200, 90 } }).pairs == 0);         // the same way
        CHECK(std::abs(wow::station::ProductionFactor(t) - 1.4) < 1e-9);
        CHECK(wow::station::ProductionFactor({}) == 1.0);
        CHECK(wow::station::RailFactor(false, false) == 1.0 && wow::station::RailFactor(true, false) == 1.5 && wow::station::RailFactor(true, true) == 2.0);
        CHECK(wow::station::SectorStationCount(8) == 1 && wow::station::SectorStationCount(1) == 0);
    }
    // (round 611) a made earth's railways: which links carry one, where they leave a map, and the plan from the exits
    {
        int on = 0;
        for (int a = 1; a <= 20; a++)
            for (int b = a + 1; b <= 20; b++)
            {
                CHECK(wow::railways::Linked(42, a, b, 50) == wow::railways::Linked(42, b, a, 50));     // both ways the same
                CHECK(!wow::railways::Linked(42, a, b, 0) && wow::railways::Linked(42, a, b, 100));
                on += wow::railways::Linked(42, a, b, 50);
            }
        CHECK(on > 60 && on < 130);     // about half of 190
        const auto n = wow::railways::EdgeExit(500, 10, 4000, 3000), e = wow::railways::EdgeExit(3990, 1500, 4000, 3000);
        CHECK(n.edge == 0 && std::abs(n.at - 0.125) < 1e-9);
        CHECK(e.edge == 1 && std::abs(e.at - 0.5) < 1e-9);
        CHECK(wow::railways::EdgeExit(2000, 2990, 4000, 3000).edge == 2 && wow::railways::EdgeExit(5, 1000, 4000, 3000).edge == 3);
        // (round 612) two exits make one line from the one to the other, through the junction
        const auto plan = wow::railways::Plan(7, { n, e }, 4000, 3000);
        REQUIRE(plan.size() == size_t(1));
        const auto& first = plan[0].points.front();
        CHECK(std::abs(first[0] - 500) < 1e-6 && std::abs(first[1] - 40) < 1e-6);       // on the exit, inset 40
        CHECK(std::abs(plan[0].points.back()[0] - 3960) < 1e-6 && std::abs(plan[0].points.back()[1] - 1500) < 1e-6);
        // smooth: points every 40 or so
        for (size_t k = 1; k < plan[0].points.size(); k++)
        {
            const auto& a = plan[0].points[k - 1]; const auto& b = plan[0].points[k];
            CHECK(std::hypot(b[0] - a[0], b[1] - a[1]) <= 45);
        }
        // three exits: the most nearly opposite pair one line, the third run on across; the two lines meet at the junction
        const auto w3 = wow::railways::EdgeExit(10, 1500, 4000, 3000);
        const auto three = wow::railways::Plan(7, { n, e, w3 }, 4000, 3000);
        REQUIRE(three.size() == size_t(2));
        CHECK(std::abs(three[0].points.front()[0] - 3960) < 1e-6 || std::abs(three[0].points.back()[0] - 3960) < 1e-6);      // east and west paired
        bool meet = false;
        for (const auto& p : three[0].points) for (const auto& q : three[1].points) if (std::hypot(p[0] - q[0], p[1] - q[1]) < 1e-6) meet = true;
        CHECK(meet);
        const auto& j = three[1].points[three[1].points.size() / 2];
        CHECK(j[0] > 4000 * 0.2 && j[0] < 4000 * 0.8 && j[1] > 3000 * 0.2 && j[1] < 3000 * 0.8);
        // the same seed the same plan; one exit runs on to the far edge
        CHECK(wow::railways::Plan(7, { n, e }, 4000, 3000)[0].points == plan[0].points);
        const auto through = wow::railways::Plan(7, { e }, 4000, 3000);
        REQUIRE(through.size() == size_t(1));
        CHECK(through[0].points.back()[0] < 100);
        std::array<double, 2> sa{}, sb{};
        CHECK(wow::railways::StraightStretch(lines, 100, sa, sb));
        CHECK(std::abs(std::hypot(sb[0] - sa[0], sb[1] - sa[1]) - 200) < 1);
        CHECK(wow::railways::Plan(7, {}, 4000, 3000).empty());
    }
    // a station's heading kept with the editor's scenery
    wow::PlacedObject o{ wow::station::Type, 100, 200, 0 };
    o.extra[0] = 135;
    const auto again = wow::ParsePlacedScenery(wow::PlacedSceneryText({ o }));
    REQUIRE(again.size() == size_t(1));
    CHECK(again[0].type == 59 && again[0].extra[0] == 135);
}
