// (round 564, V034-PLAN.md 5.10) Carriers: Martian Flying Machines and Human Ironclads that take land units with them,
// each an option. A carrier's room is its battle units times the load each carries (a Flying Machine counter is 3
// machines, 1 each by default; an Ironclad is 1 boat, 2 by default). Only land units are carried (move class 0-2):
// never a boat, a flier or another carrier (the owner: "not sea units like boats or flying machines or loaders in
// general carrying themselves ... that cant be allowed").
#pragma once
#include "core/ObjOjd.h"
#include <algorithm>
#include <map>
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
}
