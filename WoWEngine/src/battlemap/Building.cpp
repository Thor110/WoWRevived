// Building on the battle map (docs/BATTLEMAP.md "Building on the battle map"): the Build List's construction
// items start a placement tool in the view (cursor modes 4-6, 0x42E790 -> 0x485F60), which draws the footprint
// green where it can go and red where it can't, and on a click orders it (0x80A4 -> the Build List 0x460EC1 ->
// packet 0x16), the construction made where it was put at once (0x43CD10) and growing with its factory's hours.
#include "battlemap/BattleMap.h"

#include <SDL3/SDL_log.h>

#include <algorithm>
#include <cmath>

namespace wow
{
    namespace
    {
        // dword_4DAF80 / dword_4DAF7C (0x40B120): the palette's nearest to 6-bit (0, 0x30, 0) and (0x30, 0, 0)
        constexpr uint32_t PlaceGreen = 0x00C000, PlaceRed = 0xC00000;
    }

    // (round 458 / 497) a hologram's look: light green (or red), half seen through, every third line brighter
    static void HoloTint(Canvas& canvas, int x, int y, int lum, bool ok)
    {
        const int cw = canvas.Width(), ch = canvas.Height();
        if (x < 0 || y < 0 || x >= cw || y >= ch) return;
        uint32_t& d = canvas.Pixels()[size_t(y) * size_t(cw) + size_t(x)];
        const int glow = (y % 3 == 0) ? 40 : 0;
        const int hi = std::min(255, 150 + lum * 105 / 255 + glow), lo = std::min(255, lum * 2 / 3 + glow);
        const int r = ok ? lo : hi, gg = ok ? hi : lo, b = ok ? std::min(255, lo + 30) : lo;
        const int dr = (d >> 16) & 0xFF, dg = (d >> 8) & 0xFF, db = d & 0xFF;
        d = 0xFF000000u | uint32_t((r * 3 + dr * 2) / 5) << 16 | uint32_t((gg * 3 + dg * 2) / 5) << 8 | uint32_t((b * 3 + db * 2) / 5);
    }

    // a cut-out model as a hologram, its foot at the screen point (ux, uy)
    static void HoloModel(Canvas& canvas, const std::vector<uint32_t>& pic, int w, int h, int ux, int uy, bool ok)
    {
        const int x0 = ux - w / 2, y0 = uy - h * 2 / 3;
        for (int y = 0; y < h; y++)
            for (int x = 0; x < w; x++)
            {
                const uint32_t c = pic[size_t(y) * size_t(w) + size_t(x)];
                if (!c) continue;
                const int lum = int(((c >> 16) & 0xFF) * 3 + ((c >> 8) & 0xFF) * 6 + (c & 0xFF)) / 10;
                HoloTint(canvas, x0 + x, y0 + y, lum, ok);
            }
    }

    void BattleMap::StartPlacing(int type, bool scenery)
    {
        PlaceTool t;
        t.type = type;
        t.scenery = scenery;
        // 0x460D70: the military bridge (0x1BC) mode 5, the fences and walls (0x1C3-0x1C8) mode 6, the rest 4
        t.mode = type == 0x1BC ? 5 : (type >= 0x1C3 && type <= 0x1C8) ? 6 : 4;
        auto u = setup.units->find(type);
        const int half = u == setup.units->end() ? 8 : u->second.currentHitPoints;   // the type's +0x46
        t.size = ((2 * half) + 14) & ~15;
        // (round 583) scenery's ground is its own (Radius46), as the editor's footprint has it, not a hit point count
        if (scenery) t.size = std::clamp(2 * Radius46(type), 16, 96);
        t.water = type >= 0x27 && type <= 0x29;     // the shipyards (+0x41)
        tool = t;
        dragging = boxActive = false;
        // (round 497, [Modern] "Placement hologram") a building's own model, cut out once from one of its kind on
        // the map; none there (or a line of posts), the original's outline alone
        placePic.clear();
        if (setup.placeHologram && t.mode == 4 && !CutOut(type, HoloW, HoloH, placePic)) placePic.clear();
        // (round 514) the scenery's own picture, made as its made icon is (CutOutScenery), always: none stands to copy
        placeW = HoloW; placeH = HoloH;
        if (scenery && type == station::Type) { placeW = StationHoloW; placeH = StationHoloH; }
        if (scenery && type != station::Type && !CutOutScenery(type, placeW, placeH, placePic)) placePic.clear();
        // (round 607) a railway station's picture is made at the heading it snaps to (UpdatePlacing)
    }

    bool BattleMap::PlacingWheel(int steps)
    {
        if (!tool || !tool->scenery || tool->type != station::Type || !steps) return false;
        tool->flip = !tool->flip;
        return true;
    }

