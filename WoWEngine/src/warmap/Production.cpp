// The war map's factories (WBuildList 0x45F770-0x462EE0): their hourly progress and what comes of it. See
// docs/WARMAP.md "Production" and core/BuildList.h for the save format.
#include "core/OriginalLimits.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <SDL3/SDL_log.h>
#include <sstream>
#include "warmap/WarMap.h"
#include "core/EngineText.h"
#include "core/Random.h"
#include "core/Scenery.h"
#include <set>


namespace wow
{
    void WarMap::ReadFactories()
    {
        factories.clear();
        for (size_t i = 0; i < table.size(); i++)
            if (auto t = ReadTail(table[i]); t && t->hasFactory) factories[int(i)] = *t;
    }

    int WarMap::CounterOf(int ref) const
    {
        for (size_t i = 0; i < counters.size(); i++)
            for (int r : counters[i].refs) if (r == ref) return int(i);
        return -1;
    }

    bool WarMap::Working(int ref) const
    {
        auto it = factories.find(ref);
        return it != factories.end() && !it->second.queue.entries.empty();
    }

    // 0x45F970: what the object can be told to make, in type order (1-wow::original::MaxUnitType). A type is offered when the object's
    // type is one of its builders (OBJ.ojd records 49-51) and its research (the unit table's +0x04) is done or
    // obsolete, or it has none (0x442460). Where the sector has no command building finished (0x43C990) the only
    // thing offered is that building (58, or 278 in sector 30; 120, or 830 in sector 3; round 625: the capital's form
    // in the earth's own homes, warmap::CommandBuilding; both are tried whoever's
    // factory it is), and not even that while the object is working on something already (0x42A410); where it
    // has one, neither 58 nor 120 is. Type 39 isn't offered in the sectors of byte_4BD2E0.
    // whose an object is: its counter's side, or its list's (the H lists the player's)
    bool WarMap::RefPlayers(int ref) const
    {
        const int at = CounterOf(ref);
        if (at >= 0) return counters[size_t(at)].players;
        return ref >= 0 && size_t(ref) < table.size() ? table[size_t(ref)].list % 2 == 0 : true;
    }

    // (round 610) [Modern] "Matter Transfer Station": the station has no builder in the data (records 49-51), so
    // whatever builds the Repair Facility builds it; the player's (both players' in a network match, whose orders
    // each machine carries out), never a computer player's, whose choices stay the original's
    bool WarMap::MatterTransferBy(int type, int self, int ref) const
    {
        if (!matterTransfer || type != warmap::MatterTransferType || !(match || RefPlayers(ref))) return false;
        const auto repair = unitData.find(warmap::RepairFacilityType);
        if (repair == unitData.end()) return false;
        const auto& b = repair->second.builders;
        return self != 0 && (b[0] == self || b[1] == self || b[2] == self);
    }

    std::vector<int> WarMap::BuildOptions(int ref) const
    {
        std::vector<int> out;
        if (ref < 0 || size_t(ref) >= table.size()) return out;
        const int self = table[size_t(ref)].Type();
        const int at = CounterOf(ref);
        const int sector = at >= 0 ? counters[size_t(at)].sector : table[size_t(ref)].Sector();
        const bool hasPost = HasCommandPost(sector);
        const bool working = Working(ref);
        // (round 469, V034-PLAN.md 1.7k: "opening with every type of either side") the editor's Build Lists: what
        // this builder makes and what the other side's builders of its kind make (a constructor's the other side's
        // constructors', a factory's the other side's factories'), its own side's first
        if (EditorBuildLists())
        {
            const auto me = unitData.find(self);
            const int side = me != unitData.end() ? me->second.faction : 2;
            auto builds = [&](const ObjOjd::UnitData& u, int b) { return u.builders[0] == b || u.builders[1] == b || u.builders[2] == b; };
            for (const auto& [type, u] : unitData)
                if (type >= 1 && type <= wow::original::MaxUnitType && builds(u, self)) out.push_back(type);
            AddOtherSidesTypes(self, out);
            // (round 473, V034-PLAN.md 1.7k; the owner: "for the pod I mostly meant that we can find it in a menu
            // somewhere, like the build menu") a Martian builder's list ends with the pod, as U's place menu has it
            if (side == 1 && unitData.count(warmap::PodType) && std::find(out.begin(), out.end(), warmap::PodType) == out.end())
                out.push_back(warmap::PodType);
            // (round 514, V034-PLAN.md 2.21, the owner: "even units or building or natural world elements have icons
            // and can be placed") in the battle map editor, a constructor (a machine whose list holds buildings) ends
            // with the scenery, every type of it in the records' order
            if (sceneryInLists && buildWindow && buildWindow->battle && buildWindow->ref == ref && me != unitData.end() && me->second.category == 1)
            {
                bool buildings = false;
                for (int type : out)
                    if (auto u = unitData.find(type); u != unitData.end() && u->second.category >= 2) buildings = true;
                if (buildings)
                    for (int type : SceneryTypes())
                        if (std::find(out.begin(), out.end(), type) == out.end()) out.push_back(type);
            }
            return out;
        }
        for (const auto& [type, u] : unitData)
        {
            if (type < 1 || type > wow::original::MaxUnitType) continue;
            if (u.builders[0] != self && u.builders[1] != self && u.builders[2] != self && !MatterTransferBy(type, self, ref)) continue;
            bool researched = true;
            // (MODERN: in a civil war both sides' trees have every type, so the builder side's own tree decides;
            // in the game a type is in one tree only, which is the same thing)
            const bool players = at >= 0 ? counters[size_t(at)].players : table[size_t(ref)].list % 2 == 0;
            for (size_t t = 0; t < research.size(); t++)
                if (const auto& r = research[t]; r && (!IsCivilWar(campaign) || t == (players ? 0u : 1u)))
                    if (const Research::Item* item = r->ItemFor(type))
                        researched = item->state == Research::Done || item->state == Research::Obsolete;
            if (!researched) continue;
            bool ok = true;
            if (!hasPost)
            {
                if (working) ok = false;
                // (round 625) the capital's form in the side's own home only (warmap::CommandBuilding)
                const int martianPost = warmap::CommandBuilding(sector, false), humanPost = warmap::CommandBuilding(sector, true);
                if (type != martianPost && type != humanPost) ok = false;
            }
            else if (type == 120 || type == 58) ok = false;
            if (type == 39 && warmap::Landlocked(sector)) ok = false;
            if (ok) out.push_back(type);
        }
        // (round 476) [Modern] "Pod requests": the player's Martian vehicle factories (the tripods', 96-98) end their
        // list with the pod
        if (PodsOffered(ref)) out.push_back(warmap::PodType);
        // (round 513, V034-PLAN.md 2.25) the player's builders: the other side's types of their kind after their own
        if (BothSidesLists() && RefPlayers(ref)) AddOtherSidesTypes(self, out);
        // (round 583, V034-PLAN.md 5.13) [Modern] "Build the map's own buildings": in a battle the player's constructor
        // (a machine whose list holds buildings), its Build List open, ends with the buildable scenery
        if (buildScenery && !match && RefPlayers(ref) && buildWindow && buildWindow->battle && buildWindow->ref == ref)
            if (auto me = unitData.find(self); me != unitData.end() && me->second.category == 1)
            {
                bool buildings = false;
                for (int type : out)
                    if (auto u = unitData.find(type); u != unitData.end() && u->second.category >= 2) buildings = true;
                if (buildings)
                    for (int type : SceneryTypes())
                        if (SceneryBuildable(type) && std::find(out.begin(), out.end(), type) == out.end()) out.push_back(type);
            }
        return out;
    }

