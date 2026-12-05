// (round 510, V034-PLAN.md 2.12, the owner: "we can give warmap previews on the skirmishes and things like that, but with
// a red/green combo for the colours ... I always viewed the map as a sort of health bar between 2 players with potential
// neutral sectors too") a menu with the earth it plays on beside it: each sector in its side's colour at the start (the
// Humans green, the Martians red, no one grey; [Colours] "Map Humans", "Map Martians", "Map no one"), and under it a bar
// of the three shares. A war map's start is warmap::SkirmishOwners, the same the game makes it from; a battle shows its
// sector in the defenders' colour and the sector the attack comes from in the attackers'. Shown with [Modern]
// "Map preview" (on by default since round 558), in the menu's left margin. (Round 560, TASKLIST U3, the owner: "wasn't the
// other map more centred and spaced away from the menu ... it was possible to double click the map ... to jump into the
// editor") 1, the default now, laid out as the earth editor's: the menu moved aside (its ShiftBy) and the earth in the
// room beside it, a double click on a war map's earth opening its drawing (CmdEarthDraw); 2 the margin as before.
#pragma once

#include "frontend/Menu.h"
#include "frontend/Canvas.h"
#include "core/Skirmish.h"
#include "warmap/WarMap.h"
#include "warmap/WarMapData.h"

#include <SDL3/SDL_timer.h>

#include <algorithm>
#include <cstdlib>
#include <optional>
#include <array>
#include <memory>
#include <string>
#include <vector>

namespace wow
{
    class MapPreviewMenu : public Menu
    {
    public:
        using Menu::Menu;
        static constexpr Rect Place{ 6, 22, 130, 404 };     // the left margin of a 640 x 480 menu
        // (round 560) beside: the earth editor's EarthMenu::ShiftBy and Place, the menu moved right, the earth on the left
        static constexpr int ShiftBy = 145;
        static constexpr Rect Beside{ 6, 36, 280, 380 };
        bool beside = false;
        static constexpr int CmdDraw = 0x907B;              // the earth editor's drawing (CmdEarthDraw)
        int Shift() const { return on && beside ? room.x + room.w - 640 + ShiftBy : 0; }
        Rect Area() const
        {
            if (!beside) return Place;
            return Rect{ room.x + Beside.x, room.y + Beside.y, room.w - (640 - Beside.w), room.h - (480 - Beside.h) };
        }
        // the earth's picture on screen, for the drawing's zoom from it
        Rect PictureRect() const { return Rect{ pictureX, pictureY, pw, ph }; }
        const std::shared_ptr<const warmap::Geography>* shown = nullptr;
        skirmish::Settings settings;            // resolved: every choice the game will play
        uint32_t human = 0xFF2E9A3Cu, martian = 0xFFC83030u, none = 0xFF7C7C7Cu;
        bool on = false;

        // (round 511) the homes: the original's earth's moved by the settings (homes=), a made earth's its own
        int HumanHome(const warmap::Geography& g) const { return !settings.Multiverse() && settings.humanHome ? settings.humanHome : g.humanHome; }
        int MartianHome(const warmap::Geography& g) const { return !settings.Multiverse() && settings.martianHome ? settings.martianHome : g.martianHome; }
        // each sector's side at the start: 0 the Humans, 1 the Martians, 2 no one (index 0 unused)
        std::vector<int> Sides(const warmap::Geography& g) const
        {
            std::vector<int> side(size_t(warmap::SectorCapacity) + 1, 2);
            const int playerFaction = std::clamp(settings.faction, 0, 1);
            if (settings.kind == skirmish::Kind::Battle)
            {
                const int defenders = settings.defends == 1 ? playerFaction : 1 - playerFaction;
                const int attackers = settings.civilWar == 1 ? playerFaction : 1 - defenders;
                if (settings.from >= 1 && settings.from <= g.count) side[size_t(settings.from)] = attackers;
                if (settings.sector >= 1 && settings.sector <= g.count) side[size_t(settings.sector)] = defenders;
                return side;
            }
            const int hh = HumanHome(g), mh = MartianHome(g);
            const int home = playerFaction == 0 ? hh : mh, away = playerFaction == 0 ? mh : hh;
            const warmap::SkirmishStart start = warmap::SkirmishOwners(g, settings, home, away);
            for (int s = 1; s <= g.count; s++)
            {
                const int o = start.owner[size_t(s)];
                side[size_t(s)] = o == 2 ? 2 : o == 0 ? playerFaction : 1 - playerFaction;
            }
            return side;
        }