    // 0x4A14C0's test: the world point in vertices ((v << 16) / the cell), half the footprint ((size << 16) / the
    // cell + 1) / 2 either way, and 0x47B610 over that
    bool BattleMap::PostOk(int x, int y, int size, bool water) const
    {
        const int cell = std::max(1, int(land.Cell()));
        const int tx = int((int64_t(x) << 16) / cell), ty = int((int64_t(y) << 16) / cell);
        const int h = int(((int64_t(size) << 16) / cell + 1) / 2);
        return land.CanBuildAt(tx - h, ty - h, tx + h, ty + h, water);
    }

    // The tool's draw (0x4A14C0 / 0x4A0630) does its tracking, every frame: the mouse's world point (its x, the
    // ground's y under it, 0x47B3F0); the first time the centre goes there, after that half way from where it was
    // (so it eases after the mouse); then whether it can go there. A line's far post, and once anchored the run
    // from the anchor (0x47B770, over water for the bridge).
    void BattleMap::UpdatePlacing()
    {
        if (!tool || mouseX < 0 || mouseY < 0) return;
        PlaceTool& t = *tool;
        const int wx = mouseX + scrollX;
        const int wy = land.ScreenYToWorldY(wx, mouseY + scrollY);
        // (round 607, the owner: "it should show red everywhere except a point it can snap to ... users should also be
        // able to rotate it to place it on either side of the tracks") a railway station goes to the nearest railway,
        // its platform beside the pair of tracks, at their heading; X or the wheel takes it to the other side
        if (t.scenery && t.type == station::Type)
        {
            const station::Spot spot = StationSpot(wx, wy, t.flip);
            t.cx = spot.heading >= 0 && (spot.x || spot.y) ? spot.x : wx;
            t.cy = spot.heading >= 0 && (spot.x || spot.y) ? spot.y : wy;
            t.fresh = false;
            t.ok = spot.ok;
            if (t.ok && !setup.editor) t.ok = PostOk(t.cx, t.cy, t.size, false);
            if (spot.heading != t.heading)
            {
                t.heading = spot.heading;
                if (!CutOutScenery(t.type, placeW, placeH, placePic, t.heading)) placePic.clear();
            }
            return;
        }
        if (t.fresh) { t.cx = wx; t.cy = wy; t.fresh = false; }
        else { t.cx = (wx + t.cx) / 2; t.cy = (wy + t.cy) / 2; }
        // (round 514) the editor's scenery: anywhere on the map's ground but water and impassable ground, its point
        // alone (a house in a street, a tree by a wall: the original's own maps have them so)
        if (t.scenery)
        {
            const int cell = std::max(1, int(land.Cell()));
            const int tx = int((int64_t(t.cx) << 16) / cell), ty = int((int64_t(t.cy) << 16) / cell);
            t.ok = tx >= 1 && ty >= 1 && tx < land.Width() - 1 && ty < land.Height() - 1;
            if (t.ok)
            {
                const int kind = land.At(tx, ty).atm & 15;
                t.ok = kind != Landscape::Impassable && !Landscape::IsWater(kind);
            }
            // (round 583) in play only where a building of its size could stand (not on units or buildings)
            if (t.ok && !setup.editor) t.ok = PostOk(t.cx, t.cy, t.size, false);
            return;
        }
        if (t.mode == 4) { t.ok = PostOk(t.cx, t.cy, t.size, t.water); return; }
        t.endOk = PostOk(t.cx, t.cy, t.size, false);
        if (t.presses % 2 == 1)
        {
            const int cell = std::max(1, int(land.Cell()));
            auto tile = [cell](int v) { return int((int64_t(v) << 16) / cell); };
            t.lineOk = land.CanBuildLine(tile(t.ax), tile(t.ay), tile(t.cx), tile(t.cy), t.mode == 5);
            t.ok = t.anchorOk && t.lineOk && t.endOk;
        }
        else t.ok = t.endOk;
    }