    std::vector<int> WarMap::SceneryTypesIn(const std::map<int, ObjOjd::UnitData>& units, const Resources& res)
    {
        std::vector<int> out;
        for (const auto& [type, u] : units)
        {
            if (u.faction != 2 || type == 59 || (type >= 445 && type <= 447)) continue;     // (the bridges: a pair of ends)
            const GType* g = res.FindGType(u.field28);
            if (g && (g->gclass == 0 || g->gclass == 1)) out.push_back(type);
        }
        std::stable_sort(out.begin(), out.end(), [&](int a, int b) { return units.at(a).category < units.at(b).category; });
        return out;
    }

    const std::vector<int>& WarMap::SceneryTypes() const
    {
        if (sceneryTypes.empty()) sceneryTypes = SceneryTypesIn(unitData, res);
        return sceneryTypes;
    }

    // (round 583) the scenery the original's own battle maps place (dat\1-30.nsb, a mod's where it has them), of the
    // types SceneryTypesIn gives: the houses, farms, mills, churches, lamps, stones and trees; none of the editor's
    // other drawable types (the Martians' parts, the weapons' pieces), not the bridges, not the unseen sounds
    std::vector<int> WarMap::MapOwnSceneryTypes(const std::map<int, ObjOjd::UnitData>& units, Resources& res)
    {
        std::set<int> used;
        for (int sector = 1; sector <= 30; sector++)
            if (auto nsb = res.LoadFile("dat\\" + std::to_string(sector) + ".nsb"))
                try { for (const SceneryObject& o : LoadScenery(*nsb)) used.insert(o.type); }
                catch (const std::exception&) {}
        std::vector<int> out;
        for (int type : SceneryTypesIn(units, res))
            if (used.count(type) && type != warmap::PodType) out.push_back(type);
        return out;
    }

    bool WarMap::SceneryBuildable(int type) const
    {
        if (!buildScenery || editing || match || type == warmap::PodType) return false;
        if (mapOwnScenery.empty()) mapOwnScenery = MapOwnSceneryTypes(unitData, res);
        if (std::find(mapOwnScenery.begin(), mapOwnScenery.end(), type) == mapOwnScenery.end()) return false;
        return std::find(sceneryOff.begin(), sceneryOff.end(), type) == sceneryOff.end();
    }

    bool WarMap::SceneryListed(int type) const
    {
        return (sceneryInLists && EditorBuildLists() && IsSceneryType(type)) || SceneryBuildable(type);
    }

    bool WarMap::IsSceneryType(int type) const
    {
        const std::vector<int>& all = SceneryTypes();
        return std::find(all.begin(), all.end(), type) != all.end();
    }

    // (round 469) what the other side's builders of this one's kind make (a constructor's the other side's
    // constructors', a factory's the other side's factories'), each once, after what's in the list already
    void WarMap::AddOtherSidesTypes(int self, std::vector<int>& out) const
    {
        const auto me = unitData.find(self);
        const bool mobile = me != unitData.end() && me->second.category == 1;
        const int side = me != unitData.end() ? me->second.faction : 2;
        auto builds = [&](const ObjOjd::UnitData& u, int b) { return u.builders[0] == b || u.builders[1] == b || u.builders[2] == b; };
        std::vector<int> others;
        for (const auto& [b, bu] : unitData)
            if (b != self && b >= 1 && b <= wow::original::MaxUnitType && (bu.category == 1) == mobile && bu.faction != side && bu.faction < 2)
                for (const auto& [type, u] : unitData)
                    if (type >= 1 && type <= wow::original::MaxUnitType && builds(u, b) && std::find(out.begin(), out.end(), type) == out.end()
                        && std::find(others.begin(), others.end(), type) == others.end()) others.push_back(type);
        out.insert(out.end(), others.begin(), others.end());
    }

    int WarMap::RefOfId(uint32_t id) const
    {
        if (id == 0xDEADDEAD) return -1;
        for (size_t i = 0; i < table.size(); i++)
            if (uint32_t(table[i].Id()) == id) return int(i);
        return -1;
    }

    // 0x43AC10 -> 0x43AC40: room in the sector for one more of the type. Whoever's factory it is, it counts the
    // local player's (0x446370(1, 1)): boats (move class 3) against "Max boats in sector", the rest against "Max
    // units in sector", those there and those on their way there (0x420060), plus this one, kept below the limit.
    // The game adds a count per sector from 0x4F86B8 / 0x4F76F0 too, which is still to be worked out (taken as 0).
    bool WarMap::HasRoomFor(int type, int sector, bool players) const
    {
        auto unit = unitData.find(type);
        return HasRoom(!(unit != unitData.end() && unit->second.moveClass == 3), sector, 1, players);
    }

    // 0x43AC40 (land, count): the same, for `count` more (0x43AC10 asks for 1; the battle map's reinforcement
    // points and Retreat ask too, 0x43D150 / 0x43D3F0)
    bool WarMap::HasRoom(bool land, int sector, int count, bool players) const
    {
        const bool boat = !land;
        int n = 0;
        for (const Counter& c : counters)
        {
            if (c.kind != 0 || c.players != players) continue;
            const bool isBoat = c.Travelling() ? c.naval : c.moveClass == 3;
            if (isBoat != boat) continue;
            if (c.Travelling() ? c.path.back() == sector : c.sector == sector) n += c.count;
        }
        return n + count < (boat ? maxBoats : maxUnits);
    }

    // 0x45FF00: the entry at the head is done with. One with repeats left (a count of 0 is none; 4, for ever, is
    // never counted down) starts again (0x461E60: its whole time) at the back, if the queue has room (32); one
    // without goes. True while there's something to go on with: not when the queue is empty, or a vehicle is next
    // and the sector hasn't room for it (an entry going round again always asks; otherwise only the local
    // player's factories do).
    bool WarMap::PopEntry(int ref, ObjectTail& f)
    {
        auto& q = f.queue.entries;
        if (q.empty()) return false;
        BuildEntry head = q.front();
        q.erase(q.begin());
        const int at = CounterOf(ref);
        const int sector = at >= 0 ? counters[size_t(at)].sector : table[size_t(ref)].Sector();
        const bool players = at >= 0 ? counters[size_t(at)].players : table[size_t(ref)].list % 2 == 0;
        const bool human = players || match;       // (update 307: a match's players both, as AddType)
        auto isVehicle = [&](int type) { auto u = unitData.find(type); return u != unitData.end() && u->second.category == 1; };
        if (head.repeat != 0)
        {
            auto u = unitData.find(head.type);
            head.hours = u == unitData.end() ? 0.0f : float(ObjOjd::BuildHours(u->second, ModifierHuman(players), manufacture));
            if (q.size() < 32) q.push_back(head);
            return !(isVehicle(q.front().type) && !(human && unlimitedBuilding) && !HasRoomFor(q.front().type, sector, !match || players));
        }
        if (human && !unlimitedBuilding && !q.empty() && isVehicle(q.front().type) && !HasRoomFor(q.front().type, sector, !match || players)) return false;
        return !q.empty();
    }

