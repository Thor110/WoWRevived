// (round 573, V034-PLAN.md 5.10) Carrying on the battle map: the land units that came into the battle riding a
// Martian Flying Machine or a Human Ironclad (war map carrying, round 564) start it aboard, off the map, until their
// carrier sets them down: Unload on its right-click menu (U), offered only where it can (a flier over open ground, a
// boat with land at hand). A carrier that dies takes its riders with it; one that leaves the map, them with it.
// The last rider aboard is drawn on its carrier with the count. A loaded carrier holds its fire ([Modern]
// "Loaded carriers hold fire"). See README section 15 "Carrying" and V034-PLAN.md 5.10.
#include <SDL3/SDL_log.h>
#include "battlemap/BattleMap.h"
#include "warmap/Carrying.h"
#include "frontend/Resources.h"
#include "frontend/Canvas.h"
#include <algorithm>
#include <string>

namespace wow
{
    int BattleMap::CarryLoad(int type, bool players) const
    {
        if (!setup.units) return 0;
        const auto t = setup.units->find(type);
        if (t == setup.units->end() || t->second.category != 1) return 0;
        const warmap::CarrierEntry* e = warmap::FindCarrier(players ? setup.carriers : setup.otherCarriers, t->second.baseType ? t->second.baseType : type);
        return e ? e->load : 0;
    }

    int BattleMap::CarrySetDown(int type, bool players) const
    {
        if (!setup.units) return warmap::SetDownLand;
        const auto t = setup.units->find(type);
        if (t == setup.units->end()) return warmap::SetDownLand;
        const warmap::CarrierEntry* e = warmap::FindCarrier(players ? setup.carriers : setup.otherCarriers, t->second.baseType ? t->second.baseType : type);
        return e ? e->where : warmap::SetDownLand;
    }

    // Each war map route that brought carriers and riders: its riding groups, whole, in the groups' order, aboard
    // its carriers' units in theirs, each unit up to its load (a group with no room left for all of it is deployed
    // as any other: it can't happen from the war map, whose carrying needs room for all). Done as the units are
    // made, before any is started, so the riders simply leave `units` (riding: the groups that ride).
    void BattleMap::SetUpCarrying(std::vector<char>& riding)
    {
        riding.assign(setup.groups.size(), 0);
        if (setup.carriers.empty() && setup.otherCarriers.empty()) return;
        std::vector<warmap::BoardGroup> groups;
        for (const BattleGroup& g : setup.groups) groups.push_back({ g.carryRoute, g.carried, g.Players() });
        std::vector<int> unitGroup, unitLoad;
        for (const Unit& u : units) { unitGroup.push_back(u.group); unitLoad.push_back(CarryLoad(u.type, u.players)); }
        std::vector<std::pair<size_t, size_t>> seats;
        riding = warmap::Board(groups, unitGroup, unitLoad, seats);
        for (const auto& [carrier, rider] : seats)
        {
            units[carrier].riders++;
            aboard.push_back({ units[carrier].id, units[rider] });
        }
        if (aboard.empty()) return;
        SDL_Log("Carrying: %zu battle unit(s) start the battle aboard their carriers", aboard.size());
        std::erase_if(units, [&](const Unit& u) { return riding[size_t(u.group)] != 0; });
        // their places as the war map had them aren't kept: they set down where the carrier is
        for (Aboard& a : aboard) a.unit.x = a.unit.y = 0.0f;
        MakeRiderModels();
    }

    // (round 580) each riding type's model, as AddRenderer makes a unit's (its WOF at its type's scale); a type drawn as
    // something else (an IOB or a sprite) keeps round 573's icon
    void BattleMap::MakeRiderModels()
    {
        if (!setup.riderModels || !setup.units) return;
        for (const Aboard& a : aboard)
        {
            if (riderModels.count(a.unit.type)) continue;
            RiderModel& r = riderModels[a.unit.type];
            const auto u = setup.units->find(a.unit.type);
            if (u == setup.units->end()) continue;
            const int gtype = u->second.field28;
            const GType* g = res.FindGType(gtype);
            if (!g || g->gclass != 2) continue;
            r.ownLook = CivilOwnLook(gtype, -1);
            const std::vector<uint8_t>& f = WofFile(gtype, r.ownLook);
            if (f.empty()) continue;
            float scale = 65536.0f;
            int follow = 0;
            if (setup.six)
                if (auto six = setup.six->find(gtype); six != setup.six->end()) { scale = six->second.a; follow = six->second.c; }
            // smaller than when it walks, so the carrier shows round it (a slung load, not a second unit)
            scale = float(int(float(int(scale)) * u->second.scale * 0.6f));
            try { r.wof = std::make_unique<WofInstance>(f, scale, follow); }
            catch (const std::exception&) { r.wof.reset(); continue; }
            r.slot = g->paletteSlot;
        }
    }