    // The footprint's outline (0x4A14C0): its four edges in pieces 16 world units long, each end on the ground
    // (0x47B170), green or red. A line's tool draws the anchor's box, the far post's and the run between them.
    // *Provisional*: drawn over everything on the land, where the game puts each piece in the view's list at its
    // ground point's depth + 16.
    void BattleMap::DrawPlacing(Canvas& canvas) const
    {
        if (!tool || tool->fresh) return;
        const PlaceTool& t = *tool;
        if (!placePic.empty())      // (round 497) the hologram first, the original's outline over it
        {
            const int gx = std::clamp(t.cx, 0, std::max(0, land.WorldWidth() - 1)), gy = std::max(0, t.cy);
            HoloModel(canvas, placePic, placeW, placeH, t.cx - scrollX, land.ProjectY(gy, land.HeightAt(gx, gy)) - scrollY, t.ok);
        }
        const uint32_t colour = t.ok ? PlaceGreen : PlaceRed;
        uint32_t* px = canvas.Pixels();
        const int cw = canvas.Width(), ch = canvas.Height();
        auto plot = [&](int x, int y) { if (x >= 0 && y >= 0 && x < cw && y < ch) px[size_t(y) * size_t(cw) + size_t(x)] = colour; };
        auto screen = [&](int x, int y, int& sx, int& sy) {
            const int cx = std::clamp(x, 0, std::max(0, land.WorldWidth() - 1));
            sx = x - scrollX;
            sy = land.ProjectY(y, land.HeightAt(cx, std::max(0, y))) - scrollY;
        };
        auto line = [&](int x0, int y0, int x1, int y1) {
            const int dx = std::abs(x1 - x0), dy = std::abs(y1 - y0), sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1;
            int err = dx - dy;
            for (int n = 0; n < 4096; n++)
            {
                plot(x0, y0);
                if (x0 == x1 && y0 == y1) break;
                const int e2 = 2 * err;
                if (e2 > -dy) { err -= dy; x0 += sx; }
                if (e2 < dx) { err += dx; y0 += sy; }
            }
        };
        auto ground = [&](int ax, int ay, int bx, int by) {     // a world segment in pieces of 16
            const int len = std::max(std::abs(bx - ax), std::abs(by - ay));
            const int pieces = std::max(1, (len + 15) / 16);
            int px0, py0;
            screen(ax, ay, px0, py0);
            for (int i = 1; i <= pieces; i++)
            {
                int px1, py1;
                screen(ax + (bx - ax) * i / pieces, ay + (by - ay) * i / pieces, px1, py1);
                line(px0, py0, px1, py1);
                px0 = px1; py0 = py1;
            }
        };
        auto box = [&](int x, int y, int size) {
            const int h = size / 2;
            ground(x - h, y - h, x + h, y - h);
            ground(x + h, y - h, x + h, y + h);
            ground(x + h, y + h, x - h, y + h);
            ground(x - h, y + h, x - h, y - h);
        };
        box(t.cx, t.cy, t.size);
        if (t.mode != 4 && t.presses % 2 == 1)
        {
            box(t.ax, t.ay, t.size);
            ground(t.ax, t.ay, t.cx, t.cy);
        }
    }

    // The order (0x4A1460 for a building, on the left button let go; 0x4A0490 / 0x4A05B0 for a line): the
    // placement's {type, x0, y0, x1, y1} broadcast as 0x80A4, which the Build List (0x460EC1) sends on as packet
    // 0x16. Every placement ends the tool (the view's 0x80A4 / 0x8137: cursor mode 7, 0x485453), whether the
    // factory took it or not.
    void BattleMap::PlaceNow(int x0, int y0, int x1, int y1)
    {
        const int type = tool ? tool->type : 0;
        tool.reset();
        if (!setup.build || !setup.build->WindowOpen() || !type) return;
        // (update 280) as a command naming the builder, carried out alike on every machine
        Issue({ game::BattlePlace, 0, {}, { setup.build->WindowRef(), type, x0, y0, x1, y1 } });
    }

    // 0x43CD10 in a sector whose battle is on (+0x18): the new object's battle objects are made (0x42A030), put at
    // its place (0x80A7) and started (0x47CFA0, vt+0x14), unfinished (0x4865A0: health max(1, its full health x
    // +0x7C / +0x78), the build markers on the player's). The battle's group lists grow by one, as the deployment
    // makes them.
    void BattleMap::AddGroup(const BattleGroup& g)
    {
        AddGroupSlots(g);
        const int gi = int(setup.groups.size()) - 1;
        for (size_t slot = 0; slot < g.places.size(); slot++)
        {
            Unit u{};
            u.slot = int(slot);
            if (slot < g.healths.size()) u.savedHealth = g.healths[slot];
            u.type = g.type;
            u.x = g.places[slot].first;
            u.y = g.places[slot].second;
            u.heading = 0;
            u.players = g.Players();
            u.side = g.Side();      // (round 552)
            u.group = gi;
            u.ref = gi;
            u.id = nextId++;
            units.push_back(u);
            StartUnit(units.size() - 1);
        }
        RecomputeGroup(gi);
        RekeyViews();
    }

    void BattleMap::AddGroupSlots(const BattleGroup& g)
    {
        setup.groups.push_back(g);
        selected.push_back(false);
        groupPlayers.push_back(g.Players());
        groupRetreat.push_back(0);
        groupLeft.push_back(false);
        groupStance.push_back(1);
        groupTargets.push_back(GroupTarget{});
        groupMode.push_back(0);
        groupRange.push_back(100000);
        groupTicks.push_back(0);
        groupInterval.push_back(90);
        groupHomeX.push_back(0);
        groupHomeY.push_back(0);
        groupBusy.push_back(false);
        groupHalted.push_back(false);
        groupOrdered.push_back(false);
        groupArrived.push_back(0);
        groupSelfMove.push_back(false);
        grounds.push_back(GroundGroup{});
    }