        void Draw(Canvas& canvas) const override
        {
            {
                const int ox = canvas.OriginX(), oy = canvas.OriginY();
                canvas.SetOrigin(ox + Shift(), oy);
                Menu::Draw(canvas);
                canvas.SetOrigin(ox, oy);
            }
            if (!on || !shown || !shown->get()) return;
            const warmap::Geography* g = shown->get();
            if (g->labels.empty() || g->width <= 0 || g->height <= 0) return;
            const Rect r = Area();
            if (g != drawn || r.w != drawnW || r.h != drawnH)
            {
                const std::vector<int> side = Sides(*g);
                counts = { 0, 0, 0 };
                for (int s = 1; s <= g->count; s++) counts[size_t(side[size_t(s)])]++;
                const double scale = std::max(double(g->width) / r.w, double(g->height) / (r.h - 24));
                pw = std::max(1, int(g->width / scale));
                ph = std::max(1, int(g->height / scale));
                std::vector<int> lab(size_t(pw) * size_t(ph));
                for (int y = 0; y < ph; y++)
                    for (int x = 0; x < pw; x++)
                    {
                        const int sx = std::min(g->width - 1, int((x + 0.5) * scale)), sy = std::min(g->height - 1, int((y + 0.5) * scale));
                        const int l = g->labels[size_t(sy) * size_t(g->width) + size_t(sx)];
                        lab[size_t(y) * size_t(pw) + size_t(x)] = l >= 1 && l <= g->count ? l : 0;
                    }
                picture.assign(lab.size(), 0);
                const uint32_t colour[3] = { human, martian, none };
                for (int y = 0; y < ph; y++)
                    for (int x = 0; x < pw; x++)
                    {
                        const int l = lab[size_t(y) * size_t(pw) + size_t(x)];
                        // a dark line wherever a pixel's sector differs from the one beside or below it (borders, coasts)
                        bool edge = false;
                        if (x + 1 < pw && lab[size_t(y) * size_t(pw) + size_t(x + 1)] != l) edge = true;
                        if (y + 1 < ph && lab[size_t(y + 1) * size_t(pw) + size_t(x)] != l) edge = true;
                        uint32_t c = l == 0 ? 0xFF1E3248u : colour[side[size_t(l)]];
                        if (edge && l) c = 0xFF101010u;
                        // the homes marked (a war map's): dots of white
                        if (l && settings.kind != skirmish::Kind::Battle && (l == HumanHome(*g) || l == MartianHome(*g)) && ((x + y) & 3) == 0) c = 0xFFF0F0F0u;
                        picture[size_t(y) * size_t(pw) + size_t(x)] = c;
                    }
                drawn = g;
                drawnW = r.w; drawnH = r.h;
            }
            uint32_t* px = canvas.Pixels();
            const int W = canvas.Width(), H = canvas.Height();
            auto put = [&](int x, int y, uint32_t c) {
                const int sx = canvas.OriginX() + x, sy = canvas.OriginY() + y;
                if (sx >= 0 && sy >= 0 && sx < W && sy < H) px[size_t(sy) * size_t(W) + size_t(sx)] = c;
            };
            const int left = r.x + (r.w - pw) / 2, top = beside ? r.y + (r.h - 24 - ph) / 2 : r.y;
            pictureX = left; pictureY = top;
            // a dark ground a pixel round the earth and the bar
            for (int y = top - 2; y < top + ph + 16; y++)
                for (int x = left - 2; x < left + pw + 2; x++) put(x, y, 0xFF06080Cu);
            for (int y = 0; y < ph; y++)
                for (int x = 0; x < pw; x++) put(left + x, top + y, picture[size_t(y) * size_t(pw) + size_t(x)]);
            // the bar: the Humans' share from the left, the Martians' from the right, no one's between (the health bar)
            const int total = std::max(1, counts[0] + counts[1] + counts[2]);
            const int hw = pw * counts[0] / total, mw = pw * counts[1] / total;
            for (int y = top + ph + 4; y < top + ph + 12; y++)
                for (int x = 0; x < pw; x++) put(left + x, y, x < hw ? human : x >= pw - mw ? martian : none);
        }
        // the count of sectors each side holds at the start (for the tests and the log)
        std::array<int, 3> Counts() const { return counts; }

        // (round 560) beside, the menu's rows where they're drawn; a double click on a war map's earth, its drawing
        // (the menu is made again after each click, so the last click is kept here, as the earth editor's)
        std::optional<Command> OnMouseButton(int x, int y, bool down) override
        {
            if (down && on && beside && drawn && settings.kind != skirmish::Kind::Battle && x >= pictureX && y >= pictureY && x < pictureX + pw && y < pictureY + ph)
            {
                static uint64_t lastTicks = 0;
                static int lastX = -100, lastY = -100;
                const uint64_t now = SDL_GetTicks();
                const bool twice = now - lastTicks < 450 && std::abs(x - lastX) + std::abs(y - lastY) < 6;
                lastTicks = twice ? 0 : now;
                lastX = x; lastY = y;
                if (twice) return Command{ CmdDraw, 0 };
                return std::nullopt;
            }
            return Menu::OnMouseButton(x - Shift(), y, down);
        }
        void OnMouseMove(int x, int y) override { Menu::OnMouseMove(x - Shift(), y); }
        int CursorAt(int x, int y) const override { return Menu::CursorAt(x - Shift(), y); }
        int TipOwner(int x, int y) const override { return Menu::TipOwner(x - Shift(), y); }
    private:
        mutable int pictureX = 0, pictureY = 0, drawnW = 0, drawnH = 0;
        mutable const warmap::Geography* drawn = nullptr;
        mutable std::vector<uint32_t> picture;
        mutable int pw = 0, ph = 0;
        mutable std::array<int, 3> counts{};
    };
}