    // The factory's 0x802D (0x45FC90), only while it's busy (+0x12C). The hours go further the better the
    // sector's supplied: they're divided by the product of its three ratios for the factory's side (0-2 Human,
    // 3-5 Martian; 1 with the cheat byte_58913C, youlikeit). Then, while there's time and a queue, the entry at the
    // head takes it (0x461D60):
    //   - at 0 hours left it starts: its whole time (0x461E60), the type's build days (OBJ.ojd record 43, with
    //     the manufacture modifier) x 24, times its battle units for a vehicle
    //   - the object it's working on (a construction going up; not a vehicle) hears 0x80AD with the time, or
    //     0x80AC once it's done
    //   - done, its repeats count down (not 4, for ever) and what's left over goes to the next
    // An entry done: a vehicle is made in the sector (0x4620B0 -> 0x43CD10), UnitCompleted (event 2) is raised
    // for it if the factory is the local player's, and the entry forgets it; anything else raises
    // ConstructionCompleted (event 1) for the object it was working on, the same way. Then 0x45FF00; when that
    // says stop, the factory isn't busy any more (the world's 0x4192F0) and, for the local player's, raises
    // ConstructorIdle (event 9) if it's a unit or FacilityIdle (event 10) if not.
    void WarMap::Produce(int ref, int hours)
    {
        auto it = factories.find(ref);
        if (it == factories.end() || !it->second.queue.busy || hours <= 0) return;
        ObjectTail& f = it->second;
        int at = CounterOf(ref);
        const int sector = at >= 0 ? counters[size_t(at)].sector : table[size_t(ref)].Sector();
        const bool players = at >= 0 ? counters[size_t(at)].players : table[size_t(ref)].list % 2 == 0;
        float m = 1.0f;
        if (sector >= 1 && sector <= warmap::Count())
        {
            const auto& r = economy[size_t(sector)].ratio;
            const size_t k = size_t(SlotBase(players));     // (MODERN: the side's slots; its faction's in the game)
            m = r[k] * r[k + 1] * r[k + 2];
            if (resourceCheat) m = 1.0f;    // byte_58913C (0x4606D0)
        }
        float dt = (1.0f / m) * float(hours);
        // (round 608) [Modern] "Station production": the sector's railway stations hurry it along
        dt *= float(StationProductionFactor(sector, players));
        bool changed = false;
        // (a type with no build time going round for ever would never use the time up; the game would hang)
        for (int guard = 0; dt != 0.0f && !f.queue.entries.empty() && guard < 1000; guard++)
        {
            changed = true;
            BuildEntry& e = f.queue.entries.front();
            auto u = unitData.find(e.type);
            const bool vehicle = u != unitData.end() && u->second.category == 1;
            const bool pod = e.type == warmap::PodType && (e.target & 0xFFFF0000u) == PodTargetTag;   // (round 476)
            if (e.hours == 0.0f)
                e.hours = pod ? float(podRequestHours) : u == unitData.end() ? 0.0f : float(ObjOjd::BuildHours(u->second, ModifierHuman(players), manufacture));
            const int target = vehicle || pod ? -1 : RefOfId(e.target);
            const bool done = dt >= e.hours;
            if (target >= 0) // 0x80AD with the time, or 0x80AC once it's done
            {
                if (done) FinishConstruction(target);
                else ConstructionProgress(target, dt);
            }
            if (done)
            {
                if (e.repeat <= 3) e.repeat--;
                dt -= e.hours;
                e.hours = 0;
            }
            else
            {
                e.hours -= dt;
                dt = 0;
            }
            if (e.hours != 0.0f) continue;
            if (pod)
            {
                // (round 476) the requested pod lands where it was sent, or where the pods' rules draw
                int to = int(e.target & 0xFF);
                if (to < 1 || to > warmap::Count())
                {
                    const std::array<int, 8>& Sectors = warmap::Geo().podSectors;
                    to = podChoice.sector >= 1 && podChoice.sector <= warmap::Count() ? podChoice.sector : Sectors[random::Rand() & 7];
                }
                static const std::vector<int> Loads[4] = { { 62 }, { 62, 89 }, { 62, 91 }, { 62, 89 } };
                const std::vector<int>& load = !podChoice.units.empty() ? podChoice.units
                    : podChoice.load >= 1 && podChoice.load <= 4 ? Loads[podChoice.load - 1] : Loads[random::Rand() % 4];
                LandPod(to, load, true);
                e.repeat = 0;
                e.target = 0xDEADDEAD;
            }
            else if (vehicle)
            {
                // (round 406, the owner: "building larger units to begin with") [Modern] "Units to a built group": a
                // factory's group that many battle units instead of the type's own (0 the type's own)
                const int k = builtGroup > 0 ? AddObject(e.type, sector, players, 0, builtGroup) : AddUnit(e.type, sector, players);
                if (Own(players) && k >= 0) RaiseEvent(UnitCompleted, k);
                // (round 462) the editor's Build Lists: the vehicle made goes onto the battle map open over the sector
                if (EditorBuildLists() && k >= 0 && !counters[size_t(k)].refs.empty()) editorMade.push_back(counters[size_t(k)].refs.back());
                e.target = 0xDEADDEAD;
            }
            else
            {
                if (Own(players)) RaiseEvent(ConstructionCompleted, target >= 0 ? CounterOf(target) : -1);
            }
            at = CounterOf(ref); // AddUnit may have moved the counters about
            if (!PopEntry(ref, f))
            {
                if (f.queue.busy)
                {
                    f.queue.busy = false;
                    ShadeSectors();
                }
                if (Own(players) && at >= 0) RaiseEvent(counters[size_t(at)].kind == 0 ? ConstructorIdle : FacilityIdle, at);
            }
        }
        if (changed)
        {
            WriteTail(table[size_t(ref)], f);
            if (auto t = ReadTail(table[size_t(ref)])) f = *t;
        }
    }

    // The construction's side (WMOB 0x42A4B0): 0x80AE, started, sets +0x78 to the whole time and +0x7C to 0; 0x80AD
    // adds the hours to +0x7C; the counter shows +0x7C / +0x78 done.
    // (update 352, the save editor) a construction or resource added finished, its two values (the work it takes and
    // the work done) 1 and 1 as the start files' buildings have them; a unit as the game makes one
    int WarMap::EditorAdd(int type, int sector, bool players, int kind)
    {
        if (!editing) return -1;
        const size_t before = table.size();
        const int k = AddObject(type, sector, players, kind);
        if (kind != 0 && table.size() > before)
        {
            table.back().SetValue(0, 1.0f);
            table.back().SetValue(1, 1.0f);
        }
        return k;
    }

    void WarMap::StartConstruction(int ref, float hours)
    {
        if (ref < 0 || size_t(ref) >= table.size()) return;
        table[size_t(ref)].SetValue(0, hours);
        table[size_t(ref)].SetValue(1, 0.0f);
        if (int k = CounterOf(ref); k >= 0)
        {
            Counter& c = counters[size_t(k)];
            // (a shared counter, update 253: one more of its count unfinished; a counter of its own, unfinished)
            if (c.shared) c.finishedCount = std::max(0, c.finishedCount - 1);
            else { c.unfinished = true; c.progress = 0.0f; c.finishedCount = 0; }
        }
    }

    void WarMap::ConstructionProgress(int ref, float hours)
    {
        if (ref < 0 || size_t(ref) >= table.size()) return;
        SaveObject& o = table[size_t(ref)];
        o.SetValue(1, o.Value(1) + hours);
        if (int k = CounterOf(ref); k >= 0 && o.Value(0) != 0.0f) counters[size_t(k)].progress = o.Value(1) / o.Value(0);
    }