    void BattleMap::KillGroupOf(int ref)
    {
        if (ref < 0) return;
        for (size_t i = 0; i < units.size();)
        {
            const int g = units[i].group;
            if (g >= 0 && size_t(g) < setup.groups.size() && setup.groups[size_t(g)].ref == ref) Die(i);
            else i++;
        }
    }
}

namespace wow
{
    // (round 458, V034-PLAN.md 2.10) the editor's hologram: the group chosen from the place menu held under the mouse
    void BattleMap::EditorHold(BattleGroup g)
    {
        // the type's own model, cut out of the ground once, if one of its kind stands on the map (CutOut needs one);
        // else the space it takes is shown
        holoPic.clear();
        if (!CutOut(g.type, HoloW, HoloH, holoPic)) holoPic.clear();
        holoType = g.type;
        holoBuilding = g.list >= 2;
        holoOffsets = holoBuilding ? std::vector<std::pair<float, float>>{ { 0.0f, 0.0f } } : Formation(int(std::max<size_t>(1, g.places.size())), g.type);
        holo = std::move(g);
        tool.reset();
        SDL_Log("Editor: type %d held to be placed (%s)", holo->type, holoPic.empty() ? "its footprint" : "its model");
    }

    // the mouse's world point (its x, the ground's y under it)
    bool BattleMap::HoloPoint(int& wx, int& wy) const
    {
        if (mouseX < 0 || mouseY < 0) return false;
        wx = mouseX + scrollX;
        wy = land.ScreenYToWorldY(wx, mouseY + scrollY);
        return true;
    }

    // whether play would take it there: a building's footprint as the placement tool tests it, a vehicle's ground
    // as a small one
    bool BattleMap::HoloOk(int wx, int wy) const
    {
        if (!holo && !Dragging()) return false;
        auto u = setup.units->find(holoType);
        const int half = u == setup.units->end() ? 8 : u->second.currentHitPoints;
        const bool building = holoBuilding && dragProp < 0;     // (round 461: scenery tested as a small thing)
        const bool water = holoType >= 0x27 && holoType <= 0x29;
        return PostOk(wx, wy, building ? ((2 * half) + 14) & ~15 : 16, building && water);
    }

    void BattleMap::DrawHolo(Canvas& canvas) const
    {
        int wx, wy;
        if ((!holo && !Dragging()) || !HoloPoint(wx, wy)) return;
        const bool ok = HoloOk(wx, wy);
        auto tint = [&](int x, int y, int lum) { HoloTint(canvas, x, y, lum, ok); };
        if (!holoPic.empty())
        {
            // one for each unit, at its place in the formation (the back ones first)
            std::vector<std::pair<float, float>> at = holoOffsets.empty() ? std::vector<std::pair<float, float>>{ { 0.0f, 0.0f } } : holoOffsets;
            std::sort(at.begin(), at.end(), [](const auto& a, const auto& b) { return a.second < b.second; });
            for (const auto& [ox, oy] : at)
            {
                const int px0 = wx + int(ox), py0 = std::max(0, wy + int(oy));
                const int gx = std::clamp(px0, 0, std::max(0, land.WorldWidth() - 1));
                const int ux = px0 - scrollX, uy = land.ProjectY(py0, land.HeightAt(gx, py0)) - scrollY;
                HoloModel(canvas, holoPic, HoloW, HoloH, ux, uy, ok);
            }
            return;
        }
        // no model to show: the space it takes, filled, on the ground
        auto u = setup.units->find(holoType);
        const int half = u == setup.units->end() ? 8 : u->second.currentHitPoints;
        // (round 461) scenery: its own ground's size (Radius46), kept to a sensible square
        const int size = dragProp >= 0 ? std::clamp(2 * Radius46(holoType), 16, 96) : holoBuilding ? ((2 * half) + 14) & ~15 : 24, h = size / 2;
        for (int y = -h; y <= h; y += 2)
            for (int x = -h; x <= h; x += 2)
            {
                const int gx = std::clamp(wx + x, 0, std::max(0, land.WorldWidth() - 1)), gy = std::max(0, wy + y);
                const int qx = wx + x - scrollX, qy = land.ProjectY(gy, land.HeightAt(gx, gy)) - scrollY;
                const int lum = (std::abs(x) >= h - 1 || std::abs(y) >= h - 1) ? 255 : 90;
                tint(qx, qy, lum); tint(qx + 1, qy, lum); tint(qx, qy + 1, lum); tint(qx + 1, qy + 1, lum);
            }
    }
}

