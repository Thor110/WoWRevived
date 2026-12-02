// (round 371, the owner: "in the editor you could just scale the numbers around for all the settings and watch it grow
// shrink and move as a warmap"; docs/MULTIVERSE.md "The earth editor") Skirmish, Experimental: Multiverse, the Earth
// row: the earth the settings make, drawn beside them and made again as any one changes. Each row steps its setting
// when clicked, or either way with the mouse wheel over it or left and right; the seed's row goes a seed at a time,
// so the wheel runs through earth after earth. The earth is made on a thread of its own (a large one takes a few
// seconds), the last made shown meanwhile. Play this earth starts it (the Skirmish menu's other choices as they are);
// Dump the seed writes its line to Multiverse\Seeds\<code>.txt; Dump as a mod writes a mod of it (Earth.cpp); Seed
// file takes the line of each file in Multiverse\Seeds (the main folder's and every mod's) in turn.
#include "frontend/FrontEnd.h"

#include <algorithm>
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
#include "core/FileBytes.h"
#include "core/Fractal.h"
#include "core/SeedKeys.h"
#include "core/ObjOjd.h"
#include "core/Package.h"
#include "core/StateSpace.h"
#include "warmap/Generate.h"

namespace wow
{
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
        constexpr int CmdEarthDrag = 0x905F;    // param: the point << 24, the place x << 12 | y
        constexpr int CmdEarthAdd = 0x9060;     // param: the place, x << 12 | y
        constexpr int CmdEarthCut = 0x9061;     // param: the point
        constexpr int CmdEarthSize = 0x9062;    // param: 1 larger, 0 smaller
        constexpr int CmdEarthSide = 0x9063;    // H: the other side's look
        constexpr int CmdEarthBorder = 0x906B;  // (round 388) a border dragged: param a << 16 | b << 8 | amount + 128
        constexpr int CmdEarthMerge = 0x906C;   // (round 388) M: the sector (param its point) into its main neighbour
        constexpr int CmdEarthPaint = 0x9074;       // (round 404) W: sea at the mouse (Shift: land); param x << 12 | y, bit 24 land
        constexpr int CmdEarthExplain = 0x906F;     // (round 394) the line explained key by key: param the page
        constexpr int CmdEarthTranslate = 0x906E;   // (round 393) the original's earth as a made one, to edit
        constexpr int CmdEarthEdge = 0x906D;    // (round 392) E: a border's roughness, param a << 16 | b << 8 | 1 rougher
                                                // (| 2: F, the fractal along it a step; | 4 with 2: Shift+F, none)
        constexpr int CmdEarthGrow = 0x9065;    // (round 382) the wheel over a sector: param point << 8 | 1 larger
        constexpr int CmdEarthReset = 0x9064;   // (round 380) R: the hand edits gone (moves, cuts); param 1: N, a new seed
        constexpr int CmdSkirmishMenu = 0x9020;
        constexpr int MenuBackdrop = 0x36F;     // (FrontEnd.cpp's: the menus' backdrop)

        enum Field { Seed, Sectors, Width, Height, Land, Islands, Rough, Lands, Fractal, FractalHow };

        // the earth drawn: each sector its own colour (the seed's), borders dark, the sea deep blue, homes marked
        class EarthMenu : public Menu
        {
        public:
            using Menu::Menu;
            static constexpr int Shift = 145;                   // the menu moved this far right; the earth on the left
            static constexpr Rect Area{ 6, 36, 280, 380 };      // the earth's place (at 640 x 480)
            std::string status;
            const std::shared_ptr<const warmap::Geography>* shown = nullptr;
            const bool* busy = nullptr;
            bool warn = false;          // (round 376) the status a note past the original's limits: drawn red
            std::string making;
            mutable const warmap::Geography* drawn = nullptr;
            mutable std::vector<uint32_t> picture;
            mutable int pw = 0, ph = 0;
            mutable double pscale = 1;