    // 0x80AC (0x42A980): finished, its first battle unit's health (+0xC4) its type's whole (0x47DA20), +0x78 and
    // +0x7C both 1.0. (A construction goes onto a battle map with its progress's share of its health, at least 1,
    // 0x48E9D0, which the battle hands back; without this a facility placed on the battle map finished at that
    // and, short of its whole health, made nothing: update 255, a tester's report that new resource buildings
    // didn't add to the resources.) A command building (58, 278 in sector 30; 120, 830 in
    // sector 3; round 625: by the earth's homes, warmap::IsCommandBuilding) has the world think again about the sectors (0x418890: here the paths are built again) and, if
    // it's the local player's, raises CommandCentreBuilt (event 15) for the sector; anything else is laid out
    // again in its sector (0x4297C0, and 0x8145 to the view when it shows its kind).
    void WarMap::FinishConstruction(int ref)
    {
        if (ref < 0 || size_t(ref) >= table.size()) return;
        SaveObject& o = table[size_t(ref)];
        const int k = CounterOf(ref);
        const int sector = k >= 0 ? counters[size_t(k)].sector : o.Sector();
        const bool players = k >= 0 ? counters[size_t(k)].players : o.list % 2 == 0;
        if (!o.BattleHealths().empty())
            if (const int whole = UnitMaxHealth(o.Type(), players); whole > 0) o.SetBattleHealth(0, whole);
        o.SetValue(0, 1.0f);
        o.SetValue(1, 1.0f);
        if (k >= 0)
        {
            Counter& c = counters[size_t(k)];
            if (c.shared) c.finishedCount = std::min(c.count, c.finishedCount + 1);
            else if (c.unfinished) { c.unfinished = false; c.finishedCount = std::min(c.count, c.finishedCount + 1); }
            c.progress = 1.0f;
        }
        const int type = o.Type();
        const bool post = warmap::IsCommandBuilding(type, sector);     // (round 625: by the earth's homes)
        if (post)
        {
            pathsBuilt = false;
            if (Own(players) && !makingSkirmish) RaiseEvent(CommandCentreBuilt, sector);   // (not for a skirmish's own, update 309)
        }
        else if (sector >= 1 && sector <= warmap::Count()) RefreshSector(sector);
    }

    // 0x4603B0, a type added (the Build List window's units, command 0x17): one a sector hasn't room for isn't (a
    // boat for the other side's factories, any vehicle for the local player's); a vehicle the same as the last
    // queued just has its repeats counted up (0x461EE0: 1, 2, 3, then 4 for ever); otherwise a new entry at the
    // end (0x4604B0, 0x461B60: one repeat, its whole time, nothing it's working on), not past 32, and the factory
    // made busy if it wasn't (the world's 0x4192F0).
    bool WarMap::AddType(int ref, int type)
    {
        auto it = factories.find(ref);
        if (it == factories.end()) return false;
        ObjectTail& f = it->second;
        const int at = CounterOf(ref);
        const int sector = at >= 0 ? counters[size_t(at)].sector : table[size_t(ref)].Sector();
        const bool players = at >= 0 ? counters[size_t(at)].players : table[size_t(ref)].list % 2 == 0;
        auto u = unitData.find(type);
        if (u == unitData.end()) return false;
        if (type == warmap::PodType) return false;      // (round 476: a pod is RequestPod's, with its sector)
        // (the owner's player object's +0x24: a player at the machine, not the computer; update 307: in a match both
        // sides are, and the joining player's vehicles were never refused for room)
        const bool human = players || match;
        if (!human && u->second.moveClass == 3 && !HasRoomFor(type, sector, !match || players)) return false;
        auto& q = f.queue.entries;
        if (u->second.category == 1)
        {
            if (human && !unlimitedBuilding && !HasRoomFor(type, sector, !match || players)) return false;
            if (!q.empty() && q.back().type == type)
            {
                BuildEntry& e = q.back();
                if (e.repeat < 3) e.repeat++;
                else if (e.repeat == 3) e.repeat = 4;
                SaveFactory(ref);
                if (editing) BuildAtOnce(ref);
                return true;
            }
        }
        if (q.size() >= 32) return false;
        BuildEntry e;
        e.type = type;
        e.repeat = 1;
        e.hours = float(ObjOjd::BuildHours(u->second, ModifierHuman(RefPlayers(ref)), manufacture));
        q.push_back(e);
        if (!f.queue.busy) { f.queue.busy = true; ShadeSectors(); }
        SaveFactory(ref);
        if (editing && u->second.category == 1) BuildAtOnce(ref);
        return true;
    }

    // (round 476) the player's Martian tripod factories (96-98) offer the pod with [Modern] "Pod requests" 1; with 2
    // (round 477) once the Martians' research has the pod done
    bool WarMap::PodsOffered(int ref) const
    {
        if (podRequests < 1 || match || PlayersHuman() || ref < 0 || size_t(ref) >= table.size()) return false;
        const int self = table[size_t(ref)].Type();
        const int at = CounterOf(ref);
        if (self < 96 || self > 98 || !unitData.count(warmap::PodType) || (at >= 0 && !counters[size_t(at)].players)) return false;
        if (podRequests == 1) return true;
        for (const auto& r : research)
            if (r && !r->Human())
                if (const Research::Item* item = r->ItemFor(warmap::PodType))
                    return item->state == Research::Done || item->state == Research::Obsolete;
        return false;
    }

    // (round 476) a requested pod: its own entry at the end of the factory's queue, the sector picked for it (0 drawn
    // as the pods' rules say) kept in the entry's target; it lands when its [Tweak] "Pod request hours" are done
    bool WarMap::RequestPod(int ref, int sector)
    {
        auto it = factories.find(ref);
        if (it == factories.end() || !PodsOffered(ref)) return false;
        ObjectTail& f = it->second;
        if (f.queue.entries.size() >= 32) return false;
        BuildEntry e;
        e.type = warmap::PodType;
        e.repeat = 1;
        e.hours = float(podRequestHours);
        e.target = PodTargetTag | uint32_t(std::clamp(sector, 0, 0xFF));
        f.queue.entries.push_back(e);
        if (!f.queue.busy) { f.queue.busy = true; ShadeSectors(); }
        SaveFactory(ref);
        SDL_Log("War map: a pod requested, to land in sector %d (0 drawn)", sector);
        return true;
    }

    // (round 373, the owner: "if you try to build a unit it could or should be instant, unless you toggle to infinite
    // then it should bounce back to 3 and build them so that you cant spam infinite ... unless in-game") In the editor
    // a factory's vehicles are made at once, as many as their counts say; a count of for ever goes back to 3 there
    // first, so the editor never builds without end (a game being played keeps for ever).
    void WarMap::BuildAtOnce(int ref)
    {
        auto it = factories.find(ref);
        if (it == factories.end()) return;
        for (BuildEntry& e : it->second.queue.entries) if (e.repeat == 4) e.repeat = 3;
        for (int round = 0; round < 8 && !it->second.queue.entries.empty() && it->second.queue.busy; round++) Produce(ref, 1000000);
        SaveFactory(ref);
    }

    // 0x460240, a construction ordered from the war map (command 0x16, its placement all 0: the war map has no
    // battle map to place it on): added as above, then (0x461C80) the entry is set up again from the order and,
    // for anything but a vehicle, the construction made in the sector at once (0x4620B0 -> 0x43CD10) and told
    // 0x80AE with its whole time. Where its command building is to go and the order has no place, the game finds
    // one on the battle map (0x4411B0, not in); then 0x440EA0 for the sector (not traced).
    bool WarMap::OrderConstruction(int ref, int type, int* made)
    {
        if (made) *made = -1;
        if (!AddType(ref, type)) return false;
        auto u = unitData.find(type);
        if (u == unitData.end() || u->second.category == 1) return true;
        ObjectTail& f = factories[ref];
        BuildEntry& e = f.queue.entries.back();
        const int at = CounterOf(ref);
        const int sector = at >= 0 ? counters[size_t(at)].sector : table[size_t(ref)].Sector();
        const bool players = at >= 0 ? counters[size_t(at)].players : table[size_t(ref)].list % 2 == 0;
        const size_t before = table.size();
        const int k = AddObject(type, sector, players, u->second.category == 3 ? 4 : 2);
        // the object just made (the table's newest): a defence joins its type's counter, whose first object is an
        // older one (update 256; 253 took that one, starting it again and leaving the new one finished at once)
        const int target = k >= 0 && table.size() > before ? int(table.size()) - 1 : -1;
        if (target >= 0)
        {
            e.target = uint32_t(table[size_t(target)].Id());
            StartConstruction(target, e.hours);
            // (round 462) the editor's Build Lists: standing finished at once, its entry done
            if (EditorBuildLists())
            {
                table[size_t(target)].SetValue(0, 1.0f);
                table[size_t(target)].SetValue(1, 1.0f);
            }
            if (made) *made = target;
            if (!players && !match) AiPlaceAtSite(target); // 0x43CD10 -> 0x441420 (the computer player's: none in a match, update 292)
        }
        else if (k >= 0) { counters[size_t(k)].unfinished = true; counters[size_t(k)].progress = 0.0f; }
        SaveFactory(ref);
        if (EditorBuildLists()) BuildAtOnce(ref);       // (round 462: its entry done, as a vehicle's are)
        return true;
    }

