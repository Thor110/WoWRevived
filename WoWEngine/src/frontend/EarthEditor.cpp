// (round 371, the owner: "in the editor you could just scale the numbers around for all the settings and watch it grow
// shrink and move as a warmap"; docs/MULTIVERSE.md "The earth editor") Skirmish, Experimental: Multiverse, the Earth
// row: the earth the settings make, drawn beside them and made again as any one changes. Each row steps its setting
// when clicked, or either way with the mouse wheel over it or left and right; the seed's row goes a seed at a time,
// so the wheel runs through earth after earth. The earth is made on a thread of its own (a large one takes a few
// seconds), the last made shown meanwhile. Play this earth starts it (the Skirmish menu's other choices as they are);
// Dump the seed writes its line to Multiverse\Seeds\<code>.txt; Dump as a mod writes a mod of it (Earth.cpp); Seed
// file takes the line of each file in Multiverse\Seeds (the main folder's and every mod's) in turn.
#include "frontend/FrontEnd.h"
#include "frontend/MapPreview.h"

#include <algorithm>
#include <array>
#include <deque>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <map>
#include <mutex>
#include <thread>

#include <SDL3/SDL_keycode.h>
#include <SDL3/SDL_log.h>

#include "core/EngineText.h"
#include "core/Archive.h"
#include "core/Bmp.h"
#include "core/Png.h"
#include "core/FileBytes.h"
#include "core/Fractal.h"
#include "core/SeedKeys.h"
#include "core/SeedBook.h"
#include "core/ObjOjd.h"
#include "core/Package.h"
#include "core/StateSpace.h"
#include "warmap/Generate.h"
#include "warmap/RealEarth.h"
#include "warmap/WarMap.h"
#include "warmap/Drawing.h"
#include "warmap/DrawScript.h"

namespace wow
{
    namespace draw = warmap::draw;
    struct FrontEnd::EarthJob
    {
        std::mutex lock;
        bool done = false;
        std::string line;
        std::shared_ptr<const warmap::Geography> earth;
    };

    struct FrontEnd::PackJob
    {
        std::mutex lock;
        bool done = false;
        int sector = 0, shown = -1;
        std::string where, failed;
        std::vector<std::string> notes;
    };

    namespace
    {
        constexpr int CmdEarthEditor = 0x9054;  // the editor
        constexpr int CmdEarthStep = 0x9055;    // param: the row's setting, + 100 the other way
        constexpr int CmdEarthPlay = 0x9056;
        constexpr int CmdEarthDumpSeed = 0x9057;
        constexpr int CmdEarthDumpMod = 0x9058;
        constexpr int CmdEarthFile = 0x9059;
        constexpr int CmdEarthPick = 0x905A;    // param: the canvas point clicked, x x 8192 + y
        constexpr int CmdEarthUndoMove = 0x905B;
        constexpr int CmdEarthPack = 0x905C;    // (round 376) pack the battle maps for the original game
        constexpr int CmdEarthFiles = 0x905D;   // (round 378) the earth's files: seed file, the dumps, the pack
        // (round 379) the war map editor and what it sends
        constexpr int CmdEarthMap = 0x905E;
        constexpr int CmdEarthDraw = 0x907B;        // (round 451) the war map drawn by hand
        constexpr int CmdEarthDrawMake = 0x907C;    //  its earth made from the drawing
        constexpr int CmdEarthDrawSeed = 0x907D;    //  the drawing put aside: the seed's earth again
        constexpr int CmdEarthDrawNewSeed = 0x907E; // (round 453) a new seed's earth drawn (param 1: the one before, back)
        constexpr int CmdSeedBook = 0x90A1;         // (round 507) the saved seeds: param target x 10000 + page
        constexpr int CmdSeedPick = 0x90A2;         //  one loaded: param target x 100000 + its place in the list
        constexpr int CmdSeedChains = 0x90A3;       // (round 508) the seed chains: param the page
        constexpr int CmdChainPlay = 0x90A4;        //  one played from its first game: param its place in the list
        constexpr int CmdChainNext = 0x90A5;        //  the chain's next game (a skirmish's result)
        constexpr int CmdChainAdd = 0x90A6;         //  the game just played added to My chain.txt
        constexpr int CmdCampaignMakerMenu = 0x9045;
        constexpr int CmdMainMenu = 0x90;
        constexpr int CmdEditors = 0x907F;          // (round 453) the editors' list; param 1-10 one of them (Ctrl+F1-F10)
        constexpr int CmdEarthDrag = 0x905F;    // param: the point << 24, the place x << 12 | y
        constexpr int CmdEarthAdd = 0x9060;     // param: the place, x << 12 | y
        constexpr int CmdEarthCut = 0x9061;     // param: the point
        constexpr int CmdEarthSize = 0x9062;    // param: 1 larger, 0 smaller
        constexpr int CmdEarthSide = 0x9063;    // H: the other side's look
        constexpr int CmdEarthBorder = 0x906B;  // (round 388) a border dragged: param a << 16 | b << 8 | amount + 128
        constexpr int CmdEarthMerge = 0x906C;   // (round 388) M: the sector (param its point) into its main neighbour
        constexpr int CmdEarthTint = 0x90AF;        // (round 527, V034-PLAN.md 3.3b) T: the colour brush at the mouse; param x << 12 | y, bit 24: Shift, the next colour
        // (round 527) the colour brush's colours, in turn with Shift+T: the side's own looks first, then the earth's kinds
        struct TintColour { uint32_t rgb; int name; };
        const TintColour TintColours[] = {
            { 0x3C6E2E, enginetext::TcForest }, { 0x7FA04A, enginetext::TcMeadow }, { 0xC9B27A, enginetext::TcSand },
            { 0x7A6A58, enginetext::TcRock }, { 0xEAEAEE, enginetext::TcSnow }, { 0x5C6A48, enginetext::TcMarsh },
            { 0x8A3A2A, enginetext::TcRedWeed }, { 0x6FA6B4, enginetext::TcShallows }, { 0x1E3550, enginetext::TcDeep } };
        constexpr int CmdEarthPaint = 0x9074;       // (round 404) W: sea at the mouse (Shift: land); param x << 12 | y, bit 24 land
        constexpr int CmdEarthExplain = 0x906F;     // (round 394) the line explained key by key: param the page
        constexpr int CmdEarthTranslate = 0x906E;   // (round 393) the original's earth as a made one, to edit
        constexpr int CmdEarthEdge = 0x906D;    // (round 392) E: a border's roughness, param a << 16 | b << 8 | 1 rougher
                                                // (| 2: F, the fractal along it a step; | 4 with 2: Shift+F, none)
        constexpr int CmdEarthGrow = 0x9065;    // (round 382) the wheel over a sector: param point << 8 | 1 larger
        constexpr int CmdEarthReset = 0x9064;   // (round 380) R: the hand edits gone (moves, cuts); param 1: N, a new seed
        constexpr int CmdSkirmishMenu = 0x9020;
        constexpr int MenuBackdrop = 0x36F;     // (FrontEnd.cpp's: the menus' backdrop)

        enum Field { Seed, Sectors, Width, Height, Land, Islands, Rough, Lands, Fractal, FractalHow, MapScale, MapGrow, Rails, LandMatch };

        // (round 496 / 498, V034-PLAN.md 2.4) the editors' side's look, [Editor] "Theme" 1: the menus' backdrop the
        // front end drew kept, darkened to keep% (a rectangle in the canvas's origin), and a frame in the side's edge
        // colour (the Humans' brass, the Martians' red)
        void DarkenRect(Canvas& canvas, const Rect& r, int keep)
        {
            uint32_t* px = canvas.Pixels();
            const int cw = canvas.Width(), ch = canvas.Height(), ox = canvas.OriginX(), oy = canvas.OriginY();
            for (int y = std::max(0, oy + r.y); y < std::min(ch, oy + r.y + r.h); y++)
                for (int x = std::max(0, ox + r.x); x < std::min(cw, ox + r.x + r.w); x++)
                {
                    uint32_t& c = px[size_t(y) * size_t(cw) + size_t(x)];
                    c = 0xFF000000u | ((((c >> 16) & 0xFF) * keep / 100) << 16) | ((((c >> 8) & 0xFF) * keep / 100) << 8) | ((c & 0xFF) * keep / 100);
                }
        }
        uint32_t SideEdge(bool human) { return human ? 0xFFB08A48u : 0xFFA04A30u; }

        // (round 501, V034-PLAN.md 2.4, the game's loose pictures) the editors' list, themed ([Editor] "Theme" 1): on the
        // game's sepia title picture (SEPIATIT, GType 0x13, a still of the tripod the game never shows; its table F2F2 in
        // slot 13, the title group's) with the developer's logo (RAGELOGO 0x14, 160 x 48, F1F1 in slot 12) in its bottom
        // left corner. The menus' group (F6 / F7) leaves both slots empty, so the two tables are loaded beside it; the
        // publisher's gtlogo (0x36C) is a whole 640 x 480 splash, not a corner logo, so it isn't used here.
        class EditorsListMenu : public Menu
        {
        public:
            using Menu::Menu;
            bool themed = false;
            void LoadExtraShades() override { if (themed) { res.LoadExtraShade(13, "F2F2"); res.LoadExtraShade(12, "F1F1"); } }
            void Draw(Canvas& canvas) const override
            {
                const_cast<EditorsListMenu*>(this)->LoadExtraShades();     // (again, should another screen's group have come between)
                Menu::Draw(canvas);
                if (!themed) return;
                if (const IndexedImage* a = res.GetFrame(0x14, 0)) canvas.DrawSprite(0x14, 0, 8, 480 - 8 - a->height);
            }
        };

        // (round 499 / 500, V034-PLAN.md 2.4) the editors' right-click tool menu: the battle map's popup plates
        // (RBH* / RBM*, 50 x 34, frame 1 lit) in two columns at the mouse, the plate under the mouse lit and its name in
        // a box beside the menu, as the game's popup shows its tool tip. A plate's id is the editor's own; -1 is Cancel.
        struct PlateMenu
        {
            struct Plate { int id, icon; std::string label; };
            static constexpr int W = 50, H = 34, None = -1;
            std::vector<Plate> plates;
            bool open = false;
            int x = 0, y = 0, hover = -1;
            Rect At(int i) const { return Rect{ x + (i % 2) * W, y + (i / 2) * H, W, H }; }
            int Hit(int px, int py) const
            {
                for (int i = 0; i < int(plates.size()); i++)
                {
                    const Rect r = At(i);
                    if (px >= r.x && py >= r.y && px < r.x + r.w && py < r.y + r.h) return i;
                }
                return -1;
            }
            // opened at a point, kept inside the screen's rectangle (in the canvas's origin)
            void Open(int px, int py, const Rect& screen)
            {
                const int w = 2 * W, h = int((plates.size() + 1) / 2) * H;
                x = std::clamp(px, screen.x, std::max(screen.x, screen.x + screen.w - w));
                y = std::clamp(py, screen.y, std::max(screen.y, screen.y + screen.h - h));
                open = true;
                hover = Hit(px, py);
            }
            void Shut() { open = false; hover = -1; }
            // a click: the plate's id, or None (off the plates, or Cancel); the menu shut either way
            int Click(int px, int py)
            {
                const int i = Hit(px, py);
                Shut();
                return i >= 0 ? plates[size_t(i)].id : None;
            }
            // a key while open: Escape (or the Menu key) shuts it, Enter takes the lit plate, the arrows move the light;
            // every key is the menu's while it's open
            int Key(int key)
            {
                const int n = int(plates.size());
                if (key == SDLK_ESCAPE || key == SDLK_APPLICATION) { Shut(); return None; }
                if (key == SDLK_RETURN || key == SDLK_KP_ENTER) { const int i = hover; Shut(); return i >= 0 ? plates[size_t(i)].id : None; }
                if (n && (key == SDLK_DOWN || key == SDLK_UP || key == SDLK_LEFT || key == SDLK_RIGHT))
                {
                    const int step = key == SDLK_DOWN ? 2 : key == SDLK_UP ? -2 : key == SDLK_RIGHT ? 1 : -1;
                    hover = hover < 0 ? 0 : ((hover + step) % n + n) % n;
                }
                return None;
            }
            void Draw(Canvas& canvas, Resources& res, const Rect& screen, uint32_t edge) const
            {
                if (!open) return;
                for (int i = 0; i < int(plates.size()); i++)
                {
                    const Rect r = At(i);
                    const bool lit = i == hover && res.GetFrame(plates[size_t(i)].icon, 1);
                    canvas.DrawSprite(plates[size_t(i)].icon, lit ? 1 : 0, r.x, r.y);
                }
                if (hover < 0) return;
                const std::string& label = plates[size_t(hover)].label;
                const Font* font = res.GetFont(0x73);
                const int tw = (font ? font->Measure(label) : int(label.size()) * 7) + 12;
                const int right = x + 2 * W;
                const Rect tip{ right + tw + 2 <= screen.x + screen.w ? right + 2 : x - tw - 2, At(hover).y + 8, tw, 18 };
                uint32_t* px = canvas.Pixels();
                const int cw = canvas.Width(), ch = canvas.Height(), ox = canvas.OriginX(), oy = canvas.OriginY();
                for (int yy = tip.y; yy < tip.y + tip.h; yy++)
                    for (int xx = tip.x; xx < tip.x + tip.w; xx++)
                    {
                        const int sx = ox + xx, sy = oy + yy;
                        if (sx < 0 || sy < 0 || sx >= cw || sy >= ch) continue;
                        const bool rim = xx == tip.x || yy == tip.y || xx == tip.x + tip.w - 1 || yy == tip.y + tip.h - 1;
                        px[size_t(sy) * size_t(cw) + size_t(sx)] = rim ? edge : 0xFF202329u;
                    }
                canvas.DrawString(0x73, label, tip, TextCentreX | TextCentreY);
            }
        };
        void SideFrame(Canvas& canvas, const Rect& r, bool human, int t = 2)
        {
            uint32_t* px = canvas.Pixels();
            const int cw = canvas.Width(), ch = canvas.Height(), ox = canvas.OriginX(), oy = canvas.OriginY();
            const uint32_t c = SideEdge(human);
            for (int y = r.y; y < r.y + r.h; y++)
                for (int x = r.x; x < r.x + r.w; x++)
                {
                    if (x >= r.x + t && x < r.x + r.w - t && y >= r.y + t && y < r.y + r.h - t) continue;
                    const int sx = ox + x, sy = oy + y;
                    if (sx >= 0 && sy >= 0 && sx < cw && sy < ch) px[size_t(sy) * size_t(cw) + size_t(sx)] = c;
                }
        }

        // the earth drawn: each sector its own colour (the seed's), borders dark, the sea deep blue, homes marked
        class EarthMenu : public Menu
        {
        public:
            using Menu::Menu;
            static constexpr int ShiftBy = 145;                 // the menu moved this far right; the earth on the left
            static constexpr Rect Place{ 6, 36, 280, 380 };     // the earth's place (at 640 x 480)
            // (round 503, V034-PLAN.md 2.9: the drawing's [Editor] "Mirror layout" and "Flip layout" here too) mirrored,
            // the menu on the left and the earth on the right; flipped, the earth's line of text above it
            bool mirrorLayout = false, flipLayout = false;
            // (round 506, [Editor] "Full window") Screen::room larger than 640 x 480: the menu at the room's side and the
            // earth taking the rest, as tall as the room leaves (640 x 480: as before)
            int Shift() const { const Rect& R = room; return mirrorLayout ? R.x + ShiftBy - 290 : R.x + R.w - 640 + ShiftBy; }
            int RowShift() const override { return Shift(); }
            Rect Area() const
            {
                const Rect& R = room;
                const int w = R.w - (640 - Place.w), h = R.h - (480 - Place.h);
                return Rect{ mirrorLayout ? R.x + R.w - Place.x - w : R.x + Place.x, R.y + (flipLayout ? Place.y + 60 : Place.y), w, h };
            }
            int TextTop(const Rect& r) const { return flipLayout ? r.y - 60 : r.y + r.h + 6; }
            int GroundTop(const Rect& r) const { return flipLayout ? r.y - 64 : r.y - 4; }
            std::string status;
            const std::shared_ptr<const warmap::Geography>* shown = nullptr;
            const bool* busy = nullptr;
            bool warn = false;          // (round 376) the status a note past the original's limits: drawn red
            int theme = 0;              // (round 498) [Editor] "Theme": 1 the side's look (the backdrop darkened, a frame)
            bool humanLook = true;
            std::string making;
            // (round 567, V034-PLAN.md 5.9) the shown earth's sectors whose battle map is far from their size, counted once
            // an earth (warmap::FarFromScale), said after the status
            std::string scaleNote;
            mutable const warmap::Geography* scaledOf = nullptr;
            mutable int farOff = 0;
            mutable const warmap::Geography* drawn = nullptr;
            mutable std::vector<uint32_t> picture;
            mutable int pw = 0, ph = 0, drawnW = 0, drawnH = 0;
            mutable double pscale = 1;
            int view = 0;               // (round 457) 0 flat colours, 1 shaded by the relief (as the drawing's View), 2 (round 495) the war map's own look
            // (round 495, V034-PLAN.md 2.3 / 2.8) the war map's own picture of the earth shown, painted on the main thread
            // (FrontEnd::PaintEarthIfShown) once the earth's made; until then the flat colours
            const std::vector<uint32_t>* painted = nullptr;
            const warmap::Geography* const* paintedOf = nullptr;
            mutable bool drawnWar = false;
            bool WarReady(const warmap::Geography* g) const
            {
                return view == 2 && g && painted && paintedOf && *paintedOf == g && painted->size() == size_t(g->width) * size_t(g->height);
            }
            // the earth's picture on screen (the menu's 640 x 480), for the zoom into the drawing
            Rect PictureRect() const { const Rect a = Area(); return Rect{ a.x + (a.w - pw) / 2, a.y + (a.h - ph) / 2, pw, ph }; }

            void Draw(Canvas& canvas) const override
            {
                const int ox = canvas.OriginX(), oy = canvas.OriginY();
                canvas.SetOrigin(ox + Shift(), oy);
                Menu::Draw(canvas);
                canvas.SetOrigin(ox, oy);
                if (!shown) return;
                const Rect r = Area();
                // (round 498) themed: the side's backdrop darkened under the earth, in the side's frame; the text's
                // ground kept before the text so the warning's red finds the text by what changed
                std::vector<uint32_t> ground;
                if (theme)
                {
                    DarkenRect(canvas, Rect{ r.x - 4, GroundTop(r), r.w + 8, r.h + 68 }, 40);
                    SideFrame(canvas, Rect{ r.x - 6, GroundTop(r) - 2, r.w + 12, r.h + 72 }, humanLook);
                }
                else
                {
                    // a dark ground for the earth and its line of text
                    uint32_t* px = canvas.Pixels();
                    const int W = canvas.Width(), H = canvas.Height();
                    for (int y = canvas.OriginY() + GroundTop(r); y < canvas.OriginY() + GroundTop(r) + r.h + 68; y++)
                        for (int x = canvas.OriginX() + r.x - 4; x < canvas.OriginX() + r.x + r.w + 4; x++)
                            if (x >= 0 && y >= 0 && x < W && y < H) px[size_t(y) * size_t(W) + size_t(x)] = 0xFF06080Cu;
                }
                if (!status.empty() || (busy && *busy))
                    {
                        if (theme && warn)
                        {
                            const uint32_t* px = canvas.Pixels();
                            const int W = canvas.Width(), H = canvas.Height();
                            for (int y = canvas.OriginY() + TextTop(r); y < canvas.OriginY() + TextTop(r) + 54; y++)
                                for (int x = canvas.OriginX() + r.x; x < canvas.OriginX() + r.x + r.w; x++)
                                    ground.push_back(x < 0 || y < 0 || x >= W || y >= H ? 0 : px[size_t(y) * size_t(W) + size_t(x)]);
                        }
                        std::string line = busy && *busy ? making : status;
                        if (!(busy && *busy) && shown && *shown && (*shown)->generated && !scaleNote.empty())
                        {
                            if (scaledOf != shown->get()) { scaledOf = shown->get(); farOff = int(warmap::FarFromScale(**shown).size()); }
                            if (farOff > 0) line += " " + enginetext::FillText(scaleNote, std::to_string(farOff));
                        }
                        const Font* font = res.GetFont(0x73);
                        canvas.DrawString(0x73, font ? WrapText(*font, line, r.w) : line, Rect{ r.x, TextTop(r), r.w, 54 }, TextCentreX, 15);
                        if (warn && !(busy && *busy))
                        {
                            // red: the text's pixels (anything but the dark ground) kept to their brightness in red
                            uint32_t* px = canvas.Pixels();
                            const int W = canvas.Width(), H = canvas.Height();
                            size_t at = 0;
                            for (int y = canvas.OriginY() + TextTop(r); y < canvas.OriginY() + TextTop(r) + 54; y++)
                                for (int x = canvas.OriginX() + r.x; x < canvas.OriginX() + r.x + r.w; x++, at++)
                                {
                                    if (x < 0 || y < 0 || x >= W || y >= H) continue;
                                    uint32_t& c = px[size_t(y) * size_t(W) + size_t(x)];
                                    if (theme ? (at < ground.size() && c == ground[at]) : c == 0xFF06080Cu) continue;
                                    const uint32_t v = std::max({ (c >> 16) & 0xFF, (c >> 8) & 0xFF, c & 0xFF });
                                    c = 0xFF000000u | (v << 16) | ((v / 5) << 8) | (v / 5);
                                }
                        }
                    }
                const warmap::Geography* g = shown->get();
                if (g && (g != drawn || (WarReady(g) && !drawnWar) || r.w != drawnW || r.h != drawnH))
                {
                    drawnW = r.w;
                    drawnH = r.h;       // (round 506: made again when the room changes)
                    drawnWar = WarReady(g);
                    // fitted to the space, its shape kept
                    const double scale = std::max(double(g->width) / (r.w - 8), double(g->height) / (r.h - 8));
                    pscale = scale;
                    pw = std::max(1, int(g->width / scale));
                    ph = std::max(1, int(g->height / scale));
                    picture.assign(size_t(pw) * size_t(ph), 0);
                    // (round 452, the owner: "the menu preview should show some thicker lines ... where it is scaled
                    // down they sometimes fade or blend together") each preview pixel's sector first (0 the sea, -1 a
                    // border line of the original's), then a dark line wherever it differs from the pixel beside it,
                    // so borders and coasts stay two or three pixels thick however far the earth is scaled down; the
                    // sectors in the drawing's colours (DrawnColour), so a sector is the same colour in both
                    std::vector<int> lab(picture.size());
                    for (int y = 0; y < ph; y++)
                        for (int x = 0; x < pw; x++)
                        {
                            const int sx = std::min(g->width - 1, int((x + 0.5) * scale)), sy = std::min(g->height - 1, int((y + 0.5) * scale));
                            const size_t i = size_t(sy) * size_t(g->width) + size_t(sx);
                            const int v = g->sectorMap[i], l = g->labels[i];
                            lab[size_t(y) * size_t(pw) + size_t(x)] = v == 0 ? 0 : l > 0 && l <= warmap::SectorCapacity ? l : -1;
                        }
                    for (int y = 0; y < ph; y++)
                        for (int x = 0; x < pw; x++)
                        {
                            const int l = lab[size_t(y) * size_t(pw) + size_t(x)];
                            bool edge = l < 0;
                            const int nx[3] = { x + 1, x - 1, x }, ny[3] = { y, y, y + 1 };
                            for (int k = 0; k < 3 && !edge; k++)
                                if (nx[k] >= 0 && nx[k] < pw && ny[k] < ph && lab[size_t(ny[k]) * size_t(pw) + size_t(nx[k])] != l) edge = true;
                            if (y > 0 && !edge && lab[size_t(y - 1) * size_t(pw) + size_t(x)] != l) edge = true;
                            uint32_t c = edge ? 0xFF080808u : warmap::DrawnColour(l);
                            if (drawnWar && !edge)
                                c = (*painted)[size_t(std::min(g->height - 1, int((y + 0.5) * scale))) * size_t(g->width) + size_t(std::min(g->width - 1, int((x + 0.5) * scale)))];
                            if (view == 1 && !edge)
                                c = draw::Shade(c, g->relief, g->width, g->height, std::min(g->width - 1, int((x + 0.5) * scale)),
                                                std::min(g->height - 1, int((y + 0.5) * scale)), l != 0);
                            if (!edge && l && (l == g->humanHome || l == g->martianHome) && ((x + y) & 3) == 0) c = l == g->humanHome ? 0xFF3060FFu : 0xFFFF3030u;
                            picture[size_t(y) * size_t(pw) + size_t(x)] = c;
                        }
                    drawn = g;
                }
                if (!drawn || picture.empty()) return;
                uint32_t* px = canvas.Pixels();
                const int W = canvas.Width(), H = canvas.Height();
                const int left = canvas.OriginX() + r.x + (r.w - pw) / 2, top = canvas.OriginY() + r.y + (r.h - ph) / 2;
                for (int y = 0; y < ph; y++)
                    for (int x = 0; x < pw; x++)
                    {
                        const int sx = left + x, sy = top + y;
                        if (sx >= 0 && sy >= 0 && sx < W && sy < H) px[size_t(sy) * size_t(W) + size_t(sx)] = picture[size_t(y) * size_t(pw) + size_t(x)];
                    }
            }

