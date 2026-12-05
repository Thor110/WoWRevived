#pragma once
// (round 455, the owner: "making sure everything can always hook into and or call everything freely for the
// moddability") The war map drawing's tools as functions of their own, apart from the screen: the drawing screen
// (frontend/EarthEditor.cpp), a drawing script (warmap/DrawScript.h, a text file of lines such as "add 50% 40%"),
// the command line (--draw-script) and the tests all call the same ones. Each tool works on a Picture (each earth
// pixel's sector, 0 the sea) and writes what it changed into a Stroke (each pixel's old value), so whoever calls it
// can undo it. Nothing here needs SDL or the game's files.
#include <array>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace wow::warmap::draw
{
    // an undo entry: a pixel's index and its old value; an index at or past HomeSlot is a side's home (HomeSlot + 0
    // the Humans', + 1 the Martians')
    using Change = std::pair<uint32_t, uint8_t>;
    using Stroke = std::vector<Change>;
    constexpr uint32_t HomeSlot = 0xFFFFFFF0u;
    // the most sectors a drawing may have: (round 492, V034-PLAN.md 1.10) the engine's 50 (warmap::SectorCapacity);
    // past the original's 30 (OriginalMost) the drawing warns once, then draws on: an earth only the engine plays
    constexpr int MostSectors = 50, OriginalMost = 30;

    struct Picture
    {
        int w = 0, h = 0;
        std::vector<uint8_t> labels;            // each pixel's sector, 0 the sea
        std::array<uint8_t, 2> homes{};         // each side's home sector (0: the generator's choice)
        std::array<bool, 256> locked{};         // (round 455) sectors the jelly and the sector tools leave alone
        // (round 492) the most sectors the tools make: the original's 30 until the drawing is told it's full once
        // (EarthEditor's SayFull), then the engine's MostSectors
        int most = OriginalMost;

        bool Inside(int x, int y) const { return x >= 0 && y >= 0 && x < w && y < h; }
        uint8_t At(int x, int y) const { return labels[size_t(y) * size_t(w) + size_t(x)]; }
        uint8_t& Slot(uint32_t i) { return i >= HomeSlot ? homes[i - HomeSlot] : labels[i]; }
        void Set(int x, int y, int v, Stroke& stroke);
        // the first sector number not drawn anywhere, 0 when all are
        int Unused() const;
        int Count() const;
        // a stroke applied backwards (undo) or forwards again (redo): each slot swapped with what the stroke holds,
        // the stroke left holding the other way round
        void Swap(Stroke& stroke);
    };

    // each sector's middle and area (index the sector; area 0 when it isn't drawn)
    struct Middle { double x = 0, y = 0, area = 0; };
    std::array<Middle, 256> Middles(const Picture& p);

    // (round 457) a colour shaded by the earth's relief (heights 0-255, w x h), lit from the top left, higher land
    // lighter: the drawing's View and the menu's preview shade alike
    uint32_t Shade(uint32_t colour, const std::vector<uint8_t>& relief, int w, int h, int x, int y, bool land);

    // a little noise, 0-1, smooth over 4 pixels: the ragged edges
    double Fuzz(int x, int y);

    // the brush: a disc painted v
    void Dab(Picture& p, Stroke& s, int cx, int cy, int r, int v);
    // the border brush: a disc of land painted v, its edge ragged (the sea untouched)
    void BorderDab(Picture& p, Stroke& s, int cx, int cy, int r, int v);
    // dabs along a line (the brush's or the border brush's)
    void Line(Picture& p, Stroke& s, int x0, int y0, int x1, int y1, int r, int v, bool border);
    // (round 456) a disc painted v with a ragged edge; landOnly leaves the sea as it is (the border brush), else the
    // sea is painted too (the coast brush, v 0: the coast pulled in with the made earths' ragged edge)
    void RaggedDab(Picture& p, Stroke& s, int cx, int cy, int r, int v, bool landOnly);
    // (round 456) the borders in a disc smoothed: each land pixel the sector most of its neighbours are
    void Smooth(Picture& p, Stroke& s, int cx, int cy, int r);
    // (round 456) the borders in a disc roughened the generator's way: each land pixel near a border takes the sector
    // of a point a little way off, the way warped by noise (seed: which noise)
    void Roughen(Picture& p, Stroke& s, int cx, int cy, int r, int seed = 0);
    // (round 456, for fair skirmish earths) one half copied onto the other, mirrored: the left onto the right (or the
    // top onto the bottom); the copies are new sectors, but a sector across the middle stays one; a side's home on the
    // first half gives the other side's its mirror. False when there aren't numbers enough
    bool Mirror(Picture& p, Stroke& s, bool topToBottom);
    // (round 484, V034-PLAN.md 1.5: "a whole sector's outline moved") a sector's every pixel moved by dx, dy onto the
    // land there (the sea and locked sectors left as they are), where it was filled by the sectors round it, as the
    // jelly fills a sector taken out; false when it can't (not drawn, locked, nothing of it would land)
    bool MoveSector(Picture& p, Stroke& s, int sector, int dx, int dy);
    // the region of one value round a point filled with v
    void Flood(Picture& p, Stroke& s, int x, int y, int v);
    // a new sector plugged in at a point, what was round it pushed outward into a ring; its number, 0 when all are used
    int PlugIn(Picture& p, Stroke& s, int cx, int cy);
    // a side's home put on a sector; the other side's moved to where this one was if it's the same
    bool PlaceHome(Picture& p, Stroke& s, int side, int v);
    // (round 455) a sector cut in two across its longest way, the halves the same size, the cut ragged; the new
    // half's number, 0 when it can't (no number left, not drawn, locked)
    int Split(Picture& p, Stroke& s, int sector);
    // (round 566, V034-PLAN.md 5.8, the owner: "should be a new brush or button for breaking sectors down") a sector
    // broken into parts (2-4) by Split, the largest part cut each time, so every part stays inside the sector it was;
    // the parts made (the sector itself not counted), fewer when the numbers run out
    int BreakUp(Picture& p, Stroke& s, int sector, int parts);
    // a sector joined to another (its homes go with it); false when it can't
    bool Merge(Picture& p, Stroke& s, int from, int into);
    // the sectors numbered again by where they are: in rows from the top, each row from the left; homes and locks
    // follow their sectors
    void Renumber(Picture& p, Stroke& s);
    // how many sectors have a piece apart from their largest that touches another sector
    int StrayPieces(const Picture& p);
    // a land pixel picked from a random number (a simple generator kept by the caller, so a script is repeatable)
    bool RandomLand(const Picture& p, uint32_t& state, int& x, int& y);
    uint32_t NextRandom(uint32_t& state);

    // (round 454; round 455 moved here and grown) the jelly: every sector's place found again frame by frame, a
    // weighted Voronoi over the land (each sector a seed on a damped spring towards its middle, so they overshoot and
    // wobble; each seed's weight pushed until its area is its target, so each keeps its size; with keep, a pull
    // towards the pixels it had). The coasts and the sea never move; locked sectors don't either.
    class Jelly
    {
    public:
        // why a start fails (0: it started)
        enum Refusal { Started = 0, NotLand = 1, Full = 2, NoSector = 3, Locked = 4, TooFew = 5 };
        double keep = 0.5;          // Keep shape, 0-1
        int frames = 70;            // about a second at the menus' rate

        int StartAdd(const Picture& p, int cx, int cy);          // a new sector the others' size, dropped in at a point
        int StartRemove(const Picture& p, int sector);           // a sector taken out, the others filling its place
        int StartEven(const Picture& p);                         // every sector the same size
        int StartGrow(const Picture& p, int sector, double by);  // a sector grown (by > 1) or shrunk, the others round it
        int StartShake(const Picture& p, uint32_t seed);         // the borders made afresh, every size kept
        bool Running() const { return on; }
        int Added() const { return added; }
        int Sector() const { return sector; }
        // one frame: the picture as it stands; true on the last (the picture final, the change in the stroke)
        bool Step(Picture& p, Stroke& s);
        // every frame at once (a script, the command line, a test)
        void Run(Picture& p, Stroke& s) { while (on) Step(p, s); }

    private:
        struct Seed { double x = 0, y = 0, vx = 0, vy = 0, w = 0, target = 0; int label = 0; };
        bool on = false;
        int frame = 0, added = 0, sector = 0, step = 4, gw = 0, gh = 0, w = 0, h = 0;
        uint32_t warp = 0;
        double radius = 1;
        std::vector<uint8_t> before;
        std::vector<Seed> seeds;
        std::vector<int> cells;
        std::vector<uint8_t> owner;
        int Begin(const Picture& p, int skip, std::array<Middle, 256>& mid, double& land);
        void Kick(double cx, double cy, double strength);
        void Grid();
        int Nearest(int x, int y) const;
        double Warp(int x, int y, int k) const;
    };
}