namespace wow
{
    // (round 460) a drag begun on a vehicle under the mouse: the selected vehicles it's among, else its own group's;
    // (round 461) with Shift that vehicle alone (out of its group, or into another's where it's let go); a building
    // under the mouse is dragged on its own
    bool BattleMap::EditorDragStart(int x, int y, bool alone)
    {
        const Unit* under = HotspotAt(x, y);
        if (!under)
        {
            // a building has no hotspot of its own unless its type gives one: the one whose ground the point is on
            const int wx = x + scrollX, wy = land.ScreenYToWorldY(wx, y + scrollY);
            double best = 1e18;
            for (const Unit& u : units)
            {
                if (u.vehicle || !IsBuilding(u) || IsFence(u.type) || u.fenceOf >= 0) continue;
                const double r = std::max(16, Radius46(u.type)), dx = u.x - wx, dy = u.y - wy, d = dx * dx + dy * dy;
                if (d <= r * r && d < best) { best = d; under = &u; }
            }
        }
        const bool building = under && !under->vehicle && IsBuilding(*under) && !IsFence(under->type) && under->fenceOf < 0;
        if (!under || (!under->vehicle && !building))
        {
            // (round 461) else the scenery whose ground the point is on (a tree, a house, a lamp, a landed pod)
            const int wx = x + scrollX, wy = land.ScreenYToWorldY(wx, y + scrollY);
            double best = 1e18;
            int found = -1;
            for (size_t i = 0; i < props.size(); i++)
            {
                const Prop& p = props[i];
                if (!p.alive) continue;
                const double r = std::max(16, Radius46(p.type)), dx = p.x - wx, dy = p.y - wy, d = dx * dx + dy * dy;
                if (d <= r * r && d < best) { best = d; found = int(i); }
            }
            if (found >= 0)
            {
                dragIds.clear();
                dragOne = false;
                dragProp = found;
                holoType = props[size_t(found)].type;
                holoBuilding = true;
                holoPic.clear();
                holoOffsets = { { 0.0f, 0.0f } };
                PropGround(size_t(found), false);       // (its own ground let go while it's carried)
                SDL_Log("Editor: scenery (type %d) picked up to drag", holoType);
                return true;
            }
            SDL_Log("Editor: nothing under %d,%d to drag", x, y);
            return false;
        }
        dragIds.clear();
        dragOne = false;
        holoType = under->type;
        holoBuilding = building;
        holoPic.clear();
        if (!CutOut(holoType, HoloW, HoloH, holoPic)) holoPic.clear();
        if (building || alone)
        {
            dragIds.push_back(under->id);
            dragOne = !building;
            holoOffsets = { { 0.0f, 0.0f } };
            // a building's own ground let go while it's carried, so the hologram isn't red over where it stood
            // (EditorMoveBuilding takes it up again wherever it's set down)
            if (building) FreeGround(*under);
            SDL_Log("Editor: %s picked up to drag", building ? "a building" : "a vehicle alone");
            return true;
        }
        const bool inSelection = under->group >= 0 && size_t(under->group) < selected.size() && selected[size_t(under->group)];
        for (const Unit& u : units)
        {
            if (!u.vehicle) continue;
            const bool take = inSelection ? (u.group >= 0 && size_t(u.group) < selected.size() && selected[size_t(u.group)])
                                          : u.group == under->group;
            if (take) dragIds.push_back(u.id);
        }
        if (dragIds.empty()) return false;
        {
            double cx = 0, cy = 0;
            std::vector<const Unit*> ms;
            for (const Unit& u : units) if (std::find(dragIds.begin(), dragIds.end(), u.id) != dragIds.end()) { ms.push_back(&u); cx += u.x; cy += u.y; }
            cx /= double(ms.size());
            cy /= double(ms.size());
            double spread = 0;
            for (const Unit* u : ms) spread = std::max(spread, std::abs(u->x - cx) + std::abs(u->y - cy));
            holoOffsets.clear();
            if (spread < Radius46(holoType)) holoOffsets = Formation(int(ms.size()), holoType);     // (all on one spot: spread out)
            else for (const Unit* u : ms) holoOffsets.push_back({ float(u->x - cx), float(u->y - cy) });
        }
        SDL_Log("Editor: %zu vehicles picked up to drag", dragIds.size());
        return true;
    }

    // (round 461) a building moved where it stands: its ground, view objects, lights and parts let go, then started
    // again at the new point (its health, side, group and war map object kept); its place goes back to the save
    bool BattleMap::EditorMoveBuilding(size_t index, float x, float y)
    {
        if (index >= units.size()) return false;
        Unit& u = units[index];
        if (u.vehicle || IsFence(u.type) || u.fenceOf >= 0) return false;
        ClearFootprint(u);
        StopUnitSounds(u);
        FreeGround(u);
        for (const Attached& a : u.attached)
            if (a.light >= 0 && size_t(a.light) < lights.size()) lights[size_t(a.light)].alive = false;
        objects.erase(std::remove_if(objects.begin(), objects.end(), [&](const ViewObject& o) { return o.unit == int(index); }), objects.end());
        u.savedHealth = u.health;
        u.x = std::clamp(x, 0.0f, float(land.WorldWidth() - 1));
        u.y = std::max(0.0f, y);
        u.started = false;
        u.attached.clear();
        u.editorMoved = true;
        StartUnit(index);
        RekeyViews();
        return true;
    }