            int Row() const { return selected; }
            void FocusRow(int row) { if (row >= 0) Focus(size_t(row)); }
            // the row under the mouse (or with the focus), stepped by the wheel or the arrows
            std::optional<Command> Step(int steps) const
            {
                if (selected < 0 || size_t(selected) >= buttons.size()) return std::nullopt;
                const Command& c = buttons[size_t(selected)].command;
                if (c.id != CmdEarthStep) return std::nullopt;
                return Command{ CmdEarthStep, c.param + (steps < 0 ? 100 : 0) };
            }

            std::optional<Command> OnMouseButton(int x, int y, bool down) override
            {
                // (round 374) a click on the earth: a sector picked, or where the picked one's middle goes
                const Rect r = Area();
                const int left = r.x + (r.w - pw) / 2, top = r.y + (r.h - ph) / 2;
                if (down && drawn && x >= left && y >= top && x < left + pw && y < top + ph)
                {
                    // (round 380, the owner) a double click opens the war map editor on it (the menu is made again
                    // after each click, so the last click is kept here)
                    static uint64_t lastTicks = 0;
                    static int lastX = -100, lastY = -100;
                    const uint64_t now = SDL_GetTicks();
                    const bool twice = now - lastTicks < 450 && std::abs(x - lastX) + std::abs(y - lastY) < 6;
                    lastTicks = twice ? 0 : now;
                    lastX = x; lastY = y;
                    if (twice) return Command{ CmdEarthDraw, 0 };     // (round 451: the drawing)
                    const int mx = std::clamp(int((x - left + 0.5) * pscale), 0, 4095), my = std::clamp(int((y - top + 0.5) * pscale), 0, 4095);
                    return Command{ CmdEarthPick, mx * 8192 + my };
                }
                return Menu::OnMouseButton(x - Shift(), y, down);
            }
            void OnMouseMove(int x, int y) override { Menu::OnMouseMove(x - Shift(), y); }
            int CursorAt(int x, int y) const override { return Menu::CursorAt(x - Shift(), y); }
            int TipOwner(int x, int y) const override { return Menu::TipOwner(x - Shift(), y); }

            std::optional<Command> OnKey(int key) override
            {
                if (key == SDLK_LEFT) return Step(-1);
                if (key == SDLK_RIGHT) return Step(1);
                if (key == SDLK_BACKSPACE) return Command{ CmdEarthUndoMove, 0 };   // (round 374: the last move undone)
                if (key == SDLK_E) return Command{ 0x9028, 0 };                     // (round 374: E, the save editor)
                if (key == SDLK_V) return Command{ CmdEarthReset, 4 };              // (round 457: the preview flat or shaded)
                // (round 393, TASKLIST A2) the war map editor's R and N here too: the hand edits reset, a new seed
                if (key == SDLK_R) return Command{ CmdEarthReset, 0 };
                if (key == SDLK_N) return Command{ CmdEarthReset, 1 };
                return Menu::OnKey(key);
            }
        };

        // (round 379, docs/MULTIVERSE.md "The war map editor") the earth as the war map shows it, filling the screen:
        // drag a sector (press on it, let go where its middle goes), A adds a sector at the mouse, Delete cuts the
        // one under it, + and - make the canvas larger or smaller, H shows the other side's look, Backspace steps
        // back through every change, Escape goes back to the earth editor. The earth is made again on its own
        // thread after each change, the last one shown meanwhile.
        class EarthMapScreen : public Screen
        {
        public:
            // (round 503, the drawing's [Editor] "Flip layout" here too) flipped: the line of help at the top, the earth
            // under it (mirrored changes nothing: the earth fills the width)
            Rect Area{ 0, 0, 640, 440 };
            bool flipLayout = false;
            void SetFlip(bool on) { flipLayout = on; Area = on ? Rect{ 0, 42, 640, 435 } : Rect{ 0, 0, 640, 440 }; }
            const std::shared_ptr<const warmap::Geography>* shown = nullptr;
            const std::vector<uint32_t>* painted = nullptr;
            const warmap::Geography* const* paintedOf = nullptr;
            const bool* busy = nullptr;
            const std::string* status = nullptr;
            std::string help, making;
            int dragPoint = -1, dragFromX = 0, dragFromY = 0;
            int borderA = -1, borderB = -1, borderX = 0, borderY = 0;     // (round 388) a border pressed: its two sectors' points
            int mouseX = -1, mouseY = -1;
            int theme = 0;              // (round 498) [Editor] "Theme", T: the side's look
            bool humanLook = true;
            std::function<void(int)> themeChosen;
            // (round 500, V034-PLAN.md 2.4) the right-click tool menu, as the drawing's (Shift + a right click, or the
            // Menu key): its plates act where it was opened (Add, Cut and Merge on the sector there)
            enum Tool { TUndo, TAdd, TCut, TMerge, TLarger, TNewSeed, TSide, TReset, TBack };
            PlateMenu tools;
            std::array<std::string, 10> toolLabels;     // Cancel, then the tools in Tool's order
            int toolEX = -1, toolEY = -1;
            void OpenTools(int x, int y)
            {
                static constexpr int Icons[] = { 0x1C, 0x350, 0x20, 0x22, 0x353, 0x352, 0x29, 0x2E, 0x2D, 0x2C };
                tools.plates.clear();
                for (int i = 0; i < 10; i++) tools.plates.push_back({ i - 1, Icons[i], toolLabels[size_t(i)] });
                int ex, ey;
                if (ToEarth(x, y, ex, ey)) { toolEX = ex; toolEY = ey; } else toolEX = toolEY = -1;
                tools.Open(x, y, Rect{ 0, 0, 640, 480 });
            }
            std::optional<Command> UseTool(int t)
            {
                const bool at = toolEX >= 0 && shown && shown->get();
                const int sct = at ? SectorAt(toolEX, toolEY) : 0;
                const bool onSector = sct > 0 && sct <= warmap::SectorCapacity;
                switch (t)
                {
                case TUndo: return Command{ CmdEarthUndoMove, 0 };
                case TAdd: if (at) return Command{ CmdEarthAdd, (std::min(toolEX, 4095) << 12) | std::min(toolEY, 4095) }; break;
                case TCut: if (onSector) return Command{ CmdEarthCut, shown->get()->pointOf[size_t(sct)] }; break;
                case TMerge: if (onSector) return Command{ CmdEarthMerge, shown->get()->pointOf[size_t(sct)] }; break;
                case TLarger: return Command{ CmdEarthSize, 1 };
                case TNewSeed: return Command{ CmdEarthReset, 1 };
                case TSide: return Command{ CmdEarthSide, 0 };
                case TReset: return Command{ CmdEarthReset, 0 };
                case TBack: return Command{ CmdEarthEditor, 0 };
                default: break;
                }
                return std::nullopt;
            }

            EarthMapScreen(Resources& res, int background, int group) : Screen(CmdEarthMap, res, background, group) {}

            // the earth's pixel under a point on screen, or false
            bool ToEarth(int x, int y, int& ex, int& ey) const
            {
                const warmap::Geography* g = shown ? shown->get() : nullptr;
                if (!g) return false;
                const double scale = std::max(double(g->width) / Area.w, double(g->height) / Area.h);
                const int pw = int(g->width / scale), ph = int(g->height / scale);
                const int left = Area.x + (Area.w - pw) / 2, top = Area.y + (Area.h - ph) / 2;
                if (x < left || y < top || x >= left + pw || y >= top + ph) return false;
                ex = std::clamp(int((x - left + 0.5) * scale), 0, g->width - 1);
                ey = std::clamp(int((y - top + 0.5) * scale), 0, g->height - 1);
                return true;
            }
            bool ToScreen(int ex, int ey, int& x, int& y) const
            {
                const warmap::Geography* g = shown ? shown->get() : nullptr;
                if (!g) return false;
                const double scale = std::max(double(g->width) / Area.w, double(g->height) / Area.h);
                const int pw = int(g->width / scale), ph = int(g->height / scale);
                x = Area.x + (Area.w - pw) / 2 + int(ex / scale);
                y = Area.y + (Area.h - ph) / 2 + int(ey / scale);
                return true;
            }
            int SectorAt(int ex, int ey) const
            {
                const warmap::Geography* g = shown->get();
                return g->labels[size_t(ey) * size_t(g->width) + size_t(ex)];
            }

            void Draw(Canvas& canvas) const override
            {
                const int ox = canvas.OriginX(), oy = canvas.OriginY(), W = canvas.Width(), H = canvas.Height();
                uint32_t* px = canvas.Pixels();
                if (theme)      // (round 498) the side's backdrop darkened, the foot line's band darker still
                {
                    DarkenRect(canvas, Area, 60);
                    DarkenRect(canvas, Rect{ 0, flipLayout ? 0 : 440, 640, 40 }, 30);
                }
                else
                    for (int y = oy; y < oy + 480; y++)
                        for (int x = ox; x < ox + 640; x++)
                            if (x >= 0 && y >= 0 && x < W && y < H) px[size_t(y) * size_t(W) + size_t(x)] = 0xFF06080Cu;
                const warmap::Geography* g = shown ? shown->get() : nullptr;
                if (g)
                {
                    const bool paint = painted && paintedOf && *paintedOf == g && painted->size() == size_t(g->width) * size_t(g->height);
                    for (int y = Area.y; y < Area.y + Area.h; y++)
                        for (int x = Area.x; x < Area.x + Area.w; x++)
                        {
                            int ex, ey;
                            if (!ToEarth(x, y, ex, ey)) continue;
                            const size_t i = size_t(ey) * size_t(g->width) + size_t(ex);
                            uint32_t c;
                            if (paint) c = (*painted)[i];
                            else
                            {
                                const int v = g->sectorMap[i];
                                c = v == 0 ? 0xFF0A1E46u : v > 31 ? 0xFF1A1A1Au : 0xFF5A7040u;
                            }
                            // the sector being dragged shown lighter
                            if (dragPoint >= 0 && g->labels[i] && g->pointOf[g->labels[i]] == dragPoint)
                                c = 0xFF000000u | (((c >> 16 & 0xFF) + 255) / 2) << 16 | (((c >> 8 & 0xFF) + 255) / 2) << 8 | ((c & 0xFF) + 255) / 2;
                            const int sx = ox + x, sy = oy + y;
                            if (sx >= 0 && sy >= 0 && sx < W && sy < H) px[size_t(sy) * size_t(W) + size_t(sx)] = c;
                        }
                    // each sector's middle, a dot; where the dragged one goes, a cross
                    auto dot = [&](int x, int y, uint32_t c, int r) {
                        for (int dy = -r; dy <= r; dy++)
                            for (int dx = -r; dx <= r; dx++)
                            {
                                const int sx = ox + x + dx, sy = oy + y + dy;
                                if (sx >= 0 && sy >= 0 && sx < W && sy < H) px[size_t(sy) * size_t(W) + size_t(sx)] = c;
                            }
                    };
                    for (int s = 1; s <= g->count; s++)
                    {
                        int x, y;
                        if (ToScreen(g->info[size_t(s - 1)].ax, g->info[size_t(s - 1)].ay, x, y))
                            dot(x, y, s == g->humanHome ? 0xFF3060FFu : s == g->martianHome ? 0xFFFF3030u : 0xFFF0E0A0u, 1);
                    }
                    if (dragPoint >= 0 && mouseX >= 0)
                        for (int k = -5; k <= 5; k++) { dot(mouseX + k, mouseY, 0xFFFFFFFFu, 0); dot(mouseX, mouseY + k, 0xFFFFFFFFu, 0); }
                    if (theme)  // the earth in the side's frame
                    {
                        const double scale = std::max(double(g->width) / Area.w, double(g->height) / Area.h);
                        const int pw = int(g->width / scale), ph = int(g->height / scale);
                        SideFrame(canvas, Rect{ Area.x + (Area.w - pw) / 2 - 2, Area.y + (Area.h - ph) / 2 - 2, pw + 4, ph + 4 }, humanLook);
                    }
                }
                const std::string line = busy && *busy ? making : status && !status->empty() ? *status : help;
                const Font* font = res.GetFont(0x73);
                canvas.DrawString(0x73, font ? WrapText(*font, line, 620) : line, Rect{ 10, flipLayout ? 2 : 442, 620, 38 }, TextCentreX, 15);
                tools.Draw(canvas, res, Rect{ 0, 0, 640, 480 }, theme ? SideEdge(humanLook) : 0xFF8090B0u);     // (round 500)
            }

            void OnMouseMove(int x, int y) override { mouseX = x; mouseY = y; if (tools.open) tools.hover = tools.Hit(x, y); }

            // (round 500) Shift + a right click: the tool menu; a right click while it's open shuts it
            std::optional<Command> OnRightButton(int x, int y, bool down) override
            {
                if (tools.open) { if (down) tools.Shut(); return std::nullopt; }
                if (!down && (SDL_GetModState() & SDL_KMOD_SHIFT)) OpenTools(x, y);
                return std::nullopt;
            }

            std::optional<Command> OnMouseButton(int x, int y, bool down) override
            {
                mouseX = x; mouseY = y;
                if (tools.open) { if (down) return UseTool(tools.Click(x, y)); return std::nullopt; }     // (round 500)
                int ex, ey;
                if (down)
                {
                    if (!ToEarth(x, y, ex, ey)) return std::nullopt;
                    const warmap::Geography* g = shown->get();
                    // (round 388) on a border line: the two sectors either side, the border to be dragged
                    // (a press within about a screen pixel of a border line counts as on it)
                    const double scale = std::max(double(g->width) / Area.w, double(g->height) / Area.h);
                    const int reach = std::max(2, int(scale));
                    bool onBorder = false;
                    for (int dy = -reach; dy <= reach && !onBorder; dy++)
                        for (int dx = -reach; dx <= reach && !onBorder; dx++)
                        {
                            const int xx = std::clamp(ex + dx, 0, g->width - 1), yy = std::clamp(ey + dy, 0, g->height - 1);
                            onBorder = g->sectorMap[size_t(yy) * size_t(g->width) + size_t(xx)] > 31;
                        }
                    if (onBorder)
                    {
                        int a = 0, b = 0;
                        if (BorderPoints(ex, ey, a, b)) { borderA = a; borderB = b; borderX = ex; borderY = ey; return std::nullopt; }
                    }
                    const int s = SectorAt(ex, ey);
                    if (s > 0 && s <= warmap::SectorCapacity) { dragPoint = shown->get()->pointOf[size_t(s)]; dragFromX = x; dragFromY = y; }
                    return std::nullopt;
                }
                if (borderA >= 0)
                {
                    // the drag along the line from A's middle to B's: towards B, A grows into it; back, B into A
                    const int a = borderA, b = borderB;
                    borderA = borderB = -1;
                    const warmap::Geography* g = shown->get();
                    if (!ToEarth(x, y, ex, ey) || size_t(std::max(a, b)) >= g->points.size()) return std::nullopt;
                    const auto [ax, ay] = g->points[size_t(a)];
                    const auto [bx, by] = g->points[size_t(b)];
                    const double lx = bx - ax, ly = by - ay, len = std::max(1.0, std::sqrt(lx * lx + ly * ly));
                    const double along = ((ex - borderX) * lx + (ey - borderY) * ly) / len;
                    const int amount = std::clamp(int(along / (len / 2) * 100), -100, 100);
                    if (amount == 0) return std::nullopt;
                    return Command{ CmdEarthBorder, (a << 16) | (b << 8) | (amount + 128) };
                }
                const int point = dragPoint;
                dragPoint = -1;
                if (point < 0 || !ToEarth(x, y, ex, ey)) return std::nullopt;
                if (std::abs(x - dragFromX) + std::abs(y - dragFromY) < 3) return std::nullopt;     // (a click, not a drag)
                return Command{ CmdEarthDrag, (point << 24) | (std::min(ex, 4095) << 12) | std::min(ey, 4095) };
            }

            // (round 388; a helper from round 392) the points of the two sectors either side of the border near an earth
            // pixel, false if it isn't near one
            bool BorderPoints(int ex, int ey, int& pa, int& pb) const
            {
                const warmap::Geography* g = shown->get();
                const double scale = std::max(double(g->width) / Area.w, double(g->height) / Area.h);
                const int reach = std::max(2, int(scale));
                int a = 0, b = 0;
                for (int dy = -reach * 2; dy <= reach * 2 && !b; dy++)
                    for (int dx = -reach * 2; dx <= reach * 2 && !b; dx++)
                    {
                        const int xx = std::clamp(ex + dx, 0, g->width - 1), yy = std::clamp(ey + dy, 0, g->height - 1);
                        const size_t i = size_t(yy) * size_t(g->width) + size_t(xx);
                        if (g->sectorMap[i] > 31) continue;
                        const int l = g->labels[i];
                        if (l <= 0 || l > warmap::SectorCapacity) continue;
                        if (!a) a = l; else if (l != a) b = l;
                    }
                if (!a || !b) return false;
                pa = g->pointOf[size_t(a)];
                pb = g->pointOf[size_t(b)];
                return true;
            }

            std::optional<Command> OnKey(int key) override
            {
                if (tools.open) return UseTool(tools.Key(key));     // (round 500)
                if (key == SDLK_APPLICATION) { OpenTools(mouseX >= 0 ? mouseX : 270, mouseY >= 0 ? mouseY : 200); return std::nullopt; }
                int ex, ey;
                const bool at = mouseX >= 0 && ToEarth(mouseX, mouseY, ex, ey);
                if (key == SDLK_E && at)                                    // (round 392: the border's roughness, Shift smoother)
                {
                    int a = 0, b = 0;
                    if (BorderPoints(ex, ey, a, b))
                        return Command{ CmdEarthEdge, (a << 16) | (b << 8) | ((SDL_GetModState() & SDL_KMOD_SHIFT) ? 0 : 1) };
                    return std::nullopt;
                }
                if (key == SDLK_T && (at || (SDL_GetModState() & SDL_KMOD_SHIFT)))     // (round 527: the colour brush; Shift the next colour)
                    return Command{ CmdEarthTint, (std::max(0, std::min(ex, 4095)) << 12) | std::max(0, std::min(ey, 4095)) | ((SDL_GetModState() & SDL_KMOD_SHIFT) ? (1 << 24) : 0) };
                if (key == SDLK_W && at)                                    // (round 404: the sea and land brush)
                    return Command{ CmdEarthPaint, (std::min(ex, 4095) << 12) | std::min(ey, 4095) | ((SDL_GetModState() & SDL_KMOD_SHIFT) ? (1 << 24) : 0) };
                if (key == SDLK_F && at)                                    // (round 392: the earth's fractal along the border)
                {
                    int a = 0, b = 0;
                    if (BorderPoints(ex, ey, a, b))
                        return Command{ CmdEarthEdge, (a << 16) | (b << 8) | 2 | ((SDL_GetModState() & SDL_KMOD_SHIFT) ? 4 : 0) };
                    return std::nullopt;
                }
                if (key == SDLK_A && at) return Command{ CmdEarthAdd, (std::min(ex, 4095) << 12) | std::min(ey, 4095) };
                if ((key == SDLK_DELETE || key == SDLK_X) && at)
                {
                    const int s = SectorAt(ex, ey);
                    if (s > 0 && s <= warmap::SectorCapacity) return Command{ CmdEarthCut, shown->get()->pointOf[size_t(s)] };
                    return std::nullopt;
                }
                if (key == SDLK_EQUALS || key == SDLK_KP_PLUS) return Command{ CmdEarthSize, 1 };
                if (key == SDLK_MINUS || key == SDLK_KP_MINUS) return Command{ CmdEarthSize, 0 };
                if (key == SDLK_RIGHTBRACKET) return Command{ CmdEarthSize, 2 };
                if (key == SDLK_LEFTBRACKET) return Command{ CmdEarthSize, 3 };
                if (key == SDLK_H) return Command{ CmdEarthSide, 0 };
                if (key == SDLK_T) { theme = 1 - theme; if (themeChosen) themeChosen(theme); return std::nullopt; }     // (round 498)
                if (key == SDLK_R) return Command{ CmdEarthReset, 0 };
                if (key == SDLK_J) return Command{ CmdEarthReset, 2 };     // (round 383: the jelly drag on and off)
                if (key == SDLK_L) return Command{ CmdEarthReset, 3 };     // (round 383: the pull from the land, a step)
                if (key == SDLK_M && at)                                    // (round 388: merged into its main neighbour)
                {
                    const int sct = SectorAt(ex, ey);
                    if (sct > 0 && sct <= warmap::SectorCapacity) return Command{ CmdEarthMerge, shown->get()->pointOf[size_t(sct)] };
                }
                if (key == SDLK_N) return Command{ CmdEarthReset, 1 };
                if (key == SDLK_BACKSPACE) return Command{ CmdEarthUndoMove, 0 };
                if (key == SDLK_ESCAPE) return Command{ CmdEarthEditor, 0 };
                return std::nullopt;
            }
        };

