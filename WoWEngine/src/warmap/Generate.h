// (round 369, the owner: "procedurally generating different earths from the multiverse in essence"; docs/MULTIVERSE.md)
// A Multiverse earth made from a seed: a land mass on a canvas (the war map's own, MapWidth x MapHeight, by default), cut into
// `sectors` sectors, with everything the war map reads from the exe's tables made as the game's are: each sector's
// bounds, route waypoint and sea waypoint, its borders and coastline, the links a route crosses (land and sea), the
// route finder's graph, which sectors are landlocked, the two homes, names, and for each the original sector whose
// battle map, site plan and entry points it borrows. The sector map (HWMHI.SPR's values: the sector, 32 on a border,
// 0 the sea) and the land's relief are kept for the pictures (warmap/Paint.cpp paints them with the game's colours).
//
// The same seed and count make the same earth on any machine: integer hashing, and only + - * / and sqrt on doubles.
#pragma once
#include <cstdlib>
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "core/Skirmish.h"
#include "warmap/WarMapData.h"

namespace wow::warmap
{
    // (round 371, the owner: "much more distributed islands and larger maps ... scale the numbers around for all the
    // settings and watch it grow shrink and move") what an earth is made from; each a number in a range, the defaults
    // the earths of round 369
    struct EarthSettings
    {
        uint64_t seed = 0;
        int sectors = 12;                       // 2-50 (SectorCapacity, round 492)
        int width = MapWidth, height = MapHeight;   // the canvas, 600-4096 each
        int land = 42;                          // percent of the canvas that is land, 10-80
        int islands = 0;                        // 0 one land mass; up to 100, the land broken into many islands
        int rough = 50;                         // 0-100: the coasts' and borders' roughness
        // (round 374, the earth editor's moves) sectors' points put by hand: the point's number (as drawn, 0 on) and
        // where it goes on the canvas; the borders form round them as they would round the drawn ones
        struct Move { int point, x, y; };
        std::vector<Move> moves;
        // (round 378, docs/FRACTALS.md) a fractal template (by name) laid over the earth: power 1-100, use 0 land
        // raised, 1 sea cut, 2 the borders bent
        std::string fractal;
        int fractalPower = 50, fractalUse = 0;
        // (round 379, the war map editor) points cut (their numbers as drawn): their land goes to their neighbours
        std::vector<int> cut;
        // (round 382) sectors grown or shrunk: a point (its number as drawn) and its pull in percent (25-400; 100 plain)
        struct Grow { int point, percent; };
        std::vector<Grow> grow;
        // (round 383) how much the land's height sets each sector's pull (0-100; 0 none)
        int landPull = 0;
        // (round 390) a border's own roughness: the two sectors' points and 0 (straight) to 100, as rough= is (50 its default),
        // then (round 392, a:b:r:f) the earth's fractal along that border alone, 0-100
        struct Edge { int a, b, rough; int fractal = 0; };     // (round 392) fractal: 0-100, the earth's fractal along it
        std::vector<Edge> edges;
        // (round 393, the owner: "translate to new format") the land and the 30 sectors' middles taken from the
        // original's war map (its sector map, SetOriginalShape), its size too; edited from there as any made earth
        bool originalShape = false;
        // (round 404, TASKLIST A6) the sea and land brush: circles painted sea (land 0) or land (1), in order
        struct Paint { int x, y, r, land; };
        std::vector<Paint> paints;
        // (round 451, the owner: "a simple drawing program ... the original untextured colour to sector map and
        // thick basic lines") an earth drawn by hand: the name of its picture (Multiverse\Drawn\<name>.png, each
        // sector a colour of DrawnColour's, the sea its own); its sectors are exactly as drawn, and the seed only
        // makes what a picture can't say (the relief, the names, the battle maps borrowed). The moves, cuts, grows,
        // edges and paints are for made earths and are left out of a drawn one.
        std::string drawn;
        // (round 530, V034-PLAN 3.5) a real earth: the name of a file of real heights (Multiverse\Real\<name>.asc,
        // warmap/RealEarth) laid on the canvas through the original's projection; its land and relief are the earth's,
        // the seed only lays the sectors over it
        std::string real;
        // (round 532) where on the globe: realat= lon:lat at the canvas's middle (none: the British Isles where the
        // original has them), realscale= percent of the original's scale (100: 274 pixels a degree of latitude)
        bool realAt = false;
        double realLon = 0, realLat = 0;
        int realScale = 100;
        // (round 453, the owner: "the HQ or home base can be anywhere") each side's home sector put by hand, as
        // numbered on the earth made; 0 (or a number the earth hasn't): the generator's own choice
        int humanHome = 0, martianHome = 0;
        // (round 567, V034-PLAN.md 5.9, mapscale=1) the borrowed battle maps dealt by size: each sector the map nearest
        // its share of the land (OriginalMapSizes); off, dealt at random as before
        bool mapScale = false;
    };
    // (round 451) a drawn earth's picture read: each pixel's sector (1-30) or 0 the sea
    struct DrawnShape { int width = 0, height = 0; std::vector<uint8_t> labels; };
    // the front end says how a drawn earth's picture is found (by its name; nothing if there's none), so every
    // earth made from a line, on any thread, can read it; without one, a drawn earth is made as any other
    void SetDrawnLoader(std::function<std::optional<DrawnShape>(const std::string&)> loader);
    std::optional<DrawnShape> LoadDrawn(const std::string& name);
    // the colours a drawn earth is painted in: 0 the sea, 1-30 the sectors (each far from the others, so a picture
    // painted elsewhere reads back by the nearest)
    uint32_t DrawnColour(int sector);
    // a picture (0xAARRGGBB) read as a drawn earth: each pixel the sector of the nearest of DrawnColour's
    DrawnShape DrawnFromPicture(const uint32_t* pixels, int width, int height);
    // its name for a drawing: the seed's code and the drawing's own hash, so a changed drawing is a new line
    std::string DrawnName(const std::string& code, const std::vector<uint8_t>& labels);
    std::vector<EarthSettings::Paint> ParsePaints(const std::string& text);
    std::string PaintsText(const std::vector<EarthSettings::Paint>& paints);
    // (round 393) the original's sector map (each pixel its sector, 1-30, else 0), for originalShape: the front end gives
    // it once the game's pictures are read; without it an originalShape earth is made as any other
    void SetOriginalShape(int width, int height, std::vector<uint8_t> labels);
    bool HasOriginalShape();
    // a line's grow= ("3:150,7:60") and back
    std::vector<EarthSettings::Grow> ParseGrow(const std::string& text);
    std::string GrowText(const std::vector<EarthSettings::Grow>& grow);
    std::vector<EarthSettings::Edge> ParseEdges(const std::string& text);
    std::string EdgesText(const std::vector<EarthSettings::Edge>& edges);
    // a line's moves= ("3:640:1200,7:300:900") and back
    std::vector<EarthSettings::Move> ParseMoves(const std::string& text);
    std::string MovesText(const std::vector<EarthSettings::Move>& moves);
    std::shared_ptr<Geography> GenerateEarth(const EarthSettings& settings);
    // (round 532) the projection an earth of these settings lies in on a canvas of w x h
    Projection EarthProjection(const EarthSettings& settings, int w, int h);
    // a skirmish line's earth (its 0s the defaults)
    inline EarthSettings EarthOf(const skirmish::Settings& s)
    {
        EarthSettings e;
        e.seed = s.seed;
        e.sectors = s.sectors > 0 ? s.sectors : e.sectors;
        if (s.width) e.width = s.width;
        if (s.height) e.height = s.height;
        if (s.land) e.land = s.land;
        e.islands = s.islands;
        if (s.rough) e.rough = s.rough;
        e.moves = ParseMoves(s.moves);
        e.fractal = s.fractal;
        if (s.fractalPower) e.fractalPower = s.fractalPower;
        e.fractalUse = s.fractalUse;
        e.grow = ParseGrow(s.grow);
        e.landPull = s.landPull;
        e.edges = ParseEdges(s.edges);
        e.originalShape = s.shape == 1;
        e.paints = ParsePaints(s.paint);
        e.drawn = s.drawn;
        e.real = s.real;
        if (!s.realAt.empty())
        {
            char* end = nullptr;
            e.realLon = std::strtod(s.realAt.c_str(), &end);
            if (end && *end == ':') { e.realLat = std::strtod(end + 1, nullptr); e.realAt = true; }
        }
        if (s.realScale > 0) e.realScale = s.realScale;
        e.humanHome = s.humanHome;
        e.mapScale = s.mapScale != 0;
        e.martianHome = s.martianHome;
        for (const char* p = s.cut.c_str(); *p;)
        {
            char* end = nullptr;
            const long v = std::strtol(p, &end, 10);
            if (end == p) { p++; continue; }
            if (v >= 0 && v < 64) e.cut.push_back(int(v));
            p = end;
        }
        return e;
    }
    inline std::shared_ptr<Geography> GenerateEarth(uint64_t seed, int sectors) { EarthSettings e; e.seed = seed; e.sectors = sectors; return GenerateEarth(e); }
    // A Multiverse battle in `sector`, with units come from `previous`: the original sector next to the one whose land
    // it's fought on (LandOf) that lies the same way, so they come in at that side of the map (deploy::EntryPoint
    // has the original's pairs); `previous` itself on the original's earth
    int EntrySector(int sector, int previous);
}