    void BattleMap::EditorLandPod()
    {
        harmlessBlasts = true;      // (round 473: its blasts shown, nothing harmed)
        LandPod(sun, placeX, placeY);
        harmlessBlasts = false;
        SDL_Log("Editor: a pod landed at %d,%d from the place menu", placeX, placeY);
    }

    void BattleMap::EditorLandPodBy(int builderRef)
    {
        int x = placeX, y = placeY;
        for (const Unit& u : units)
            if (u.ref >= 0 && size_t(u.ref) < setup.groups.size() && setup.groups[size_t(u.ref)].ref == builderRef)
            {
                x = int(u.x);
                y = int(u.y) + Radius46(u.type) + Radius46(0xB3) + 32;     // (clear of the builder, the pod's own radius out)
                break;
            }
        harmlessBlasts = true;      // (the owner: the game's landing explosion shown "in the editor as well when you place one")
        LandPod(sun, x, y);
        harmlessBlasts = false;
        SDL_Log("Editor: a pod landed at %d,%d from the Build List", x, y);
    }

    // (round 462) [Editor] "Build lists in the editor": the vehicles a factory's Build List made at once on the war map
    // go onto the battle map beside the factory (below it, in a row), moved by the editor so their places are saved
    void BattleMap::EditorPlaceMade(int factoryRef)
    {
        if (!setup.build) return;
        std::vector<BattleGroup> made = setup.build->TakeEditorMade();
        if (made.empty()) return;
        float fx = placeX, fy = placeY;
        for (const Unit& u : units)
            if (u.ref >= 0 && size_t(u.ref) < setup.groups.size() && setup.groups[size_t(u.ref)].ref == factoryRef)
            {
                fx = u.x;
                fy = u.y + float(Radius46(u.type)) + 24.0f;
                break;
            }
        int n = 0;
        for (BattleGroup& g : made)
        {
            const size_t count = std::max<size_t>({ g.places.size(), g.healths.size(), size_t(1) });
            const float gap = float(std::max(16, Radius46(g.type) * 2 + 8));
            g.places.assign(count, { 0.0f, 0.0f });
            for (size_t i = 0; i < count; i++, n++)
            {
                const float x = std::clamp(fx + float((n % 6) - 2) * gap, 0.0f, float(land.WorldWidth() - 1));
                g.places[i] = { x, std::max(0.0f, fy + float(n / 6) * gap) };
            }
            const size_t before = units.size();
            AddGroup(g);
            for (size_t i = before; i < units.size(); i++) units[i].editorMoved = true;
            SDL_Log("Editor: type %d made by the Build List, %zu on the battle map", g.type, count);
        }
    }

    // (round 461) a scenery object's ground (its footprint, as Occupy and RemoveProp have it) taken up or let go
    void BattleMap::PropGround(size_t index, bool take)
    {
        const Prop& p = props[index];
        auto t = setup.units->find(p.type);
        if (t == setup.units->end() || p.tree || (p.type >= 0xCF && p.type <= 0xE5)) return;
        const int c = t->second.category;
        if (c != 0 && c != 2 && c != 3) return;
        if (take) land.MarkOccupied(int(p.x), int(p.y), Radius46(p.type), 2);
        else land.ClearOccupied(int(p.x), int(p.y), Radius46(p.type), 2);
    }

    // (round 461) a scenery object moved: its view objects and light go with it, its ground taken up where it now
    // stands (its ground must be let go first: PropGround). Its shadow is laid into the ground's light as the map is
    // made, so it stays where it was until the map is made again
    void BattleMap::EditorMoveProp(size_t index, float x, float y)
    {
        Prop& p = props[index];
        propMoves++;    // (round 591) ObjectAt's grid made again
        const int ox = int(p.x), oy = int(p.y);
        p.x = std::clamp(x, 0.0f, float(land.WorldWidth() - 1));
        p.y = std::max(0.0f, y);
        const int ix = int(p.x), iy = int(p.y);
        for (ViewObject& o : objects)
            if (o.prop == int(index) && o.light < 0)
            {
                o.x += ix - ox;
                o.y = land.ProjectY(iy, int(float(land.HeightAt(ix, iy)) + p.z));
                o.key += iy - oy;
            }
        if (p.light >= 0 && size_t(p.light) < lights.size())
        {
            Light& l = lights[size_t(p.light)];
            l.x += ix - ox;
            l.y += iy - oy;
            for (ViewObject& o : objects)
                if (o.light == p.light) { o.x = l.x; o.y = l.y; o.key = l.y + (-32 - l.range); }
        }
        PropGround(index, true);
        RekeyViews();
        // (round 487) one the editor set down keeps its new place with the sector
        for (size_t k = 0; k < placedProps.size(); k++)
            if (placedProps[k] == int(index) && k < setup.placedScenery.size())
            {
                setup.placedScenery[k].x = p.x;
                setup.placedScenery[k].y = p.y;
                if (setup.sceneryPlaced) setup.sceneryPlaced(setup.placedScenery);
            }
    }