        // (round 451, the owner: "I can't make heads nor tails of the war map editor ... It should really be a simple
        // drawing program that can display much larger ... focus on the edges as if it was the original untextured
        // colour to sector map and thick basic lines") the war map drawn by hand: the sector map in flat colours, each
        // sector its own, the sea blue, every border and coast a thick dark line, over the whole window. Paint with
        // the left button in the chosen sector's colour (or the sea), fill a region, take a colour with a right click,
        // move the view by dragging with the right button, zoom with the wheel. Nothing is made again while drawing:
        // Make this earth writes the picture (Multiverse\Drawn) and the earth is made from it, its sectors exactly as
        // drawn (warmap::GenerateEarth, drawn=).
        class EarthDrawScreen : public Screen
        {
        public:
            static constexpr int Side = 70;                         // the colours' column (pixels)
            mutable int Bar = 30, Foot = 46;                        // the tool bar's and the status's heights, as laid out
            enum Tool { Brush, Fill, HomeH, HomeM, Place, Border, Add, SplitTool, MergeTool, RemoveTool, LockTool, SmoothTool, RoughenTool, CoastTool, MoveTool, BreakTool };
            // the tools dragged like a brush
            bool Brushy() const { return tool == Brush || tool == Border || tool == SmoothTool || tool == RoughenTool || tool == CoastTool; }
            // (round 455) two pages of tools, the earth's own buttons on both: painting (Add sector to Brush +) and the
            // sector tools (Split to Scripts); More tools swaps them
            // (round 456) Brush - and Brush + became the size slider (BSize) and what it's measured in (BSizeIn)
            enum Button { BAdd, BShape, BBrush, BFill, BNew, BPlace, BBorder, BHomeH, BHomeM, BSize, BSizeIn,
                          BSplit, BMerge, BRemove, BEven, BShake, BLock, BRenumber, BWheel, BRandom, BPoint, BScripts,
                          BSmooth, BRoughen, BCoast, BMirror, BView, BMove, BBreak,
                          BMore, BUndo, BRedo, BWhole, BMake, BReshape, BSeed, BNewSeed, BEditors, BBack, BCount };
            int page = 0;
            bool Shown(int b) const { return b >= BMore || (page == 0 ? b <= BSizeIn : b >= BSplit); }
            // (round 456, V034-PLAN.md 1.6) the brush's size: in the earth's pixels, or the screen's (the same on screen
            // at any zoom); the slider on the bar sets it (1-300, by its share of the slider's width)
            bool screenSize = false, sizeDragging = false;
            int R() const { return screenSize ? std::max(1, int(radius / zoom + 0.5)) : radius; }
            void SizeFrom(int x)
            {
                const Rect& r = buttons[BSize];
                const double t = std::clamp(double(x - r.x) / std::max(1, r.w), 0.0, 1.0);
                radius = std::clamp(int(std::lround(std::exp(t * std::log(300.0)))), 1, 300);
                NameToggles();
            }
            std::string sizeText, sizeInText, sizeMapText, sizeScreenText, viewText, viewFlatText, viewReliefText, mirroredText, smoothHelp, roughenHelp, coastHelp;
            // (round 456, V034-PLAN.md 2.3 / 2.8) how the drawing is shown: 0 flat colours, 1 shaded by the earth's relief
            int viewMode = 0;
            // (round 495) 2: the war map's own look, its picture painted as the game paints it (FrontEnd::PaintedEarth) the
            // first time it's asked for; a pixel the drawing's changed since shows its flat colour until the earth's made
            std::vector<uint32_t> warPicture;
            std::vector<uint8_t> warLabels;
            std::function<std::vector<uint32_t>()> paintWar;
            std::string viewWarText;
            // (round 496, V034-PLAN.md 2.4, [Editor] "Theme") 0 plain (the default): flat greys; 1 the side's own look: the
            // menus' backdrop (the side's picture) showing through darkened panels, the buttons in the side's colours
            int theme = 0;
            bool humanLook = true;
            std::function<void(int)> themeChosen;
            struct Look { uint32_t button, on, make, panel; };
            Look Colours() const
            {
                if (theme == 0) return { 0xFF33373Fu, 0xFF4A5A78u, 0xFF2F5A2Fu, 0xFF1B1D22u };
                return humanLook ? Look{ 0xFF4E3A22u, 0xFF8A6A32u, 0xFF3E5A26u, 0 }      // brass and wood
                                 : Look{ 0xFF4A1E1Au, 0xFF7E3A26u, 0xFF285A3Au, 0 };     // the Martians' red and green
            }
            bool WarView()
            {
                if (warPicture.empty() && paintWar) { warPicture = paintWar(); paintWar = nullptr; }
                return warPicture.size() == labels.size() && warLabels.size() == labels.size();
            }
            std::function<void(int)> viewChosen;     // (round 457) the View kept as the general setting ([Editor] Earth view)
            // (round 457, [Editor] "Zoom into the drawing") the preview's place it grows from, in the menu's 640 x 480,
            // and when it began (0: no zoom)
            Rect zoomFrom{};
            uint64_t zoomStart = 0;
            int zoomMs = 0;
            std::vector<uint8_t> relief;            // the earth's heights (0-255), as made; empty for the original's
            int roughSeed = 0;
            // (round 455) the drawing itself, its tools in warmap/Drawing.h (the same ones a drawing script and the
            // command line call); the names below are the picture's own
            draw::Picture pic;
            int& W = pic.w;
            int& H = pic.h;
            std::vector<uint8_t>& labels = pic.labels;
            // (round 453) each side's home sector (as drawn; 0 none), changed with the home tools and undone with the
            // drawing's strokes: an undo entry past HomeSlot is a home's (HomeSlot + 0 the Humans', + 1 the Martians')
            static constexpr uint32_t HomeSlot = 0xFFFFFFF0u;
            std::array<uint8_t, 2>& homes = pic.homes;
            bool homesTouched = false, painted = false, seedBack = false;
            std::string homeSetText[2], newSeedText;
            // (round 454, the owner: "draw a new sector rather than an existing sector by default") each brush stroke
            // or fill a new sector (the first number not drawn) until a colour is picked; New sector turns it back on
            bool autoNew = true;
            int borderColour = 0;                   // the border brush's sector: the one its stroke started in
            std::string placedText, fullText, mostText, borderSeaText, toolHelp, addedText, landOnlyText, addHelp, placeHelp, borderHelp, shapeText;
            // (round 454, the owner: "drop new sectors in similar size to the others and have them bounce around a
            // little like jelly, still attached, but one piece maintaining volume"; "try to maintain shape too ... a
            // tool slider 0 - 1") Add sector, the default tool: a new sector of the mean size dropped in where clicked,
            // then every sector's place found again frame by frame (a weighted Voronoi over the land: each sector a
            // seed on a spring towards its middle, so they overshoot and wobble; each seed's weight pushed until its
            // area is its share, so each keeps its size; with Keep shape, a pull towards the pixels it had), drawn as
            // it goes, and kept as one undoable stroke at the end. The coasts and the sea never move.
            draw::Jelly jelly;
            int jellyKind = 0;                          // what the jelly is doing: Add, RemoveTool, BEven + 100, BShake + 100, BWheel + 100 (grow)
            int shapeStep = 2;                          // Keep shape: 0, 25, 50, 75, 100%
            // (round 455, the owner: "cycle mouse wheel to add new sectors ... another toggle to randomly add them or add
            // them all from a point, either selected or hovered") the wheel: 0 zooms, 1 adds (up) and takes out (down)
            // sectors, 2 grows and shrinks; Random and Point say where; what's wheeled while the jelly runs waits its turn
            int wheelMode = 0;
            // (round 566) Break up's count of parts (2-4) and its texts
            int breakParts = 2;
            std::string breakName, breakText, breakHelp;
            bool randomPoint = false, selectedPoint = false;
            struct Pending { int what = 0, x = -1, y = -1, sector = 0; bool atMouse = false; };     // what: +1 add, -1 take out, +2 grow, -2 shrink
            std::deque<Pending> pending;
            uint32_t randomState = 0x9E3779B9u;
            std::string wheelText, randomText, pointText, onText, offText, moreText, lessText;
            std::array<std::string, 3> wheelNames;
            std::array<std::string, 2> pointNames;
            std::string movedText, moveHelp, splitText, mergedText, removedText, evenText, shakenText, lockedText, unlockedText, renumberedText, lockedNoText,
                        splitHelp, mergeHelp, removeHelp, lockHelp, wheelHelp, scriptRunText, scriptBadText, noScriptsText, scriptsHeading;
            int mergeFrom = 0;
            int moveFrom = 0, moveX = 0, moveY = 0;     // (round 484) the sector being moved, and where it was picked up
            // (round 455) the drawing scripts found (Multiverse\Scripts, the game's and each mod's): a list over the map
            struct Script { std::string name, text; };
            std::vector<Script> scripts;
            bool scriptsOpen = false;
            mutable std::vector<Rect> scriptRows;

            // (round 492, V034-PLAN.md 1.10, the owner: "if you try to draw twice at 30 sectors it can warn and then make
            // a larger map than the original could handle") the first time all 30 are drawn it says so and lets the
            // next try go past them, up to the engine's 50; at 50 it says that's the most
            void SayFull()
            {
                if (pic.most < draw::MostSectors) { pic.most = draw::MostSectors; note = fullText; }
                else note = mostText;
            }
            void Refused(int why)
            {
                note = why == draw::Jelly::NotLand ? landOnlyText : why == draw::Jelly::Full ? (SayFull(), note) : why == draw::Jelly::Locked ? lockedNoText : note;
            }
            void StartJelly(int cx, int cy)
            {
                jelly.keep = shapeStep * 0.25;
                jelly.frames = pending.empty() ? 70 : 35;
                const int why = jelly.StartAdd(pic, cx, cy);
                if (why) { Refused(why); return; }
                jellyKind = Add;
                colour = jelly.Added();
                note.clear();
            }
            void StartJellyOf(int kind, int sector, double by = 1)
            {
                jelly.keep = kind == BShake + 100 ? 0 : shapeStep * 0.25;
                jelly.frames = pending.empty() ? 70 : 35;
                const int why = kind == RemoveTool ? jelly.StartRemove(pic, sector) : kind == BEven + 100 ? jelly.StartEven(pic)
                              : kind == BShake + 100 ? jelly.StartShake(pic, draw::NextRandom(randomState)) : jelly.StartGrow(pic, sector, by);
                if (why) { Refused(why); return; }
                jellyKind = kind;
                note.clear();
            }
            // where a wheeled sector goes or which it is: anywhere at random, the selected sector's middle, the mouse
            void Resolve(Pending& op)
            {
                const bool adding = op.what == 1;
                if (op.atMouse) { if (op.x >= 0 && op.y >= 0 && op.x < W && op.y < H) op.sector = At(op.x, op.y); return; }
                if (randomPoint)
                {
                    if (adding) { draw::RandomLand(pic, randomState, op.x, op.y); return; }
                    std::vector<int> there;
                    const auto mid = draw::Middles(pic);
                    for (int l = 1; l <= draw::MostSectors; l++) if (mid[size_t(l)].area > 0 && !pic.locked[size_t(l)]) there.push_back(l);
                    if (!there.empty()) op.sector = there[draw::NextRandom(randomState) % uint32_t(there.size())];
                    return;
                }
                if (selectedPoint && colour > 0)
                {
                    const auto mid = draw::Middles(pic);
                    if (mid[size_t(colour)].area > 0) { op.x = int(mid[size_t(colour)].x); op.y = int(mid[size_t(colour)].y); }
                }
                if (op.x >= 0 && op.y >= 0 && op.x < W && op.y < H && !adding) op.sector = At(op.x, op.y);
            }
            void Update() override
            {
                if (!jelly.Running())
                {
                    if (pending.empty()) return;
                    Pending op = pending.front();
                    pending.pop_front();
                    Resolve(op);
                    if (op.what == 1) { if (op.x >= 0) StartJelly(op.x, op.y); }
                    else if (op.sector > 0) StartJellyOf(op.what == -1 ? RemoveTool : BWheel + 100, op.sector, op.what == 2 ? 1.25 : op.what == -2 ? 0.8 : 1);
                    if (!jelly.Running()) pending.clear();      // (refused: the rest would be too)
                    return;
                }
                const bool done = jelly.Step(pic, stroke);
                version++;
                if (!done) return;
                const int kind = jellyKind;
                EndStroke();
                note = kind == Add ? enginetext::FillText(addedText, std::to_string(jelly.Added()))
                     : kind == RemoveTool ? enginetext::FillText(removedText, std::to_string(jelly.Sector()))
                     : kind == BEven + 100 ? evenText : kind == BShake + 100 ? shakenText : note;
            }
            void Wheel(int steps)
            {
                // (round 464, the owner: "have the draw mode accept mouse wheel to increase the overall size or volume of
                // a sector") Ctrl + the wheel grows (up) or shrinks (down) the sector under the mouse, whatever the
                // wheel's mode
                const bool ctrl = (SDL_GetModState() & SDL_KMOD_CTRL) != 0;
                // (round 566) with Break up chosen, the wheel sets its count (2-4)
                if (tool == BreakTool && !ctrl && steps != 0) { breakParts = std::clamp(breakParts + (steps > 0 ? 1 : -1), 2, 4); NameToggles(); return; }
                if ((wheelMode == 0 && !ctrl) || steps == 0) { Zoom(steps > 0 ? 1 : -1, mouseX, mouseY); return; }
                Pending op;
                op.what = (wheelMode == 1 && !ctrl ? 1 : 2) * (steps > 0 ? 1 : -1);
                op.atMouse = ctrl;
                int ex, ey;
                if (mouseX >= 0 && ToEarth(mouseX, mouseY, ex, ey)) { op.x = ex; op.y = ey; }
                else if (ctrl || (!randomPoint && !selectedPoint)) return;
                if (pending.size() < 12) pending.push_back(op);
            }
            void RunScript(size_t which)
            {
                scriptsOpen = false;
                if (which >= scripts.size()) return;
                const auto r = draw::RunScript(pic, scripts[which].text, draw::NextRandom(randomState));
                stroke.insert(stroke.end(), r.stroke.begin(), r.stroke.end());
                EndStroke();
                note = r.bad.empty() ? enginetext::FillText(enginetext::FillText(scriptRunText, scripts[which].name), std::to_string(r.run))
                                     : enginetext::FillText(enginetext::FillText(scriptBadText, scripts[which].name), std::to_string(r.bad.front()));
            }
            void PressSector(int ex, int ey)
            {
                const int v = At(ex, ey);
                if (tool == LockTool)
                {
                    if (!v) return;
                    pic.locked[size_t(v)] = !pic.locked[size_t(v)];
                    note = enginetext::FillText(pic.locked[size_t(v)] ? lockedText : unlockedText, std::to_string(v));
                    version++;
                    return;
                }
                if (!v) { note = landOnlyText; return; }
                if (pic.locked[size_t(v)]) { note = enginetext::FillText(lockedNoText, std::to_string(v)); return; }
                if (tool == BreakTool)
                {
                    // (round 566, V034-PLAN.md 5.8) broken into parts inside its own borders
                    const int made = draw::BreakUp(pic, stroke, v, breakParts);
                    if (!made) { SayFull(); return; }
                    EndStroke();
                    note = enginetext::FillText(enginetext::FillText(breakText, std::to_string(v)), std::to_string(made + 1));
                }
                else if (tool == SplitTool)
                {
                    const int n = draw::Split(pic, stroke, v);
                    if (!n) { SayFull(); return; }
                    EndStroke();
                    note = enginetext::FillText(enginetext::FillText(splitText, std::to_string(v)), std::to_string(n));
                    colour = n;
                }
                else if (tool == RemoveTool) StartJellyOf(RemoveTool, v);
                else if (tool == MergeTool) { mergeFrom = v; painting = true; }
                else if (tool == MoveTool) { moveFrom = v; moveX = ex; moveY = ey; painting = true; }     // (round 484)
            }
            int colour = 1, radius = 12, tool = Brush;
            mutable double zoom = 1, viewX = 0, viewY = 0;  // screen pixels to an earth pixel; the earth point at the area's top left
            mutable bool fitted = false;            // (the whole earth in view once the window's size is known)
            bool painting = false, rightDown = false, rightMoved = false, changed = false, leaving = false;
            int lastEX = -1, lastEY = -1, rightX = 0, rightY = 0, mouseX = -1, mouseY = -1;
            std::vector<std::vector<std::pair<uint32_t, uint8_t>>> undo, redo;
            std::vector<std::pair<uint32_t, uint8_t>> stroke;
            std::string note;                       // the last thing said (made, too few, unsaved)
            std::array<std::string, BCount> names;
            // (round 499, V034-PLAN.md 2.4) the right-click tool menu: Shift + a right click (or the Menu key) opens the
            // battle map's popup plates (RBH*/RBM*, GTypes 0x1C on) at the mouse, each a button of the bar; the plate
            // under the mouse lit and its name beside it, as the game's popup shows its tool tip. -1 is Cancel.
            struct ToolPlate { int button, icon; };
            static constexpr ToolPlate ToolPlates[] = {
                { -1, 0x1C }, { BUndo, 0x350 }, { BAdd, 0x20 }, { BRemove, 0x22 }, { BWhole, 0x352 },
                { BView, 0x2E }, { BReshape, 0x29 }, { BEditors, 0x2A }, { BMake, 0x23 }, { BBack, 0x2C } };
            PlateMenu tools;
            std::string cancelText;
            void OpenTools(int x, int y)
            {
                tools.plates.clear();
                for (const ToolPlate& t : ToolPlates) tools.plates.push_back({ t.button, t.icon, t.button < 0 ? cancelText : names[size_t(t.button)] });
                tools.Open(x, y, Rect{ -ox, -oy, cw, ch });
            }
            std::optional<Command> PickTool(int b)
            {
                if (b < 0) return std::nullopt;
                if (!Shown(b)) page = 1 - page;     // (a tool on the other page: that page shown, so it's seen lit)
                return Press(b);
            }
            std::string help, statusText, seaText, sectorText;
            mutable int cw = 640, ch = 480, ox = 0, oy = 0;     // the window, and where the 640 x 480 origin sits in it
            mutable std::array<Rect, BCount> buttons{};
            mutable std::vector<uint32_t> cache;
            mutable int cacheVersion = -1, version = 0;
            mutable double cacheZoom = 0, cacheX = 0, cacheY = 0;
            mutable int cacheW = 0, cacheH = 0;
            mutable std::array<std::pair<double, double>, warmap::SectorCapacity + 1> middles{};
            mutable std::array<int, warmap::SectorCapacity + 1> areas{};
            mutable int middlesVersion = -1;

            EarthDrawScreen(Resources& res, int background, int group) : Screen(0x907B, res, background, group) {}

            // (round 456, the owner: "a simple mirror and flip option to the x and y of the painting ui ... where everything
            // is on the screen", [Editor] "Mirror layout" and "Flip layout") the bar, the colours and the status placed the
            // other way round; the map and the text as they are
            bool mirrorLayout = false, flipLayout = false;
            int BarTop() const { return flipLayout ? ch - Bar : 0; }
            int FootTop() const { return flipLayout ? 0 : ch - Foot; }
            int MiddleTop() const { return flipLayout ? Foot : Bar; }
            int SideLeft() const { return mirrorLayout ? cw - Side : 0; }
            // the drawing area, in the screen's own coordinates (the 640 x 480 origin's; the window can be larger)
            Rect Area() const { return Rect{ -ox + (mirrorLayout ? 0 : Side), -oy + MiddleTop(), std::max(40, cw - Side), std::max(40, ch - Bar - Foot) }; }
            void Fit() const
            {
                fitted = true;
                const Rect a = Area();
                zoom = std::min(double(a.w) / W, double(a.h) / H) * 0.96;
                viewX = -(a.w / zoom - W) / 2;
                viewY = -(a.h / zoom - H) / 2;
            }
            bool ToEarth(int x, int y, int& ex, int& ey) const
            {
                const Rect a = Area();
                if (x < a.x || y < a.y || x >= a.x + a.w || y >= a.y + a.h) return false;
                ex = int(std::floor(viewX + (x - a.x + 0.5) / zoom));
                ey = int(std::floor(viewY + (y - a.y + 0.5) / zoom));
                return ex >= 0 && ey >= 0 && ex < W && ey < H;
            }
            int At(int ex, int ey) const { return labels[size_t(ey) * size_t(W) + size_t(ex)]; }
            void Set(int ex, int ey, int v) { pic.Set(ex, ey, v, stroke); }
            void Dab(int cx, int cy)
            {
                const int r = R();
                switch (tool)
                {
                case Border: draw::BorderDab(pic, stroke, cx, cy, r, borderColour); break;
                case SmoothTool: draw::Smooth(pic, stroke, cx, cy, r); break;
                case RoughenTool: draw::Roughen(pic, stroke, cx, cy, r, roughSeed); break;
                case CoastTool: draw::RaggedDab(pic, stroke, cx, cy, r, 0, false); break;
                default: draw::Dab(pic, stroke, cx, cy, r, colour); break;
                }
            }
            void Line(int x0, int y0, int x1, int y1)
            {
                const int steps = std::max(1, int(std::max(std::abs(x1 - x0), std::abs(y1 - y0)) / std::max(1.0, R() * 0.5)));
                for (int k = 1; k <= steps; k++) Dab(x0 + (x1 - x0) * k / steps, y0 + (y1 - y0) * k / steps);
            }
            void Flood(int sx, int sy) { draw::Flood(pic, stroke, sx, sy, colour); }
            uint8_t& Slot(uint32_t i) { return pic.Slot(i); }
            // a side's home put on a sector; the other side's moved to where this one was if it's the same
            void PlaceHome(int side, int v)
            {
                if (!draw::PlaceHome(pic, stroke, side, v)) return;
                homesTouched = true;
                note = enginetext::FillText(homeSetText[side], std::to_string(v));
            }
            void EndStroke()
            {
                painting = false;
                if (stroke.empty()) return;
                for (const auto& e : stroke) if (e.first < HomeSlot) { painted = true; break; }
                undo.push_back(std::move(stroke));
                stroke.clear();
                if (undo.size() > 200) undo.erase(undo.begin());
                redo.clear();
                changed = true;
                leaving = false;
                version++;
            }
            void Step(std::vector<std::vector<std::pair<uint32_t, uint8_t>>>& from, std::vector<std::vector<std::pair<uint32_t, uint8_t>>>& to)
            {
                if (from.empty()) return;
                auto s = std::move(from.back());
                from.pop_back();
                for (auto it = s.rbegin(); it != s.rend(); ++it) { std::swap(Slot(it->first), it->second); if (it->first >= HomeSlot) homesTouched = true; }
                std::reverse(s.begin(), s.end());
                to.push_back(std::move(s));
                changed = true;
                version++;
            }
            // (round 451) how many sectors have a piece apart from their largest that touches another sector: the
            // earth gives such a piece to the sector beside it (an island apart in the sea stays its sector's)
            int StrayPieces() const { return draw::StrayPieces(pic); }
            // the first sector number not drawn anywhere
            int Unused() const { const int v = pic.Unused(); return v ? v : colour; }
            int Count() const
            {
                Middles();
                int n = 0;
                for (int s = 1; s <= warmap::SectorCapacity; s++) n += areas[size_t(s)] > 0;
                return n;
            }
            void Middles() const
            {
                if (middlesVersion == version) return;
                middlesVersion = version;
                std::array<double, warmap::SectorCapacity + 1> sx{}, sy{};
                areas.fill(0);
                for (int y = 0; y < H; y += 2)
                    for (int x = 0; x < W; x += 2)
                    {
                        const int v = At(x, y);
                        if (v < 1 || v > warmap::SectorCapacity) continue;
                        sx[size_t(v)] += x; sy[size_t(v)] += y; areas[size_t(v)]++;
                    }
                for (int s = 1; s <= warmap::SectorCapacity; s++)
                    middles[size_t(s)] = areas[size_t(s)] ? std::pair<double, double>{ sx[size_t(s)] / areas[size_t(s)], sy[size_t(s)] / areas[size_t(s)] } : std::pair<double, double>{ -1, -1 };
            }
            void Zoom(int steps, int x, int y)
            {
                const Rect a = Area();
                if (x < a.x || y < a.y || x >= a.x + a.w || y >= a.y + a.h) { x = a.x + a.w / 2; y = a.y + a.h / 2; }
                const double ex = viewX + (x - a.x) / zoom, ey = viewY + (y - a.y) / zoom;
                zoom = std::clamp(zoom * std::pow(1.25, steps), 0.05, 16.0);
                viewX = ex - (x - a.x) / zoom;
                viewY = ey - (y - a.y) / zoom;
            }
            std::string Name(int v) const { return v == 0 ? seaText : enginetext::FillText(sectorText, std::to_string(v)); }

