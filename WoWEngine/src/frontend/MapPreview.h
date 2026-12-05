// (round 510, V034-PLAN.md 2.12, the owner: "we can give warmap previews on the skirmishes and things like that, but with
// a red/green combo for the colours ... I always viewed the map as a sort of health bar between 2 players with potential
// neutral sectors too") a menu with the earth it plays on beside it: each sector in its side's colour at the start (the
// Humans green, the Martians red, no one grey; [Colours] "Map Humans", "Map Martians", "Map no one"), and under it a bar
// of the three shares. A war map's start is warmap::SkirmishOwners, the same the game makes it from; a battle shows its
// sector in the defenders' colour and the sector the attack comes from in the attackers'. Shown with [Modern]
// "Map preview" (on by default since round 558), in the menu's left margin.
#pragma once

#include "frontend/Menu.h"
#include "frontend/Canvas.h"
#include "core/Skirmish.h"
#include "warmap/WarMap.h"
#include "warmap/WarMapData.h"

#include <algorithm>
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
            Menu::Draw(canvas);
            if (!on || !shown || !shown->get()) return;
            const warmap::Geography* g = shown->get();
            if (g->labels.empty() || g->width <= 0 || g->height <= 0) return;
            const Rect r = Place;
            if (g != drawn)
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
            }
            uint32_t* px = canvas.Pixels();
            const int W = canvas.Width(), H = canvas.Height();
            auto put = [&](int x, int y, uint32_t c) {
                const int sx = canvas.OriginX() + x, sy = canvas.OriginY() + y;
                if (sx >= 0 && sy >= 0 && sx < W && sy < H) px[size_t(sy) * size_t(W) + size_t(sx)] = c;
            };
            const int left = r.x + (r.w - pw) / 2, top = r.y;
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
    private:
        mutable const warmap::Geography* drawn = nullptr;
        mutable std::vector<uint32_t> picture;
        mutable int pw = 0, ph = 0;
        mutable std::array<int, 3> counts{};
    };
}