    // (round 461) an empty battle group like another's: a vehicle taken out of its group stands in it; it has no war
    // map object of its own (the vehicle's own stays its), so the save keeps its units as they were
    int BattleMap::EditorNewGroup(int like)
    {
        BattleGroup g = like >= 0 && size_t(like) < setup.groups.size() ? setup.groups[size_t(like)] : BattleGroup{};
        g.places.clear();
        g.healths.clear();
        g.ref = -1;
        AddGroupSlots(g);
        return int(setup.groups.size()) - 1;
    }

    // let go: each dragged vehicle put about the point under the mouse as they stood round their middle (as Insert
    // does), what they were kept to undo; (round 461) a building moved, a vehicle alone into its own group or another's
    void BattleMap::EditorDragDrop(bool cancel)
    {
        int wx = 0, wy = 0;
        const bool at = !cancel && HoloPoint(wx, wy);
        if (at && !dragIds.empty() && !HoloOk(wx, wy)) SDL_Log("Editor: set down where play wouldn't take it");
        const std::vector<int> ids = std::move(dragIds);
        dragIds.clear();
        holoPic.clear();
        const bool one = dragOne;
        dragOne = false;
        if (dragProp >= 0)
        {
            const size_t pi = size_t(dragProp);
            dragProp = -1;
            holoOffsets.clear();
            if (pi >= props.size()) return;
            if (!at) { PropGround(pi, true); return; }
            if (props[pi].type == station::Type)
            {
                // (round 607) a station keeps beside a railway at its own heading: dropped where it snaps so, or back
                const station::Spot spot = StationSpot(wx, wy);
                const station::Spot other = StationSpot(wx, wy, true);
                const int heading = PropHeading(pi);
                const station::Spot* use = spot.ok && spot.heading == heading ? &spot : other.ok && other.heading == heading ? &other : nullptr;
                if (!use) { SDL_Log("Editor: a railway station moves only along a railway at its heading (or place a new one)"); PropGround(pi, true); return; }
                wx = use->x; wy = use->y;
            }
            MoveUndo undo{ {}, groundUndo.size() };
            undo.was.push_back({ int(pi), props[pi].x, props[pi].y, -1, false, true });
            EditorMoveProp(pi, float(wx), float(wy));
            moveUndo.push_back(std::move(undo));
            SDL_Log("Editor: scenery dragged to %d,%d", wx, wy);
            return;
        }
        if (!ids.empty() && !at && holoBuilding)
            for (size_t i = 0; i < units.size(); i++)
                if (units[i].id == ids[0]) { EditorMoveBuilding(i, units[i].x, units[i].y); break; }  // (its ground back)
        if (ids.empty() || !at) return;
        MoveUndo undo{ {}, groundUndo.size() };
        if (holoBuilding)
        {
            for (size_t i = 0; i < units.size(); i++)
                if (units[i].id == ids[0])
                {
                    undo.was.push_back({ units[i].id, units[i].x, units[i].y, -1, true });
                    if (EditorMoveBuilding(i, float(wx), float(wy)))
                    {
                        moveUndo.push_back(std::move(undo));
                        SDL_Log("Editor: a building dragged to %d,%d", wx, wy);
                    }
                    break;
                }
            holoOffsets.clear();
            return;
        }
        if (one)
        {
            // onto another group's vehicle (the same side's): into that group; else a group of its own
            const Unit* onto = mouseX >= 0 ? HotspotAt(mouseX, mouseY) : nullptr;
            for (size_t i = 0; i < units.size(); i++)
            {
                if (units[i].id != ids[0]) continue;
                const int was = units[i].group;
                int to = -1;
                if (onto && onto->id != ids[0] && onto->vehicle && !Hostile(*onto, units[i]) && onto->group != was) to = onto->group;
                undo.was.push_back({ units[i].id, units[i].x, units[i].y, was, false });
                const bool joined = to >= 0;
                if (!joined) to = EditorNewGroup(was);
                Unit& u = units[i];         // (EditorNewGroup doesn't move the units)
                u.group = to;
                if (joined)
                {
                    // beside the vehicle it joined
                    const float gap = float(std::max(16, Radius46(u.type) * 2 + 8));
                    u.x = std::clamp(onto->x + gap, 0.0f, float(land.WorldWidth() - 1));
                    u.y = onto->y;
                }
                else
                {
                    u.x = std::clamp(float(wx), 0.0f, float(land.WorldWidth() - 1));
                    u.y = std::max(0.0f, float(wy));
                }
                Muster(i, int(u.x), int(u.y));
                if (was >= 0) RecomputeGroup(was);
                RecomputeGroup(to);
                SDL_Log(joined ? "Editor: a vehicle dragged into group %d" : "Editor: a vehicle dragged out into a group of its own (%d)", to);
                break;
            }
            holoOffsets.clear();
            if (!undo.was.empty()) moveUndo.push_back(std::move(undo));
            return;
        }
        double cx = 0, cy = 0;
        int n = 0;
        for (const Unit& u : units)
            if (std::find(ids.begin(), ids.end(), u.id) != ids.end()) { cx += u.x; cy += u.y; n++; }
        if (!n) return;
        cx /= n;
        cy /= n;
        size_t k = 0;
        for (size_t i = 0; i < units.size(); i++)
        {
            Unit& u = units[i];
            if (std::find(ids.begin(), ids.end(), u.id) == ids.end()) continue;
            undo.was.push_back({ u.id, u.x, u.y });
            const auto [ox, oy] = k < holoOffsets.size() ? holoOffsets[k] : std::pair<float, float>{ float(u.x - cx), float(u.y - cy) };
            k++;
            u.x = std::clamp(float(wx) + ox, 0.0f, float(land.WorldWidth() - 1));
            u.y = std::max(0.0f, float(wy) + oy);
            Muster(i, int(u.x), int(u.y));
        }
        holoOffsets.clear();
        moveUndo.push_back(std::move(undo));
        if (moveUndo.size() > 200) moveUndo.erase(moveUndo.begin());
        SDL_Log("Editor: %d vehicles dragged to %d,%d", n, wx, wy);
    }