            void Draw(Canvas& canvas) const override
            {
                cw = canvas.Width(); ch = canvas.Height(); ox = canvas.OriginX(); oy = canvas.OriginY();
                uint32_t* px = canvas.Pixels();
                const Font* font = res.GetFont(0x73);
                // the tool bar's buttons laid out first, in as many rows as the window's width needs; the keys' help
                // wrapped to it too: the drawing has the rest
                {
                    int bx = 6, rowsUsed = 1;
                    for (int b = 0; b < BCount; b++)
                    {
                        if (!Shown(b)) { buttons[size_t(b)] = Rect{ -100000, -100000, 0, 0 }; continue; }
                        const int w = (font ? font->Measure(names[size_t(b)]) : 60) + 16;
                        if (b == BMake) bx += 12;      // (the earth's own buttons set apart)
                        if (bx + w > cw - 6 && bx > 6) { bx = 6; rowsUsed++; }
                        buttons[size_t(b)] = Rect{ -ox + (mirrorLayout ? cw - bx - w : bx), -oy + 4 + (rowsUsed - 1) * 26, w, 22 };
                        bx += w + 4;
                    }
                    Bar = 4 + rowsUsed * 26 + 2;
                    if (flipLayout) for (auto& r : buttons) if (r.w > 0) r.y += ch - Bar;
                    const std::string wrapped = font ? WrapText(*font, help, cw - 16) : help;
                    const int lines = 1 + int(std::count(wrapped.begin(), wrapped.end(), '\n'));
                    Foot = 24 + lines * 18;
                }
                if (!fitted) Fit();
                auto put = [&](int x, int y, uint32_t c) {
                    const int sx = ox + x, sy = oy + y;
                    if (sx >= 0 && sy >= 0 && sx < cw && sy < ch) px[size_t(sy) * size_t(cw) + size_t(sx)] = c;
                };
                auto box = [&](const Rect& r, uint32_t c) { for (int y = r.y; y < r.y + r.h; y++) for (int x = r.x; x < r.x + r.w; x++) put(x, y, c); };
                auto frame = [&](const Rect& r, uint32_t c, int t) {
                    box(Rect{ r.x, r.y, r.w, t }, c); box(Rect{ r.x, r.y + r.h - t, r.w, t }, c);
                    box(Rect{ r.x, r.y, t, r.h }, c); box(Rect{ r.x + r.w - t, r.y, t, r.h }, c);
                };
                // (round 496) themed: the backdrop the front end drew stays, darkened (the earth is drawn over it)
                auto darken = [&](const Rect& r, int keep) {
                    for (int y = std::max(0, oy + r.y); y < std::min(ch, oy + r.y + r.h); y++)
                        for (int x = std::max(0, ox + r.x); x < std::min(cw, ox + r.x + r.w); x++)
                        {
                            uint32_t& c = px[size_t(y) * size_t(cw) + size_t(x)];
                            c = 0xFF000000u | ((((c >> 16) & 0xFF) * keep / 100) << 16) | ((((c >> 8) & 0xFF) * keep / 100) << 8) | ((c & 0xFF) * keep / 100);
                        }
                };
                const Look look = Colours();
                if (theme) darken(Rect{ -ox, -oy, cw, ch }, 55);
                else box(Rect{ -ox, -oy, cw, ch }, 0xFF14161Au);
                const Rect a = Area();
                // the map: each screen pixel its earth pixel's colour; a border or coast where the colour changes
                // within a pixel or two on screen, so the lines are thick at any zoom
                if (cacheVersion != version || cacheZoom != zoom || cacheX != viewX || cacheY != viewY || cacheW != a.w || cacheH != a.h)
                {
                    cacheVersion = version; cacheZoom = zoom; cacheX = viewX; cacheY = viewY; cacheW = a.w; cacheH = a.h;
                    std::vector<int> lab(size_t(a.w) * size_t(a.h));
                    std::vector<int> col(size_t(a.w)), row(size_t(a.h));
                    for (int x = 0; x < a.w; x++) col[size_t(x)] = int(std::floor(viewX + (x + 0.5) / zoom));
                    for (int y = 0; y < a.h; y++) row[size_t(y)] = int(std::floor(viewY + (y + 0.5) / zoom));
                    for (int y = 0; y < a.h; y++)
                        for (int x = 0; x < a.w; x++)
                        {
                            const int ex = col[size_t(x)], ey = row[size_t(y)];
                            lab[size_t(y) * size_t(a.w) + size_t(x)] = ex < 0 || ey < 0 || ex >= W || ey >= H ? -1 : At(ex, ey);
                        }
                    std::array<uint32_t, 256> colours{};
                    for (int s = 0; s <= warmap::SectorCapacity; s++) colours[size_t(s)] = warmap::DrawnColour(s);
                    cache.assign(lab.size(), theme ? 0u : 0xFF14161Au);     // (round 496: 0 leaves the backdrop)
                    for (int y = 0; y < a.h; y++)
                        for (int x = 0; x < a.w; x++)
                        {
                            const int v = lab[size_t(y) * size_t(a.w) + size_t(x)];
                            if (v < 0) continue;
                            bool edge = false;
                            for (int d = 1; d <= 2 && !edge; d++)
                            {
                                const int nx[4] = { x - d, x + d, x, x }, ny[4] = { y, y, y - d, y + d };
                                for (int k = 0; k < 4 && !edge; k++)
                                    if (nx[k] >= 0 && ny[k] >= 0 && nx[k] < a.w && ny[k] < a.h)
                                    {
                                        const int u = lab[size_t(ny[k]) * size_t(a.w) + size_t(nx[k])];
                                        edge = u >= 0 && u != v && (d == 1 || k == 1 || k == 3);  // (3 pixels: 1 each way, 2 right and down)
                                    }
                            }
                            uint32_t c = edge ? 0xFF101010u : colours[size_t(std::min(v, 255))];
                            // (round 456) shaded by the earth's relief: lit from the top left, higher land lighter
                            if (viewMode == 2 && !edge && warPicture.size() == labels.size())
                            {
                                const size_t i = size_t(row[size_t(y)]) * size_t(W) + size_t(col[size_t(x)]);
                                if (i < warLabels.size() && warLabels[i] == labels[i]) c = warPicture[i];
                            }
                            if (viewMode == 1 && !edge && relief.size() == labels.size())
                            {
                                c = draw::Shade(c, relief, W, H, col[size_t(x)], row[size_t(y)], v != 0);
                            }
                            cache[size_t(y) * size_t(a.w) + size_t(x)] = c;
                        }
                }
                for (int y = 0; y < a.h; y++)
                    for (int x = 0; x < a.w; x++)
                        if (const uint32_t c = cache[size_t(y) * size_t(a.w) + size_t(x)]) put(a.x + x, a.y + y, c);
                // each sector's number at its middle
                Middles();
                for (int s = 1; s <= warmap::SectorCapacity; s++)
                {
                    if (!areas[size_t(s)]) continue;
                    const int x = a.x + int((middles[size_t(s)].first - viewX) * zoom), y = a.y + int((middles[size_t(s)].second - viewY) * zoom);
                    if (x < a.x + 10 || y < a.y + 8 || x > a.x + a.w - 10 || y > a.y + a.h - 8) continue;
                    box(Rect{ x - 11, y - 8, 22, 16 }, 0xFF101010u);
                    if (pic.locked[size_t(s)]) frame(Rect{ x - 13, y - 10, 26, 20 }, 0xFFE8C040u, 2);     // (round 455: locked)
                    canvas.DrawString(0x73, std::to_string(s), Rect{ x - 11, y - 8, 22, 16 }, TextCentreX | TextCentreY);
                    // (round 453) a home: a flag below its number, blue the Humans', red the Martians'
                    for (int side = 0; side < 2; side++)
                        if (homes[size_t(side)] == s)
                        {
                            const uint32_t c = side == 0 ? 0xFF3A78E0u : 0xFFD8402Au;
                            box(Rect{ x - 8, y + 9, 2, 16 }, 0xFFF0F0F0u);
                            box(Rect{ x - 6, y + 9, 14, 9 }, c);
                            frame(Rect{ x - 6, y + 9, 14, 9 }, 0xFF101010u, 1);
                        }
                }
                // the brush's circle under the mouse
                int mex, mey;
                if (Brushy() && mouseX >= 0 && ToEarth(mouseX, mouseY, mex, mey))
                {
                    const double r = R() * zoom;
                    for (int k = 0; k < 96; k++)
                    {
                        const double t = k * 6.2831853 / 96;
                        const int x = mouseX + int(std::cos(t) * r), y = mouseY + int(std::sin(t) * r);
                        if (x >= a.x && y >= a.y && x < a.x + a.w && y < a.y + a.h) put(x, y, 0xFFFFFFFFu);
                    }
                }
                // the tool bar
                box(Rect{ -ox, -oy + BarTop(), cw, Bar }, 0xFF22252Bu);
                for (int b = 0; b < BCount; b++)
                {
                    if (!Shown(b)) continue;
                    const bool on = (b == BBrush && tool == Brush) || (b == BFill && tool == Fill) || (b == BHomeH && tool == HomeH) || (b == BHomeM && tool == HomeM)
                                 || (b == BPlace && tool == Place) || (b == BBorder && tool == Border) || (b == BAdd && tool == Add)
                                 || (b == BSplit && tool == SplitTool) || (b == BMerge && tool == MergeTool) || (b == BRemove && tool == RemoveTool)
                                 || (b == BLock && tool == LockTool) || (b == BWheel && wheelMode) || (b == BRandom && randomPoint)
                                 || (b == BPoint && selectedPoint) || (b == BScripts && scriptsOpen)
                                 || (b == BSmooth && tool == SmoothTool) || (b == BRoughen && tool == RoughenTool) || (b == BCoast && tool == CoastTool)
                                 || (b == BSizeIn && screenSize) || (b == BView && viewMode) || (b == BMove && tool == MoveTool) || (b == BBreak && tool == BreakTool);
                    box(buttons[size_t(b)], b == BMake ? look.make : on ? look.on : b == BHomeH ? 0xFF2C3E66u : b == BHomeM ? 0xFF5E2E2Au : look.button);
                    if (theme) frame(buttons[size_t(b)], humanLook ? 0xFFB08A48u : 0xFFA04A30u, 1);     // (round 496: an edge)
                    if (on) frame(buttons[size_t(b)], 0xFFFFFFFFu, 1);
                    if (b == BSize)
                    {
                        const Rect& r = buttons[size_t(b)];
                        const int fill = int((r.w - 4) * std::log(double(std::max(1, radius))) / std::log(300.0));
                        box(Rect{ r.x + 2, r.y + r.h - 5, std::max(1, fill), 3 }, 0xFF9FB8E0u);
                    }
                    canvas.DrawString(0x73, names[size_t(b)], buttons[size_t(b)], TextCentreX | TextCentreY);
                }
                // the colours: the sea, then the sectors
                if (theme) darken(Rect{ -ox + SideLeft(), -oy + MiddleTop(), Side, ch - Bar - Foot }, 50);
                else box(Rect{ -ox + SideLeft(), -oy + MiddleTop(), Side, ch - Bar - Foot }, look.panel);
                const int cell = Cell();
                for (int v = 0; v <= Swatches(); v++)
                {
                    const Rect r = Swatch(v, cell);
                    box(r, warmap::DrawnColour(v));
                    frame(r, v == colour ? 0xFFFFFFFFu : 0xFF101010u, v == colour ? 2 : 1);
                    const std::string label = v == 0 ? seaText : std::to_string(v);
                    const int lw = font ? font->Measure(label) + 6 : 18;
                    box(Rect{ r.x + (r.w - lw) / 2, r.y + r.h / 2 - 7, lw, 14 }, 0xFF101010u);
                    canvas.DrawString(0x73, label, r, TextCentreX | TextCentreY);
                }
                // (round 455) the drawing scripts, a list over the map
                scriptRows.clear();
                if (scriptsOpen)
                {
                    const int rows = int(std::min<size_t>(scripts.size(), size_t(std::max(1, (a.h - 40) / 24))));
                    const Rect panel{ a.x + 20, a.y + 10, std::min(a.w - 40, 420), 30 + rows * 24 };
                    box(panel, 0xF0202329u);
                    frame(panel, 0xFF8090B0u, 1);
                    canvas.DrawString(0x73, scriptsHeading, Rect{ panel.x + 8, panel.y + 4, panel.w - 16, 20 }, 0);
                    for (int k = 0; k < rows; k++)
                    {
                        const Rect r{ panel.x + 8, panel.y + 26 + k * 24, panel.w - 16, 22 };
                        box(r, Colours().button);
                        canvas.DrawString(0x73, scripts[size_t(k)].name, Rect{ r.x + 6, r.y, r.w - 12, r.h }, TextCentreY);
                        scriptRows.push_back(r);
                    }
                }
                // the status: what's painted, the brush, what's under the mouse; the keys
                box(Rect{ -ox, -oy + FootTop(), cw, Foot }, 0xFF22252Bu);
                const std::string under = mouseX >= 0 && ToEarth(mouseX, mouseY, mex, mey) ? Name(At(mex, mey)) : "-";
                std::string line = enginetext::FillText(enginetext::FillText(enginetext::FillText(enginetext::FillText(statusText,
                    Name(colour)), std::to_string(R())), under), std::to_string(Count()));
                if (!note.empty()) line = note;
                if (font) line = FitLine(*font, std::move(line), cw - 16);     // (round 592: one line, in each language)
                canvas.DrawString(0x73, line, Rect{ -ox + 8, -oy + FootTop() + 3, cw - 16, 18 }, 0);
                canvas.DrawString(0x73, font ? WrapText(*font, help, cw - 16) : help, Rect{ -ox + 8, -oy + FootTop() + 22, cw - 16, Foot - 22 }, 0);
                // (round 499) the right-click tool menu over everything: the plates, the one under the mouse lit
                // (its frame 1), its name in a box beside the menu
                tools.Draw(canvas, res, Rect{ -ox, -oy, cw, ch }, theme ? SideEdge(humanLook) : 0xFF8090B0u);
                // (round 457) grown from the menu's preview: the whole frame drawn small at the preview's place and
                // growing to the window over zoomMs
                if (zoomMs > 0 && zoomFrom.w > 0)
                {
                    const uint64_t now = SDL_GetTicks();
                    const double t = double(now - zoomStart) / zoomMs;
                    if (t < 1.0)
                    {
                        const double e = 1.0 - (1.0 - t) * (1.0 - t) * (1.0 - t);     // (eased out)
                        const double fx = ox + zoomFrom.x, fy = oy + zoomFrom.y;
                        const int rx = int(fx * (1 - e)), ry = int(fy * (1 - e));
                        const int rw = std::max(1, int(zoomFrom.w + (cw - zoomFrom.w) * e)), rh = std::max(1, int(zoomFrom.h + (ch - zoomFrom.h) * e));
                        const std::vector<uint32_t> whole(px, px + size_t(cw) * size_t(ch));
                        std::fill(px, px + size_t(cw) * size_t(ch), 0xFF06080Cu);
                        for (int y = 0; y < rh; y++)
                            for (int x = 0; x < rw; x++)
                            {
                                const int sx = rx + x, sy = ry + y;
                                if (sx < 0 || sy < 0 || sx >= cw || sy >= ch) continue;
                                px[size_t(sy) * size_t(cw) + size_t(sx)] = whole[size_t(y * ch / rh) * size_t(cw) + size_t(x * cw / rw)];
                            }
                    }
                }
            }
            // the colours: the sea across the top, then sectors 1-15 and 16-30 side by side; (round 492) once the
            // drawing goes past 30, 1-25 and 26-50
            int Rows() const { return pic.most > draw::OriginalMost ? draw::MostSectors / 2 : draw::OriginalMost / 2; }
            int Swatches() const { return Rows() * 2; }
            int Cell() const { return std::clamp((ch - Bar - Foot - 8) / (Rows() + 1), 8, 30); }
            Rect Swatch(int v, int cell) const
            {
                const int left = -ox + SideLeft(), top = -oy + MiddleTop();
                if (v == 0) return Rect{ left + 4, top + 4, Side - 10, cell - 2 };
                const int column = v <= Rows() ? 0 : 1, rowAt = v <= Rows() ? v : v - Rows();
                return Rect{ left + 4 + column * (Side - 8) / 2, top + 4 + rowAt * cell, (Side - 8) / 2 - 2, cell - 2 };
            }

            void OnMouseMove(int x, int y) override
            {
                if (tools.open) { tools.hover = tools.Hit(x, y); mouseX = x; mouseY = y; return; }
                if (rightDown)
                {
                    if (std::abs(x - rightX) + std::abs(y - rightY) > 3) rightMoved = true;
                    if (rightMoved && mouseX >= 0) { viewX -= (x - mouseX) / zoom; viewY -= (y - mouseY) / zoom; }
                }
                mouseX = x; mouseY = y;
                int ex, ey;
                if (sizeDragging) { SizeFrom(x); return; }
                if (painting && Brushy() && ToEarth(x, y, ex, ey))
                {
                    if (lastEX >= 0) Line(lastEX, lastEY, ex, ey); else Dab(ex, ey);
                    lastEX = ex; lastEY = ey;
                    version++;
                }
            }

            std::optional<Command> OnMouseButton(int x, int y, bool down) override
            {
                mouseX = x; mouseY = y;
                if (tools.open) { if (down) return PickTool(tools.Click(x, y)); return std::nullopt; }     // (round 499)
                if (jelly.Running()) return std::nullopt;      // (round 454: the sectors still settling)
                if (!down && sizeDragging) { sizeDragging = false; return std::nullopt; }
                if (!down)
                {
                    int ux, uy;
                    // (round 484, V034-PLAN.md 1.5) let go: the sector's whole outline moved by the drag
                    if (tool == MoveTool && moveFrom)
                    {
                        const int from = moveFrom;
                        moveFrom = 0;
                        painting = false;
                        if (ToEarth(x, y, ux, uy) && draw::MoveSector(pic, stroke, from, ux - moveX, uy - moveY))
                        {
                            EndStroke();
                            note = enginetext::FillText(movedText, std::to_string(from));
                            colour = from;
                        }
                        return std::nullopt;
                    }
                    if (tool == MergeTool && mergeFrom)
                    {
                        // (round 455) let go over the sector it joins
                        const int into = ToEarth(x, y, ux, uy) ? At(ux, uy) : 0;
                        const int from = mergeFrom;
                        mergeFrom = 0;
                        painting = false;
                        if (into && into != from && draw::Merge(pic, stroke, from, into))
                        {
                            EndStroke();
                            note = enginetext::FillText(enginetext::FillText(mergedText, std::to_string(from)), std::to_string(into));
                            colour = into;
                        }
                        else if (into && pic.locked[size_t(into)]) note = enginetext::FillText(lockedNoText, std::to_string(into));
                        return std::nullopt;
                    }
                    if (painting) EndStroke();
                    return std::nullopt;
                }
                if (scriptsOpen)
                {
                    for (size_t k = 0; k < scriptRows.size(); k++)
                    {
                        const Rect& r = scriptRows[k];
                        if (x >= r.x && y >= r.y && x < r.x + r.w && y < r.y + r.h) { RunScript(k); return std::nullopt; }
                    }
                    scriptsOpen = false;
                    return std::nullopt;
                }
                for (int b = 0; b < BCount; b++)
                {
                    const Rect& r = buttons[size_t(b)];
                    if (!Shown(b) || x < r.x || y < r.y || x >= r.x + r.w || y >= r.y + r.h) continue;
                    if (b == BSize) { sizeDragging = true; SizeFrom(x); return std::nullopt; }
                    return Press(b);
                }
                const int cell = Cell();
                for (int v = 0; v <= Swatches(); v++)
                {
                    const Rect r = Swatch(v, cell);
                    if (x >= r.x && y >= r.y && x < r.x + r.w && y < r.y + r.h) { colour = v; autoNew = false; note.clear(); return std::nullopt; }
                }
                int ex, ey;
                if (!ToEarth(x, y, ex, ey)) return std::nullopt;
                note.clear();
                if (tool == Add) { StartJelly(ex, ey); return std::nullopt; }
                if (tool == Place)
                {
                    const int v = draw::PlugIn(pic, stroke, ex, ey);
                    if (!v) { SayFull(); return std::nullopt; }
                    EndStroke();
                    note = enginetext::FillText(placedText, std::to_string(v));
                    colour = v;
                    return std::nullopt;
                }
                if (tool == SplitTool || tool == BreakTool || tool == MergeTool || tool == RemoveTool || tool == LockTool || tool == MoveTool) { PressSector(ex, ey); return std::nullopt; }
                if (tool == Border)
                {
                    borderColour = At(ex, ey);
                    if (!borderColour) { note = borderSeaText; return std::nullopt; }
                }
                if (autoNew && (tool == Brush || tool == Fill)) colour = Unused();
                if (tool == Fill) { Flood(ex, ey); EndStroke(); return std::nullopt; }
                if (tool == HomeH || tool == HomeM) { PlaceHome(tool == HomeH ? 0 : 1, At(ex, ey)); EndStroke(); return std::nullopt; }
                // (round 456) Shift+click: a straight line from where the last stroke ended
                if ((SDL_GetModState() & SDL_KMOD_SHIFT) != 0 && lastEX >= 0 && lastEX < W && lastEY < H)
                {
                    Line(lastEX, lastEY, ex, ey);
                    lastEX = ex; lastEY = ey;
                    EndStroke();
                    return std::nullopt;
                }
                painting = true;
                lastEX = ex; lastEY = ey;
                Dab(ex, ey);
                version++;
                return std::nullopt;
            }

            std::optional<Command> OnRightButton(int x, int y, bool down) override
            {
                if (tools.open) { if (down) tools.Shut(); return std::nullopt; }     // (round 499: shut)
                if (down) { rightDown = true; rightMoved = false; rightX = x; rightY = y; mouseX = x; mouseY = y; return std::nullopt; }
                rightDown = false;
                // (round 499) Shift + a right click: the tool menu at the mouse
                if (!rightMoved && (SDL_GetModState() & SDL_KMOD_SHIFT)) { OpenTools(x, y); return std::nullopt; }
                int ex, ey;
                if (!rightMoved && x >= 0 && ToEarth(x, y, ex, ey)) { colour = At(ex, ey); autoNew = false; note.clear(); }
                return std::nullopt;
            }

            std::optional<Command> Press(int b)
            {
                note.clear();
                switch (b)
                {
                case BBrush: tool = Brush; note = toolHelp; break;
                case BFill: tool = Fill; break;
                case BNew: colour = Unused(); autoNew = true; tool = tool == Fill ? Fill : Brush; break;
                case BAdd: tool = Add; note = addHelp; break;
                case BShape: shapeStep = (shapeStep + 1) % 5; names[BShape] = enginetext::FillText(shapeText, std::to_string(shapeStep * 25) + "%"); break;
                case BPlace: tool = Place; note = placeHelp; break;
                case BBorder: tool = Border; note = borderHelp; break;
                case BHomeH: tool = HomeH; break;
                case BHomeM: tool = HomeM; break;
                // (round 455) the sector tools
                case BSplit: tool = SplitTool; note = splitHelp; break;
                case BMerge: tool = MergeTool; note = mergeHelp; break;
                case BRemove: tool = RemoveTool; note = removeHelp; break;
                case BLock: tool = LockTool; note = lockHelp; break;
                case BEven: StartJellyOf(BEven + 100, 0); break;
                case BShake: StartJellyOf(BShake + 100, 0); break;
                case BRenumber:
                    draw::Renumber(pic, stroke);
                    EndStroke();
                    note = renumberedText;
                    break;
                case BWheel: wheelMode = (wheelMode + 1) % 3; NameToggles(); note = wheelHelp; break;
                case BRandom: randomPoint = !randomPoint; NameToggles(); break;
                case BPoint: selectedPoint = !selectedPoint; NameToggles(); break;
                case BScripts:
                    scriptsOpen = !scriptsOpen && !scripts.empty();
                    if (scripts.empty()) note = noScriptsText;
                    break;
                case BMore: page = 1 - page; NameToggles(); break;
                case BSize: break;      // (the slider: OnMouseButton and OnMouseMove)
                case BSizeIn:
                    // the same size on screen as it was, in the other measure
                    radius = std::clamp(int(std::lround(screenSize ? radius / zoom : radius * zoom)), 1, 300);
                    screenSize = !screenSize;
                    NameToggles();
                    break;
                case BSmooth: tool = SmoothTool; note = smoothHelp; break;
                case BMove: tool = MoveTool; note = moveHelp; break;     // (round 484)
                case BBreak:
                    // (round 566) chosen, then each click again another count, 2-4
                    if (tool == BreakTool) breakParts = breakParts >= 4 ? 2 : breakParts + 1;
                    tool = BreakTool; note = breakHelp; NameToggles(); break;
                case BRoughen: tool = RoughenTool; note = roughenHelp; roughSeed++; break;
                case BCoast: tool = CoastTool; note = coastHelp; break;
                case BMirror:
                {
                    const bool down = (SDL_GetModState() & SDL_KMOD_SHIFT) != 0;
                    if (!draw::Mirror(pic, stroke, down)) { stroke.clear(); SayFull(); break; }
                    EndStroke();
                    note = enginetext::FillText(mirroredText, std::to_string(pic.Count()));
                    break;
                }
                case BView:
                    // (round 495) flat, relief, the war map's own look, round again; a view the earth hasn't is passed by
                    for (int k = 0; k < 3; k++)
                    {
                        viewMode = (viewMode + 1) % 3;
                        if (viewMode == 0 || (viewMode == 1 && relief.size() == labels.size()) || (viewMode == 2 && WarView())) break;
                    }
                    NameToggles(); version++; if (viewChosen) viewChosen(viewMode); break;
                case BUndo:
                    // (round 453) past the drawing's first stroke after a new seed: the earth before it
                    if (undo.empty() && seedBack) return Command{ CmdEarthDrawNewSeed, 1 };
                    Step(undo, redo);
                    break;
                case BRedo: Step(redo, undo); break;
                case BWhole: Fit(); break;
                case BMake: return Command{ 0x907C, 0 };
                case BReshape: return Command{ 0x905E, 0 };
                case BSeed: return Command{ 0x907D, 0 };
                case BNewSeed:
                    if (changed && !leaving) { leaving = true; note = unsavedText; return std::nullopt; }
                    return Command{ CmdEarthDrawNewSeed, 0 };
                case BEditors: return Command{ CmdEditors, 0 };
                case BBack: return Back();
                }
                return std::nullopt;
            }
            void NameToggles()
            {
                names[BWheel] = enginetext::FillText(wheelText, wheelNames[size_t(wheelMode)]);
                names[BBreak] = enginetext::FillText(breakName, std::to_string(breakParts));
                names[BRandom] = enginetext::FillText(randomText, randomPoint ? onText : offText);
                names[BPoint] = enginetext::FillText(pointText, pointNames[selectedPoint ? 1 : 0]);
                names[BMore] = page == 0 ? moreText : lessText;
                names[BSize] = enginetext::FillText(sizeText, std::to_string(radius));
                names[BSizeIn] = enginetext::FillText(sizeInText, screenSize ? sizeScreenText : sizeMapText);
                names[BView] = enginetext::FillText(viewText, viewMode == 2 ? viewWarText : viewMode ? viewReliefText : viewFlatText);
            }
            std::optional<Command> Back()
            {
                if (changed && !leaving) { leaving = true; note = unsavedText; return std::nullopt; }
                return Command{ 0x9054, 0 };
            }
            std::string unsavedText;