    // MODERN (update 294, docs/MODERN.md "Building from the war map"): a construction vehicle's building ordered from
    // the war map's Build List goes on the first preset site (AI.ojd's, the computer player's list for its faction)
    // of its base type in the sector that nothing stands on, as the computer player's do (0x441420); with none free
    // it isn't ordered, and the player who ordered it is told to place it on the battle map. Both machines of a
    // match carry the order out alike; only the message is the one player's.
    const WarMap::AiSite* WarMap::FreeSite(int sector, int type) const
    {
        auto u = unitData.find(type);
        if (u == unitData.end() || u->second.faction > 1) return nullptr;
        const int base = u->second.baseType ? u->second.baseType : type;
        const int own = u->second.faction;
        if (auto it = factionSites[own].find(sector); it != factionSites[own].end())
            for (const AiSite& s : it->second)
                if (s.type == base && s.x && s.y && !SiteTaken(sector, s)) return &s;
        // (update 295, the owner) none free: the other faction's sites of the same kind (AI.ojd's class: command
        // building, factory, other building, resource building, defence), the first with room for this type.
        // Only when the faction's own list has no site for the type at all, so a sector's own plan is kept to.
        if (auto it = factionSites[own].find(sector); it != factionSites[own].end())
            for (const AiSite& s : it->second)
                if (s.type == base) return nullptr;
        const int cls = AiClass(type);
        if (cls == 0 || (type >= 451 && type <= 456)) return nullptr;
        if (auto it = factionSites[1 - own].find(sector); it != factionSites[1 - own].end())
            for (const AiSite& s : it->second)
                if (s.x && s.y && !(s.type >= 451 && s.type <= 456) && AiClass(s.type) == cls && !SiteTaken(sector, s) && SiteRoom(sector, s, type))
                    return &s;
        return nullptr;
    }

    // (update 295) whether the type can stand on a site meant for another: the battle map's placement test
    // (0x4A14C0 -> 0x47B610, BattleMap::PostOk) over the sector's landscape for the type's footprint (((2 x its
    // +0x46) + 14) & ~15 square), and none of the vertices it covers within an object's +0x46 of a building or
    // defence already in the sector, either side's (what the battle map marks blocked, 0x48A950). The game's own
    // sites aren't held to it: its plans put defences closer together than this allows.
    bool WarMap::SiteRoom(int sector, const AiSite& site, int type, bool loose) const
    {
        auto u = unitData.find(type);
        const int half46 = u == unitData.end() ? 8 : u->second.currentHitPoints;
        const int size = ((2 * half46) + 14) & ~15;
        const double h = size / 2.0;
        for (bool players : { true, false })
            for (int kind = 1; kind <= 2; kind++)
                for (int c : SectorObjects(sector, players, kind))
                    for (int ref : counters[size_t(c)].refs)
                    {
                        const int t = table[size_t(ref)].Type();
                        if (t >= 451 && t <= 456) continue;
                        float x, y;
                        if (!table[size_t(ref)].BattlePosition(x, y) || (x == 0 && y == 0)) continue;
                        auto o = unitData.find(t);
                        const double r = o == unitData.end() ? 8 : o->second.currentHitPoints;
                        const double dx = std::max(std::abs(double(site.x) - x) - h, 0.0);
                        const double dy = std::max(std::abs(double(site.y) - y) - h, 0.0);
                        if (dx * dx + dy * dy < r * r) return false;
                    }
        if (sectorLand)
            if (const Landscape* land = sectorLand(sector))
            {
                const int cell = std::max(1, int(land->Cell()));
                const int tx = int((int64_t(site.x) << 16) / cell), ty = int((int64_t(site.y) << 16) / cell);
                const int hv = int(((int64_t(size) << 16) / cell + 1) / 2);
                if (!loose && !land->CanBuildAt(tx - hv, ty - hv, tx + hv, ty + hv, type >= 0x27 && type <= 0x29)) return false;
                if (loose)
                {
                    const int x0 = tx - hv, y0 = ty - hv, x1 = std::max(tx + hv, x0 + 1), y1 = std::max(ty + hv, y0 + 1);
                    if (x0 < 1 || y0 < 1 || x1 >= land->Width() - 1 || y1 >= land->Height() - 1) return false;
                    for (int yy = y0; yy < y1; yy++)
                        for (int xx = x0; xx < x1; xx++)
                        {
                            const Landscape::Vertex& v = land->At(xx, yy);
                            const int kind = v.atm & 15;
                            if (kind == Landscape::Impassable || Landscape::IsWater(kind) || (v.flags & 6)) return false;
                        }
                }
            }
        return true;
    }

    // a site has an object of its type on it, either side's (a command building anywhere in the sector, 0x440F80)
    bool WarMap::SiteTaken(int sector, const AiSite& site) const
    {
        const bool post = warmap::IsCommandBuilding(site.type, sector);     // (round 625: by the earth's homes)
        for (bool players : { true, false })
            for (int kind = 1; kind <= 2; kind++)
                for (int c : SectorObjects(sector, players, kind))
                    for (int ref : counters[size_t(c)].refs)
                    {
                        auto u = unitData.find(table[size_t(ref)].Type());
                        const int base = u == unitData.end() || !u->second.baseType ? table[size_t(ref)].Type() : u->second.baseType;
                        if (base != site.type) continue;
                        if (post) return true;
                        float x, y;
                        if (table[size_t(ref)].BattlePosition(x, y) && int16_t(int(x)) == int16_t(site.x) && int16_t(int(y)) == int16_t(site.y))
                            return true;
                    }
        return false;
    }

    void WarMap::OrderFromMap(int ref, int type)
    {
        const int at = CounterOf(ref);
        auto u = unitData.find(type);
        const bool vehicle = at >= 0 && counters[size_t(at)].kind == 0;
        if (!vehicle || u == unitData.end() || u->second.category == 1) { OrderConstruction(ref, type); return; }
        if (!warMapBuilding || !ItemEnabled(ref, type)) return;
        const AiSite* s = FreeSite(counters[size_t(at)].sector, type);
        if (!s)
        {
            // (the owner: in the box at the bottom of the screen, as the game's events are)
            if (applyingPlayer == localPlayer)
            {
                const std::string text = res.String(enginetext::NoFreeSite);
                OpenBox(text, 0, {}, 0x8122);
                Log(text);
            }
            return;
        }
        const AiSite site = *s;
        int made = -1;
        if (!OrderConstruction(ref, type, &made) || made < 0) return;
        auto& q = factories[ref].queue.entries;
        if (!q.empty()) q.back().place = { site.x, site.y, site.x2, site.y2 };
        SaveFactory(ref);
        table[size_t(made)].SetBattlePosition(float(site.x), float(site.y));
        const int line[4] = { site.x, site.y, site.x2, site.y2 };
        table[size_t(made)].SetLinePoints(line);       // (a fence's ends; nothing for anything else)
        SDL_Log("War map: type %d ordered in sector %d, on the preset site at %d,%d%s", type, counters[size_t(at)].sector, site.x, site.y,
                AiClass(site.type) == AiClass(type) && site.type != (u->second.baseType ? u->second.baseType : type) ? " (the other side's, borrowed)" : "");
    }

