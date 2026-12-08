// (round 402, the owner: "the state space viewer should be accessible in the human and martian menu somewhere as a
// nondescript thing") the state space drawn by the game itself: Game Options' row showing only WoW Engine's number
// (10^218,568) opens it. A chart at a time, the row under the heading stepping through the series: the shape (a
// spoke a dimension, the original's inside WoW Engine's, as docs/statespace/chart.svg) and the bars (each
// dimension's two counts, as bars.svg); core/StateSpace.h's rows, the same the README's numbers come from.
#include "frontend/FrontEnd.h"

#include <algorithm>
#include <cstdio>
#include <cmath>
#include <optional>

#include <SDL3/SDL_keyboard.h>
#include <SDL3/SDL_keycode.h>
#include <string>

#include "core/EngineText.h"
#include "core/StateSpace.h"

namespace wow
{
    namespace
    {
        constexpr double Pi = 3.14159265358979323846;   // (round 417: MSVC has no M_PI without _USE_MATH_DEFINES)

        constexpr int CmdStateSpace = 0x9073;   // the viewer: param the chart (0 the shape, 1 the bars)

        constexpr int Charts = 6;   // the shape, the bars, the pie, the lines, the gain, (round 568) the table
        constexpr uint32_t OriginalColour = 0xFFFFA060u, EngineColour = 0xFF7FC4FFu;

        class StateSpaceMenu : public Menu
        {
        public:
            using Menu::Menu;
            static constexpr int Shift = 145;                       // the menu to the right, the chart on the left
            static constexpr Rect Area{ 6, 36, 280, 410 };          // (the earth editor's layout)
            static constexpr int CaptionH = 100;                    // (round 404: room for the Martians' larger letters)
            int RowShift() const override { return Shift; }
            int chart = 0;
            int counting = 0;       // (round 568) [WoW Engine] "Data analysis counts"
            bool martian = false;      // (the frame and grid in the side's own tint)

