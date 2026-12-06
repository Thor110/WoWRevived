// (round 564, V034-PLAN.md 5.10) Carriers: Martian Flying Machines and Human Ironclads that take land units with them,
// each an option. A carrier's room is its battle units times the load each carries (a Flying Machine counter is 3
// machines, 1 each by default; an Ironclad is 1 boat, 2 by default). Only land units are carried (move class 0-2):
// never a boat, a flier or another carrier (the owner: "not sea units like boats or flying machines or loaders in
// general carrying themselves ... that cant be allowed").
#pragma once
#include "core/ObjOjd.h"
#include <algorithm>
#include <cctype>
#include <map>
#include <string>
#include <utility>
#include <vector>

namespace wow::warmap
{
    // (round 575, V034-PLAN.md 5.10, the owner: "all and multiple of the same types would be possible ie sea and sky
    // and land units such as boat and blimp or more each for the game through the moddable system") Carrying is a
    // property of a unit type: a carrier entry is a base type, the battle units each of its machines carries, and
    // where it sets them down: over dry ground (a flier), with land within reach (a boat), or anywhere it stands
    // with land at hand (a land lander, a type neither side has yet).
    enum SetDown { SetDownLand = 0, SetDownShore = 1, SetDownAnywhere = 2 };
    struct CarrierEntry { int base = 0; int load = 0; int where = SetDownLand; };

    struct CarryRules
    {
        bool fliers = false;    // [Modern] "Flying machines carry"
        int flierLoad = 1;      // [Modern] "Flying machine load": battle units each machine carries
        bool boats = false;     // [Modern] "Boats carry"
        int boatLoad = 2;       // [Modern] "Boat load"
        bool balloons = false;  // (round 575) [Modern] "Balloons carry": the Humans' Observation Balloon, off by default
        int balloonLoad = 1;    // [Modern] "Balloon load"
        std::vector<CarrierEntry> extra;    // [Modern] "Carriers": a mod's own entries ("type:load:where", ParseCarriers)
        // (round 576, V034-PLAN.md 5.10) [Modern] "Carrying research": the Flying Machines and Ironclads carry only once
        // researched, each side by its own grades (0-3; [0] the player's side, [1] the other): the Humans' Landers
        // (grade 1 the Ironclads carry, each grade past it one more), the Martians' Handling (grade 1 the Flying
        // Machines carry, each grade a surer grip: DropChance). A side whose research hasn't the items has grade 3.
        bool research = false;
        struct Grades { int lander = 3, handling = 3; };
        Grades grades[2];
    };
    constexpr int FlyingMachineBase = 77, IroncladBase = 19, BalloonBase = 25;