    // 0x45FE60: on (with something queued, and room for a vehicle at the head) makes it busy; off stops it
    void WarMap::SetBusy(int ref, bool on)
    {
        auto it = factories.find(ref);
        if (it == factories.end()) return;
        ObjectTail& f = it->second;
        if (!on)
        {
            if (f.queue.busy) { f.queue.busy = false; ShadeSectors(); }
        }
        else if (!f.queue.entries.empty() && !f.queue.busy)
        {
            const int type = f.queue.entries.front().type;
            auto u = unitData.find(type);
            const int at = CounterOf(ref);
            const int sector = at >= 0 ? counters[size_t(at)].sector : table[size_t(ref)].Sector();
            const bool players = at >= 0 ? counters[size_t(at)].players : table[size_t(ref)].list % 2 == 0;
            if (u != unitData.end() && u->second.category == 1 && !(players && unlimitedBuilding) && !HasRoomFor(type, sector, !match || players)) return;
            f.queue.busy = true;
            ShadeSectors();
        }
        SaveFactory(ref);
    }

    // 0x460080: an entry taken out; with nothing left, the factory isn't busy any more
    void WarMap::RemoveEntry(int ref, int index)
    {
        auto it = factories.find(ref);
        if (it == factories.end()) return;
        auto& q = it->second.queue.entries;
        if (index < 0 || size_t(index) >= q.size()) return;
        q.erase(q.begin() + index);
        if (q.empty() && it->second.queue.busy) { it->second.queue.busy = false; ShadeSectors(); }
        SaveFactory(ref);
    }

    // 0x460140 (0x813D to a war map object, 0x428F75): for a vehicle (its type's +0x10, 0x440700, 1) each entry of
    // a copy of its queue cancelled (0x462120: a construction being worked on goes from the sector, then the entry),
    // then the window refreshed
    void WarMap::CancelAll(int ref)
    {
        auto it = factories.find(ref);
        if (it == factories.end()) return;
        const int k = CounterOf(ref);
        if (k < 0) return;
        auto unit = unitData.find(counters[size_t(k)].type);
        if (unit == unitData.end() || unit->second.category != 1) return;
        while (!factories[ref].queue.entries.empty())
        {
            const uint32_t target = factories[ref].queue.entries.front().target;
            if (target != 0xDEADDEAD)
            {
                const int t = RefOfId(target);
                if (t >= 0)
                    if (int c = CounterOf(t); c >= 0) RemoveObject(c, t);
            }
            if (factories.find(ref) == factories.end()) break;
            RemoveEntry(ref, 0);
        }
    }

    // (update 265, a tester's report) a constructor's last unit destroyed in a battle: in the game its war map object
    // goes at once (0x495BE8 -> 0x42A0B0), which cancels its queue (0x460140); a construction under way is sent
    // 0x80A0 on the battle map (0x462120 there) and dies. The engine takes the war map's objects out after the
    // battle, so the queue is cancelled here, and the constructions handed back for the battle map to kill.
    std::vector<int> WarMap::BuilderLost(int ref)
    {
        std::vector<int> kill;
        auto it = factories.find(ref);
        if (it == factories.end()) return kill;
        const int k = CounterOf(ref);
        if (k < 0) return kill;
        auto unit = unitData.find(counters[size_t(k)].type);
        if (unit == unitData.end() || unit->second.category != 1) return kill;
        while (!factories[ref].queue.entries.empty())
        {
            const uint32_t target = factories[ref].queue.entries.front().target;
            if (target != 0xDEADDEAD)
                if (const int t = RefOfId(target); t >= 0) kill.push_back(t);
            RemoveEntry(ref, 0);
        }
        if (buildWindow && buildWindow->ref == ref) buildWindow.reset();
        return kill;
    }

    // 0x4605A0, "promote" (a queue slot's 0x2FC button): the entry to the front, the factory made busy
    void WarMap::PromoteEntry(int ref, int index)
    {
        auto it = factories.find(ref);
        if (it == factories.end()) return;
        auto& q = it->second.queue.entries;
        if (index <= 0 || size_t(index) >= q.size()) return;
        BuildEntry e = q[size_t(index)];
        q.erase(q.begin() + index);
        q.insert(q.begin(), e);
        if (!it->second.queue.busy) { it->second.queue.busy = true; ShadeSectors(); }
        SaveFactory(ref);
    }

    // A queue slot clicked (0x4625B0, either button): a repeat less (0x461EB0: for ever goes to 3); at none, an
    // entry working on a construction is cancelled (0x462120: on the war map the construction goes from the sector
    // and the entry with it; on the battle map the object hears 0x80A0), any other just goes.
    int WarMap::SlotClicked(int ref, int index, bool battle)
    {
        auto it = factories.find(ref);
        if (it == factories.end()) return -1;
        auto& q = it->second.queue.entries;
        if (index < 0 || size_t(index) >= q.size()) return -1;
        BuildEntry& e = q[size_t(index)];
        if (e.repeat == 4) e.repeat = 3;
        else if (e.repeat >= 1) e.repeat--;
        if (e.repeat != 0) { SaveFactory(ref); return -1; }
        int kill = -1;
        if (e.target != 0xDEADDEAD)
        {
            // 0x462120 (+0x20 at 0x462159): on the war map the sector takes it out (its vt+0x2C); on the battle map
            // the construction is sent 0x80A0, so it dies there and goes with the battle's losses
            const int target = RefOfId(e.target);
            if (target >= 0)
            {
                kill = target;
                if (!battle)
                    if (int k = CounterOf(target); k >= 0) RemoveObject(k, target);
            }
        }
        RemoveEntry(ref, index);
        return kill;
    }

    // ---- Building on the battle map (battlemap/BuildHost.h) ----

    BuildHost::Factory WarMap::FactoryOf(int ref) const
    {
        Factory f;
        auto it = factories.find(ref);
        if (it == factories.end()) return f;
        f.exists = true;
        f.queued = int(it->second.queue.entries.size());
        f.busy = it->second.queue.busy;
        return f;
    }

    // 0x47DF74: 0x45FE60 with the opposite of 0x45FEF0 (busy)
    void WarMap::ToggleSuspend(int ref)
    {
        auto it = factories.find(ref);
        if (it != factories.end()) SetBusy(ref, !it->second.queue.busy);
    }

    void WarMap::OpenBattleWindow(int ref, int height)
    {
        if (factories.find(ref) == factories.end()) return;
        buildWindow = BuildWindowState{ ref };
        buildWindow->battle = true;
        buildWindow->height = std::max(480, height);
    }

    // Packet 0x16 from the placement (0x4A1460 / 0x4A0490 -> 0x80A4 -> 0x460EC1 -> 0x4601C0) to 0x460240: the entry
    // (0x4603B0), its place's four values (0x461C80: +0x1C-+0x28; a building's third and fourth are whatever was on
    // the stack in the original, kept 0 here), the construction made in the sector at once (0x4620B0 -> 0x43CD10)
    // and put where it was placed (0x80A7, its second point 0x80A6): the object's battle position, and a fence's
    // two ends in its four values after BATP (as it saves them, 0x498890), which the battle lays its posts from.
    std::optional<BattleGroup> WarMap::PlaceConstruction(int ref, int type, int x0, int y0, int x1, int y1)
    {
        if (!ItemEnabled(ref, type, nullptr, true)) return std::nullopt;
        int made = -1;
        if (!OrderConstruction(ref, type, &made) || made < 0) return std::nullopt;
        auto& q = factories[ref].queue.entries;
        if (!q.empty()) q.back().place = { x0, y0, x1, y1 };
        SaveFactory(ref);
        table[size_t(made)].SetBattlePosition(float(x0), float(y0));
        const int line[4] = { x0, y0, x1, y1 };
        table[size_t(made)].SetLinePoints(line);       // (a fence's ends; nothing for anything else)
        const int at = CounterOf(made);
        return GroupOf(made, at >= 0 ? counters[size_t(at)].previous : 0);
    }

