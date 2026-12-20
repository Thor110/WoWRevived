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
#include <cmath>
#include <cstdlib>
#include <optional>
#include <array>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace wow
{
    struct MapPreviewPicture { int x = 0, y = 0, w = 0, h = 0; std::vector<int> labels; };   // (round 563)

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
        // (round 565, V034-PLAN.md 5.7) a double click on a sector: its battle map in the editor, then back to this menu
        static constexpr int CmdSectorEditor = 0x90BE;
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
        // (round 563, the owner: "drag the little dashed HQs on the main menu warmap preview and rearrange the map") a
        // war map's homes dragged to another sector on the earth ([Modern] "Drag homes on the map"): CmdHome, param the
        // side (0 the Humans, 1 the Martians) times 100 plus the sector dropped on
        bool dragHomes = false;
        static constexpr int CmdHome = 0x90BB;
        // (round 563, the owner: "mouse wheel any thing on screen, including the minimap preview ... adjust strength from
        // neutral 0 to 100% green or -100% red") the wheel over a war map's sector steps its lean by 25 (up the Humans'
        // way): CmdLean, param the sector times 1000 plus the new percent plus 100 (leans= in the seed line)
        static constexpr int CmdLean = 0x90BC;
        // (round 563, the owner: "a swap hq toggle button available in any place the warmap mini preview appears") a
        // war map's earth has Swap homes under its bar: CmdHome with SwapHomes, the two homes traded
        static constexpr int SwapHomes = 9999;
        std::string swapLabel = "Swap homes";
        bool SwapShown() const { return settings.kind != skirmish::Kind::Battle && !swapLabel.empty(); }
        int Below() const { return SwapShown() ? 46 : 24; }      // the room under the earth: the bar, and the button
        // (round 563, the owner: "centre the preview of the mini warmap as per the height of the menu alongside it") beside,
        // the earth, its bar and the button centred on the menu's own rows (its heading to its bottom button), kept
        // inside the room
        std::pair<int, int> RowsSpan() const
        {
            int lo = 1 << 30, hi = -(1 << 30);
            for (const Button& b : buttons) if (b.rect.h > 0) { lo = std::min(lo, b.rect.y); hi = std::max(hi, b.rect.y + b.rect.h); }
            return { lo, hi };
        }
        int MiddleTop(const Rect& r) const { return r.y + (r.h - Below() - ph) / 2; }
        Rect SwapRect() const { return Rect{ pictureX, pictureY + ph + 18, pw, 20 }; }
        // (round 563, the owner: "scroll the green or the red side of the health ... such that its strength grows to its
        // limits and or becomes neutral") the wheel over the bar of shares under the earth: every sector but the homes
        // stepped by 25 the same way, the leans written whole (CmdLean with param -1 takes them from here)
        inline static std::string barLeans;
        // a sector's lean now, the Humans' way, in percent: set by hand, else as the start draws it (to the nearest 25)
        int LeanOf(const warmap::Geography& g, int sector, const warmap::SkirmishStart& start, const std::map<int, int>& set) const
        {
            if (auto it = set.find(sector); it != set.end()) return it->second;
            const double v = start.lean[size_t(sector)] * (std::clamp(settings.faction, 0, 1) == 1 ? -1.0 : 1.0);
            return start.owner[size_t(sector)] == 2 ? 0 : std::clamp(int(std::lround(v * 4.0)) * 25, -100, 100);
            (void)g;
        }
        // (round 568, V034-PLAN.md 5.7: "more of the war map editor's controls there") the wheel with Shift or Ctrl, or
        // over the bar's ends: CmdPreviewSet, param the field times 1000 plus the new value plus 100. Fields: 1 the
        // neutral share (Shift over the bar, 0-100 by 10), 2 the balance (Ctrl over the bar, 0-3 round), 3 and 4 the
        // Humans' and the Martians' weapons (over the bar's left and right ends, 1-3), 5 the hour (Shift over the
        // earth, 0-23 round), 6 the pods on a made earth (Ctrl over the earth, 0 or 1: [Modern] "Pods on made earths")
        static constexpr int CmdPreviewSet = 0x90C0;
        bool podsOn = false;            // ([Modern] "Pods on made earths", as the menu was made)
        static constexpr int BarEnd = 14;   // the bar's ends, in pixels, where the wheel steps a side's weapons
        // (round 648, docs/PROCEDURAL-MAPS.md phase 13, "Make this sector again") Alt and the wheel over a sector of a
        // made earth with procedural battle maps: its sub-seed stepped (sectorseed=; 0 its own seed, 1-999 another):
        // CmdSectorSeed, param the sector times 1000 plus the new sub-seed
        static constexpr int CmdSectorSeed = 0x90CB;
        std::optional<Command> WheelAt(int steps, bool shift = false, bool ctrl = false, bool alt = false) const
        {
            if (alt && on && shown && shown->get() && steps && settings.Multiverse() && settings.lands == skirmish::ProceduralLands)
            {
                const int sector = SectorAt(mouseX, mouseY);
                if (sector < 1) return std::nullopt;
                const int now = skirmish::SectorSubSeed(settings, sector);
                return Command{ CmdSectorSeed, sector * 1000 + std::clamp(now + (steps > 0 ? 1 : -1), 0, 999) };
            }
            if (!on || !dragHomes || !shown || !shown->get() || settings.kind == skirmish::Kind::Battle || !steps) return std::nullopt;
            const warmap::Geography& g = *shown->get();
            {
                const Picture& q = drawn ? Picture{ pictureX, pictureY, pw, ph, labels } : lastPicture;
                const bool overBar = q.w > 0 && mouseX >= q.x - 2 && mouseX < q.x + q.w + 2 && mouseY >= q.y + q.h + 2 && mouseY < q.y + q.h + 15;
                const bool overEarth = q.w > 0 && mouseX >= q.x && mouseX < q.x + q.w && mouseY >= q.y && mouseY < q.y + q.h;
                const int dir = steps > 0 ? 1 : -1;
                auto set = [](int field, int value) { return Command{ CmdPreviewSet, field * 1000 + value + 100 }; };
                if (overBar && shift) return set(1, std::clamp((settings.neutral < 0 ? 0 : settings.neutral) + 10 * dir, 0, 100));
                if (overBar && ctrl) return set(2, ((std::max(settings.balance, 0) + dir) % 4 + 4) % 4);
                if (overBar && (mouseX < q.x + BarEnd || mouseX >= q.x + q.w - BarEnd))
                {
                    // the bar's Humans' end on the left, the Martians' on the right; generation[0] the player's side
                    const bool humansEnd = mouseX < q.x + BarEnd;
                    const bool players = humansEnd == (std::clamp(settings.faction, 0, 1) == 0);
                    const int now = std::clamp(settings.generation[players ? 0 : 1], 1, 3);
                    return set(humansEnd ? 3 : 4, std::clamp(now + dir, 1, 3));
                }
                if (overEarth && shift) return set(5, ((std::max(settings.hour, 0) + dir) % 24 + 24) % 24);
                if (overEarth && ctrl && settings.Multiverse()) return set(6, podsOn ? 0 : 1);
                if (shift || ctrl) return std::nullopt;
            }
            const int hh = HumanHome(g), mh = MartianHome(g), playerFaction = std::clamp(settings.faction, 0, 1);
            const warmap::SkirmishStart start = warmap::SkirmishOwners(g, settings, playerFaction == 0 ? hh : mh, playerFaction == 0 ? mh : hh);
            const std::map<int, int> set = skirmish::ParseLeans(settings.leans);
            const int step = steps > 0 ? 25 : -25;
            const Picture& p = drawn ? Picture{ pictureX, pictureY, pw, ph, labels } : lastPicture;
            if (p.w > 0 && mouseX >= p.x - 2 && mouseX < p.x + p.w + 2 && mouseY >= p.y + p.h + 2 && mouseY < p.y + p.h + 15)
            {
                std::map<int, int> all;
                for (int s = 1; s <= g.count; s++)
                    if (s != hh && s != mh) all[s] = std::clamp(LeanOf(g, s, start, set) + step, -100, 100);
                barLeans = skirmish::LeansText(all);
                return Command{ CmdLean, -1 };
            }
            const int sector = SectorAt(mouseX, mouseY);
            // (round 569, V034-PLAN.md 5.7) the wheel over a home: its own strength, 25% a step (homestrength=)
            if (sector >= 1 && (sector == hh || sector == mh))
            {
                const int side = sector == hh ? 0 : 1;
                return Command{ CmdPreviewSet, (7 + side) * 1000 + std::clamp(settings.homeStrength[side] + (steps > 0 ? 25 : -25), 25, 300) + 100 };
            }
            if (sector < 1) return std::nullopt;
            const int next = std::clamp(LeanOf(g, sector, start, set) + step, -100, 100);
            return Command{ CmdLean, sector * 1000 + next + 100 };
        }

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
                firm.clear();
                const int defenders = settings.defends == 1 ? playerFaction : 1 - playerFaction;
                const int attackers = settings.civilWar == 1 ? playerFaction : 1 - defenders;
                if (settings.from >= 1 && settings.from <= g.count) side[size_t(settings.from)] = attackers;
                if (settings.sector >= 1 && settings.sector <= g.count) side[size_t(settings.sector)] = defenders;
                return side;
            }
            const int hh = HumanHome(g), mh = MartianHome(g);
            const int home = playerFaction == 0 ? hh : mh, away = playerFaction == 0 ? mh : hh;
            const warmap::SkirmishStart start = warmap::SkirmishOwners(g, settings, home, away);
            firm.assign(size_t(warmap::SectorCapacity) + 1, 1.0);
            for (int s = 1; s <= g.count; s++) firm[size_t(s)] = std::fabs(start.lean[size_t(s)]);   // (round 563)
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
            Rect r = Area();
            // (round 563) beside, as tall as the menu's rows (its panel's edges a little past them), centred on them
            if (beside)
            {
                const auto [lo, hi] = RowsSpan();
                if (lo < hi)
                {
                    // the same room above and below the rows' middle, so the earth's middle is level with theirs
                    const int middle = (lo + hi) / 2, half = std::min({ (hi - lo) / 2 + 8, middle - r.y, r.y + r.h - middle });
                    if (half > 60) { r.y = middle - half; r.h = 2 * half; }
                }
            }
            if (g != drawn || r.w != drawnW || r.h != drawnH)
            {
                const std::vector<int> side = Sides(*g);
                counts = { 0, 0, 0 };
                for (int s = 1; s <= g->count; s++) counts[size_t(side[size_t(s)])]++;
                const double scale = std::max(double(g->width) / r.w, double(g->height) / (r.h - Below()));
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
                labels = lab;
                {
                    // (round 648) each sector's middle, for its sub-seed's number
                    std::vector<long long> sx(size_t(g->count) + 1, 0), sy(sx.size(), 0), n(sx.size(), 0);
                    for (int y = 0; y < ph; y++)
                        for (int x = 0; x < pw; x++)
                            if (const int l = lab[size_t(y) * size_t(pw) + size_t(x)]; l > 0) { sx[size_t(l)] += x; sy[size_t(l)] += y; n[size_t(l)]++; }
                    middles.assign(sx.size(), { -1, -1 });
                    for (size_t l = 1; l < sx.size(); l++)
                        if (n[l]) middles[l] = { int(sx[l] / n[l]), int(sy[l] / n[l]) };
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
                        // (round 563) a war map's sector shaded by how firmly it's held: full colour at 100%, darker toward 0
                        if (l && side[size_t(l)] != 2 && size_t(l) < firm.size())
                        {
                            const double k = 0.45 + 0.55 * std::clamp(firm[size_t(l)], 0.0, 1.0);
                            c = 0xFF000000u | (uint32_t(((c >> 16) & 0xFF) * k) << 16) | (uint32_t(((c >> 8) & 0xFF) * k) << 8) | uint32_t((c & 0xFF) * k);
                        }
                        if (edge && l) c = 0xFF101010u;
                        // the homes marked (a war map's): dots of white
                        // (round 569) thicker for a home made stronger (homestrength=), thinner for one made weaker
                        if (l && settings.kind != skirmish::Kind::Battle && (l == HumanHome(*g) || l == MartianHome(*g)))
                        {
                            const int strength = settings.homeStrength[l == HumanHome(*g) ? 0 : 1];
                            const int mask = strength > 100 ? 1 : strength < 100 ? 7 : 3;
                            if (((x + y) & mask) == 0 && (mask != 7 || (y & 1) == 0)) c = 0xFFF0F0F0u;
                        }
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
            const int left = r.x + (r.w - pw) / 2, top = beside ? MiddleTop(r) : r.y;
            pictureX = left; pictureY = top;
            if (lastPicture.x != left || lastPicture.y != top || lastPicture.labels.size() != labels.size()) lastPicture = Picture{ left, top, pw, ph, labels };
            else if (lastPicture.labels != labels) lastPicture.labels = labels;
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
            // (round 648, phase 13) a procedural sector made again (sectorseed=): its sub-seed's number on it, "#S"
            if (settings.Multiverse() && settings.lands == skirmish::ProceduralLands && !settings.sectorSeeds.empty())
                for (const auto& [sector, sub] : skirmish::ParseSectorSeeds(settings.sectorSeeds))
                    if (size_t(sector) < middles.size() && middles[size_t(sector)].first >= 0)
                    {
                        const auto [mx, my] = middles[size_t(sector)];
                        const Rect at{ left + mx - 20, top + my - 6, 40, 12 };
                        for (int y = at.y + 2; y < at.y + at.h - 1; y++)
                            for (int x = at.x + 8; x < at.x + at.w - 8; x++) put(x, y, 0xFF101010u);
                        canvas.DrawString(0x73, "#" + std::to_string(sub), at, TextCentreX | TextCentreY);
                    }
            // (round 563) Swap homes, a button under the bar
            if (SwapShown())
            {
                const Rect b = SwapRect();
                const bool over = mouseX >= b.x && mouseY >= b.y && mouseX < b.x + b.w && mouseY < b.y + b.h;
                for (int y = 0; y < b.h; y++)
                    for (int x = 0; x < b.w; x++)
                        put(b.x + x, b.y + y, x == 0 || y == 0 || x == b.w - 1 || y == b.h - 1 ? 0xFF8C7A50u : over ? 0xFF3A3222u : 0xFF1E1A12u);
                canvas.DrawString(0x73, swapLabel, Rect{ b.x, b.y, b.w, b.h }, TextCentreX | TextCentreY);
            }
            // (round 563) a home being dragged: the sector under the mouse lit in white dots, a square in the side's colour
            if (dragging)
            {
                const int under = SectorAt(mouseX, mouseY);
                if (under > 0)
                    for (int y = 0; y < ph; y++)
                        for (int x = 0; x < pw; x++)
                            if (labels[size_t(y) * size_t(pw) + size_t(x)] == under && ((x + y) & 1) == 0) put(left + x, top + y, 0xFFF0F0F0u);
                const uint32_t c = dragging == 1 ? human : martian;
                for (int y = -4; y <= 4; y++)
                    for (int x = -4; x <= 4; x++) put(mouseX + x, mouseY + y, std::abs(x) == 4 || std::abs(y) == 4 ? 0xFFF0F0F0u : c);
            }
        }
        // (round 563) the sector at a point on the screen (0 the sea or off the earth)
        // (the last one drawn's, kept across the menu made again, so a turn of the wheel straight after another finds it)
        int SectorAt(int x, int y) const
        {
            const Picture& p = drawn ? Picture{ pictureX, pictureY, pw, ph, labels } : lastPicture;
            if (x < p.x || y < p.y || x >= p.x + p.w || y >= p.y + p.h || p.labels.empty()) return 0;
            return p.labels[size_t(y - p.y) * size_t(p.w) + size_t(x - p.x)];
        }
        // the count of sectors each side holds at the start (for the tests and the log)
        std::array<int, 3> Counts() const { return counts; }

        // (round 560) beside, the menu's rows where they're drawn; a double click on a war map's earth, its drawing
        // (the menu is made again after each click, so the last click is kept here, as the earth editor's)
        std::optional<Command> OnMouseButton(int x, int y, bool down) override
        {
            // (round 563) a home dropped: the sector under the mouse, if it isn't where it was
            if (!down && dragging)
            {
                const int side = dragging - 1, from = dragFrom, to = SectorAt(x, y);
                dragging = 0;
                if (to > 0 && to != from) return Command{ CmdHome, side * 100 + to };
                return std::nullopt;
            }
            if (down && on && drawn && SwapShown())
            {
                const Rect b = SwapRect();
                if (x >= b.x && y >= b.y && x < b.x + b.w && y < b.y + b.h) return Command{ CmdHome, SwapHomes };
            }
            if (down && on && dragHomes && drawn && shown && shown->get() && settings.kind != skirmish::Kind::Battle)
            {
                const int at = SectorAt(x, y);
                const warmap::Geography& g = *shown->get();
                if (at > 0 && (at == HumanHome(g) || at == MartianHome(g)))
                {
                    dragging = at == HumanHome(g) ? 1 : 2;
                    dragFrom = at;
                    mouseX = x; mouseY = y;
                    if (!beside) return std::nullopt;
                }
            }
            if (down && on && beside && drawn && settings.kind != skirmish::Kind::Battle && x >= pictureX && y >= pictureY && x < pictureX + pw && y < pictureY + ph)
            {
                static uint64_t lastTicks = 0;
                static int lastX = -100, lastY = -100;
                const uint64_t now = SDL_GetTicks();
                const bool twice = now - lastTicks < 450 && std::abs(x - lastX) + std::abs(y - lastY) < 6;
                lastTicks = twice ? 0 : now;
                lastX = x; lastY = y;
                if (twice)
                {
                    dragging = 0;
                    const int at = SectorAt(x, y);
                    return at > 0 ? Command{ CmdSectorEditor, at } : Command{ CmdDraw, 0 };   // (the sea: the drawing)
                }
                return std::nullopt;
            }
            return Menu::OnMouseButton(x - Shift(), y, down);
        }
        void OnMouseMove(int x, int y) override { mouseX = x; mouseY = y; Menu::OnMouseMove(x - Shift(), y); }
        int CursorAt(int x, int y) const override { return Menu::CursorAt(x - Shift(), y); }
        int TipOwner(int x, int y) const override { return Menu::TipOwner(x - Shift(), y); }
    private:
        mutable int pictureX = 0, pictureY = 0, drawnW = 0, drawnH = 0;
        mutable const warmap::Geography* drawn = nullptr;
        mutable std::vector<uint32_t> picture;
        mutable int pw = 0, ph = 0;
        mutable std::array<int, 3> counts{};
        mutable std::vector<int> labels;            // (round 563) each picture pixel's sector
        mutable std::vector<std::pair<int, int>> middles;   // (round 648) each sector's middle on the picture (-1 none)
        mutable std::vector<double> firm;           // (round 563) each sector's hold, 0-1 (a war map's)
        using Picture = MapPreviewPicture;
        inline static Picture lastPicture;
        int dragging = 0, dragFrom = 0;             // (round 563) 1 the Humans' home held, 2 the Martians'
        // (the menu's made again after every change, so the mouse kept across them: the wheel turned again where it was)
        inline static int mouseX = -100, mouseY = -100;
    };
}