    // (round 576) the chance in 100 a hit on a loaded Flying Machine drops its last rider: none without "Carrying
    // research"; with it, by the side's Handling grade, 30 / 15 / 5
    inline int DropChance(const CarryRules& r, bool players)
    {
        if (!r.research) return 0;
        static constexpr int ByGrade[4] = { 30, 30, 15, 5 };
        return ByGrade[std::clamp(r.grades[players ? 0 : 1].handling, 0, 3)];
    }
    // the carriers in play: the three of the base game where they're on, then the extra entries (one for a base type
    // already there replaces it; load 0 takes it out)
    inline std::vector<CarrierEntry> CarrierTable(const CarryRules& r, bool players = true)
    {
        std::vector<CarrierEntry> t;
        const CarryRules::Grades& g = r.grades[players ? 0 : 1];
        if (r.fliers && (!r.research || g.handling >= 1)) t.push_back({ FlyingMachineBase, r.flierLoad, SetDownLand });
        if (r.boats && (!r.research || g.lander >= 1))
            t.push_back({ IroncladBase, std::min(5, r.boatLoad + (r.research ? std::clamp(g.lander, 1, 3) - 1 : 0)), SetDownShore });
        if (r.balloons) t.push_back({ BalloonBase, r.balloonLoad, SetDownLand });
        for (const CarrierEntry& e : r.extra)
        {
            std::erase_if(t, [&](const CarrierEntry& c) { return c.base == e.base; });
            if (e.load > 0) t.push_back(e);
        }
        return t;
    }
    inline const CarrierEntry* FindCarrier(const std::vector<CarrierEntry>&& table, int base) = delete;    // (a temporary's would dangle)
    inline const CarrierEntry* FindCarrier(const std::vector<CarrierEntry>& table, int base)
    {
        for (const CarrierEntry& e : table)
            if (e.base == base) return &e;
        return nullptr;
    }
    // [Modern] "Carriers": entries "type:load:where" apart by commas or spaces, where land, shore or any (or 0-2;
    // land when left out); the type its base (generation 1) type, 1-255; the load 0-5. Anything else is skipped.
    inline std::vector<CarrierEntry> ParseCarriers(const std::string& text)
    {
        std::vector<CarrierEntry> out;
        std::string item;
        auto take = [&] {
            if (item.empty()) return;
            std::vector<std::string> f(1);
            for (char ch : item) { if (ch == ':') f.emplace_back(); else f.back() += char(std::tolower((unsigned char)ch)); }
            item.clear();
            if (f.size() < 2 || f[0].empty() || f[1].empty()) return;
            for (size_t k = 0; k < 2; k++)
                if (f[k].find_first_not_of("0123456789") != std::string::npos || f[k].size() > 3) return;
            CarrierEntry e{ std::stoi(f[0]), std::stoi(f[1]), SetDownLand };
            if (e.base < 1 || e.base > 255 || e.load > 5) return;
            if (f.size() > 2)
            {
                const std::string& w = f[2];
                if (w == "land" || w == "0") e.where = SetDownLand;
                else if (w == "shore" || w == "1") e.where = SetDownShore;
                else if (w == "any" || w == "anywhere" || w == "2") e.where = SetDownAnywhere;
                else return;
            }
            out.push_back(e);
        };
        for (char ch : text)
            if (ch == ',' || ch == ' ' || ch == ';' || ch == '\t') take(); else item += ch;
        take();
        return out;
    }

    // one counter of a group: its unit type and how many objects it is
    struct CarryItem { int type = 0; int count = 0; bool players = true; };  // (players: its side, round 576)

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
        const std::vector<CarrierEntry> table = CarrierTable(r, c.players);
        const CarrierEntry* e = FindCarrier(table, base);
        return e ? std::max(0, e->load) * std::max(1, u->battleUnits) * c.count : 0;
    }
    // a land unit that isn't itself a carrier (whatever the settings: a Flying Machine, an Ironclad or a Balloon is
    // never land; a mod's land carrier in the table doesn't ride either)
    inline bool Loadable(const std::map<int, ObjOjd::UnitData>& units, const CarryItem& c, const CarryRules& r = {})
    {
        const ObjOjd::UnitData* u = CarryUnit(units, c.type);
        if (!u || c.count <= 0 || u->category != 1 || u->moveClass > 2) return false;
        const int base = u->baseType ? u->baseType : c.type;
        const std::vector<CarrierEntry> table = CarrierTable(r);
        return base != FlyingMachineBase && base != IroncladBase && !FindCarrier(table, base);
    }
    // the battle units a group's land units need carried
    inline int CarryNeed(const std::map<int, ObjOjd::UnitData>& units, const std::vector<CarryItem>& group, const CarryRules& r = {})
    {
        int need = 0;
        for (const CarryItem& c : group)
            if (Loadable(units, c, r)) need += std::max(1, CarryUnit(units, c.type)->battleUnits) * c.count;
        return need;
    }
    // every land unit of a group sent together rides with its carriers: there are carriers, and room for them all
    inline bool GroupCarried(const std::map<int, ObjOjd::UnitData>& units, const std::vector<CarryItem>& group, const CarryRules& r)
    {
        int room = 0;
        for (const CarryItem& c : group) room += CarryRoom(units, c, r);
        const int need = CarryNeed(units, group, r);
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