    // (round 580) the rider's model posed with its carrier: a flier's (lifted) hangs low under
    // it, as if slung; a boat's or anything on the ground stands on its deck. Drawn after the land and its objects, so
    // over them, as the labels are
    void BattleMap::DrawRiderModel(Canvas& canvas, const Unit& c, size_t index, const Aboard& a) const
    {
        auto it = riderModels.find(a.unit.type);
        if (it == riderModels.end() || !it->second.wof) return;
        RiderModel& r = it->second;
        const int ix = int(c.x), iy = int(c.y);
        const int ground = land.HeightAt(ix, iy);
        const bool flies = c.drive.lift > 24.0f;
        const int z = flies ? ground + int(c.drive.lift * 0.15f) : ground + int(c.drive.lift) + 18;
        r.wof->Transform(land, c.heading & 0xFFF, ix, iy + (flies ? 0 : 2), z);
        ViewObject v{ iy, ix, 0, nullptr, nullptr, r.slot };
        v.unit = int(index);
        v.ownLook = r.ownLook;
        const ShadeTable* shade = ShadeFor(v);
        if (!shade) return;
        TerrainView::Target t{ canvas.Pixels(), canvas.Width(), 0, 0, canvas.Width(), canvas.Height() };
        r.wof->Draw(sun, *shade, t, -scrollX, -scrollY, {}, setup.wofBrightness, 1.0f);
    }

    // where a carrier can set its riders down, by its entry's where (round 575): over land, its own cell dry (a
    // flier, a balloon); shore or anywhere, the nearest dry point within a few cells (a boat; a land lander)
    bool BattleMap::CanUnload(const Unit& carrier, int& x, int& y) const
    {
        if (carrier.riders <= 0 || !carrier.started || carrier.health <= 0 || carrier.leaving) return false;
        const int32_t cell = land.Cell();
        if (cell <= 0) return false;
        const int vx = int((int64_t(int32_t(uint32_t(int(carrier.x)) << 16)) + cell / 2) / cell);
        const int vy = int((int64_t(int32_t(uint32_t(int(carrier.y)) << 16)) + cell / 2) / cell);
        auto dry = [&](int cx, int cy) {
            return cx >= 0 && cy >= 0 && cx < land.Width() && cy < land.Height() && !Landscape::IsWater(land.At(cx, cy).atm & 15);
        };
        const int reach = CarryLoad(carrier.type, carrier.players) && CarrySetDown(carrier.type, carrier.players) != warmap::SetDownLand ? 4 : 0;
        int best = -1;
        for (int dy = -reach; dy <= reach; dy++)
            for (int dx = -reach; dx <= reach; dx++)
                if (dry(vx + dx, vy + dy) && (best < 0 || dx * dx + dy * dy < best))
                {
                    best = dx * dx + dy * dy;
                    x = int((int64_t(vx + dx) * cell) >> 16);
                    y = int((int64_t(vy + dy) * cell) >> 16);
                }
        return best >= 0;
    }

    bool BattleMap::AnyUnload() const
    {
        if (aboard.empty()) return false;
        int x = 0, y = 0;
        for (const Unit& u : units)
            if (u.riders > 0 && Mine(u) && u.group >= 0 && size_t(u.group) < selected.size() && selected[size_t(u.group)] && CanUnload(u, x, y))
                return true;
        return false;
    }

    void BattleMap::Unload(int carrierId)
    {
        size_t ci = units.size();
        for (size_t i = 0; i < units.size(); i++)
            if (units[i].id == carrierId) { ci = i; break; }
        if (ci == units.size()) return;
        int x = 0, y = 0;
        if (!CanUnload(units[ci], x, y)) return;
        // the riders back on the map, group by group, each group placed round the point as a deployment places it
        std::vector<Unit> off;
        for (size_t k = 0; k < aboard.size();)
            if (aboard[k].carrier == carrierId) { off.push_back(aboard[k].unit); aboard.erase(aboard.begin() + std::ptrdiff_t(k)); }
            else k++;
        units[ci].riders = 0;
        std::vector<int> groups;
        for (const Unit& u : off)
            if (std::find(groups.begin(), groups.end(), u.group) == groups.end()) groups.push_back(u.group);
        for (int g : groups)
        {
            std::vector<size_t> members;
            for (const Unit& u : off)
                if (u.group == g) { members.push_back(units.size()); units.push_back(u); }
            Place(members, x, y);       // (placed and started as a deployment's: the group's ground costs are its own)
            RecomputeGroup(g);
        }
        RekeyViews();
        SDL_Log("Carrying: carrier %d set down %zu battle unit(s) at %d,%d", carrierId, off.size(), x, y);
    }

