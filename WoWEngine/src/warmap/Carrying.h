// (round 564, V034-PLAN.md 5.10) Carriers: Martian Flying Machines and Human Ironclads that take land units with them,
// each an option. A carrier's room is its battle units times the load each carries (a Flying Machine counter is 3
// machines, 1 each by default; an Ironclad is 1 boat, 2 by default). Only land units are carried (move class 0-2):
// never a boat, a flier or another carrier (the owner: "not sea units like boats or flying machines or loaders in
// general carrying themselves ... that cant be allowed").
#pragma once
#include "core/ObjOjd.h"
#include <algorithm>
#include <map>
#include <utility>
#include <vector>

namespace wow::warmap
{
    struct CarryRules
    {
        bool fliers = false;    // [Modern] "Flying machines carry"
        int flierLoad = 1;      // [Modern] "Flying machine load": battle units each machine carries
        bool boats = false;     // [Modern] "Boats carry"
        int boatLoad = 2;       // [Modern] "Boat load"
    };
    constexpr int FlyingMachineBase = 77, IroncladBase = 19;

    // one counter of a group: its unit type and how many objects it is
    struct CarryItem { int type = 0; int count = 0; };

    inline const ObjOjd::UnitData* CarryUnit(const std::map<int, ObjOjd::UnitData>& units, int type)
    {
        const auto u = units.find(type);
        return u == units.end() ? nullptr : &u->second;
    }
    // the battle units a counter's carriers can hold (0: not a carrier, or its setting off)
    inline int CarryRoom(const std::map<int, ObjOjd::UnitData>& units, const CarryItem& c, const CarryRules& r)
    {
        const ObjOjd::UnitData* u = CarryUnit(units, c.type);
        if (!u || c.count <= 0 || u->category != 1) return 0;
        const int base = u->baseType ? u->baseType : c.type;
        const int load = base == FlyingMachineBase && r.fliers ? r.flierLoad : base == IroncladBase && r.boats ? r.boatLoad : 0;
        return std::max(0, load) * std::max(1, u->battleUnits) * c.count;
    }
    // a land unit that isn't itself a carrier (whatever the settings: a Flying Machine or an Ironclad never rides)
    inline bool Loadable(const std::map<int, ObjOjd::UnitData>& units, const CarryItem& c)
    {
        const ObjOjd::UnitData* u = CarryUnit(units, c.type);
        if (!u || c.count <= 0 || u->category != 1 || u->moveClass > 2) return false;
        const int base = u->baseType ? u->baseType : c.type;
        return base != FlyingMachineBase && base != IroncladBase;
    }
    // the battle units a group's land units need carried
    inline int CarryNeed(const std::map<int, ObjOjd::UnitData>& units, const std::vector<CarryItem>& group)
    {
        int need = 0;
        for (const CarryItem& c : group)
            if (Loadable(units, c)) need += std::max(1, CarryUnit(units, c.type)->battleUnits) * c.count;
        return need;
    }
    // every land unit of a group sent together rides with its carriers: there are carriers, and room for them all
    inline bool GroupCarried(const std::map<int, ObjOjd::UnitData>& units, const std::vector<CarryItem>& group, const CarryRules& r)
    {
        int room = 0;
        for (const CarryItem& c : group) room += CarryRoom(units, c, r);
        const int need = CarryNeed(units, group);
        return room > 0 && need > 0 && need <= room;
    }

    // (round 573, V034-PLAN.md 5.10) who rides what as a battle begins. groups: each battle group's war map route
    // with carriers (0 none), whether it rode there, its side and its battle units; units: each battle unit's group
    // and its load (the battle units it carries, 0 not a carrier). Each route's riding groups, whole, in order, go
    // aboard its carriers' units in order, each up to its load; a group with no room left for all of it doesn't
    // ride. Gives each group's riding, and seats as (carrier unit, rider unit) in the units' order.
    struct BoardGroup { int route = 0; bool carried = false; bool players = true; };
    inline std::vector<char> Board(const std::vector<BoardGroup>& groups, const std::vector<int>& unitGroup, const std::vector<int>& unitLoad,
                                   std::vector<std::pair<size_t, size_t>>& seats)
    {
        std::vector<char> riding(groups.size(), 0);
        seats.clear();
        std::vector<int> routes;
        for (const BoardGroup& g : groups)
            if (g.carried && g.route && std::find(routes.begin(), routes.end(), g.route) == routes.end()) routes.push_back(g.route);
        for (int route : routes)
        {
            std::vector<std::pair<size_t, int>> room;   // a carrier unit, its room left
            for (size_t i = 0; i < unitGroup.size(); i++)
            {
                const BoardGroup& g = groups[size_t(unitGroup[i])];
                if (g.route == route && !g.carried && unitLoad[i] > 0) room.push_back({ i, unitLoad[i] });
            }
            for (size_t gi = 0; gi < groups.size(); gi++)
            {
                const BoardGroup& g = groups[gi];
                if (g.route != route || !g.carried) continue;
                int need = 0, free = 0;
                for (int ug : unitGroup) need += ug == int(gi);
                for (const auto& r : room) free += groups[size_t(unitGroup[r.first])].players == g.players ? r.second : 0;
                if (need == 0 || free < need) continue;
                riding[gi] = 1;
                for (size_t i = 0; i < unitGroup.size(); i++)
                {
                    if (unitGroup[i] != int(gi)) continue;
                    auto r = std::find_if(room.begin(), room.end(), [&](const auto& c) { return c.second > 0 && groups[size_t(unitGroup[c.first])].players == g.players; });
                    r->second--;
                    seats.push_back({ r->first, i });
                }
            }
        }
        return riding;
    }
}