    float WarMap::Progress(int ref) const
    {
        if (ref < 0 || size_t(ref) >= table.size()) return 1.0f;
        const SaveObject& o = table[size_t(ref)];
        if (o.list >= 2 && o.Value(0) != 0.0f) return o.Value(1) / o.Value(0);
        return 1.0f;
    }

    // 0x462DC0: an item in the window can be ordered when the sector allows another of it (0x43C7F0), it isn't
    // one only the battle map can make (a constructor vehicle's, on the war map), its prerequisite building is
    // there finished (0x442420) and the queue isn't full. 0x43C7F0: the type's faction (+0x0C) must be the
    // sector's owner's, and the side's objects of its kind there (for a vehicle, those there and those queued
    // in the sector's factories, 0x421C60) fewer than its "max per sector" (record 52, default 20).
    bool WarMap::ItemEnabled(int ref, int type, bool* battleMapOnly, bool fromBattle) const
    {
        auto it = factories.find(ref);
        auto u = unitData.find(type);
        if (it == factories.end() || u == unitData.end()) return false;
        const int at = CounterOf(ref);
        const int sector = at >= 0 ? counters[size_t(at)].sector : table[size_t(ref)].Sector();
        // (0x462770 at 0x46289C: only with the factory's +0x20 set, the war map's window; from the battle map the
        // constructor's items can be ordered)
        // (MODERN, update 294: "Building from the war map" lets them be ordered there too)
        const bool mapOnly = !warMapBuilding && at >= 0 && counters[size_t(at)].kind == 0 && !fromBattle && !(buildWindow && buildWindow->battle && buildWindow->ref == ref);
        if (battleMapOnly) *battleMapOnly = mapOnly;
        if (mapOnly) return false;
        if (EditorBuildLists()) return it->second.queue.entries.size() < 32;    // (round 462: the editor's, no limits)
        const int who = owner[size_t(sector)];
        if (who == 2) return false;
        // (update 292) whose objects count against the limits: the player's (the game's, for every factory), in a
        // network match the factory's own side's
        const bool own = !match || at < 0 || counters[size_t(at)].players;
        const int side = (who == 0 ? PlayersHuman() : OtherIsHuman()) ? 0 : 1;   // the holder's faction (MODERN)
        // (round 513, V034-PLAN.md 2.25) the other side's types in a player's list: seen only (1), or ordered (2) with
        // the limits per sector as any, but no prerequisite of their own side's (no such building stands here)
        bool otherSides = false;
        if (u->second.faction != side)
        {
            if (BothSidesLists() != 2 || u->second.faction > 1 || !RefPlayers(ref)) return false;
            otherSides = true;
        }
        const int kind = u->second.category - 1;
        int n = 0;
        if (kind >= 0 && kind <= 2)
            for (const Counter& c : counters)
                if (c.players == own && !c.Travelling() && c.sector == sector && c.kind == kind && c.type == type) n += c.count;
        if (kind == 0)
            for (const auto& [r, f] : factories)
            {
                const int fk = CounterOf(r);
                if (fk < 0 || counters[size_t(fk)].sector != sector || counters[size_t(fk)].players != own) continue;
                for (const BuildEntry& e : f.queue.entries) if (e.type == type) n++;
            }
        // (MODERN, "Unlimited building": no limit but the command buildings' one, 58 and 120, whose OBJ.ojd limit
        // is 1: the war map takes a sector's command building as its only one, 0x80AC)
        if (n >= u->second.maxPerSector && !(unlimitedBuilding && u->second.maxPerSector > 1)) return false;
        if (u->second.prerequisite && !otherSides)
        {
            const std::vector<int> here = Finished(sector);
            if (std::find(here.begin(), here.end(), u->second.prerequisite) == here.end()) return false;
        }
        return it->second.queue.entries.size() < 32;
    }

    void WarMap::SaveFactory(int ref)
    {
        auto it = factories.find(ref);
        if (it == factories.end()) return;
        WriteTail(table[size_t(ref)], it->second);
        if (auto t = ReadTail(table[size_t(ref)])) it->second = *t;
    }
}

namespace wow
{
    const std::vector<WarMap::BrokenBridge>& WarMap::BrokenBridges(int sector) const
    {
        static const std::vector<BrokenBridge> none;
        auto it = brokenBridges.find(sector);
        return it == brokenBridges.end() || !bridgesStayBroken ? none : it->second;
    }

    void WarMap::SetBrokenBridges(int sector, const std::vector<std::pair<int, int>>& places)
    {
        if (!bridgesStayBroken) return;
        std::vector<BrokenBridge> now;
        const std::vector<BrokenBridge>& before = brokenBridges[sector];
        for (const auto& [x, y] : places)
        {
            BrokenBridge b{ x, y, 0 };
            for (const BrokenBridge& o : before) if (o.x == x && o.y == y) b.hours = o.hours;
            now.push_back(b);
        }
        if (now.empty()) brokenBridges.erase(sector);
        else brokenBridges[sector] = std::move(now);
    }

    // Each hour of a sector: every construction vehicle there (a unit with a factory, either side's) with nothing
    // queued puts its hours into the sector's first broken bridge; at BridgeRebuildHours it's whole again (the next
    // battle builds it). After everything a vehicle can build: a queue with anything in it does that instead.
    void WarMap::RebuildBridges(int sector, int hours)
    {
        if (!bridgesStayBroken || hours <= 0) return;
        auto it = brokenBridges.find(sector);
        if (it == brokenBridges.end() || it->second.empty()) return;
        int workers = 0;
        for (const auto& [ref, f] : factories)
        {
            const int at = CounterOf(ref);
            if (at < 0 || counters[size_t(at)].kind != 0 || counters[size_t(at)].sector != sector || counters[size_t(at)].Travelling()) continue;
            if (f.queue.entries.empty()) workers++;
        }
        if (!workers) return;
        BrokenBridge& b = it->second.front();
        b.hours += hours * workers;
        if (b.hours >= BridgeRebuildHours)
        {
            SDL_Log("Bridge at %d,%d in sector %d rebuilt", b.x, b.y, sector);
            it->second.erase(it->second.begin());
            if (it->second.empty()) brokenBridges.erase(it);
        }
    }

    const std::vector<WarMap::FallenPiece>& WarMap::FallenScenery(int sector) const
    {
        static const std::vector<FallenPiece> none;
        auto it = fallenScenery.find(sector);
        return it == fallenScenery.end() || !sceneryStays ? none : it->second;
    }

    void WarMap::SetFallenScenery(int sector, const std::vector<std::array<int, 3>>& pieces)
    {
        if (!sceneryStays) return;
        std::vector<FallenPiece> now;
        const std::vector<FallenPiece>& before = fallenScenery[sector];
        int fresh = 0;
        for (const auto& [type, x, y] : pieces)
        {
            FallenPiece f{ type, x, y, 0.0f };
            bool known = false;
            for (const FallenPiece& o : before) if (o.type == type && o.x == x && o.y == y) { f.work = o.work; known = true; }
            if (!known && type >= 0) fresh++;
            now.push_back(f);
        }
        SDL_Log("Scenery stays destroyed: sector %d, %zu piece(s) down", sector, now.size());
        // (round 582, the hooks' scenery events) what this battle knocked down, as an event of the war map's
        if (fresh > 0) RaiseEvent(SceneryFell, sector, std::to_string(fresh));
        if (now.empty()) fallenScenery.erase(sector);
        else fallenScenery[sector] = std::move(now);
    }