    // the carrier gone: dead, its riders die with it (each noted dead for the war map); off the map, they leave too
    void BattleMap::RidersGo(const Unit& carrier, bool died)
    {
        if (carrier.riders <= 0) return;
        for (size_t k = 0; k < aboard.size();)
        {
            if (aboard[k].carrier != carrier.id) { k++; continue; }
            const Unit rider = aboard[k].unit;
            aboard.erase(aboard.begin() + std::ptrdiff_t(k));
            if (died) NoteDead(rider);
            else if (rider.ref >= 0 && size_t(rider.ref) < groupLeft.size())
            {
                groupLeft[size_t(rider.ref)] = true;
                if (size_t(rider.ref) < groupRetreat.size() && carrier.ref >= 0 && size_t(carrier.ref) < groupRetreat.size())
                    groupRetreat[size_t(rider.ref)] = groupRetreat[size_t(carrier.ref)];
            }
            const bool last = std::none_of(units.begin(), units.end(), [&](const Unit& o) { return o.ref == rider.ref; }) &&
                              std::none_of(aboard.begin(), aboard.end(), [&](const Aboard& a) { return a.unit.ref == rider.ref; });
            if (last && rider.ref >= 0) ObjectGone(rider.ref);
            if (!died && last && rider.ref >= 0 && size_t(rider.ref) < groupRetreat.size()) leftLand[groupRetreat[size_t(rider.ref)]]++;
        }
    }

    // (round 576, V034-PLAN.md 5.10, the owner: "the requirement to research or improve handling strength so that
    // flying machines dont drop machines when shot at, anything dropped might make it if land is below it") each drop
    // a hit rolled (Damage, by the side's Handling grade): the carrier's last rider falls. Over dry ground it lands
    // beside where the carrier is, hurt by the fall (half its health); over water it's lost. Done at the tick's start,
    // as nothing then is going through `units`.
    void BattleMap::DropRiders()
    {
        std::vector<int> drops;
        drops.swap(pendingDrops);
        for (int id : drops)
        {
            size_t ci = units.size();
            for (size_t i = 0; i < units.size(); i++)
                if (units[i].id == id) { ci = i; break; }
            if (ci == units.size() || units[ci].riders <= 0) continue;
            size_t last = aboard.size();
            for (size_t k = 0; k < aboard.size(); k++)
                if (aboard[k].carrier == id) last = k;
            if (last == aboard.size()) continue;
            Unit rider = aboard[last].unit;
            aboard.erase(aboard.begin() + std::ptrdiff_t(last));
            units[ci].riders--;
            const int32_t cell = land.Cell();
            const int vx = cell > 0 ? int((int64_t(int32_t(uint32_t(int(units[ci].x)) << 16)) + cell / 2) / cell) : -1;
            const int vy = cell > 0 ? int((int64_t(int32_t(uint32_t(int(units[ci].y)) << 16)) + cell / 2) / cell) : -1;
            const bool dry = vx >= 0 && vy >= 0 && vx < land.Width() && vy < land.Height() && !Landscape::IsWater(land.At(vx, vy).atm & 15);
            const int x = int(units[ci].x), y = int(units[ci].y);
            if (!dry)
            {
                NoteDead(rider);
                const bool gone = std::none_of(units.begin(), units.end(), [&](const Unit& o) { return o.ref == rider.ref; }) &&
                                  std::none_of(aboard.begin(), aboard.end(), [&](const Aboard& a) { return a.unit.ref == rider.ref; });
                if (gone && rider.ref >= 0) ObjectGone(rider.ref);
                SDL_Log("Carrying: carrier %d dropped a battle unit into the water", id);
                continue;
            }
            const size_t idx = units.size();
            units.push_back(rider);
            Place({ idx }, x, y);
            units[idx].health = std::max(1, units[idx].health / 2);
            RecomputeGroup(units[idx].group);
            RekeyViews();
            SDL_Log("Carrying: carrier %d dropped a battle unit at %d,%d", id, x, y);
        }
    }

    // over each loaded carrier the player can see: the last rider taken aboard, as its type's group icon, and how
    // many battle units ride it
    void BattleMap::DrawRiders(Canvas& canvas) const
    {
        if (aboard.empty() || !setup.units) return;
        for (const Unit& c : units)
        {
            if (c.riders <= 0 || !c.started || (!Mine(c) && (c.fogged || c.hidden))) continue;
            const Aboard* last = nullptr;
            for (const Aboard& a : aboard)
                if (a.carrier == c.id) last = &a;
            if (!last) continue;
            // (round 580) its model under (on) the carrier, the count beside it; round 573's icon where there's no model
            if (setup.riderModels)
                if (auto m = riderModels.find(last->unit.type); m != riderModels.end() && m->second.wof)
                {
                    DrawRiderModel(canvas, c, size_t(&c - units.data()), *last);
                    if (c.riders > 1)
                    {
                        int sx = 0, sy = 0;
                        UnitScreen(c, sx, sy);
                        canvas.DrawString(0x72, "x" + std::to_string(c.riders), { sx - 20, sy - 44, 40, 14 }, TextCentreX);
                    }
                    continue;
                }
            auto t = setup.units->find(last->unit.type);
            const int frame = t == setup.units->end() ? 0 : t->second.counterFrame;
            const IndexedImage* image = res.GetFrame(0x76, frame);
            const int w = image ? image->width : 32, h = image ? image->height : 32;
            int sx = 0, sy = 0;
            UnitScreen(c, sx, sy);
            const int x = sx - w / 2, y = sy - h - 28;
            canvas.DrawSprite(0x76, frame, x, y);
            canvas.DrawString(0x72, "x" + std::to_string(c.riders), { x - 6, y + h + 1, w + 12, 14 }, TextCentreX);
        }
    }
}