    // (round 461) Ctrl+Z on a drag: each unit back where it stood (a building started again there), a vehicle back
    // in the group it was in
    void BattleMap::EditorDragUndo()
    {
        if (moveUndo.empty()) return;
        MoveUndo back = std::move(moveUndo.back());
        moveUndo.pop_back();
        for (const DragMove& m : back.was)
        {
            // (round 487) one the editor set down: taken out again, and out of what's kept with the sector
            if (m.placed)
            {
                if (size_t(m.id) < props.size() && props[size_t(m.id)].alive) RemoveProp(size_t(m.id));
                for (size_t k = 0; k < placedProps.size(); k++)
                    if (placedProps[k] == m.id)
                    {
                        placedProps.erase(placedProps.begin() + std::ptrdiff_t(k));
                        setup.placedScenery.erase(setup.placedScenery.begin() + std::ptrdiff_t(k));
                        break;
                    }
                if (setup.sceneryPlaced) setup.sceneryPlaced(setup.placedScenery);
                continue;
            }
            if (m.prop) { if (size_t(m.id) < props.size()) { PropGround(size_t(m.id), false); EditorMoveProp(size_t(m.id), m.x, m.y); } continue; }
            for (size_t i = 0; i < units.size(); i++)
            {
                if (units[i].id != m.id) continue;
                if (m.building) { EditorMoveBuilding(i, m.x, m.y); break; }
                const int now = units[i].group;
                if (m.group >= 0 && m.group != now) units[i].group = m.group;
                units[i].x = m.x;
                units[i].y = m.y;
                Muster(i, int(m.x), int(m.y));
                if (m.group >= 0 && m.group != now) { RecomputeGroup(now); RecomputeGroup(m.group); }
                break;
            }
        }
        SDL_Log("Editor: the drag of %zu undone", back.was.size());
    }
}

namespace wow
{
    // (round 460) n units' places round a point: a triangle of rows (1, 2, 3 ... from the front), up to ten; a square
    // grid past that; spaced by the type's size so none stands on another
    std::vector<std::pair<float, float>> BattleMap::Formation(int n, int type) const
    {
        std::vector<std::pair<float, float>> at;
        n = std::max(1, n);
        const float gap = float(std::max(16, Radius46(type) * 2 + 8));
        if (n <= 10)
        {
            for (int row = 0; int(at.size()) < n; row++)
                for (int k = 0; k <= row && int(at.size()) < n; k++)
                    at.push_back({ (float(k) - float(row) / 2.0f) * gap, float(row) * gap * 0.87f });
        }
        else
        {
            const int side = int(std::ceil(std::sqrt(double(n))));
            for (int i = 0; i < n; i++) at.push_back({ float(i % side) * gap, float(i / side) * gap });
        }
        // about their middle
        float mx = 0, my = 0;
        for (const auto& [x, y] : at) { mx += x; my += y; }
        mx /= float(at.size());
        my /= float(at.size());
        for (auto& [x, y] : at) { x -= mx; y -= my; }
        return at;
    }
}