    // Each hour of a held sector: its first fallen piece gains the hours at the holder's building speed there (the
    // three resource ratios of its side, as Produce takes them; the resource cheat at 1); at SceneryRebuildHours it
    // stands again (the next battle has it).
    void WarMap::RebuildScenery(int sector, int hours)
    {
        if (!sceneryStays || !sceneryRebuilds || hours <= 0 || sector < 1 || sector > warmap::Count()) return;
        auto it = fallenScenery.find(sector);
        if (it == fallenScenery.end() || it->second.empty()) return;
        const int holder = owner[size_t(sector)];
        if (holder != 0 && holder != 1) return;
        const auto& r = economy[size_t(sector)].ratio;
        const size_t k = size_t(SlotBase(holder == SideOwner(true)));
        float m = resourceCheat ? 1.0f : r[k] * r[k + 1] * r[k + 2];
        if (!(m > 0.0f)) return;
        // the first piece the holder can put right: a fallen one, or (round 582) a landed pod's wreck in the Humans'
        auto piece = std::find_if(it->second.begin(), it->second.end(), [&](const FallenPiece& f) { return f.type >= 0 || (f.type == -0xB3 && holder == 0); });
        if (piece == it->second.end()) return;
        FallenPiece& f = *piece;
        f.work += float(hours) / m;
        if (f.work >= float(SceneryRebuildHours))
        {
            const bool pod = f.type < 0;
            if (pod) SDL_Log("Pod's wreck at %d,%d in sector %d cleared", f.x, f.y, sector);
            else SDL_Log("Scenery type %d at %d,%d in sector %d rebuilt", f.type, f.x, f.y, sector);
            it->second.erase(piece);
            if (it->second.empty()) fallenScenery.erase(it);
            RaiseEvent(pod ? PodCleared : SceneryRebuilt, sector);
        }
    }

    station::Tally WarMap::Stations(int sector) const
    {
        if (auto it = stationTally.find(sector); it != stationTally.end()) return it->second;
        station::Tally t;
        if (sector >= 0 && size_t(sector) < stationDefaults.size()) t.stations = stationDefaults[size_t(sector)];
        return t;
    }

    void WarMap::SetStations(int sector, const station::Tally& t)
    {
        // (only kept where the battle's scenery is: otherwise the next battle sets out the map's own again)
        if (!sceneryStays || sector < 1 || sector > warmap::Count()) return;
        stationTally[sector] = t;
        SDL_Log("Railway stations: sector %d has %d standing, %d pair(s)", sector, t.stations, t.pairs);
    }

    std::string WarMap::StationsText() const
    {
        std::string out;
        for (const auto& [sector, t] : stationTally)
            out += std::to_string(sector) + " " + std::to_string(t.stations) + " " + std::to_string(t.pairs) + "\n";
        return out;
    }

    void WarMap::ReadStations(const std::string& text)
    {
        stationTally.clear();
        size_t at = 0;
        while (at < text.size())
        {
            size_t end = text.find('\n', at);
            if (end == std::string::npos) end = text.size();
            int sector = 0, n = 0, pairs = 0;
            if (std::sscanf(text.substr(at, end - at).c_str(), "%d %d %d", &sector, &n, &pairs) == 3 && sector >= 1 && n >= 0 && pairs >= 0 && pairs * 2 <= n)
                stationTally[sector] = { n, pairs };
            at = end + 1;
        }
    }

    double WarMap::StationProductionFactor(int sector, bool players) const
    {
        if (!stationProduction || sector < 1 || sector > warmap::Count()) return 1.0;
        if (!(players ? PlayersHuman() : OtherIsHuman())) return 1.0;      // (the Martians run no trains)
        return station::ProductionFactor(Stations(sector));
    }

    bool WarMap::RailServed(int sector, bool players) const
    {
        if (!stationRail || sector < 1 || sector > warmap::Count()) return false;
        if (owner[size_t(sector)] != SideOwner(players)) return false;
        if (!(players ? PlayersHuman() : OtherIsHuman())) return false;
        return Stations(sector).stations > 0;
    }

    int WarMap::MatterHolder(int sector) const
    {
        if (sector < 1 || sector > warmap::Count()) return -1;
        const int who = owner[size_t(sector)];
        if (who != 0 && who != 1) return -1;
        if (who == 0 ? PlayersHuman() : OtherIsHuman()) return -1;     // (a Martian side's own building)
        const std::vector<int> here = Finished(sector);
        return std::find(here.begin(), here.end(), warmap::MatterTransferType) != here.end() ? who : -1;
    }

    float WarMap::RouteHours(const Counter& k, const std::vector<int>& path) const
    {
        // the original: the route's length over the unit's speed; (round 608, "Reinforcements by rail") a land
        // unit's leg from or to a served sector at its speed times station::RailFactor
        const float speed = PixelsPerHour(k);
        const bool land = k.moveClass >= 0 && k.moveClass <= 2;
        float hours = 0;
        for (size_t n = 1; n < path.size(); n++)
        {
            auto a = warmap::Waypoint(path[n - 1]), b = warmap::Waypoint(path[n]);
            const int dx = b.x - a.x, dy = b.y - a.y;
            const float leg = float(std::sqrt(double(dx * dx + dy * dy)));
            const double f = land ? station::RailFactor(RailServed(path[n - 1], k.players), RailServed(path[n], k.players)) : 1.0;
            hours += leg / (speed * float(f));
        }
        // (round 611) [Modern] "Organisation": from one Matter Transfer Station sector of the unit's side to another
        if (matterOrganise && path.size() > 1)
            if (const int side = SideOwner(k.players); MatterHolder(path.front()) == side && MatterHolder(path.back()) == side)
                hours /= float(OrganisationFactor);
        return hours;
    }

    std::string WarMap::FallenSceneryText() const
    {
        std::string out;
        for (const auto& [sector, list] : fallenScenery)
            for (const FallenPiece& f : list)
                out += std::to_string(sector) + " " + std::to_string(f.type) + " " + std::to_string(f.x) + " " + std::to_string(f.y) + " " +
                       std::to_string(int(f.work)) + "\n";
        return out;
    }

    void WarMap::ReadFallenScenery(const std::string& text)
    {
        fallenScenery.clear();
        std::istringstream in(text);
        std::string line;
        while (std::getline(in, line))
        {
            if (line.empty() || line[0] == '#') continue;
            std::istringstream words(line);
            int sector = 0, work = 0;
            FallenPiece f;
            if (words >> sector >> f.type >> f.x >> f.y >> work && sector >= 1 && sector <= warmap::Count())
            {
                f.work = float(work);
                fallenScenery[sector].push_back(f);
            }
        }
    }

    std::string WarMap::BrokenBridgesText() const
    {
        std::string out;
        for (const auto& [sector, list] : brokenBridges)
            for (const BrokenBridge& b : list)
                out += std::to_string(sector) + " " + std::to_string(b.x) + " " + std::to_string(b.y) + " " + std::to_string(b.hours) + "\n";
        return out;
    }

    void WarMap::ReadBrokenBridges(const std::string& text)
    {
        brokenBridges.clear();
        std::istringstream in(text);
        std::string line;
        while (std::getline(in, line))
        {
            if (line.empty() || line[0] == '#') continue;
            std::istringstream words(line);
            int sector = 0;
            BrokenBridge b;
            if (words >> sector >> b.x >> b.y >> b.hours && sector >= 1 && sector <= warmap::Count()) brokenBridges[sector].push_back(b);
        }
    }
}