            std::optional<Command> OnKey(int key) override
            {
                const bool ctrl = (SDL_GetModState() & SDL_KMOD_CTRL) != 0;
                // (round 499) the tool menu: Escape shuts it, Enter takes the lit plate; the Menu key opens it at the mouse
                if (tools.open) return PickTool(tools.Key(key));
                if (key == SDLK_APPLICATION) { OpenTools(mouseX >= 0 ? mouseX : -ox + cw / 2, mouseY >= 0 ? mouseY : -oy + ch / 2); return std::nullopt; }
                if (ctrl && key == SDLK_Z) return Press(BUndo);
                if (ctrl && key == SDLK_Y) return Press(BRedo);
                if (key == SDLK_B) return Press(BBrush);
                if (key == SDLK_F) return Press(BFill);
                if (key == SDLK_LEFTBRACKET) { radius = std::max(1, radius * 4 / 5); NameToggles(); return std::nullopt; }
                if (key == SDLK_RIGHTBRACKET) { radius = std::min(300, radius * 5 / 4 + 1); NameToggles(); return std::nullopt; }
                if (key == SDLK_V) return Press(BView);
                // (round 496) T: plain or the side's own look, kept ([Editor] "Theme")
                if (key == SDLK_T) { theme = 1 - theme; version++; if (themeChosen) themeChosen(theme); return std::nullopt; }
                if (key == SDLK_HOME || key == SDLK_W) return Press(BWhole);
                if (key == SDLK_N) return Press(BNew);
                if (key == SDLK_EQUALS || key == SDLK_KP_PLUS) { Zoom(1, mouseX, mouseY); return std::nullopt; }
                if (key == SDLK_MINUS || key == SDLK_KP_MINUS) { Zoom(-1, mouseX, mouseY); return std::nullopt; }
                const double pan = 80 / zoom;
                if (key == SDLK_LEFT) { viewX -= pan; return std::nullopt; }
                if (key == SDLK_RIGHT) { viewX += pan; return std::nullopt; }
                if (key == SDLK_UP) { viewY -= pan; return std::nullopt; }
                if (key == SDLK_DOWN) { viewY += pan; return std::nullopt; }
                if (key == SDLK_RETURN || key == SDLK_KP_ENTER) return Press(BMake);
                if (key == SDLK_ESCAPE) { if (scriptsOpen) { scriptsOpen = false; return std::nullopt; } return Back(); }
                if (key == SDLK_TAB) return Press(BMore);
                return std::nullopt;
            }
        };

        std::vector<std::filesystem::path> TextFilesIn(const GameFiles& files, const char* where);
        std::vector<std::filesystem::path> SeedFiles(const GameFiles& files) { return TextFilesIn(files, "Multiverse\\Seeds"); }
        // (round 455) the game's and every mod's folder of the kind, each's .txt files in name order
        std::vector<std::filesystem::path> TextFilesIn(const GameFiles& files, const char* where)
        {
            std::vector<std::filesystem::path> out;
            std::vector<std::filesystem::path> places{ files.Root() };
            for (const auto& o : files.Overlays()) places.push_back(o);
            for (const auto& place : places)
            {
                std::error_code ec;
                auto folder = GameFiles::ResolveIn(place, where);
                if (!folder || !std::filesystem::is_directory(*folder, ec)) continue;
                std::vector<std::filesystem::path> here;
                for (const auto& e : std::filesystem::directory_iterator(*folder, ec))
                    if (e.is_regular_file(ec) && e.path().extension() == ".txt") here.push_back(e.path());
                std::sort(here.begin(), here.end());
                out.insert(out.end(), here.begin(), here.end());
            }
            return out;
        }
    }

    // the choices as a Multiverse line (the Skirmish menu's, made one if they aren't)
    skirmish::Settings FrontEnd::EarthChoices() const
    {
        skirmish::Settings s = SkirmishChoices();
        // (round 384) a war map skirmish on the original's earth stays the original's (shown as the British Isles' own
        // 30 sectors); any other kind becomes a made earth
        if (s.kind != skirmish::Kind::WarMap && s.sectors == 0) s.sectors = -1;
        s.kind = skirmish::Kind::WarMap;
        return s;
    }

    // the earth the settings make, on its own thread; one at a time, the newest wanted next
    void FrontEnd::PumpEarthPreview()
    {
        if (earthJob)
        {
            std::lock_guard<std::mutex> guard(earthJob->lock);
            if (!earthJob->done) return;
            earthShown = earthJob->earth;
            earthShownLine = earthJob->line;
            earthPaintedOf = nullptr;
        }
        earthJob.reset();
        earthBusy = false;
        if (earthWanted.empty() || earthWanted == earthShownLine) return;
        auto parsed = skirmish::Parse(earthWanted);
        if (parsed && parsed->kind == skirmish::Kind::WarMap && parsed->sectors == 0)
        {
            // (round 384, the owner) the original's earth previewed as a made one is: its 30 sectors each in a colour
            earthShown = OriginalEarthPreview();
            earthShownLine = earthWanted;
            earthPaintedOf = nullptr;
            return;
        }
        if (!parsed || !parsed->Multiverse()) return;
        KeepOriginalShape();
        skirmish::Settings s = *parsed;
        if (s.sectors < 0) s.sectors = 12;
        auto job = std::make_shared<EarthJob>();
        job->line = earthWanted;
        earthJob = job;
        earthBusy = true;
        const warmap::EarthSettings e = warmap::EarthOf(s);
        // (a developer's: WOWENGINE_EARTH_SYNC=1 makes it at once, for the headless pictures and tests)
        if (const char* sync = std::getenv("WOWENGINE_EARTH_SYNC"); sync && *sync == '1')
        {
            earthShown = warmap::GenerateEarth(e);
            earthShownLine = earthWanted;
            earthPaintedOf = nullptr;
            earthJob.reset();
            earthBusy = false;
            return;
        }
        std::thread([job, e] {
            std::shared_ptr<const warmap::Geography> g = warmap::GenerateEarth(e);
            std::lock_guard<std::mutex> guard(job->lock);
            job->earth = std::move(g);
            job->done = true;
        }).detach();
    }

    // the packing's progress in the editor's status line; when done, where it went (or a note past the limits, red)
    void FrontEnd::PumpEarthPack()
    {
        std::string line;
        bool done = false, warn = false;
        {
            std::lock_guard<std::mutex> guard(packJob->lock);
            if (!packJob->done && packJob->sector == packJob->shown) return;
            packJob->shown = packJob->sector;
            done = packJob->done;
            if (!done) line = enginetext::FillText(res.String(enginetext::EePacking), std::to_string(std::min(30, packJob->sector + 1)));
            else if (!packJob->failed.empty()) { line = packJob->failed; warn = true; }
            else if (!packJob->notes.empty())
            {
                std::string all;
                for (const std::string& n : packJob->notes) all += (all.empty() ? "" : "; ") + n;
                line = enginetext::FillText(res.String(enginetext::EeBeyond), all);
                warn = true;
            }
            else line = enginetext::FillText(res.String(enginetext::EePacked), packJob->where);
        }
        if (done) { SDL_Log("Multiverse: packed for the original game: %s", line.c_str()); packJob.reset(); }
        earthStatus = line;
        earthWarn = warn;
        if (screen && screen->Id() == CmdEarthEditor)
        {
            earthFocus = static_cast<EarthMenu*>(screen.get())->Row();
            ShowMenu(EarthEditor(), CmdSkirmishMenu);
        }
    }

    // (round 384) the British Isles as a Geography the earth editor can draw: the original's tables, and its sector map
    // read from the game's own picture (HWMHI / MWMHI's sector map: 0 the sea, 1-30 the sectors, 32 and up borders)
    // (round 394, TASKLIST A5, the owner: the seed's controls "explained, split apart, diagnosed, analysed, and
    // understood") the earth's line taken apart, a key a row: its value (red where it isn't the original game's), then
    // what it is in the game's language (core/SeedKeys.h); four keys a page
    std::unique_ptr<Screen> FrontEnd::EarthExplainMenu(int page)
    {
        const std::string line = skirmish::Describe(EarthChoices(), true);
        std::vector<std::pair<std::string, std::string>> keys;
        for (size_t at = 0; at < line.size();)
        {
            const size_t end = std::min(line.find(' ', at), line.size());
            const std::string token = line.substr(at, end - at);
            const size_t eq = token.find('=');
            if (!token.empty()) keys.emplace_back(eq == std::string::npos ? token.substr(0, 1) : token.substr(0, eq), eq == std::string::npos ? token.substr(1) : token.substr(eq + 1));
            at = end + 1;
        }
        // the game's language: the one whose engine texts the game has
        int language = enginetext::English;
        for (int l = 0; l < enginetext::Languages; l++)
            if (const char* t = enginetext::Find(enginetext::EeMenu, enginetext::Language(l)); t && enginetext::Latin1(t) == res.String(enginetext::EeMenu)) language = l;
        const int PerPage = PageRows(4, "Seed keys");      // (round 465: more where the menus have room)
        const int pages = std::max(1, int((keys.size() + PerPage - 1) / PerPage));
        page = std::clamp(page, 0, pages - 1);
        auto m = NewMenu(CmdEarthExplain);
        m->AddHeadingText(enginetext::FillText(res.String(enginetext::EeExplainHeading), std::to_string(page + 1) + "/" + std::to_string(pages)));
        for (size_t i = size_t(page) * PerPage; i < keys.size() && i < size_t(page + 1) * PerPage; i++)
        {
            const auto& [key, value] = keys[i];
            const seedkeys::Key* k = seedkeys::Find(key.c_str());
            m->AddButtonText(CmdEarthExplain, key + " = " + value, page);
            if (k && k->original && value != k->original) m->WarnLast();
            if (k) m->AddTextBlock(m->WrapBlock(enginetext::Latin1(k->text[language])));
        }
        if (pages > 1) m->AddButtonText(CmdEarthExplain, res.String(enginetext::EeExplainMore), (page + 1) % pages);
        m->AddBottomButton(CmdEarthFiles, 0x40F);
        m->SetPrevious(CmdEarthFiles);
        return m;
    }

    // (round 393) the original's sector map, read while its pictures are the ones in use (no made earth active),
    // handed to the generator once for shape=original
    void FrontEnd::KeepOriginalShape()
    {
        // (round 451) a drawn earth's picture found by its name: Multiverse\Drawn\<name>.png, the main folder's or
        // a mod's; read on whichever thread makes the earth
        static bool loader = false;
        if (!loader)
        {
            loader = true;
            warmap::SetDrawnLoader([this](const std::string& name) -> std::optional<warmap::DrawnShape> {
                auto path = files.Resolve("Multiverse\\Drawn\\" + name + ".png");
                if (!path) { SDL_Log("Multiverse: no drawing %s.png", name.c_str()); return std::nullopt; }
                try
                {
                    const PngImage img = DecodePng(ReadFileBytes(*path));
                    return warmap::DrawnFromPicture(img.rgba.data(), img.width, img.height);
                }
                catch (const std::exception& e) { SDL_Log("Multiverse: the drawing %s can't be read (%s)", name.c_str(), e.what()); return std::nullopt; }
            });
        }
        // (round 530, V034-PLAN 3.5) a real earth's heights: Multiverse\Real\<name>.asc, laid on the canvas through
        // the original's projection (warmap/RealEarth), the last one read kept for the next earth of the same size
        static bool realLoader = false;
        if (!realLoader)
        {
            realLoader = true;
            warmap::SetRealLoader([this](const std::string& name, const warmap::Projection& p, int w, int h) -> std::optional<warmap::RealHeights> {
                static std::mutex lock;
                static std::string keptName;
                static warmap::Projection keptP;
                static std::optional<warmap::RealHeights> kept;
                std::lock_guard<std::mutex> hold(lock);
                if (kept && keptName == name && kept->width == w && kept->height == h && keptP.cx == p.cx && keptP.cy == p.cy &&
                    keptP.ppd == p.ppd && keptP.lon0 == p.lon0 && keptP.lat0 == p.lat0) return kept;
                // (round 542) with its water and regions beside it, if they're there
                std::string why;
                auto read = [this](const std::string& file) -> std::optional<std::string> {
                    auto path = files.Resolve("Multiverse\\Real\\" + file);
                    if (!path) return std::nullopt;
                    return ReadFileText(*path);
                };
                auto made = warmap::LoadRealFiles(read, name, p, w, h, &why);
                if (!made) { SDL_Log("Multiverse: the real earth %s can't be read (%s)", name.c_str(), why.c_str()); return std::nullopt; }
                SDL_Log("Multiverse: the real earth %s%s%s", name.c_str(), made->water.empty() ? "" : ", its lakes", made->regions.empty() ? "" : ", its regions");
                kept = std::move(made);
                keptName = name;
                keptP = p;
                return kept;
            });
        }
        if (warmap::HasOriginalShape() || !activeEarthLine.empty()) return;
        if (const IndexedImage* os = res.GetFrame(warmap::SectorMapGType))
        {
            std::vector<uint8_t> labels(os->pixels.size());
            // (round 441: the border lines, values past 30, are land too, of no sector, 255; as sea they had cut the
            // British Isles made again into 30 islands joined only by sea, the homes' armies unable to march)
            for (size_t i = 0; i < labels.size(); i++)
                labels[i] = os->pixels[i] >= 1 && os->pixels[i] <= 30 ? os->pixels[i] : os->pixels[i] > 30 ? 255 : 0;
            warmap::SetOriginalShape(os->width, os->height, std::move(labels));
        }
    }

    std::shared_ptr<const warmap::Geography> FrontEnd::OriginalEarthPreview()
    {
        auto g = std::make_shared<warmap::Geography>(warmap::OriginalGeography());
        ActivateEarth(std::nullopt);
        if (const IndexedImage* os = res.GetFrame(warmap::SectorMapGType))
        {
            g->width = os->width;
            g->height = os->height;
            g->sectorMap = os->pixels;
            g->labels.resize(os->pixels.size());
            for (size_t i = 0; i < os->pixels.size(); i++) g->labels[i] = os->pixels[i] >= 1 && os->pixels[i] <= 30 ? os->pixels[i] : 0;
            for (int s = 0; s <= warmap::SectorCount; s++) g->pointOf[size_t(s)] = s - 1;
        }
        loadedGroup = -1;
        return g;
    }

    std::unique_ptr<Screen> FrontEnd::EarthEditor()
    {
        const skirmish::Settings s = EarthChoices();
        earthWanted = skirmish::Describe(s);
        PumpEarthPreview();
        auto text = [&](int id) { return res.String(id); };
        auto fill = [&](int id, const std::string& v) { return enginetext::FillText(text(id), v); };
        auto m = std::make_unique<EarthMenu>(CmdEarthEditor, res, settings.colours, MenuBackdrop, res.Human() ? 0x2F6 : 0x2F7, 0);
        m->mirrorLayout = ini.GetInt("Editor", "Mirror layout", 0) != 0;     // (round 503, the drawing's two)
        m->flipLayout = ini.GetInt("Editor", "Flip layout", 0) != 0;
        m->AddHeadingText(text(enginetext::EeMenu));
        m->shown = &earthShown;
        m->busy = &earthBusy;
        m->theme = std::clamp(ini.GetInt("Editor", "Theme", 0), 0, 1);     // (round 498, the drawing's T)
        m->humanLook = res.Human();
        // (round 457) the preview's view: its own ([Editor] "Preview view", 0 or 1), else the drawing's (Earth view)
        {
            const int own = ini.GetInt("Editor", "Preview view", -1);
            m->view = own >= 0 ? std::min(own, 2) : std::clamp(ini.GetInt("Editor", "Earth view", 0), 0, 2);
            m->painted = &earthPainted;         // (round 495: the war map's own look, 2)
            m->paintedOf = &earthPaintedOf;
        }
        m->status = !earthStatus.empty() ? earthStatus : text(enginetext::EeHelp);
        // (round 451) a drawn earth: the rows that make an earth from the seed don't change it
        if (earthStatus.empty() && !s.drawn.empty()) m->status = text(enginetext::DrDrawnNote);
        m->making = text(enginetext::EeMaking);
        m->scaleNote = text(enginetext::MsFar);
        const warmap::EarthSettings e = warmap::EarthOf(s);
        const std::string random = text(enginetext::SkRandom);
        m->AddButtonText(CmdEarthStep, fill(enginetext::EeSeed, skirmish::Code(s.seed)), Seed);
        if (s.sectors == 0)
        {
            // (round 384) the original's earth: its 30 sectors shown; nothing of its shape to change here
            m->AddButtonText(CmdEarthStep, fill(enginetext::MvSectors, text(enginetext::EeOriginalEarth)), Sectors);
            if (earthStatus.empty()) m->status = text(enginetext::EeOriginalAbout);
            // (round 393, the owner: "a translate to new format button") the British Isles made again as a made earth:
            // its land and its 30 sectors' middles, a place to start a map from
            m->AddButtonText(CmdEarthTranslate, text(enginetext::EeTranslate));
            m->AddButtonText(CmdEarthFiles, text(enginetext::EeFiles));
            m->AddButtonText(CmdEarthPlay, text(enginetext::EePlay));
            m->AddBottomButton(earthFrom, 0x40F);
            m->SetPrevious(earthFrom);
            m->FocusRow(earthFocus);
            return m;
        }
        m->AddButtonText(CmdEarthStep, fill(enginetext::MvSectors, s.sectors < 0 ? random : std::to_string(s.sectors)), Sectors);
        m->AddButtonText(CmdEarthStep, fill(enginetext::EeSize, std::to_string(e.width) + " x " + std::to_string(e.height)), Width);
        m->AddButtonText(CmdEarthStep, fill(enginetext::EeLand, std::to_string(e.land) + "%"), Land);
        m->AddButtonText(CmdEarthStep, fill(enginetext::EeIslands, std::to_string(e.islands)), Islands);
        m->AddButtonText(CmdEarthStep, fill(enginetext::EeRough, std::to_string(e.rough)), Rough);
        m->AddButtonText(CmdEarthStep, fill(enginetext::EeLands, text(s.lands == skirmish::ProceduralLands ? enginetext::EeLandsProcedural : s.lands == 4 ? enginetext::EeLandsVillages : s.lands == 3 ? enginetext::EeLandsTowns : s.lands == 2 ? enginetext::EeLandsScenery : s.lands ? enginetext::EeLandsMade : enginetext::EeLandsOriginal)), Lands);
        // (round 567, V034-PLAN.md 5.9) the borrowed battle maps dealt by size (mapscale=1), or as before
        m->AddButtonText(CmdEarthStep, fill(enginetext::MsRow, text(s.mapScale ? enginetext::MsBySize : enginetext::MsDealt)), MapScale);
        // (round 570, V034-PLAN.md 5.5 / 5.9) a made battle map's size (mapgrow=, made maps only): 100% the borrowed map's
        // (round 640, docs/PROCEDURAL-MAPS.md) procedural battle maps alike with the war map's earth (landmatch=)
        if (s.lands == skirmish::ProceduralLands)
            m->AddButtonText(CmdEarthStep, fill(enginetext::EeLandMatch, text(s.landMatch ? enginetext::MoOn : enginetext::MoOff)), LandMatch);
        if (s.lands && s.lands != skirmish::ProceduralLands)
            m->AddButtonText(CmdEarthStep, fill(enginetext::MgRow, s.mapGrow > 100 ? std::to_string(s.mapGrow) + "%" : text(enginetext::MgSame)), MapGrow);
        // (round 611, TASKLIST A6f) railways between the sectors (rails=): the share of the land links that carry one
        m->AddButtonText(CmdEarthStep, fill(enginetext::EeRails, s.rails ? std::to_string(s.rails) + "%" : text(enginetext::EeNone)), Rails);
        m->SetLastTip(text(enginetext::EeRailsTip));
        // (round 378, docs/FRACTALS.md) a fractal over the earth: which, then what it does and how strongly
        m->AddButtonText(CmdEarthStep, fill(enginetext::EeFractal, s.fractal.empty() ? text(enginetext::EeNone) : s.fractal), Fractal);
        if (!s.fractal.empty())
        {
            const int use = std::clamp(s.fractalUse, 0, 2);
            const std::string how = text(use == 0 ? enginetext::EeFractalLand : use == 1 ? enginetext::EeFractalSea : enginetext::EeFractalBorders);
            m->AddButtonText(CmdEarthStep, enginetext::FillText(how, std::to_string(s.fractalPower ? s.fractalPower : 50) + "%"), FractalHow);
        }
        // (round 379: the war map editor; round 451: drawn by hand, its points' reshaping a button on it)
        m->AddButtonText(CmdEarthDraw, text(enginetext::EeMapEditor));
        // (round 378: the files' rows on a menu of their own, so the editor fits 640 x 480)
        m->AddButtonText(CmdEarthFiles, text(enginetext::EeFiles));
        m->warn = earthWarn;
        m->AddButtonText(CmdEarthPlay, text(enginetext::EePlay));
        m->AddBottomButton(earthFrom, 0x40F);      // (round 398, TASKLIST A4: back to where it was opened from)
        m->SetPrevious(earthFrom);
        m->FocusRow(earthFocus);
        return m;
    }

    // (round 378) the earth's files: a seed file read, its seed or itself dumped, its battle maps packed for the
    // original game; each goes back to the editor, its status under the earth
    std::unique_ptr<Screen> FrontEnd::EarthFilesMenu(const std::string& warning)
    {
        auto text = [&](int id) { return res.String(id); };
        auto m = NewMenu(CmdEarthFiles);
        m->AddHeadingText(text(enginetext::EeFiles));
        const auto seedFiles = SeedFiles(files);
        m->AddButtonText(CmdEarthFile, enginetext::FillText(text(enginetext::EeFile), seedFiles.empty() ? text(enginetext::EeNone) : std::to_string(seedFiles.size())));
        m->AddButtonText(CmdSeedBook, enginetext::FillText(text(enginetext::SbSaved), std::to_string(SavedSeeds().size())), 10000);   // (round 507)
        m->AddButtonText(CmdEarthDumpSeed, text(enginetext::EeDumpSeed));
        m->AddButtonText(CmdEarthDumpMod, text(enginetext::EeDumpMod));
        m->AddButtonText(CmdEarthPack, text(enginetext::EePack));
        if (!warning.empty()) m->AddTextBlock(m->WrapBlock(warning));     // (round 493: what packing changes, said first)
        m->AddButtonText(CmdEarthExplain, text(enginetext::EeExplain), 0);     // (round 394, TASKLIST A5)
        m->AddButtonText(CmdEditors, text(enginetext::DrEditors), 0);          // (round 453: every editor, a key each)
        // (round 389) how many earths and maps there are to make, the original's and WoW Engine's (core/StateSpace.h)
        {
            double o = 0, e = 0;
            statespace::Totals(statespace::Rows(), o, e);
            m->AddTextBlock(m->WrapBlock(enginetext::FillText(enginetext::FillText(text(enginetext::EeStateSpace), std::to_string(int(o + 0.5))), std::to_string(int(e + 0.5)))));
        }
        m->AddBottomButton(CmdEarthEditor, 0x40F);
        m->SetPrevious(CmdEarthEditor);
        if (!warning.empty()) m->FocusAt(5);       // (Pack, chosen again to go ahead; the heading is the first)
        return m;
    }

    // (round 379) a change kept: the line before on the history (the last 500), the new one kept and made
    void FrontEnd::EarthEdited(const skirmish::Settings& before, const skirmish::Settings& after)
    {
        const std::string was = skirmish::Describe(before), now = skirmish::Describe(after);
        if (was != now)
        {
            earthHistory.push_back(was);
            if (earthHistory.size() > 500) earthHistory.erase(earthHistory.begin());
        }
        KeepSkirmishChoices(after);
        earthWanted = now;
        PumpEarthPreview();
    }