            void Draw(Canvas& canvas) const override
            {
                const int ox = canvas.OriginX(), oy = canvas.OriginY();
                canvas.SetOrigin(ox + Shift, oy);
                Menu::Draw(canvas);
                canvas.SetOrigin(ox, oy);
                if (!shown) return;
                const Rect r = Area;
                {
                    // a dark ground for the earth and its line of text
                    uint32_t* px = canvas.Pixels();
                    const int W = canvas.Width(), H = canvas.Height();
                    for (int y = canvas.OriginY() + r.y - 4; y < canvas.OriginY() + r.y + r.h + 64; y++)
                        for (int x = canvas.OriginX() + r.x - 4; x < canvas.OriginX() + r.x + r.w + 4; x++)
                            if (x >= 0 && y >= 0 && x < W && y < H) px[size_t(y) * size_t(W) + size_t(x)] = 0xFF06080Cu;
                }
                if (!status.empty() || (busy && *busy))
                    {
                        const std::string line = busy && *busy ? making : status;
                        const Font* font = res.GetFont(0x73);
                        canvas.DrawString(0x73, font ? WrapText(*font, line, r.w) : line, Rect{ r.x, r.y + r.h + 6, r.w, 54 }, TextCentreX, 15);
                        if (warn && !(busy && *busy))
                        {
                            // red: the text's pixels (anything but the dark ground) kept to their brightness in red
                            uint32_t* px = canvas.Pixels();
                            const int W = canvas.Width(), H = canvas.Height();
                            for (int y = canvas.OriginY() + r.y + r.h + 6; y < canvas.OriginY() + r.y + r.h + 60; y++)
                                for (int x = canvas.OriginX() + r.x; x < canvas.OriginX() + r.x + r.w; x++)
                                {
                                    if (x < 0 || y < 0 || x >= W || y >= H) continue;
                                    uint32_t& c = px[size_t(y) * size_t(W) + size_t(x)];
                                    if (c == 0xFF06080Cu) continue;
                                    const uint32_t v = std::max({ (c >> 16) & 0xFF, (c >> 8) & 0xFF, c & 0xFF });
                                    c = 0xFF000000u | (v << 16) | ((v / 5) << 8) | (v / 5);
                                }
                        }
                    }
                const warmap::Geography* g = shown->get();
                if (g && g != drawn)
                {
                    // fitted to the space, its shape kept
                    const double scale = std::max(double(g->width) / (r.w - 8), double(g->height) / (r.h - 8));
                    pscale = scale;
                    pw = std::max(1, int(g->width / scale));
                    ph = std::max(1, int(g->height / scale));
                    picture.assign(size_t(pw) * size_t(ph), 0);
                    for (int y = 0; y < ph; y++)
                        for (int x = 0; x < pw; x++)
                        {
                            const int sx = std::min(g->width - 1, int((x + 0.5) * scale)), sy = std::min(g->height - 1, int((y + 0.5) * scale));
                            const size_t i = size_t(sy) * size_t(g->width) + size_t(sx);
                            const int v = g->sectorMap[i], l = g->labels[i];
                            uint32_t c;
                            if (v == 0) c = 0xFF0A1E46u;
                            else if (v > 31) c = 0xFF1A1A1Au;
                            else
                            {
                                const uint32_t h = uint32_t(l) * 2654435761u;
                                c = 0xFF000000u | ((((h >> 8) & 0x7F) + 80) << 16) | ((((h >> 16) & 0x7F) + 80) << 8) | (((h >> 24) & 0x7F) + 80);
                            }
                            if (l && (l == g->humanHome || l == g->martianHome) && ((x + y) & 3) == 0) c = l == g->humanHome ? 0xFF3060FFu : 0xFFFF3030u;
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
                const Rect r = Area;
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
                    if (twice) return Command{ CmdEarthMap, 0 };
                    const int mx = std::clamp(int((x - left + 0.5) * pscale), 0, 4095), my = std::clamp(int((y - top + 0.5) * pscale), 0, 4095);
                    return Command{ CmdEarthPick, mx * 8192 + my };
                }
                return Menu::OnMouseButton(x - Shift, y, down);
            }
            void OnMouseMove(int x, int y) override { Menu::OnMouseMove(x - Shift, y); }
            int CursorAt(int x, int y) const override { return Menu::CursorAt(x - Shift, y); }
            int TipOwner(int x, int y) const override { return Menu::TipOwner(x - Shift, y); }

            std::optional<Command> OnKey(int key) override
            {
                if (key == SDLK_LEFT) return Step(-1);
                if (key == SDLK_RIGHT) return Step(1);
                if (key == SDLK_BACKSPACE) return Command{ CmdEarthUndoMove, 0 };   // (round 374: the last move undone)
                if (key == SDLK_E) return Command{ 0x9028, 0 };                     // (round 374: E, the save editor)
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
            static constexpr Rect Area{ 0, 0, 640, 440 };
            const std::shared_ptr<const warmap::Geography>* shown = nullptr;
            const std::vector<uint32_t>* painted = nullptr;
            const warmap::Geography* const* paintedOf = nullptr;
            const bool* busy = nullptr;
            const std::string* status = nullptr;
            std::string help, making;
            int dragPoint = -1, dragFromX = 0, dragFromY = 0;
            int borderA = -1, borderB = -1, borderX = 0, borderY = 0;     // (round 388) a border pressed: its two sectors' points
            int mouseX = -1, mouseY = -1;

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
                }
                const std::string line = busy && *busy ? making : status && !status->empty() ? *status : help;
                const Font* font = res.GetFont(0x73);
                canvas.DrawString(0x73, font ? WrapText(*font, line, 620) : line, Rect{ 10, 442, 620, 38 }, TextCentreX, 15);
            }