            void Draw(Canvas& canvas) const override
            {
                const int ox = canvas.OriginX(), oy = canvas.OriginY();
                canvas.SetOrigin(ox + Shift, oy);
                Menu::Draw(canvas);
                canvas.SetOrigin(ox, oy);
                uint32_t* px = canvas.Pixels();
                const int W = canvas.Width(), H = canvas.Height();
                const int x0 = ox + Area.x, y0 = oy + Area.y;
                auto put = [&](int x, int y, uint32_t c) {
                    if (x >= 0 && y >= 0 && x < W && y < H) px[size_t(y) * size_t(W) + size_t(x)] = c;
                };
                // (round 403, the owner: "the background of a solid colour doesnt work ... make it fit in") the menu's own
                // backdrop darkened under the chart, as the menus' see-through plates are, a thin frame round it
                for (int y = y0; y < y0 + Area.h; y++)
                    for (int x = x0; x < x0 + Area.w; x++)
                    {
                        if (x < 0 || y < 0 || x >= W || y >= H) continue;
                        uint32_t& c = px[size_t(y) * size_t(W) + size_t(x)];
                        c = 0xFF000000u | ((((c >> 16) & 0xFF) * 2 / 5) << 16) | ((((c >> 8) & 0xFF) * 2 / 5) << 8) | ((c & 0xFF) * 2 / 5);
                    }
                const uint32_t FrameColour = martian ? 0xFF6A5C9Cu : 0xFF8C7458u, Grid = martian ? 0xFF4A4470u : 0xFF6A5A48u;
                for (int x = x0; x < x0 + Area.w; x++) { put(x, y0, FrameColour); put(x, y0 + Area.h - 1, FrameColour); }
                for (int y = y0; y < y0 + Area.h; y++) { put(x0, y, FrameColour); put(x0 + Area.w - 1, y, FrameColour); }
                auto line = [&](double ax, double ay, double bx, double by, uint32_t c) {
                    const int n = std::max(1, int(std::max(std::abs(bx - ax), std::abs(by - ay))));
                    for (int i = 0; i <= n; i++) put(int(ax + (bx - ax) * i / n + 0.5), int(ay + (by - ay) * i / n + 0.5), c);
                };
                const auto rows = statespace::Rows(30, counting);
                double top = 1;
                for (const auto& r : rows) top = std::max(top, r.engine);
                const double logTop = std::log10(1 + top);
                const Font* font = res.GetFont(0x6F);
                if (chart == 0)
                {
                    // the shape: a spoke a dimension, the distance out the digits in its count (a log scale)
                    const double cx = x0 + Area.w / 2.0, cy = y0 + (Area.h - CaptionH) / 2.0, R = std::min(Area.w / 2.0 - 30, (Area.h - CaptionH) / 2.0 - 12);
                    for (double ring = 1; ring <= top * 1.0001; ring *= 10)
                    {
                        const double rr = R * std::log10(1 + ring) / logTop;
                        for (int a = 0; a < 360; a++)
                            put(int(cx + rr * std::cos(a * Pi / 180)), int(cy + rr * std::sin(a * Pi / 180)), Grid);
                    }
                    const size_t n = rows.size();
                    auto at = [&](size_t i, double v, double& x, double& y) {
                        const double a = -Pi / 2 + 2 * Pi * double(i) / double(n), rr = R * std::log10(1 + v) / logTop;
                        x = cx + rr * std::cos(a);
                        y = cy + rr * std::sin(a);
                    };
                    for (size_t i = 0; i < n; i++)
                    {
                        double x, y;
                        at(i, top, x, y);
                        line(cx, cy, x, y, Grid);
                    }
                    for (int side = 0; side < 2; side++)
                        for (size_t i = 0; i < n; i++)
                        {
                            double ax, ay, bx, by;
                            at(i, side ? rows[i].engine : rows[i].original, ax, ay);
                            at((i + 1) % n, side ? rows[(i + 1) % n].engine : rows[(i + 1) % n].original, bx, by);
                            const uint32_t c = side ? EngineColour : OriginalColour;
                            line(ax, ay, bx, by, c);
                            line(ax + 1, ay, bx + 1, by, c);
                        }
                }
                else if (chart == 2)
                {
                    // (round 403) the pie: two rings of slices, the original's inside, WoW Engine's outside, each slice a
                    // dimension weighed by the digits in its count (a log scale, so none vanishes)
                    const double cx = x0 + Area.w / 2.0, cy = y0 + (Area.h - CaptionH) / 2.0, R = std::min(Area.w / 2.0 - 24, (Area.h - CaptionH) / 2.0 - 8);
                    for (int ring = 0; ring < 2; ring++)
                    {
                        double sum = 0;
                        for (const auto& r : rows) sum += std::log10(1 + (ring ? r.engine : r.original)) + 0.02;
                        const double inner = ring ? R * 0.55 : R * 0.12, outer = ring ? R : R * 0.5;
                        for (int py = int(cy - outer); py <= int(cy + outer); py++)
                            for (int px2 = int(cx - outer); px2 <= int(cx + outer); px2++)
                            {
                                const double dx = px2 - cx, dy = py - cy, d = std::sqrt(dx * dx + dy * dy);
                                if (d < inner || d > outer) continue;
                                double a = std::atan2(dy, dx) + Pi / 2;
                                if (a < 0) a += 2 * Pi;
                                double acc = 0;
                                size_t which = 0;
                                for (size_t i = 0; i < rows.size(); i++)
                                {
                                    acc += (std::log10(1 + (ring ? rows[i].engine : rows[i].original)) + 0.02) / sum * 2 * Pi;
                                    if (a <= acc) { which = i; break; }
                                }
                                put(px2, py, Hue(which, ring));
                            }
                    }
                }
                else if (chart == 5)
                {
                    // (round 568, the owner: "we might have more ways we can display those charts") the table: each
                    // dimension by name, the original's count and WoW Engine's as powers of ten, a swatch of its colour
                    const int rowH = std::max(12, (Area.h - CaptionH - 16) / std::max<int>(1, int(rows.size())));
                    for (size_t i = 0; i < rows.size(); i++)
                    {
                        const int y = Area.y + 8 + int(i) * rowH;
                        for (int yy = 2; yy < 9; yy++)
                            for (int xx = 0; xx < 7; xx++) put(x0 + 8 + xx, oy + y + yy, Hue(i, 1));
                        // powers past a thousand shortened (10^1.7M), the name cut to its first line in the menus' font
                        auto power = [](double v) {
                            if (v <= 0) return std::string("1");
                            char b[32];
                            if (v >= 1e6) std::snprintf(b, sizeof b, "10^%.1fM", v / 1e6);
                            else if (v >= 1e4) std::snprintf(b, sizeof b, "10^%.0fk", v / 1e3);
                            else std::snprintf(b, sizeof b, "10^%d", int(v + 0.5));
                            return std::string(b);
                        };
                        if (const Font* f = res.GetFont(0x73))
                        {
                            std::string name = WrapText(*f, rows[i].name, Area.w - 160);
                            if (const size_t nl = name.find('\n'); nl != std::string::npos) name = name.substr(0, nl) + "...";
                            canvas.DrawString(0x73, name, Rect{ Area.x + 20, y, Area.w - 160, rowH }, TextCentreY, TextColours().staticText);
                            canvas.DrawString(0x73, power(rows[i].original) + " / " + power(rows[i].engine), Rect{ Area.x + Area.w - 138, y, 134, rowH }, TextCentreY, TextColours().staticText);
                        }
                    }
                }
                else if (chart == 3 || chart == 4)
                {
                    // (round 403) the lines: each side's counts as a line across the dimensions; the gain (4): the bars
                    // WoW Engine adds to each dimension (its digits over the original's), the original's line over them
                    const int left = x0 + 14, right = x0 + Area.w - 14, bottom = y0 + Area.h - CaptionH - 12, topY = y0 + 14;
                    auto yOf = [&](double v) { return bottom - (bottom - topY) * std::log10(1 + v) / logTop; };
                    auto xOf = [&](size_t i) { return left + (right - left) * double(i) / double(rows.size() - 1); };
                    for (double ring = 1; ring <= top * 1.0001; ring *= 10) line(left, yOf(ring), right, yOf(ring), Grid);
                    if (chart == 4)
                        for (size_t i = 0; i < rows.size(); i++)
                        {
                            const double gain = std::max(0.0, rows[i].engine - rows[i].original);
                            const int bx = int(xOf(i)), by = int(yOf(gain));
                            for (int yy = by; yy <= bottom; yy++)
                                for (int xx = bx - 6; xx <= bx + 6; xx++) put(xx, yy, Hue(i, 1));
                        }
                    for (int side = 0; side < 2; side++)
                    {
                        if (chart == 4 && side == 1) continue;
                        const uint32_t c = side ? EngineColour : OriginalColour;
                        for (size_t i = 0; i + 1 < rows.size(); i++)
                        {
                            const double a = side ? rows[i].engine : rows[i].original, b = side ? rows[i + 1].engine : rows[i + 1].original;
                            line(xOf(i), yOf(a), xOf(i + 1), yOf(b), c);
                            line(xOf(i), yOf(a) + 1, xOf(i + 1), yOf(b) + 1, c);
                        }
                    }
                }
                else
                {
                    // the bars: each dimension's two counts, the original's over WoW Engine's
                    const int rowH = (Area.h - CaptionH - 24) / int(rows.size());    // (above the caption)
                    for (size_t i = 0; i < rows.size(); i++)
                    {
                        const int y = y0 + 10 + int(i) * rowH;
                        for (int side = 0; side < 2; side++)
                        {
                            const double v = side ? rows[i].engine : rows[i].original;
                            const int len = std::max(2, int((Area.w - 20) * std::log10(1 + v) / logTop));
                            for (int yy = 0; yy < 5; yy++)
                                for (int xx = 0; xx < len; xx++) put(x0 + 10 + xx, y + side * 7 + yy, side ? EngineColour : OriginalColour);
                        }
                    }
                }
                if (const Font* f = res.GetFont(0x73))
                    canvas.DrawString(0x73, WrapText(*f, caption, Area.w - 12), Rect{ Area.x + 6, Area.y + Area.h - CaptionH - 4, Area.w - 12, CaptionH }, TextCentreX, TextColours().staticText);   // (the menus' own text colour, [Colours])
                (void)font;
            }
            std::string caption;
            // a dimension's colour in the pie and the gain: round the colour wheel, the outer ring brighter
            static uint32_t Hue(size_t i, int ring)
            {
                const double h = double(i) * 0.61803398875 * 6.0;
                const int k = int(h) % 6;
                const double f = h - std::floor(h);
                const double v = ring ? 200 : 140, lo = v * 0.45, up = lo + (v - lo) * f, down = v - (v - lo) * f;
                double r = v, g = lo, b = lo;
                switch (k) { case 0: r = v; g = up; b = lo; break; case 1: r = down; g = v; b = lo; break; case 2: r = lo; g = v; b = up; break;
                             case 3: r = lo; g = down; b = v; break; case 4: r = up; g = lo; b = v; break; default: r = v; g = lo; b = down; break; }
                return 0xFF000000u | (uint32_t(r) << 16) | (uint32_t(g) << 8) | uint32_t(b);
            }
            // (round 406, the owner: "it fits with the H key that maybe the G key does it for graph") G or Right the next
            // chart, Shift+G or Left the one before
            std::optional<Command> OnKey(int key) override
            {
                const bool shift = (SDL_GetModState() & SDL_KMOD_SHIFT) != 0;
                if (key == SDLK_G || key == SDLK_RIGHT) return Command{ 0x9073, (chart + (shift && key == SDLK_G ? Charts - 1 : 1)) % Charts };
                if (key == SDLK_LEFT) return Command{ 0x9073, (chart + Charts - 1) % Charts };
                return Menu::OnKey(key);
            }
            // the menu's controls where the menu is drawn
            std::optional<Command> OnMouseButton(int x, int y, bool down) override { return Menu::OnMouseButton(x - Shift, y, down); }
            void OnMouseMove(int x, int y) override { Menu::OnMouseMove(x - Shift, y); }
            int CursorAt(int x, int y) const override { return Menu::CursorAt(x - Shift, y); }
            int TipOwner(int x, int y) const override { return Menu::TipOwner(x - Shift, y); }
        };
    }