    // the war map editor's picture painted again when a new earth has come (on the main thread: the pictures)
    void FrontEnd::PaintEarthIfShown()
    {
        // (round 495) the earth editor's preview too, when its view is the war map's own look (a made earth's)
        auto previewWar = [&] {
            if (!screen || screen->Id() != CmdEarthEditor || !earthShown || !earthShown->generated) return false;
            const int own = ini.GetInt("Editor", "Preview view", -1);
            return (own >= 0 ? own : ini.GetInt("Editor", "Earth view", 0)) == 2;
        };
        if (!screen || (screen->Id() != CmdEarthMap && !previewWar()) || !earthShown || earthPaintedOf == earthShown.get()) return;
        const auto started = SDL_GetTicks();
        earthPainted = PaintedEarth(*earthShown, earthShownLine);
        earthPaintedOf = earthShown.get();
        SDL_Log("Earth editor: the war map painted in %u ms", unsigned(SDL_GetTicks() - started));
    }

    std::unique_ptr<Screen> FrontEnd::EarthMapEditor()
    {
        earthWanted = skirmish::Describe(EarthChoices());
        PumpEarthPreview();
        auto m = std::make_unique<EarthMapScreen>(res, MenuBackdrop, res.Human() ? 0x2F6 : 0x2F7);
        m->SetFlip(ini.GetInt("Editor", "Flip layout", 0) != 0);      // (round 503, the drawing's Flip layout)
        m->shown = &earthShown;
        m->painted = &earthPainted;
        m->paintedOf = &earthPaintedOf;
        m->busy = &earthBusy;
        m->status = &earthStatus;
        m->help = res.String(enginetext::EeMapHelp);
        m->making = res.String(enginetext::EeMaking);
        m->theme = std::clamp(ini.GetInt("Editor", "Theme", 0), 0, 1);     // (round 498, the drawing's own setting)
        m->humanLook = res.Human();
        m->themeChosen = [this](int t) { ini.SetInt("Editor", "Theme", t); };
        // (round 500) the tool menu's names: the popup menus' own Cancel, then the [Keys] screen's names for the keys
        m->toolLabels = { res.String(0x476), res.String(enginetext::KyMapUndo), res.String(enginetext::KyMapAdd),
                          res.String(enginetext::KyMapCut), res.String(enginetext::KyMapMerge), res.String(enginetext::KyMapLarger),
                          res.String(enginetext::KyMapNewSeed), res.String(enginetext::KyMapSide), res.String(enginetext::KyMapReset),
                          res.String(enginetext::DrBack) };
        m->SetPrevious(CmdEarthEditor);
        return m;
    }