            void OnMouseMove(int x, int y) override { mouseX = x; mouseY = y; }

            std::optional<Command> OnMouseButton(int x, int y, bool down) override
            {
                mouseX = x; mouseY = y;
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
                    if (s > 0 && s <= warmap::SectorCount) { dragPoint = shown->get()->pointOf[size_t(s)]; dragFromX = x; dragFromY = y; }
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
                        if (l <= 0 || l > warmap::SectorCount) continue;
                        if (!a) a = l; else if (l != a) b = l;
                    }
                if (!a || !b) return false;
                pa = g->pointOf[size_t(a)];
                pb = g->pointOf[size_t(b)];
                return true;
            }

            std::optional<Command> OnKey(int key) override
            {
                int ex, ey;
                const bool at = mouseX >= 0 && ToEarth(mouseX, mouseY, ex, ey);
                if (key == SDLK_E && at)                                    // (round 392: the border's roughness, Shift smoother)
                {
                    int a = 0, b = 0;
                    if (BorderPoints(ex, ey, a, b))
                        return Command{ CmdEarthEdge, (a << 16) | (b << 8) | ((SDL_GetModState() & SDL_KMOD_SHIFT) ? 0 : 1) };
                    return std::nullopt;
                }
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
                    if (s > 0 && s <= warmap::SectorCount) return Command{ CmdEarthCut, shown->get()->pointOf[size_t(s)] };
                    return std::nullopt;
                }
                if (key == SDLK_EQUALS || key == SDLK_KP_PLUS) return Command{ CmdEarthSize, 1 };
                if (key == SDLK_MINUS || key == SDLK_KP_MINUS) return Command{ CmdEarthSize, 0 };
                if (key == SDLK_RIGHTBRACKET) return Command{ CmdEarthSize, 2 };
                if (key == SDLK_LEFTBRACKET) return Command{ CmdEarthSize, 3 };
                if (key == SDLK_H) return Command{ CmdEarthSide, 0 };
                if (key == SDLK_R) return Command{ CmdEarthReset, 0 };
                if (key == SDLK_J) return Command{ CmdEarthReset, 2 };     // (round 383: the jelly drag on and off)
                if (key == SDLK_L) return Command{ CmdEarthReset, 3 };     // (round 383: the pull from the land, a step)
                if (key == SDLK_M && at)                                    // (round 388: merged into its main neighbour)
                {
                    const int sct = SectorAt(ex, ey);
                    if (sct > 0 && sct <= warmap::SectorCount) return Command{ CmdEarthMerge, shown->get()->pointOf[size_t(sct)] };
                }
                if (key == SDLK_N) return Command{ CmdEarthReset, 1 };
                if (key == SDLK_BACKSPACE) return Command{ CmdEarthUndoMove, 0 };
                if (key == SDLK_ESCAPE) return Command{ CmdEarthEditor, 0 };
                return std::nullopt;
            }
        };

        std::vector<std::filesystem::path> SeedFiles(const GameFiles& files)
        {
            std::vector<std::filesystem::path> out;
            std::vector<std::filesystem::path> places{ files.Root() };
            for (const auto& o : files.Overlays()) places.push_back(o);
            for (const auto& place : places)
            {
                std::error_code ec;
                auto folder = GameFiles::ResolveIn(place, "Multiverse\\Seeds");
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
        constexpr int PerPage = 4;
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
        m->AddHeadingText(text(enginetext::EeMenu));
        m->shown = &earthShown;
        m->busy = &earthBusy;
        m->status = !earthStatus.empty() ? earthStatus : text(enginetext::EeHelp);
        m->making = text(enginetext::EeMaking);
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
        m->AddButtonText(CmdEarthStep, fill(enginetext::EeLands, text(s.lands ? enginetext::EeLandsMade : enginetext::EeLandsOriginal)), Lands);
        // (round 378, docs/FRACTALS.md) a fractal over the earth: which, then what it does and how strongly
        m->AddButtonText(CmdEarthStep, fill(enginetext::EeFractal, s.fractal.empty() ? text(enginetext::EeNone) : s.fractal), Fractal);
        if (!s.fractal.empty())
        {
            const int use = std::clamp(s.fractalUse, 0, 2);
            const std::string how = text(use == 0 ? enginetext::EeFractalLand : use == 1 ? enginetext::EeFractalSea : enginetext::EeFractalBorders);
            m->AddButtonText(CmdEarthStep, enginetext::FillText(how, std::to_string(s.fractalPower ? s.fractalPower : 50) + "%"), FractalHow);
        }
        m->AddButtonText(CmdEarthMap, text(enginetext::EeMapEditor));       // (round 379: the war map editor)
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
    std::unique_ptr<Screen> FrontEnd::EarthFilesMenu()
    {
        auto text = [&](int id) { return res.String(id); };
        auto m = NewMenu(CmdEarthFiles);
        m->AddHeadingText(text(enginetext::EeFiles));
        const auto seedFiles = SeedFiles(files);
        m->AddButtonText(CmdEarthFile, enginetext::FillText(text(enginetext::EeFile), seedFiles.empty() ? text(enginetext::EeNone) : std::to_string(seedFiles.size())));
        m->AddButtonText(CmdEarthDumpSeed, text(enginetext::EeDumpSeed));
        m->AddButtonText(CmdEarthDumpMod, text(enginetext::EeDumpMod));
        m->AddButtonText(CmdEarthPack, text(enginetext::EePack));
        m->AddButtonText(CmdEarthExplain, text(enginetext::EeExplain), 0);     // (round 394, TASKLIST A5)
        // (round 389) how many earths and maps there are to make, the original's and WoW Engine's (core/StateSpace.h)
        {
            double o = 0, e = 0;
            statespace::Totals(statespace::Rows(), o, e);
            m->AddTextBlock(m->WrapBlock(enginetext::FillText(enginetext::FillText(text(enginetext::EeStateSpace), std::to_string(int(o + 0.5))), std::to_string(int(e + 0.5)))));
        }
        m->AddBottomButton(CmdEarthEditor, 0x40F);
        m->SetPrevious(CmdEarthEditor);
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
        if (!screen || screen->Id() != CmdEarthMap || !earthShown || earthPaintedOf == earthShown.get()) return;
        const auto started = SDL_GetTicks();
        earthPainted = PaintedEarth(*earthShown);
        earthPaintedOf = earthShown.get();
        SDL_Log("Earth editor: the war map painted in %u ms", unsigned(SDL_GetTicks() - started));
    }

    std::unique_ptr<Screen> FrontEnd::EarthMapEditor()
    {
        earthWanted = skirmish::Describe(EarthChoices());
        PumpEarthPreview();
        auto m = std::make_unique<EarthMapScreen>(res, MenuBackdrop, res.Human() ? 0x2F6 : 0x2F7);
        m->shown = &earthShown;
        m->painted = &earthPainted;
        m->paintedOf = &earthPaintedOf;
        m->busy = &earthBusy;
        m->status = &earthStatus;
        m->help = res.String(enginetext::EeMapHelp);
        m->making = res.String(enginetext::EeMaking);
        m->SetPrevious(CmdEarthEditor);
        return m;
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
            if (s <= 0 || s > warmap::SectorCount) return std::nullopt;
            const bool side = (SDL_GetModState() & SDL_KMOD_SHIFT) != 0;     // (round 383: Shift, all of its side)
            return Command{ CmdEarthGrow, (earthShown->pointOf[size_t(s)] << 8) | (side ? 2 : 0) | (steps > 0 ? 1 : 0) };
        }
        if (!screen || screen->Id() != CmdEarthEditor) return std::nullopt;
        return static_cast<EarthMenu*>(screen.get())->Step(steps);
    }

    bool FrontEnd::EarthCommand(const Command& command)
    {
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
            case Lands: s.lands = s.lands ? 0 : 1; break;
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
                    s.faction = keep.faction; s.hour = keep.hour; s.size = keep.size; s.balance = keep.balance;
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
            auto work = [job, s, line, from = *mapsFile, maps, nsb, out] {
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
                        [&](int sector) { std::lock_guard<std::mutex> guard(job->lock); job->sector = sector; });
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
                std::vector<size_t> touch(size_t(warmap::SectorCount) + 1, 0);
                size_t own = 0;
                std::vector<size_t> area(size_t(warmap::SectorCount) + 1, 0);
                for (int y = 1; y < g->height - 1; y++)
                    for (int x = 1; x < g->width - 1; x++)
                    {
                        const size_t i = size_t(y) * size_t(g->width) + size_t(x);
                        const int l = g->labels[i];
                        if (l > 0 && l <= warmap::SectorCount) area[size_t(l)]++;
                        if (l != sector) continue;
                        own++;
                        for (const size_t n : { i - 3, i + 3, i - 3 * size_t(g->width), i + 3 * size_t(g->width) })
                        {
                            if (n >= g->labels.size()) continue;
                            const int m = g->labels[n];
                            if (m > 0 && m <= warmap::SectorCount && m != sector) touch[size_t(m)]++;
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