    std::unique_ptr<Screen> FrontEnd::StateSpaceView(int chart)
    {
        auto m = std::make_unique<StateSpaceMenu>(CmdStateSpace, res, settings.colours, 0x36F, res.Human() ? 0x2F6 : 0x2F7, 0);
        m->chart = ((chart % Charts) + Charts) % Charts;
        m->martian = !res.Human();
        double o = 0, e = 0;
        m->counting = std::clamp(ini.GetInt("WoW Engine", "Data analysis counts", 0), 0, 2);
        statespace::Totals(statespace::Rows(30, m->counting), o, e);
        m->AddHeadingText(res.String(enginetext::SsButton));
        // (round 403, the owner: "toggle the type of graph or chart it displays, pie charts, bar graphs, line graphs,
        // combined graphs") the row steps through the series
        static constexpr int Names[Charts] = { enginetext::SsShape, enginetext::SsBars, enginetext::SsPie, enginetext::SsLines, enginetext::SsGain, enginetext::SsTable };
        m->AddButtonText(CmdStateSpace, enginetext::FillText(res.String(enginetext::SsChart), res.String(Names[m->chart])), (m->chart + 1) % Charts);
        // (round 568) what's counted, a row stepping round the three
        static constexpr int Counts[3] = { enginetext::SsCountBase, enginetext::SsCountOptions, enginetext::SsCountPlay };
        m->AddButtonText(CmdStateSpace, enginetext::FillText(res.String(enginetext::SsCount), res.String(Counts[m->counting])), 1000 + m->chart);
        m->caption = enginetext::FillText(enginetext::FillText(res.String(enginetext::SsAbout), std::to_string(int(o + 0.5))), std::to_string(int(e + 0.5)), "%e") +
                     " " + res.String(enginetext::SsKey);
        m->AddBottomButton(0x8E, 0x40F);
        m->SetPrevious(0x8E);
        return m;
    }

    bool FrontEnd::StateSpaceCommand(const Command& command)
    {
        if (command.id != CmdStateSpace) return false;
        if (command.param >= 1000)
        {
            // (round 568) the counting row: the next of the three, the same chart
            ini.SetInt("WoW Engine", "Data analysis counts", (std::clamp(ini.GetInt("WoW Engine", "Data analysis counts", 0), 0, 2) + 1) % 3);
            ShowMenu(StateSpaceView(command.param - 1000), 0x8E);
            return true;
        }
        ShowMenu(StateSpaceView(command.param), 0x8E);
        return true;
    }
}