    // (round 451) the war map drawn by hand: started from the earth as it stands (made, drawn or the original's)
    std::unique_ptr<Screen> FrontEnd::EarthDrawEditor()
    {
        const std::string line = skirmish::Describe(EarthChoices());
        earthWanted = line;
        PumpEarthPreview();
        std::shared_ptr<const warmap::Geography> g = earthShownLine == line ? earthShown : nullptr;
        if (!g)
        {
            // (made here and now: a drawing starts from the earth it's of, not the last one shown)
            KeepOriginalShape();
            auto parsed = skirmish::Parse(line);
            if (parsed && parsed->Multiverse())
            {
                skirmish::Settings t = *parsed;
                if (t.sectors < 0) t.sectors = 12;
                g = warmap::GenerateEarth(warmap::EarthOf(t));
            }
            else g = OriginalEarthPreview();
        }
        auto d = std::make_unique<EarthDrawScreen>(res, MenuBackdrop, res.Human() ? 0x2F6 : 0x2F7);
        d->W = g->width;
        d->H = g->height;
        d->labels.assign(size_t(d->W) * size_t(d->H), 0);
        for (size_t i = 0; i < d->labels.size() && i < g->labels.size(); i++)
            d->labels[i] = g->labels[i] <= warmap::SectorCapacity ? g->labels[i] : 0;     // (round 492: an earth's 31-50 too)
        // the original's border lines (its sector map's values past 30) are land of no sector: each given the sector
        // beside it, so the drawing has no sea lines through it
        if (!g->generated && g->sectorMap.size() == d->labels.size())
            for (int pass = 0; pass < 4; pass++)
                for (int y = 0; y < d->H; y++)
                    for (int x = 0; x < d->W; x++)
                    {
                        const size_t i = size_t(y) * size_t(d->W) + size_t(x);
                        if (d->labels[i] || g->sectorMap[i] <= 30) continue;
                        const int nx[4] = { x - 1, x + 1, x, x }, ny[4] = { y, y, y - 1, y + 1 };
                        for (int k = 0; k < 4 && !d->labels[i]; k++)
                            if (nx[k] >= 0 && ny[k] >= 0 && nx[k] < d->W && ny[k] < d->H) d->labels[i] = d->labels[size_t(ny[k]) * size_t(d->W) + size_t(nx[k])];
                    }
        d->radius = std::max(4, std::max(d->W, d->H) / 40);      // (round 454: a few screen pixels wide at the whole map, /120 before)
        // (round 492) an earth already past the original's 30 draws on up to the engine's most
        if (std::any_of(d->labels.begin(), d->labels.end(), [](uint8_t v) { return v > draw::OriginalMost && v <= draw::MostSectors; })) d->pic.most = draw::MostSectors;
        d->colour = d->Unused();     // (round 454: a new sector by default)
        // (round 453) the homes the earth has (a made earth's numbers are the drawing's, a drawn one's as drawn)
        d->homes = { uint8_t(std::clamp(g->humanHome, 0, warmap::SectorCapacity)), uint8_t(std::clamp(g->martianHome, 0, warmap::SectorCapacity)) };
        auto text = [&](int id) { return res.String(id); };
        d->names = { text(enginetext::DrAdd), enginetext::FillText(text(enginetext::DrShape), "50%"), text(enginetext::DrBrush), text(enginetext::DrFill), text(enginetext::DrNewSector), text(enginetext::DrPlace),
                     text(enginetext::DrBorder), text(enginetext::DrHomeHumans), text(enginetext::DrHomeMartians),
                     "", "",
                     text(enginetext::DrSplit), text(enginetext::DrMerge), text(enginetext::DrRemove), text(enginetext::DrEven), text(enginetext::DrShake),
                     text(enginetext::DrLock), text(enginetext::DrRenumber), "", "", "", text(enginetext::DrScripts),
                     text(enginetext::DrSmooth), text(enginetext::DrRoughen), text(enginetext::DrCoast), text(enginetext::DrMirror), "", text(enginetext::DrMove), "", "",
                     text(enginetext::DrUndo), text(enginetext::DrRedo), text(enginetext::DrWhole),
                     text(enginetext::DrMake), text(enginetext::DrReshape), text(enginetext::DrSeedEarth), text(enginetext::DrNewSeed),
                     text(enginetext::DrEditors), text(enginetext::DrBack) };
        d->homeSetText[0] = text(enginetext::DrHomeSetH);
        d->homeSetText[1] = text(enginetext::DrHomeSetM);
        d->newSeedText = text(enginetext::DrNewSeedDone);
        d->placedText = text(enginetext::DrPlaced);
        d->fullText = text(enginetext::DrFull);
        d->mostText = text(enginetext::DrMost);
        d->borderSeaText = text(enginetext::DrBorderSea);
        d->toolHelp = text(enginetext::DrToolHelp);
        d->addedText = text(enginetext::DrAdded);
        d->landOnlyText = text(enginetext::DrLandOnly);
        d->addHelp = text(enginetext::DrAddHelp);
        d->placeHelp = text(enginetext::DrPlaceHelp);
        d->borderHelp = text(enginetext::DrBorderHelp);
        d->shapeText = text(enginetext::DrShape);
        // (round 455) the sector tools, the wheel's toggles and the drawing scripts
        d->wheelText = text(enginetext::DrWheel);
        d->wheelNames = { text(enginetext::DrWheelZoom), text(enginetext::DrWheelAdd), text(enginetext::DrWheelGrow) };
        d->randomText = text(enginetext::DrRandom);
        d->onText = text(enginetext::DrOn);
        d->offText = text(enginetext::DrOff);
        d->pointText = text(enginetext::DrPoint);
        d->pointNames = { text(enginetext::DrPointMouse), text(enginetext::DrPointSelected) };
        d->moreText = text(enginetext::DrMore);
        d->lessText = text(enginetext::DrLess);
        d->splitText = text(enginetext::DrSplitDone);
        d->breakName = text(enginetext::DrBreak);
        d->breakText = text(enginetext::DrBreakDone);
        d->breakHelp = text(enginetext::DrBreakHelp);
        d->movedText = text(enginetext::DrMoved);
        d->moveHelp = text(enginetext::DrMoveHelp);
        d->mergedText = text(enginetext::DrMerged);
        d->removedText = text(enginetext::DrRemoved);
        d->evenText = text(enginetext::DrEvened);
        d->shakenText = text(enginetext::DrShaken);
        d->lockedText = text(enginetext::DrLocked);
        d->unlockedText = text(enginetext::DrUnlocked);
        d->renumberedText = text(enginetext::DrRenumbered);
        d->lockedNoText = text(enginetext::DrLockedNo);
        d->splitHelp = text(enginetext::DrSplitHelp);
        d->mergeHelp = text(enginetext::DrMergeHelp);
        d->removeHelp = text(enginetext::DrRemoveHelp);
        d->lockHelp = text(enginetext::DrLockHelp);
        d->wheelHelp = text(enginetext::DrWheelHelp);
        d->scriptRunText = text(enginetext::DrScriptRun);
        d->scriptBadText = text(enginetext::DrScriptBad);
        d->noScriptsText = text(enginetext::DrNoScripts);
        d->scriptsHeading = text(enginetext::DrScriptsHeading);
        d->sizeText = text(enginetext::DrSize);
        d->sizeInText = text(enginetext::DrSizeIn);
        d->sizeMapText = text(enginetext::DrSizeMap);
        d->sizeScreenText = text(enginetext::DrSizeScreen);
        d->viewText = text(enginetext::DrView);
        d->viewFlatText = text(enginetext::DrViewFlat);
        d->viewReliefText = text(enginetext::DrViewRelief);
        d->mirroredText = text(enginetext::DrMirrored);
        d->smoothHelp = text(enginetext::DrSmoothHelp);
        d->roughenHelp = text(enginetext::DrRoughenHelp);
        d->coastHelp = text(enginetext::DrCoastHelp);
        if (g->relief.size() == d->labels.size()) d->relief = g->relief;     // (round 456: the View's relief)
        // (round 457, the owner: "your general setting for the preview type stays recorded") the View as last chosen
        d->viewWarText = text(enginetext::DrViewWar);
        d->theme = std::clamp(ini.GetInt("Editor", "Theme", 0), 0, 1);     // (round 496)
        d->humanLook = res.Human();
        d->themeChosen = [this](int t) { ini.SetInt("Editor", "Theme", t); };
        d->cancelText = res.String(0x476);     // (round 499: the popup menus' own Cancel)
        // (round 495) the war map's own look, for a made earth (painted when it's first asked for)
        if (g->generated)
        {
            d->warLabels = d->labels;
            d->paintWar = [this, g] { return PaintedEarth(*g); };
        }
        d->viewMode = std::clamp(ini.GetInt("Editor", "Earth view", 0), 0, 2);
        if ((d->viewMode == 1 && d->relief.empty()) || (d->viewMode == 2 && !d->WarView())) d->viewMode = 0;
        d->viewChosen = [this](int v) { ini.SetInt("Editor", "Earth view", v); };
        if (earthZoomFrom.w > 0 && ini.GetInt("Editor", "Zoom into the drawing", 0) > 0)
        {
            d->zoomFrom = earthZoomFrom;
            d->zoomMs = std::clamp(ini.GetInt("Editor", "Zoom into the drawing", 0), 50, 3000);
            d->zoomStart = SDL_GetTicks();
        }
        earthZoomFrom = Rect{};
        d->mirrorLayout = ini.GetInt("Editor", "Mirror layout", 0) != 0;
        d->flipLayout = ini.GetInt("Editor", "Flip layout", 0) != 0;
        d->NameToggles();
        for (const auto& path : TextFilesIn(files, "Multiverse\\Scripts"))
        {
            std::ifstream in(path, std::ios::binary);
            std::string body((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
            d->scripts.push_back({ path.stem().string(), body });
        }
        d->randomState = uint32_t(std::hash<std::string>{}(line)) | 1u;
        d->tool = EarthDrawScreen::Add;      // (round 454, the owner: Add sector the default tool)
        d->help = text(enginetext::DrHelp);
        d->statusText = text(enginetext::DrStatus);
        d->seaText = text(enginetext::DrSea);
        d->sectorText = text(enginetext::DrSectorN);
        d->unsavedText = text(enginetext::DrUnsaved);
        // the whole earth in view, the window's size known once it's drawn (the 640 x 480's until then)
        d->SetPrevious(CmdEarthEditor);
        return d;
    }

    std::optional<Command> FrontEnd::EarthWheel(int steps)
    {
        // (round 382) in the war map editor, the wheel over a sector grows or shrinks it
        if (screen && screen->Id() == CmdEarthMap)
        {
            auto* m = static_cast<EarthMapScreen*>(screen.get());
            int ex, ey;
            if (steps == 0 || m->mouseX < 0 || !m->ToEarth(m->mouseX, m->mouseY, ex, ey)) return std::nullopt;
            const int s = m->SectorAt(ex, ey);
            if (s <= 0 || s > warmap::SectorCapacity) return std::nullopt;
            const bool side = (SDL_GetModState() & SDL_KMOD_SHIFT) != 0;     // (round 383: Shift, all of its side)
            return Command{ CmdEarthGrow, (earthShown->pointOf[size_t(s)] << 8) | (side ? 2 : 0) | (steps > 0 ? 1 : 0) };
        }
        if (screen && screen->Id() == CmdEarthDraw)     // (round 451: the drawing zoomed about the mouse)
        {
            // (round 455) or adds, takes out, grows and shrinks sectors (the bar's Wheel)
            static_cast<EarthDrawScreen*>(screen.get())->Wheel(steps);
            return std::nullopt;
        }
        if (!screen || screen->Id() != CmdEarthEditor) return std::nullopt;
        return static_cast<EarthMenu*>(screen.get())->Step(steps);
    }

    // (round 507, V034-PLAN.md 2.6, TASKLIST A5 / X6) every seed the game has kept, newest first: the skirmish history,
    // the last record, the lines beside the Multiverse saves (newest saved first), the seed files (the game's and the mods')
    std::vector<seedbook::Saved> FrontEnd::SavedSeeds() const
    {
        namespace fs = std::filesystem;
        std::vector<seedbook::Saved> book;
        const fs::path saves = SaveFolder();
        // (round 572, the owner: "favourite seeds or recent seeds the system has seen") the favourites first (F in a
        // demo battle), then the games played, then the demo battles seen
        seedbook::AddHistory(book, ReadFileText(saves / "Favourites.txt"), "favourite");
        seedbook::AddHistory(book, ReadFileText(saves / "Skirmish.txt"));
        seedbook::AddRecord(book, ReadFileText(saves / "Skirmish.rec"), "Skirmish.rec");
        seedbook::AddHistory(book, ReadFileText(saves / "Demos.txt"), "seen");
        std::vector<std::pair<fs::file_time_type, fs::path>> lines;
        for (const fs::path& folder : { files.Root() / "GameSave", saves })
        {
            std::error_code ec;
            if (!fs::is_directory(folder, ec)) continue;
            for (const auto& e : fs::directory_iterator(folder, ec))
                if (e.is_regular_file(ec) && e.path().extension() == ".multiverse") lines.emplace_back(e.last_write_time(ec), e.path());
        }
        std::sort(lines.begin(), lines.end(), [](const auto& a, const auto& b) { return a.first > b.first; });
        for (const auto& [when, path] : lines) seedbook::AddLineFile(book, ReadFileText(path), path.stem().string());
        for (const fs::path& f : SeedFiles(files)) seedbook::AddLineFile(book, ReadFileText(f), f.filename().string());
        return book;
    }

    std::unique_ptr<Screen> FrontEnd::SeedBookMenu(int target, int page)
    {
        const auto book = SavedSeeds();
        auto m = NewMenu(CmdSeedBook);
        const int per = PageRows(6, "Seeds");
        const int pages = std::max(1, int((book.size() + size_t(per) - 1) / size_t(per)));
        page = std::clamp(page, 0, pages - 1);
        m->AddHeadingText(res.String(enginetext::SbHeading) + (pages > 1 ? " " + std::to_string(page + 1) + "/" + std::to_string(pages) : std::string()));
        // (round 508) the chains first, for the Skirmish menu (a chain is games played, not a seed for a box)
        if (target == 0) m->AddButtonText(CmdSeedChains, enginetext::FillText(res.String(enginetext::ScChains), std::to_string(SeedChainFiles().size())), 0);
        if (book.empty()) m->AddTextBlock(m->WrapBlock(res.String(enginetext::SbNone)));
        for (size_t i = size_t(page) * size_t(per); i < book.size() && i < size_t(page + 1) * size_t(per); i++)
        {
            // the row: the line without its version and "seed=" (the code first, then what it makes); the tip: where
            // it was found and the whole line
            m->AddButtonText(CmdSeedPick, seedbook::Summary(book[i]), target * 100000 + int(i));
            m->SetLastTip(book[i].from + ": " + book[i].line);
        }
        if (pages > 1) m->AddButtonText(CmdSeedBook, res.String(enginetext::EdMoreTypes), target * 10000 + (page + 1) % pages);
        const int back = target == 1 ? CmdEarthFiles : target == 2 ? CmdCampaignMakerMenu : 0x9049;    // (the Skirmish menu's More choices)
        m->AddBottomButton(back, 0x40F);
        m->SetPrevious(back);
        return m;
    }

    // (round 508, V034-PLAN.md 2.6) the chains: the player's own (SaveGame\Chains) first, then the game's and each mod's
    // (Multiverse\Chains), each a text file of seed lines
    std::vector<std::filesystem::path> FrontEnd::SeedChainFiles() const
    {
        namespace fs = std::filesystem;
        std::vector<fs::path> out;
        std::error_code ec;
        const fs::path mine = SaveFolder() / "Chains";
        if (fs::is_directory(mine, ec))
        {
            for (const auto& e : fs::directory_iterator(mine, ec))
                if (e.is_regular_file(ec) && e.path().extension() == ".txt") out.push_back(e.path());
            std::sort(out.begin(), out.end());
        }
        for (const fs::path& f : TextFilesIn(files, "Multiverse\\Chains")) out.push_back(f);
        // (a file without a seed line isn't a chain)
        std::erase_if(out, [](const fs::path& f) { return seedbook::ChainLines(ReadFileText(f)).empty(); });
        return out;
    }

    std::unique_ptr<Screen> FrontEnd::SeedChainsMenu(int page, const std::string& note)
    {
        const auto chains = SeedChainFiles();
        auto m = NewMenu(CmdSeedChains);
        const int per = PageRows(6, "Seeds");
        const int pages = std::max(1, int((chains.size() + size_t(per) - 1) / size_t(per)));
        page = std::clamp(page, 0, pages - 1);
        m->AddHeadingText(res.String(enginetext::ScHeading) + (pages > 1 ? " " + std::to_string(page + 1) + "/" + std::to_string(pages) : std::string()));
        if (!note.empty()) m->AddTextBlock(m->WrapBlock(note));
        if (chains.empty()) m->AddTextBlock(m->WrapBlock(res.String(enginetext::ScNone)));
        for (size_t i = size_t(page) * size_t(per); i < chains.size() && i < size_t(page + 1) * size_t(per); i++)
        {
            const auto lines = seedbook::ChainLines(ReadFileText(chains[i]));
            m->AddButtonText(CmdChainPlay, enginetext::FillText(enginetext::FillText(res.String(enginetext::ScRow), chains[i].stem().string()), std::to_string(lines.size())), int(i));
            m->SetLastTip(chains[i].string());
        }
        if (pages > 1) m->AddButtonText(CmdSeedChains, res.String(enginetext::EdMoreTypes), (page + 1) % pages);
        m->AddBottomButton(CmdSeedBook, 0x40F);
        m->SetPrevious(CmdSeedBook);
        return m;
    }

    // a chain's game started as the Skirmish menu would start it, its line kept as the menu's choices
    void FrontEnd::PlayChainGame(int at)
    {
        if (at < 0 || size_t(at) >= chainLines.size()) { chainAt = -1; return; }
        const auto parsed = skirmish::Parse(chainLines[size_t(at)]);
        if (!parsed) { chainAt = -1; return; }
        chainAt = at;
        SDL_Log("Seeds: the chain %s, game %d of %zu: %s", chainName.c_str(), at + 1, chainLines.size(), chainLines[size_t(at)].c_str());
        KeepSkirmishChoices(*parsed);
        StartSkirmish(*parsed);
    }

    bool FrontEnd::SeedBookCommand(const Command& command)
    {
        switch (command.id)
        {
        case CmdSeedChains:
            ShowMenu(SeedChainsMenu(command.param), CmdSeedBook);
            return true;
        case CmdChainPlay:
        {
            const auto chains = SeedChainFiles();
            if (command.param < 0 || size_t(command.param) >= chains.size()) return true;
            chainLines = seedbook::ChainLines(ReadFileText(chains[size_t(command.param)]));
            chainResults.assign(chainLines.size(), -1);
            chainName = chains[size_t(command.param)].stem().string();
            PlayChainGame(0);
            return true;
        }
        case CmdChainNext:
            PlayChainGame(chainAt + 1);
            return true;
        case CmdChainAdd:
        {
            // the game just played, as the result screen shows it, added to the end of My chain.txt
            if (!skirmishLast) return true;
            std::error_code ec;
            const std::filesystem::path folder = SaveFolder() / "Chains";
            std::filesystem::create_directories(folder, ec);
            const std::filesystem::path file = folder / "My chain.txt";
            const std::string line = skirmish::Describe(*skirmishLast);
            const auto had = seedbook::ChainLines(ReadFileText(file));
            if (std::find(had.begin(), had.end(), line) == had.end())
            {
                std::ofstream out(file, std::ios::binary | std::ios::app);
                if (had.empty()) out << "# A seed chain (round 508): a seed line a line, played one after another (Skirmish, More choices, Saved seeds, Seed chains)\r\n";
                out << line << "\r\n";
            }
            SDL_Log("Seeds: %s added to %s", line.c_str(), file.string().c_str());
            ShowMenu(SeedChainsMenu(0, enginetext::FillText(res.String(enginetext::ScAdded), file.filename().string())), CmdSeedBook);
            return true;
        }
        default: break;
        }
        if (command.id == CmdSeedBook)
        {
            ShowMenu(SeedBookMenu(command.param / 10000, command.param % 10000), 0);
            return true;
        }
        if (command.id != CmdSeedPick) return false;
        const int target = command.param / 100000, at = command.param % 100000;
        const auto book = SavedSeeds();
        if (at < 0 || size_t(at) >= book.size()) return true;
        const auto parsed = skirmish::Parse(book[size_t(at)].line);
        if (!parsed) return true;
        SDL_Log("Seeds: %s loaded into %s", book[size_t(at)].line.c_str(), target == 1 ? "the earth editor" : target == 2 ? "the campaign maker" : "the skirmish menu");
        if (target == 2)
        {
            makerSeed = parsed->seed;
            Show(CampaignMakerMenu());
        }
        else if (target == 1)
        {
            // the earth's keys from the line, the player's own (side, hour, size, balance, weapons) kept, as a seed file
            skirmish::Settings keep = SkirmishChoices(), s = *parsed;
            s.faction = keep.faction; s.hour = keep.hour; s.size = keep.size; s.balance = keep.balance; s.neutral = keep.neutral;
            s.generation[0] = keep.generation[0]; s.generation[1] = keep.generation[1];
            EarthEdited(EarthChoices(), s);
            earthStatus = enginetext::FillText(res.String(enginetext::SbLoaded), skirmish::Code(s.seed));
            earthFocus = -1;
            ShowMenu(EarthEditor(), earthFrom);
        }
        else
        {
            KeepSkirmishChoices(*parsed);       // the whole line: its kind and every choice as it was played
            ShowMenu(SkirmishMenu(), CmdMainMenu);
        }
        return true;
    }

    bool FrontEnd::EarthCommand(const Command& command)
    {
        if (SeedBookCommand(command)) return true;
        auto reshow = [&](int focus) { earthFocus = focus; ShowMenu(EarthEditor(), earthFrom); };
        switch (command.id)
        {
        case CmdEarthEditor:
            // (round 398, TASKLIST A4) opened from outside its own screens: where from, so its back button and Escape
            // go there (the save editor, else the skirmish menu)
            if (screen && screen->Id() == 0x9028) earthFrom = 0x9028;
            else if (screen && (screen->Id() < 0x9054 || screen->Id() > 0x9070)) earthFrom = CmdSkirmishMenu;
            earthStatus.clear();
            reshow(-1);
            return true;
        case CmdEarthFiles:
            originalWarned.clear();
            ShowMenu(EarthFilesMenu(), CmdEarthEditor);
            return true;
        case CmdEarthStep:
        {
            skirmish::Settings s = EarthChoices();
            const int field = command.param % 100, dir = command.param >= 100 ? -1 : 1;
            warmap::EarthSettings e = warmap::EarthOf(s);
            auto step = [&](int value, int by, int lo, int hi) { return std::clamp(value + by * dir, lo, hi); };
            switch (field)
            {
            case Seed: s.seed += uint64_t(int64_t(dir)); break;
            case Sectors:
                // (round 384) the original's earth below the made ones' least: 0, then 2 to 30
                if (s.sectors < 0) s.sectors = 12;
                else if (s.sectors == 0) s.sectors = dir > 0 ? skirmish::MinSectors : skirmish::MaxSectors;
                else if ((s.sectors == skirmish::MinSectors && dir < 0) || (s.sectors == skirmish::MaxSectors && dir > 0)) s.sectors = 0;
                else s.sectors = step(s.sectors, 1, skirmish::MinSectors, skirmish::MaxSectors);
                break;
            case Width:
            case Height:
            {
                // (round 379) the size, its shape kept, the moved points with it
                const double f = dir > 0 ? 1.1 : 1 / 1.1;
                auto moves = warmap::ParseMoves(s.moves);
                s.width = std::clamp(int(e.width * f), 600, 4096);
                s.height = std::clamp(int(e.height * f), 600, 4096);
                for (auto& m : moves) { m.x = std::clamp(int(m.x * double(s.width) / e.width), 0, s.width - 1); m.y = std::clamp(int(m.y * double(s.height) / e.height), 0, s.height - 1); }
                s.moves = warmap::MovesText(moves);
                break;
            }
            case Land: s.land = step(e.land, 2, 10, 80); break;
            case Islands: s.islands = step(e.islands, 5, 0, 100); break;
            case Rough: s.rough = step(e.rough, 5, 1, 100); break;
            case Lands: s.lands = (s.lands + 1) % (skirmish::MaxLands + 1); break;     // (round 534: 2 made with scenery; round 539: 3 its towns moved; round 541: 4 new villages; round 640: 5 procedural)
            case LandMatch: s.landMatch = s.landMatch ? 0 : 1; break;      // (round 640)
            case MapScale: s.mapScale = s.mapScale ? 0 : 1; break;      // (round 567)
            case Rails: s.rails = ((s.rails / 25 + (dir < 0 ? 4 : 1)) % 5) * 25; break;      // (round 611: none, 25, 50, 75, 100%)
            case MapGrow: s.mapGrow = s.mapGrow + 25 * dir > 200 ? 100 : s.mapGrow + 25 * dir < 100 ? 200 : s.mapGrow + 25 * dir; break;     // (round 570: 100-200, round)
            case Fractal:
            {
                // (round 378) none, then each template in turn
                const auto& all = fractal::Templates();
                int at = -1;
                for (size_t k = 0; k < all.size(); k++) if (all[k].name == s.fractal) at = int(k);
                const int n = int(all.size()) + 1;
                at = ((at + 1 + dir) % n + n) % n - 1;
                s.fractal = at < 0 ? std::string() : all[size_t(at)].name;
                break;
            }
            case FractalHow:
            {
                // what it does and how strongly, as one row: each use from 10% to 100%, then the next use
                const int power = s.fractalPower ? s.fractalPower : 50;
                int k = s.fractalUse * 10 + std::clamp((power + 5) / 10, 1, 10) - 1 + dir;
                k = (k % 30 + 30) % 30;
                s.fractalUse = k / 10;
                s.fractalPower = (k % 10 + 1) * 10;
                if (s.fractalPower == 50) s.fractalPower = 0;
                break;
            }
            default: break;
            }
            EarthEdited(EarthChoices(), s);
            earthStatus.clear();
            // (the row stays focused, so the wheel goes on stepping it)
            reshow(screen ? static_cast<int>(static_cast<EarthMenu*>(screen.get())->Row()) : -1);
            return true;
        }
        case CmdEarthFile:
        {
            const auto seedFiles = SeedFiles(files);
            if (!seedFiles.empty())
            {
                earthFileAt = (earthFileAt + 1) % int(seedFiles.size());
                const std::filesystem::path& f = seedFiles[size_t(earthFileAt)];
                std::string line = ReadFileText(f);
                while (!line.empty() && (line.back() == '\n' || line.back() == '\r' || line.back() == ' ')) line.pop_back();
                if (auto parsed = skirmish::Parse(line); parsed && parsed->Multiverse())
                {
                    skirmish::Settings keep = SkirmishChoices();
                    skirmish::Settings s = *parsed;
                    s.faction = keep.faction; s.hour = keep.hour; s.size = keep.size; s.balance = keep.balance; s.neutral = keep.neutral;
                    s.generation[0] = keep.generation[0]; s.generation[1] = keep.generation[1];
                    KeepSkirmishChoices(s);
                    earthStatus = enginetext::FillText(res.String(enginetext::EeFile), f.filename().string());
                }
                else earthStatus = f.filename().string() + ": ?";
            }
            reshow(-1);
            return true;
        }
        case CmdEarthDumpSeed:
        case CmdEarthDumpMod:
        {
            const skirmish::Settings s = EarthChoices();
            std::string where;
            const bool ok = command.id == CmdEarthDumpSeed ? DumpEarthSeed(s, where) : DumpEarthMod(s, where);
            earthStatus = ok ? enginetext::FillText(res.String(enginetext::EeWritten), where) : where;
            earthWarn = false;
            reshow(-1);
            return true;
        }
        case CmdEarthPack:
        {
            // (round 376, docs/MULTIVERSE.md "For the original game") the 30 sectors' battle maps made from the seed
            // into a MAPS.WoW and their scenery kept off the new water, in Multiverse\For the original game\<code>
            if (packJob) return true;
            const skirmish::Settings s = EarthChoices();
            // (round 493) what packing changes by itself said first; chosen again, it packs
            // (the warning's shown in the Files menu, Pack still chosen, so a second Enter goes ahead)
            {
                std::string note;
                if (OriginalExportWarn("pack", res.String(enginetext::ExPack), note))
                {
                    ShowMenu(EarthFilesMenu(note), CmdEarthEditor);
                    return true;
                }
            }
            namespace fs = std::filesystem;
            auto mapsFile = files.Resolve("MAPS\\MAPS.WoW");
            if (!mapsFile)
            {
                earthStatus = "MAPS\\MAPS.WoW ?";
                earthWarn = true;
                reshow(-1);
                return true;
            }
            std::map<int, std::string> maps = sectorMaps;
            // (the table's read as a game starts: from the menus, read here)
            if (maps.empty())
                if (auto obj = files.Resolve("OBJ.ojd"))
                {
                    try { maps = ObjOjd::LoadSectorMaps(ReadFileBytes(*obj)); }
                    catch (const std::exception&) {}
                }
            std::map<int, fs::path> nsb;
            for (int sector = 1; sector <= 30; sector++)
                if (auto f = files.Resolve("DAT\\" + std::to_string(sector) + ".nsb")) nsb[sector] = *f;
            const fs::path out = files.Root() / "Multiverse" / "For the original game" / skirmish::Code(s.seed);
            auto job = std::make_shared<PackJob>();
            job->where = out.string();
            packJob = job;
            earthStatus = enginetext::FillText(res.String(enginetext::EePacking), "1");
            earthWarn = false;
            const std::string line = skirmish::Describe(s);
            // (round 649, docs/PROCEDURAL-MAPS.md phase 13) an earth with procedural battle maps packs procedural maps:
            // the line's generator and sub-seeds, the bases' sites from AI.ojd
            std::optional<package::Procedural> procedural;
            if (s.lands == skirmish::ProceduralLands)
            {
                procedural.emplace();
                procedural->version = s.mapGen;
                procedural->sectorSeeds = s.sectorSeeds;
                if (auto ai = files.Resolve("AI.ojd")) procedural->aiOjd = ReadFileBytes(*ai);
            }
            auto work = [job, s, line, from = *mapsFile, maps, nsb, out, procedural] {
                std::string failed;
                std::vector<std::string> notes;
                try
                {
                    Archive a(from);
                    std::vector<std::pair<std::string, std::vector<uint8_t>>> entries;
                    for (size_t i = 0; i < a.Entries().size(); i++) entries.emplace_back(a.Entries()[i].name, a.Read(i, true));
                    const package::Result r = package::PackMaps(entries, s.seed,
                        [&](int sector) { auto it = maps.find(sector); return it == maps.end() ? std::string() : it->second; },
                        [](int sector) { return warmap::OriginalGeography().landlocked[size_t(sector)]; },
                        [&](int sector) -> std::optional<std::vector<uint8_t>> {
                            auto it = nsb.find(sector);
                            if (it == nsb.end()) return std::nullopt;
                            return ReadFileBytes(it->second);
                        },
                        [&](int sector) { std::lock_guard<std::mutex> guard(job->lock); job->sector = sector; },
                        procedural ? &*procedural : nullptr);
                    std::error_code ec;
                    fs::create_directories(out / "MAPS", ec);
                    fs::create_directories(out / "DAT", ec);
                    auto write = [](const fs::path& to, const std::vector<uint8_t>& bytes) {
                        std::ofstream o(to, std::ios::binary);
                        o.write(reinterpret_cast<const char*>(bytes.data()), std::streamsize(bytes.size()));
                        return bool(o);
                    };
                    if (!write(out / "MAPS" / "MAPS.WoW", r.maps)) failed = "can't write " + (out / "MAPS" / "MAPS.WoW").string();
                    for (const auto& [sector, bytes] : r.scenery) write(out / "DAT" / (std::to_string(sector) + ".nsb"), bytes);
                    std::ofstream readme(out / "README.txt", std::ios::binary);
                    readme << "WoW Engine - a Multiverse earth's battle maps, for the original game\r\n"
                              "===================================================================\r\n\r\n"
                              "Written by the earth editor (Skirmish, Experimental: Multiverse, Earth, Pack for the original game)\r\n"
                              "from the earth\r\n\r\n    " << line << "\r\n\r\n"
                              "MAPS\\MAPS.WoW holds each of the 30 sectors' battle maps (LANDnn.CLS and .ATM) made from its seed, as WoW\r\n"
                              "Engine makes them, and both sides' mini-maps of them (HMINnn and MMINnn.SPR); everything else in it is the\r\n"
                              "game's own. DAT\\<sector>.nsb is each sector's scenery without its bridges and without what would stand in\r\n"
                              "the new water. To play them in the original game (or WoWRevived): keep a copy of the game's MAPS and DAT\r\n"
                              "folders, then copy these over them. The original reads its maps only from MAPS.WoW, so the whole archive\r\n"
                              "goes. The war map is the original's: its sectors and their shapes are in WoW.exe (ENGINE_LIMITS.md).\r\n";
                    if (procedural)
                        readme << "\r\nThe battle maps are procedural (lands=5): each made wholly from the seed, its hills, water, fields,\r\n"
                                  "woods, roads, towns and scenery its own; the entry points and the bases' sites are the original's.\r\n"
                                  "DAT\\<sector>.nsb is each map's own scenery.\r\n";
                    for (const std::string& n : r.notes) readme << "\r\nBeyond the original: " << n;
                    notes = r.notes;
                }
                catch (const std::exception& e) { failed = e.what(); }
                std::lock_guard<std::mutex> guard(job->lock);
                job->failed = failed;
                job->notes = std::move(notes);
                job->done = true;
            };
            // (WOWENGINE_EARTH_SYNC=1, the developer's: at once, for the headless checks)
            if (const char* sync = std::getenv("WOWENGINE_EARTH_SYNC"); sync && *sync == '1') { work(); PumpEarthPack(); return true; }
            std::thread(std::move(work)).detach();
            reshow(-1);
            return true;
        }
        case CmdEarthPick:
        {
            const int mx = command.param / 8192, my = command.param % 8192;
            const warmap::Geography* g = earthShown.get();
            if (!g || mx >= g->width || my >= g->height) return true;
            if (earthPicked < 0)
            {
                const int s = g->labels[size_t(my) * size_t(g->width) + size_t(mx)];
                if (s <= 0) return true;
                earthPicked = g->pointOf[size_t(s)];
                earthStatus = enginetext::FillText(res.String(enginetext::EePicked), g->names[size_t(s)]);
            }
            else
            {
                skirmish::Settings s = EarthChoices();
                auto moves = warmap::ParseMoves(s.moves);
                std::erase_if(moves, [&](const warmap::EarthSettings::Move& m) { return m.point == earthPicked; });
                moves.push_back({ earthPicked, mx, my });
                s.moves = warmap::MovesText(moves);
                EarthEdited(EarthChoices(), s);
                earthPicked = -1;
                earthStatus = res.String(enginetext::EeMoved);
            }
            reshow(-1);
            return true;
        }
        case CmdEarthUndoMove:
        {
            // (round 379) every change the editors made, stepped back through one at a time
            earthPicked = -1;
            if (!earthHistory.empty())
            {
                if (auto back = skirmish::Parse(earthHistory.back())) { KeepSkirmishChoices(*back); earthStatus = res.String(enginetext::EeUndone); }
                earthHistory.pop_back();
            }
            else
            {
                skirmish::Settings s = EarthChoices();
                auto moves = warmap::ParseMoves(s.moves);
                if (!moves.empty()) { moves.pop_back(); s.moves = warmap::MovesText(moves); KeepSkirmishChoices(s); earthStatus = res.String(enginetext::EeUndone); }
            }
            if (screen && screen->Id() == CmdEarthMap) { earthWanted = skirmish::Describe(EarthChoices()); PumpEarthPreview(); }
            else reshow(-1);
            return true;
        }
        case CmdEarthEdge:
        {
            // (round 392) a border's own roughness a step (10) rougher or smoother: the line's edges=
            const skirmish::Settings before = EarthChoices();
            skirmish::Settings s = before;
            auto edges = warmap::ParseEdges(s.edges);
            const int a = command.param >> 16, b = (command.param >> 8) & 255;
            const bool rougher = (command.param & 1) != 0, fractalStep = (command.param & 2) != 0, fractalOff = (command.param & 4) != 0;
            int rough = s.rough ? std::clamp(s.rough, 0, 100) : 50;     // (the earth's own; 0 in the line is its 50)
            int bend = 0;
            for (const auto& e : edges) if ((e.a == a && e.b == b) || (e.a == b && e.b == a)) { rough = e.rough; bend = e.fractal; }
            std::erase_if(edges, [&](const warmap::EarthSettings::Edge& e) { return (e.a == a && e.b == b) || (e.a == b && e.b == a); });
            if (fractalStep)
            {
                // (round 392) the earth's fractal along this border: a quarter more each press, Shift+F none
                if (s.fractal.empty()) { earthStatus = res.String(enginetext::EeEdgeNoFractal); earthWarn = true; return true; }
                bend = fractalOff ? 0 : std::min(100, bend + 25);
                earthStatus = enginetext::FillText(res.String(enginetext::EeEdgeFractal), std::to_string(bend) + "%");
            }
            else
            {
                rough = std::clamp(rough + (rougher ? 10 : -10), 0, 100);
                earthStatus = enginetext::FillText(res.String(enginetext::EeEdgeRough), std::to_string(rough));
            }
            edges.push_back({ std::min(a, b), std::max(a, b), rough, bend });
            s.edges = warmap::EdgesText(edges);
            earthWarn = false;
            EarthEdited(before, s);
            return true;
        }
        case CmdEarthBorder:
        case CmdEarthMerge:
        {
            const skirmish::Settings before = EarthChoices();
            skirmish::Settings s = before;
            auto grow = warmap::ParseGrow(s.grow);
            auto pullOf = [&](int p) { for (const auto& g : grow) if (g.point == p) return g.percent; return 100; };
            auto setPull = [&](int p, int pc) {
                std::erase_if(grow, [&](const warmap::EarthSettings::Grow& g) { return g.point == p; });
                grow.push_back({ p, std::clamp(pc, 25, 400) });
            };
            const warmap::Geography* g = earthShown.get();
            if (command.id == CmdEarthBorder)
            {
                // (round 388) a border dragged: one sector's pull up, the other's down, by how far it went
                const int a = command.param >> 16, b = (command.param >> 8) & 255, amount = (command.param & 255) - 128;
                const double f = 1.0 + std::abs(amount) / 100.0 * 0.6;
                const int grower = amount > 0 ? a : b, shrinker = amount > 0 ? b : a;
                setPull(grower, int(pullOf(grower) * f));
                setPull(shrinker, int(pullOf(shrinker) / f));
                earthStatus = res.String(enginetext::EeBorderMoved);
            }
            else if (g)
            {
                // (round 388) merged: the sector cut, the neighbour it shares the longest border with grown to its land
                const int point = command.param;
                int sector = 0;
                for (int k = 1; k <= g->count; k++) if (g->pointOf[size_t(k)] == point) sector = k;
                if (!sector) return true;
                std::vector<size_t> touch(size_t(warmap::SectorCapacity) + 1, 0);
                size_t own = 0;
                std::vector<size_t> area(size_t(warmap::SectorCapacity) + 1, 0);
                for (int y = 1; y < g->height - 1; y++)
                    for (int x = 1; x < g->width - 1; x++)
                    {
                        const size_t i = size_t(y) * size_t(g->width) + size_t(x);
                        const int l = g->labels[i];
                        if (l > 0 && l <= warmap::SectorCapacity) area[size_t(l)]++;
                        if (l != sector) continue;
                        own++;
                        for (const size_t n : { i - 3, i + 3, i - 3 * size_t(g->width), i + 3 * size_t(g->width) })
                        {
                            if (n >= g->labels.size()) continue;
                            const int m = g->labels[n];
                            if (m > 0 && m <= warmap::SectorCapacity && m != sector) touch[size_t(m)]++;
                        }
                    }
                const int into = int(std::max_element(touch.begin(), touch.end()) - touch.begin());
                if (!into || !touch[size_t(into)]) return true;
                const int intoPoint = g->pointOf[size_t(into)];
                const int drawn = s.sectors < 0 ? 12 : s.sectors;
                const int cutNow = s.cut.empty() ? 0 : int(std::count(s.cut.begin(), s.cut.end(), ',')) + 1;
                if (drawn - cutNow <= 2) return true;
                s.cut += (s.cut.empty() ? "" : ",") + std::to_string(point);
                if (s.sectors < 0) s.sectors = drawn;
                const double grown = std::sqrt(double(area[size_t(into)] + own) / std::max<size_t>(1, area[size_t(into)]));
                setPull(intoPoint, int(pullOf(intoPoint) * grown));
                earthStatus = res.String(enginetext::EeMerged);
            }
            s.grow = warmap::GrowText(grow);
            earthWarn = false;
            EarthEdited(before, s);
            return true;
        }
        case CmdEarthGrow:
        {
            const skirmish::Settings before = EarthChoices();
            skirmish::Settings s = before;
            auto grow = warmap::ParseGrow(s.grow);
            const int point = command.param >> 8;
            // the points to step: the one under the mouse, or with Shift every sector on its side (nearer the same
            // home: the Humans' or the Martians')
            std::vector<int> which{ point };
            const warmap::Geography* g = earthShown.get();
            if ((command.param & 2) && g)
            {
                auto way = [&](int sector) { return std::pair<int, int>{ g->info[size_t(sector - 1)].ax, g->info[size_t(sector - 1)].ay }; };
                auto d2 = [](std::pair<int, int> a, std::pair<int, int> b) { return double(a.first - b.first) * (a.first - b.first) + double(a.second - b.second) * (a.second - b.second); };
                auto humanSide = [&](int sector) { return d2(way(sector), way(g->humanHome)) <= d2(way(sector), way(g->martianHome)); };
                int under = 0;
                for (int sector = 1; sector <= g->count; sector++) if (g->pointOf[size_t(sector)] == point) under = sector;
                if (under)
                {
                    which.clear();
                    for (int sector = 1; sector <= g->count; sector++) if (humanSide(sector) == humanSide(under)) which.push_back(g->pointOf[size_t(sector)]);
                }
            }
            int percent = 100;
            for (const int p : which)
            {
                int pc = 100;
                for (const auto& gr : grow) if (gr.point == p) pc = gr.percent;
                pc = std::clamp(pc + ((command.param & 1) ? 10 : -10), 25, 400);
                std::erase_if(grow, [&](const warmap::EarthSettings::Grow& gr) { return gr.point == p; });
                grow.push_back({ p, pc });
                if (p == point) percent = pc;
            }
            s.grow = warmap::GrowText(grow);
            earthStatus = enginetext::FillText(res.String(enginetext::EeGrown), std::to_string(percent) + "%");
            earthWarn = false;
            EarthEdited(before, s);
            return true;
        }
        case CmdEarthReset:
        {
            // R: the moves and cuts gone; N: a new seed (its shape kept); both on the history, so Backspace brings
            // back what was
            if (command.param == 4)
            {
                // (round 457) V on the earth editor: the preview flat or shaded; its own setting if it has one, else
                // the general one the drawing's View keeps too
                const int own = ini.GetInt("Editor", "Preview view", -1);
                // (round 495) and the war map's own look: flat, relief, war map, round again
                const int now = own >= 0 ? std::min(own, 2) : std::clamp(ini.GetInt("Editor", "Earth view", 0), 0, 2);
                const int next = (now + 1) % 3;
                ini.SetInt("Editor", own >= 0 ? "Preview view" : "Earth view", next);
                earthStatus = enginetext::FillText(res.String(enginetext::DrView),
                                                   res.String(next == 2 ? enginetext::DrViewWar : next == 1 ? enginetext::DrViewRelief : enginetext::DrViewFlat));
                earthWarn = false;
                reshow(-1);
                return true;
            }
            if (command.param == 2)
            {
                earthJelly = !earthJelly;
                earthStatus = res.String(earthJelly ? enginetext::EeJellyOn : enginetext::EeJellyOff);
                return true;
            }
            const skirmish::Settings before = EarthChoices();
            skirmish::Settings s = before;
            if (command.param == 3)
            {
                s.landPull = (s.landPull / 25 * 25 + 25) % 125;
                earthStatus = enginetext::FillText(res.String(enginetext::EeLandPull), std::to_string(s.landPull) + "%");
                earthWarn = false;
                EarthEdited(before, s);
                return true;
            }
            if (command.param) s.seed = skirmish::FreshSeed();
            else { s.moves.clear(); s.cut.clear(); s.grow.clear(); s.edges.clear(); s.paint.clear(); }     // (round 393: the borders' own too; 404: the brush's)
            earthStatus = res.String(command.param ? enginetext::EeNewSeed : enginetext::EeReset);
            earthWarn = false;
            EarthEdited(before, s);
            if (!screen || screen->Id() != CmdEarthMap) reshow(-1);
            return true;
        }
        case CmdEarthExplain:
            ShowMenu(EarthExplainMenu(command.param), CmdEarthFiles);
            return true;
        case CmdEarthTint:
        {
            // (round 527, V034-PLAN.md 3.3b) Shift+T: the next colour; T: a soft circle of it where the mouse is, a
            // twenty-fifth of the earth across, kept in the line's tint= (shown with Layered war map 2)
            const int count = int(std::size(TintColours));
            if ((command.param >> 24) & 1)
            {
                tintPick = (tintPick + 1) % count;
                earthStatus = enginetext::FillText(res.String(enginetext::EeTintColour), res.String(TintColours[tintPick].name));
                earthWarn = false;
                if (screen && screen->Id() == CmdEarthMap) ShowMenu(EarthMapEditor(), CmdEarthEditor);
                return true;
            }
            const skirmish::Settings before = EarthChoices();
            skirmish::Settings s = before;
            const warmap::EarthSettings e = warmap::EarthOf(s);
            auto tints = warmap::ParseTints(s.tint);
            const auto& colour = TintColours[std::clamp(tintPick, 0, count - 1)];
            tints.push_back({ (command.param >> 12) & 4095, command.param & 4095, std::max(16, std::max(e.width, e.height) / 25), colour.rgb });
            s.tint = warmap::TintsText(tints);
            if (s.sectors < 0) s.sectors = e.sectors;
            earthStatus = enginetext::FillText(res.String(enginetext::EeTintPainted), res.String(colour.name));
            earthWarn = LayeredLook() != 2;      // (seen only on an earth painted from its relief)
            if (earthWarn) earthStatus += " " + res.String(enginetext::EeTintUnseen);
            EarthEdited(before, s);
            return true;
        }
        case CmdEarthPaint:
        {
            // (round 404, TASKLIST A6) a circle of sea (or land) where the mouse is, a fiftieth of the earth across,
            // kept in the line's paint= so the earth is made the same again
            const skirmish::Settings before = EarthChoices();
            skirmish::Settings s = before;
            const warmap::EarthSettings e = warmap::EarthOf(s);
            auto paints = warmap::ParsePaints(s.paint);
            const bool landBrush = (command.param >> 24) & 1;
            paints.push_back({ (command.param >> 12) & 4095, command.param & 4095, std::max(12, std::max(e.width, e.height) / 50), landBrush ? 1 : 0 });
            s.paint = warmap::PaintsText(paints);
            if (s.sectors < 0) s.sectors = e.sectors;
            earthStatus = res.String(landBrush ? enginetext::EePaintLand : enginetext::EePaintSea);
            earthWarn = false;
            EarthEdited(before, s);
            return true;
        }
        case CmdEarthTranslate:
        {
            KeepOriginalShape();
            const skirmish::Settings before = EarthChoices();
            skirmish::Settings s = before;
            s.sectors = warmap::SectorCount;
            s.shape = 1;
            s.moves.clear(); s.cut.clear(); s.grow.clear(); s.edges.clear();
            if (const IndexedImage* os = res.GetFrame(warmap::SectorMapGType)) { s.width = os->width; s.height = os->height; }
            earthStatus = res.String(enginetext::EeTranslated);
            earthWarn = false;
            EarthEdited(before, s);
            reshow(-1);
            return true;
        }
        case CmdEarthDraw:
            earthStatus.clear();
            // (round 457) from the preview: where the drawing grows from
            if (screen && screen->Id() == CmdEarthEditor) earthZoomFrom = static_cast<EarthMenu*>(screen.get())->PictureRect();
            // (round 560, TASKLIST U3) from a Skirmish menu's earth beside it: the drawing of that earth, back to the editor
            if (screen && (screen->Id() == CmdSkirmishMenu || screen->Id() == 0x9049))
            {
                earthFrom = CmdSkirmishMenu;
                earthZoomFrom = static_cast<MapPreviewMenu*>(screen.get())->PictureRect();
            }
            ShowMenu(EarthDrawEditor(), CmdEarthEditor);
            return true;
        case CmdEarthDrawMake:
        {
            // (round 451) the drawing written as its picture and the earth made from it, its sectors as drawn
            if (!screen || screen->Id() != CmdEarthDraw) return true;
            auto* d = static_cast<EarthDrawScreen*>(screen.get());
            const int count = d->Count();
            if (count < 2) { d->note = res.String(enginetext::DrTooFew); return true; }
            const skirmish::Settings before = EarthChoices();
            skirmish::Settings s = before;
            // (round 453) only the homes moved on a made earth (nothing painted): the line's homes=, its earth as it was
            if (!d->painted && d->homesTouched && s.drawn.empty() && s.Multiverse())
            {
                s.humanHome = d->homes[0];
                s.martianHome = d->homes[1] != d->homes[0] ? d->homes[1] : 0;
                EarthEdited(before, s);
                earthStatus = enginetext::FillText(enginetext::FillText(res.String(enginetext::DrHomesNow), std::to_string(s.humanHome)), std::to_string(s.martianHome));
                earthWarn = false;
                reshow(-1);
                return true;
            }
            const std::string name = warmap::DrawnName(skirmish::Code(s.seed), d->labels);
            namespace fs = std::filesystem;
            const fs::path folder = files.Root() / "Multiverse" / "Drawn";
            std::error_code ec;
            fs::create_directories(folder, ec);
            // a paletted picture, each sector's index its number (any paint program keeps it; read back by colour)
            std::array<uint32_t, 256> palette{};
            for (int v = 0; v < 256; v++) palette[size_t(v)] = warmap::DrawnColour(std::min(v, warmap::SectorCapacity)) & 0xFFFFFFu;
            try { WriteIndexedPng(folder / (name + ".png"), d->labels.data(), d->W, d->H, palette.data(), false, true); }
            catch (const std::exception& e) { d->note = e.what(); return true; }
            int most = 0;
            for (uint8_t v : d->labels) if (v <= warmap::SectorCapacity) most = std::max(most, int(v));
            s.drawn = name;
            s.sectors = std::max(2, most);
            // (round 453) the homes, numbered as the earth will be: the drawn numbers closed up where one isn't drawn
            {
                std::array<bool, 256> present{};
                for (uint8_t v : d->labels) present[v] = true;
                std::array<int, 256> renumber{};
                int next = 1;
                for (int v = 1; v <= warmap::SectorCapacity; v++) if (present[size_t(v)]) renumber[size_t(v)] = next++;
                if (d->homesTouched || before.humanHome || before.martianHome)
                {
                    s.humanHome = renumber[d->homes[0]];
                    s.martianHome = renumber[d->homes[1]] != s.humanHome ? renumber[d->homes[1]] : 0;
                }
            }
            s.width = d->W;
            s.height = d->H;
            SDL_Log("Multiverse: the war map drawn by hand, %d sectors, %s.png", count, name.c_str());
            EarthEdited(before, s);
            earthStatus = enginetext::FillText(res.String(enginetext::DrMade), std::to_string(count));
            if (const int stray = d->StrayPieces()) earthStatus += " " + enginetext::FillText(res.String(enginetext::DrStray), std::to_string(stray));
            earthWarn = false;
            reshow(-1);
            return true;
        }
        case CmdEditors:
            if (command.param >= 1 && command.param <= 10) { GoToEditor(command.param); return true; }
            if (command.param == 11) { ShowMenu(EditorBrushesMenu(), CmdEditors); return true; }     // (round 561)
            if (command.param == 12) { ToggleMenuEditor(); return true; }              // (round 586: on the list itself)
            if (screen && screen->Id() != CmdEditors) editorsFrom = InEditor() && screen->Id() != WarMap::Id ? screen->Id() : CmdEarthEditor;
            editorsNote.clear();
            ShowMenu(EditorsMenu(), editorsFrom);
            return true;
        case CmdEarthDrawNewSeed:
        {
            // (round 453, the owner: "the warmap editor also needs to be able to generate seeds") a new seed's earth in
            // the drawing (its other settings kept; no drawing, no homes put by hand); param 1: the earth before it
            if (command.param == 1)
            {
                Execute({ CmdEarthUndoMove, 0 });
                ShowMenu(EarthDrawEditor(), CmdEarthEditor);
                if (screen && screen->Id() == CmdEarthDraw) static_cast<EarthDrawScreen*>(screen.get())->note = res.String(enginetext::EeUndone);
                return true;
            }
            const skirmish::Settings before = EarthChoices();
            skirmish::Settings s = before;
            s.seed = skirmish::FreshSeed();
            s.drawn.clear();
            s.humanHome = s.martianHome = 0;
            if (s.sectors == 0) s.sectors = -1;
            EarthEdited(before, s);
            ShowMenu(EarthDrawEditor(), CmdEarthEditor);
            if (screen && screen->Id() == CmdEarthDraw)
            {
                auto* d = static_cast<EarthDrawScreen*>(screen.get());
                d->seedBack = true;
                d->note = enginetext::FillText(d->newSeedText, skirmish::Code(s.seed));
            }
            SDL_Log("Multiverse: the drawing's new seed %s", skirmish::Code(s.seed).c_str());
            return true;
        }
        case CmdEarthDrawSeed:
        {
            // (round 451) the seed's own earth again (the drawing kept in its folder, the line no longer naming it)
            const skirmish::Settings before = EarthChoices();
            skirmish::Settings s = before;
            s.drawn.clear();
            EarthEdited(before, s);
            earthStatus.clear();
            reshow(-1);
            return true;
        }
        case CmdEarthMap:
            earthPicked = -1;
            earthStatus.clear();
            ShowMenu(EarthMapEditor(), CmdEarthEditor);
            return true;
        case CmdEarthDrag:
        case CmdEarthAdd:
        case CmdEarthCut:
        case CmdEarthSize:
        {
            const skirmish::Settings before = EarthChoices();
            skirmish::Settings s = before;
            const warmap::EarthSettings e = warmap::EarthOf(s);
            auto moves = warmap::ParseMoves(s.moves);
            auto place = [&](int point, int x, int y) {
                std::erase_if(moves, [&](const warmap::EarthSettings::Move& m) { return m.point == point; });
                moves.push_back({ point, x, y });
                s.moves = warmap::MovesText(moves);
            };
            if (command.id == CmdEarthDrag)
            {
                const int point = command.param >> 24, nx = (command.param >> 12) & 4095, ny = command.param & 4095;
                // (round 383, the owner: "like semi solid jelly ... you could move one sector around and the other would
                // fall behind it") the points near the one dragged follow it, less the further they are; J turns it off
                const warmap::Geography* g = earthShown.get();
                if (earthJelly && g && size_t(point) < g->points.size() && g->points[size_t(point)].first >= 0)
                {
                    const auto [ox, oy] = g->points[size_t(point)];
                    const double sigma = std::sqrt(double(g->width) * g->height * 0.42 / std::max(2, g->count)) * 0.8;
                    for (size_t j = 0; j < g->points.size(); j++)
                    {
                        const auto [px, py] = g->points[j];
                        if (int(j) == point || px < 0) continue;
                        const double d2 = double(px - ox) * (px - ox) + double(py - oy) * (py - oy);
                        const double w = std::exp(-d2 / (2 * sigma * sigma)) * 0.7;
                        if (w < 0.06) continue;
                        place(int(j), std::clamp(int(px + (nx - ox) * w), 0, g->width - 1), std::clamp(int(py + (ny - oy) * w), 0, g->height - 1));
                    }
                }
                place(point, nx, ny);
                earthStatus = res.String(enginetext::EeMoved);
            }
            else if (command.id == CmdEarthAdd)
            {
                // a new point after the drawn ones (the earlier ones come out as they were), put where the mouse is
                const int drawn = s.sectors < 0 ? 12 : s.sectors;
                // (round 492) at the original's 30 it says so once; the next Add goes past it
                if (drawn == skirmish::OriginalMostSectors && !earthPastAsked) { earthPastAsked = true; earthStatus = res.String(enginetext::EePastOriginal); earthWarn = true; return true; }
                if (drawn >= skirmish::MaxSectors) { earthStatus = enginetext::FillText(res.String(enginetext::EeBeyond), std::to_string(skirmish::MaxSectors) + " sectors"); earthWarn = true; return true; }
                s.sectors = drawn + 1;
                place(drawn, (command.param >> 12) & 4095, command.param & 4095);
                earthStatus = res.String(enginetext::EeAdded);
            }
            else if (command.id == CmdEarthCut)
            {
                const int cutNow = int(std::count(s.cut.begin(), s.cut.end(), ',')) + (s.cut.empty() ? 0 : 1);
                const int drawn = s.sectors < 0 ? 12 : s.sectors;
                if (drawn - cutNow <= 2) return true;
                s.cut += (s.cut.empty() ? "" : ",") + std::to_string(command.param);
                if (s.sectors < 0) s.sectors = drawn;
                earthStatus = res.String(enginetext::EeCut);
            }
            else
            {
                // 1 larger, 0 smaller (its shape kept), 2 wider, 3 narrower
                const double f = command.param == 1 ? 1.1 : command.param == 0 ? 1 / 1.1 : 1.0;
                const double fw = command.param == 2 ? 1.1 : command.param == 3 ? 1 / 1.1 : f;
                s.width = std::clamp(int(e.width * fw), 600, 4096);
                s.height = std::clamp(int(e.height * f), 600, 4096);
                // the moved points go with it
                for (auto& m : moves) { m.x = std::clamp(int(m.x * double(s.width) / e.width), 0, s.width - 1); m.y = std::clamp(int(m.y * double(s.height) / e.height), 0, s.height - 1); }
                s.moves = warmap::MovesText(moves);
                earthStatus.clear();
            }
            earthWarn = false;
            EarthEdited(before, s);
            return true;
        }
        case CmdEarthSide:
            SwitchSide(!res.Human());
            earthPaintedOf = nullptr;
            ShowMenu(EarthMapEditor(), CmdEarthEditor);
            return true;
        case CmdEarthPlay:
        {
            skirmish::Settings s = EarthChoices();
            KeepSkirmishChoices(s);
            skirmishReplay.reset();
            StartSkirmish(s);
            return true;
        }
        default:
            return false;
        }
    }
}

namespace wow
{
    // (round 453, the owner: "WarMap Editor, Save Editor, Level Editor, they all need binding together in some way so
    // that they are together as options and all can flow between each other easily, similar to H swapping factions,
    // perhaps F1 / F2 / F3 like the economies in the warmap") Ctrl+F1 to Ctrl+F8 (round 491: F10) from any editor to another (Ctrl, as
    // the war map's own F1-F5 are its views); a game being edited stays open behind the others and comes back with
    // Ctrl+F3. The AI editor is the engine's own (round 490, AiEditor.cpp); the TEXT, OBJ and SFX editors (round 491,
    // OjdEditors.cpp) are Ctrl+F8-F10.
    namespace
    {
        constexpr int CmdSaveEditorList = 0x9028, CmdMaker = 0x9045;
        // (round 491) the OJD editor split into three, a file each: Ctrl+F8 TEXT.ojd, F9 OBJ.ojd, F10 SFX.ojd
        constexpr int EditorCount = 10;
        constexpr int EditorNames[EditorCount + 1] = { 0, enginetext::EeMenu, enginetext::EdsDraw, enginetext::EdsWarMap, enginetext::EdsBattleMap,
                                                       enginetext::EdSaveEditor, enginetext::EdMakeCampaign, enginetext::EdsAi, enginetext::EdsText,
                                                       enginetext::EdsObj, enginetext::EdsSfx };
        int OjdKindFor(int which) { return which == 8 ? OjdFile::Text : which == 9 ? OjdFile::Obj : OjdFile::Sfx; }
    }

    bool FrontEnd::InEditor() const
    {
        if (!screen || netMatch) return false;
        const int id = screen->Id();
        if (id == WarMap::Id) { const WarMap* map = ActiveWarMap(); return map && map->Editing(); }
        return (id >= 0x9054 && id <= 0x9070) || id == CmdEarthDraw || id == CmdEditors || id == CmdSaveEditorList || id == CmdMaker
            || (id >= 0x903A && id <= 0x9044) || id == 0x9068 || id == 0x9069
            || (id == 0x9099 && aiOjdBack != BattleMap::MenuCommand)
            || (id == 0x909D && ojdLeave != BattleMap::MenuCommand);     // (round 491) the TEXT, OBJ and SFX editors     // (round 490) the AI editor, not over a battle
    }

    bool FrontEnd::EditorsKey(int key)
    {
        if (!(SDL_GetModState() & SDL_KMOD_CTRL)) return false;
        int which = 0;
        if (key >= int(SDLK_F1) && key <= int(SDLK_F10)) which = key - int(SDLK_F1) + 1;
        else if (key == int(SDLK_TAB))
        {
            // (round 495, V034-PLAN.md 2.8, the owner: "cycle through ... all editor modes") Ctrl+Tab the next editor in
            // Ctrl+F order, Ctrl+Shift+Tab the one before, round from 10 to 1
            int now = 0;
            if (screen && !netMatch)
            {
                const int id = screen->Id();
                if (id == BattleMap::Id && static_cast<BattleMap*>(screen.get())->EditorOn()) now = 4;
                else if (id == WarMap::Id) { const WarMap* map = ActiveWarMap(); if (map && map->Editing()) now = 3; }
                else if (id == CmdEarthDraw) now = 2;
                else if (id == CmdSaveEditorList) now = 5;
                else if (id == CmdMaker) now = 6;
                else if (id == 0x9099) now = 7;
                else if (id == 0x909D) { const int k = (ojdView >> 28) & 3; now = k == OjdFile::Text ? 8 : k == OjdFile::Obj ? 9 : 10; }
                else if (InEditor()) now = 1;
            }
            if (!now) return false;
            const bool back = (SDL_GetModState() & SDL_KMOD_SHIFT) != 0;
            which = back ? (now == 1 ? EditorCount : now - 1) : (now == EditorCount ? 1 : now + 1);
            SDL_Log("Editors: Ctrl+%sTab, %d to %d", back ? "Shift+" : "", now, which);
        }
        else return false;
        // (round 461, the owner: "they could all be launchable from anywhere in the warmap or battlemap in their own
        // way") from the battle map editor too: the battle map left as Return to Warmap leaves it (its edits and
        // places kept with the game), then the editor asked for; Ctrl+F4 is where it already is
        if (screen && screen->Id() == BattleMap::Id && !netMatch && static_cast<BattleMap*>(screen.get())->EditorOn())
        {
            if (which == 4) return true;
            // (round 490) the AI editor over the held battle, as the battle map editor's A panel opens it
            if (which == 7) { OpenAiEditor(); return true; }
            if (which >= 8) { OpenOjdEditor(OjdKindFor(which)); return true; }     // (round 491) the same for 8-10
            SDL_Log("Editors: Ctrl+F%d from the battle map editor", which);
            Execute(Command{ BattleMap::ReturnCommand, 0 });
            // the debriefing passed straight by (the editor's battle settles nothing to read), as its click would
            if (screen && screen->Id() == 0x97) Execute(Command{ 0x99, 0 });
            if (which != 3) editorAfterBattle = which;     // (once the war map's back: Update)
            return true;
        }
        if (!InEditor()) return false;
        GoToEditor(which);
        return true;
    }

    std::unique_ptr<Screen> FrontEnd::EditorsMenu()
    {
        const bool themed = ini.GetInt("Editor", "Theme", 0) == 1;       // (round 501)
        auto m = std::make_unique<EditorsListMenu>(CmdEditors, res, settings.colours, themed && res.GetFrame(0x13, 0) ? 0x13 : MenuBackdrop,
                                                   res.Human() ? 0x2F6 : 0x2F7);
        m->themed = themed;
        m->AddHeadingText(res.String(enginetext::EdsHeading));
        for (int e = 1; e <= EditorCount; e++)
            m->AddButtonText(CmdEditors, res.String(enginetext::EdsCtrl) + "+F" + std::to_string(e) + "  " + res.String(EditorNames[e]), e);
        // (round 561) the help as the list's tip, its room the brushes' row; a note (why an editor didn't open) still shown
        if (editorsNote.empty()) m->SetLastTip(res.String(enginetext::EdsHelp));
        m->AddButtonText(CmdEditors, res.String(enginetext::EdsBrushes), 11);
        if (ini.GetBool("Editor", "Menu editor", true))
            m->AddButtonText(CmdEditors, res.String(enginetext::EdsCtrl) + "+F11  " + res.String(enginetext::MeEditors), 12);   // (round 586)
        if (!editorsNote.empty()) m->AddTextBlock(m->WrapBlock(editorsNote));
        m->AddBottomButton(editorsFrom, 0x40F);
        m->SetPrevious(editorsFrom);
        return m;
    }

    // (round 561, V034-PLAN.md 5.6) the battle map editor's road and railway brushes (L, K): their widths, 4-64 in steps
    // of 2, and whether they curve ([Editor] "Road brush width", "Railway brush width", "Road brush curves"); the
    // Editors list's own id, so its back button keeps where the list came from
    std::unique_ptr<Screen> FrontEnd::EditorBrushesMenu()
    {
        const bool themed = ini.GetInt("Editor", "Theme", 0) == 1;
        auto m = std::make_unique<EditorsListMenu>(CmdEditors, res, settings.colours, themed && res.GetFrame(0x13, 0) ? 0x13 : MenuBackdrop,
                                                   res.Human() ? 0x2F6 : 0x2F7);
        m->themed = themed;
        m->AddHeadingText(res.String(enginetext::EdsBrushes));
        auto width = [&](int textId, const char* key, int def) {
            const int v = (std::clamp(ini.GetInt("Editor", key, def), 4, 64) - 4) / 2;
            const std::string text = res.String(textId);
            m->AddSlider(v, 30, [text](int x) { std::string t = text; if (const size_t at = t.find("%d"); at != std::string::npos) t.replace(at, 2, std::to_string(4 + x * 2)); return t; },
                         [this, key](Button& b) { ini.SetInt("Editor", key, 4 + b.value * 2); });
        };
        width(enginetext::EdsRoadWidth, "Road brush width", 16);
        width(enginetext::EdsRailWidth, "Railway brush width", 14);
        m->AddCheck(enginetext::EdsRoadCurves, ini.GetBool("Editor", "Road brush curves", true),
                    [this](Button& b) { ini.SetBool("Editor", "Road brush curves", b.value != 0); });
        m->AddTextBlock(m->WrapBlock(res.String(enginetext::KyEdRoad) + "\n" + res.String(enginetext::KyEdRailway) + "\n" + res.String(enginetext::KyEdBridge)));
        m->AddBottomButton(CmdEditors, 0x40F);
        m->SetPrevious(CmdEditors);
        return m;
    }

    void FrontEnd::GoToEditor(int which)
    {
        SDL_Log("Editors: Ctrl+F%d", which);
        WarMap* map = ActiveWarMap();
        const bool onMap = screen && screen->Id() == WarMap::Id;
        // the game being edited kept behind the editor shown next, as a briefing keeps it
        auto stash = [&] { if (screen && screen->Id() == WarMap::Id) warMap.reset(screen.release()); };
        auto list = [&](const std::string& note) {
            stash();
            if (screen && screen->Id() != CmdEditors) editorsFrom = screen->Id();
            else if (!screen) editorsFrom = CmdEarthEditor;
            editorsNote = note;
            ShowMenu(EditorsMenu(), editorsFrom);
        };
        switch (which)
        {
        case 1: stash(); Execute({ CmdEarthEditor, 0 }); return;
        case 2: stash(); Execute({ CmdEarthDraw, 0 }); return;
        case 3:
            if (map && map->Editing()) { if (!onMap && warMap) Show(std::move(warMap)); return; }
            {
                // the earth editor's earth as a new campaign (its slot chosen as any), opened in the editor once it's up
                skirmish::Settings s = EarthChoices();
                KeepSkirmishChoices(s);
                skirmishReplay.reset();
                warMap.reset();
                StartSkirmish(s);
                editorStartSeed = s.seed ? s.seed : 1;
                SDL_Log("Editors: %s started as a campaign for the editor", skirmish::Code(s.seed).c_str());
            }
            return;
        case 4:
            // (round 456, the owner: "generate, click a sector, go into battle map, go into battlemap editor") from the
            // drawing with no game being edited: the earth started for the editor, then the selected sector's (or the
            // one under the mouse's) battle map opened in its editor
            if ((!map || !map->Editing()) && screen && screen->Id() == CmdEarthDraw)
            {
                auto* d = static_cast<EarthDrawScreen*>(screen.get());
                if (d->changed) { d->note = res.String(enginetext::DrMakeFirst); return; }
                int sector = 0, ex, ey;
                if (d->colour > 0 && d->Count() > 0) { d->Middles(); if (d->areas[size_t(std::min(d->colour, warmap::SectorCapacity))] > 0) sector = d->colour; }
                if (!sector && d->mouseX >= 0 && d->ToEarth(d->mouseX, d->mouseY, ex, ey)) sector = d->At(ex, ey);
                if (sector < 1 || sector > warmap::SectorCapacity) { d->note = res.String(enginetext::EdsPickSector); return; }
                SDL_Log("Editors: sector %d's battle map from the drawing", sector);
                GoToEditor(3);
                editorStartSector = sector;
                return;
            }
            if (!map || !map->Editing()) { list(res.String(enginetext::EdsNoGame)); return; }
            if (!onMap && warMap) Show(std::move(warMap));
            if (WarMap* m = ActiveWarMap(); m && m->SelectedSector() > 0) m->ViewSelectedMap();     // its View map, as the popup's
            else if (m) m->Message(res.String(enginetext::EdsPickSector));
            return;
        case 5: stash(); Execute({ CmdSaveEditorList, 0 }); return;
        case 6: stash(); Execute({ CmdMaker, 0 }); return;
        case 7: OpenAiEditor(); return;     // (round 490) AiEditor.cpp
        case 8: case 9: case 10: OpenOjdEditor(OjdKindFor(which)); return;     // (round 491) OjdEditors.cpp
        default: return;
        }
    }
}
