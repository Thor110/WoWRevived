// Skirmishes on the war map (docs/SKIRMISH.md, update 309): sectors emptied and made again through the war map's own
// ways of making things, so what follows is a state the original's war map could have reached:
// - a base: its side's faction's site plan for the sector (AI.ojd, the lists 0x4411B0 walks), taken in its order,
//   each building on its site as a construction made in a sector is (0x43D4F0: the first free site of its base type,
//   its two points), the command building first;
// - a force: vehicles drawn from the faction's types at the side's generation (each type's upgrade chain, +0x88),
//   against a budget of build days, each a new war map object (0x42A220) of the type's own units or the settings'
//   count (1-256: BMOL holds any);
// - the research: each side's items for types of its generation or below done, and that share of its enhancements;
// - the hour.
// The draws here are the settings' streams (core/Skirmish.h), never the game's random numbers, which the game then
// starts from the seed's own srand.
#include "warmap/WarMap.h"

#include <algorithm>
#include <cmath>
#include <deque>
#include <vector>
#include <array>

#include <SDL3/SDL_log.h>

#include "core/Deployment.h"
#include "warmap/WarMapData.h"

namespace wow
{
    void WarMap::SetHour(int hour)
    {
        const double day = std::floor(game.ticks / 24.0);
        game.ticks = float(day * 24.0 + std::clamp(hour, 0, 23));
        game.dateTime[2] = uint16_t(std::clamp(hour, 0, 23));     // (update 324, wave 1: the briefing's clock reads this)
    }

    int WarMap::SkirmishUpgrade(const std::map<int, ObjOjd::UnitData>& units, int base, int generation)
    {
        int t = base;
        for (int i = 1; i < generation; i++)
        {
            auto u = units.find(t);
            if (u == units.end() || u->second.upgrade == 0 || u->second.upgrade == t) break;
            t = u->second.upgrade;
        }
        return t;
    }

    int WarMap::SkirmishType(int base, int generation) const { return SkirmishUpgrade(unitData, base, generation); }

    std::vector<int> WarMap::SkirmishKinds(const std::map<int, ObjOjd::UnitData>& units, int faction)
    {
        std::vector<int> out;
        for (const auto& [t, u] : units)
            if (u.category == 1 && u.faction == faction && (u.baseType == 0 || u.baseType == t) && u.moveClass != 3 && u.builders[0] != 0)
                out.push_back(t);
        return out;
    }

    bool WarMap::SkirmishBuilder(const std::map<int, ObjOjd::UnitData>& units, int type)
    {
        for (const auto& [t, u] : units)
            if (u.category >= 2 && type != 0 && (u.builders[0] == type || u.builders[1] == type || u.builders[2] == type)) return true;
        return false;
    }

    void WarMap::SkirmishPlan(bool players, int generation, const SkirmishForceChoices& choices, std::vector<int>& kinds, std::vector<int>& fixed) const
    {
        const int f = (players ? PlayersHuman() : OtherIsHuman()) ? 0 : 1;
        kinds.clear();
        fixed.clear();
        for (int base : SkirmishKinds(unitData, f))
        {
            auto c = choices.units.find(base);
            if (c == choices.units.end()) kinds.push_back(SkirmishType(base, generation));
            else for (int i = 0; i < c->second; i++) fixed.push_back(SkirmishType(base, generation));
        }
        // (a list that names every type leaves nothing to draw: the force is the fixed ones)
    }

    int WarMap::SkirmishGeneration(int type) const
    {
        auto u = unitData.find(type);
        if (u == unitData.end()) return 1;
        const int base = u->second.baseType ? u->second.baseType : type;
        for (int g = 1; g <= 3; g++) if (SkirmishType(base, g) == type) return g;
        return 1;
    }

    void WarMap::SkirmishResearch(const skirmish::Settings& s)
    {
        for (int side = 0; side < 2; side++)
            if (research[size_t(side)])
            {
                const int g = std::clamp(s.generation[side], 1, 3);
                Research& r = *research[size_t(side)];
                int enhancements = 0;
                for (const Research::Item& item : r.Items()) if (item.kind == Research::EnhancementItem) enhancements++;
                const int enhanceDone = (enhancements * (g - 1) + 1) / 2;
                int seen = 0;
                r.CompleteWhere([&](const Research::Item& item) {
                    if (item.kind == Research::EnhancementItem) return seen++ < enhanceDone;
                    if (item.kind == Research::TriggerItem) return g >= 2;
                    return item.type != 0 && SkirmishGeneration(item.type) <= g;
                });
                // (update 343, the configuration tests: research scaling with the generation, in the log)
                int done = 0;
                for (const Research::Item& item : r.Items()) if (item.state == 2) done++;
                SDL_Log("Skirmish: research, %s side, generation %d: %d of %zu items done", side == 0 ? "the player's" : "the other",
                        g, done, r.Items().size());
            }
    }

    int WarMap::SkirmishBase(int sector, bool players, int level, int generation)
    {
        const int f = (players ? PlayersHuman() : OtherIsHuman()) ? 0 : 1;
        auto it = factionSites[f].find(sector);
        if (it == factionSites[f].end()) return 0;
        std::vector<AiSite> plan;
        const int hq = f == 0 ? deploy::HumanHq(sector) : deploy::MartianHq(sector);
        for (const AiSite& site : it->second) if (site.type == hq && site.x && site.y) plan.push_back(site);
        for (const AiSite& site : it->second) if (site.type != hq && site.x && site.y) plan.push_back(site);
        const size_t take = level >= 2 ? plan.size() : (plan.size() * size_t(std::max(0, level) + 1) + 2) / 3;
        int made = 0;
        for (size_t i = 0; i < plan.size() && i < take; i++)
        {
            const int type = SkirmishType(plan[i].type, generation);
            auto u = unitData.find(type);
            if (u == unitData.end() || u->second.category < 2) continue;
            const size_t before = table.size();
            if (AddObject(type, sector, players, u->second.category == 3 ? 4 : 2) < 0 || table.size() == before) continue;
            const int ref = int(table.size()) - 1;
            FinishConstruction(ref);
            table[size_t(ref)].SetBattlePosition(float(plan[i].x), float(plan[i].y));
            if (plan[i].type >= 451 && plan[i].type <= 456)
            {
                const int line[4] = { plan[i].x, plan[i].y, plan[i].x2, plan[i].y2 };
                table[size_t(ref)].SetLinePoints(line);
            }
            made++;
        }
        return made;
    }

    int WarMap::SkirmishForces(uint64_t seed, const char* stream, int sector, bool players, double budget, int from, int generation, int perObject,
                               const SkirmishForceChoices& choices)
    {
        std::vector<int> kinds, fixed;
        SkirmishPlan(players, generation, choices, kinds, fixed);
        int made = 0;
        double spent = 0;
        // (round 478) the chosen counts first, whatever the budget (the player asked for them); their cost comes off it
        for (int type : fixed)
        {
            if (!HasRoom(unitData.at(type).moveClass != 3, sector, 1, players)) break;
            const int k = AddObject(type, sector, players, 0, perObject);
            if (k < 0) break;
            counters[size_t(k)].previous = from;
            spent += std::max(1.0, double(unitData.at(type).buildDays));
            made++;
        }
        if (kinds.empty() || budget <= 0) return made;
        skirmish::Stream pick(seed, stream);
        skirmish::Stream keep(seed, (std::string(stream) + "-builders").c_str());
        for (int guard = 0; guard < 400; guard++)
        {
            const int type = kinds[size_t(pick.Below(int(kinds.size())))];
            // (round 478) a builder drawn kept builders% of the time (100: always, and no draw made, as before)
            if (choices.builders < 100 && SkirmishBuilder(unitData, type) && keep.Below(100) >= choices.builders) continue;
            const double cost = std::max(1.0, double(unitData.at(type).buildDays));
            if (made > 0 && spent + cost > budget) { if (spent >= budget * 0.8) break; continue; }
            if (!HasRoom(unitData.at(type).moveClass != 3, sector, 1, players)) break;      // (the sector's limit, 0x43AC40)
            const int k = AddObject(type, sector, players, 0, perObject);
            if (k < 0) break;
            counters[size_t(k)].previous = from;
            spent += cost;
            made++;
        }
        return made;
    }

    int WarMap::SkirmishForcesStacked(uint64_t seed, const char* stream, int sector, bool players, double budget, int from, int generation, int perObject, int most,
                                      const SkirmishForceChoices& choices)
    {
        std::vector<int> kinds, fixed;
        SkirmishPlan(players, generation, choices, kinds, fixed);
        // (round 478) the chosen counts first, whatever the budget; their cost comes off it
        std::vector<int> plan = fixed;
        double spent = 0;
        for (int type : fixed) spent += std::max(1.0, double(unitData.at(type).buildDays));
        if (plan.empty() && (kinds.empty() || budget <= 0)) return 0;
        // the draws as SkirmishForces makes them (the same stream, the same rule for the budget), without the room
        skirmish::Stream pick(seed, stream);
        skirmish::Stream keep(seed, (std::string(stream) + "-builders").c_str());
        for (int guard = 0; guard < 1000 && !kinds.empty() && budget > 0; guard++)
        {
            const int type = kinds[size_t(pick.Below(int(kinds.size())))];
            if (choices.builders < 100 && SkirmishBuilder(unitData, type) && keep.Below(100) >= choices.builders) continue;
            const double cost = std::max(1.0, double(unitData.at(type).buildDays));
            // (the first drawn is always taken, as before, unless chosen ones came first)
            if (!plan.empty() && spent + cost > budget) { if (spent >= budget * 0.8) break; continue; }
            plan.push_back(type);
            spent += cost;
        }
        int room = 0;
        while (room < 256 && HasRoom(true, sector, room + 1, players)) room++;
        if (room == 0) return 0;
        auto own = [&](int type) { return perObject > 0 ? perObject : std::max(1, unitData.at(type).battleUnits); };
        // the units the whole plan stands for, shared over the objects there's room for (each at least its own)
        double wanted = 0, kept = 0;
        for (size_t i = 0; i < plan.size(); i++) { wanted += own(plan[i]); if (int(i) < room) kept += own(plan[i]); }
        const double scale = kept > 0 ? std::max(1.0, wanted / kept) : 1.0;
        int made = 0, units = 0;
        for (size_t i = 0; i < plan.size() && int(i) < room; i++)
        {
            const int base = own(plan[i]), top = std::max(base, std::max(most, perObject));
            const int vehicles = std::clamp(int(std::lround(base * scale)), base, top);
            const int k = AddObject(plan[i], sector, players, 0, vehicles);
            if (k < 0) break;
            counters[size_t(k)].previous = from;
            made++;
            units += vehicles;
        }
        SDL_Log("Skirmish: %s: %zu objects drawn, %d made (room for %d), %d units", stream, plan.size(), made, room, units);
        return made;
    }

    static constexpr double Budgets[3] = { 80, 200, 400 };
    // (update 355, measured: at 6 units to a counter 300% played as 200%) the most units a counter stands for when a
    // force is stacked: 6 (the advised, the game's speed) up to 200%, then in proportion: 9 at 300%, 12 at 400%
    static int StackMost(int percent) { return std::max(6, (6 * percent + 199) / 200); }

    bool WarMap::MakeSkirmishBattle(const skirmish::Settings& s)
    {
        if (s.sector < 1 || s.sector > warmap::Count()) return false;
        const int sector = s.sector;
        const bool defenders = s.defends != 0;          // the base's side: true the player's
        auto generationOf = [&](bool players) { return std::clamp(players ? s.generation[0] : s.generation[1], 1, 3); };
        makingSkirmish = true;
        ClearSide(sector, true);
        ClearSide(sector, false);
        SkirmishResearch(s);
        const int buildings = SkirmishBase(sector, defenders, s.base, generationOf(defenders));
        RecomputeOwner(sector);
        const double budget = Budgets[std::clamp(s.size, 0, 2)];
        // (update 355, the owner: the invaders stronger, as the defenders have a base) the settings' attack= and
        // garrison= share the size's budget; at v1's values (100 and 60) the forces are made exactly as before
        const bool old = s.OldForces();
        // (round 478) each side's own choices: the base's side the defenders' list, the other the attackers'
        SkirmishForceChoices attackChoices{ skirmish::UnitChoices(s.attackUnits), s.builders }, defendChoices{ skirmish::UnitChoices(s.defendUnits), s.builders };
        const int garrison = old ? SkirmishForces(s.seed, "garrison", sector, defenders, budget * 0.6, 0, generationOf(defenders), s.perObject, defendChoices)
                                 : SkirmishForcesStacked(s.seed, "garrison", sector, defenders, budget * s.garrison / 100.0, 0, generationOf(defenders), s.perObject, StackMost(s.garrison), defendChoices);
        const int attackers = old ? SkirmishForces(s.seed, "attackers", sector, !defenders, budget, s.from, generationOf(!defenders), s.perObject, attackChoices)
                                  : SkirmishForcesStacked(s.seed, "attackers", sector, !defenders, budget * s.attack / 100.0, s.from, generationOf(!defenders), s.perObject, StackMost(s.attack), attackChoices);
        makingSkirmish = false;
        // (round 478) what each force is made of, by type (the menu's choices and the builders' share, checked)
        for (bool side : { defenders, !defenders })
        {
            std::map<int, int> made;
            for (const Counter& k : counters) if (k.kind == 0 && k.sector == sector && k.players == side) made[k.type]++;
            std::string list;
            for (const auto& [type, n] : made) list += (list.empty() ? "" : ", ") + std::to_string(n) + " x " + std::to_string(type);
            SDL_Log("Skirmish: the %s: %s", side == defenders ? "defenders" : "attackers", list.empty() ? "none" : list.c_str());
        }
        SetHour(s.hour);
        RefreshSector(sector);
        pendingBattle = sector;
        battleSector = sector;
        SDL_Log("Skirmish: sector %d, %d buildings and %d units defending, %d attacking from sector %d", sector, buildings, garrison, attackers, s.from);
        if (!old) SDL_Log("Skirmish: the attackers' budget %d%%, the defenders' %d%%", s.attack, s.garrison);
        return attackers > 0;
    }

    // Random campaigns: each sector's balance from -1 (the other side's, firmly) to 1 (the player's): the two homes'
    // distances along the route graph (0x4BD260) give the front, the settings' balance moves it (ahead +0.35, behind
    // -0.35; a foothold leaves the other side its home and its neighbours only), and each sector's own draw stirs it
    // by up to 0.3. Over 0.15 the player's, under -0.15 the other side's, between them no one's. A held sector's
    // base level and garrison grow with how firmly it's held; each home is a fortress with a full garrison.
    bool WarMap::MakeSkirmishCampaign(const skirmish::Settings& s)
    {
        const int home = PlayerHome(), away = OtherHome();
        auto distances = [](int from) {
            std::array<int, warmap::SectorCapacity + 1> d;
            d.fill(99);
            std::deque<int> q{ from };
            d[size_t(from)] = 0;
            while (!q.empty())
            {
                const int a = q.front(); q.pop_front();
                for (const int* n = warmap::Neighbours(a); *n >= 0; n++)
                    if (*n >= 1 && *n <= warmap::Count() && d[size_t(*n)] > d[size_t(a)] + 1) { d[size_t(*n)] = d[size_t(a)] + 1; q.push_back(*n); }
            }
            return d;
        };
        const auto dHome = distances(home), dAway = distances(away);
        {
            // (round 441) the homes' neighbours in the log: a home none reaches can't start a war
            auto count = [](int from) { int n = 0; for (const int* p = warmap::Neighbours(from); *p >= 0; p++) n++; return n; };
            SDL_Log("Skirmish campaign: homes %d (%d neighbours) and %d (%d neighbours), %d apart", home, count(home), away, count(away), dHome[size_t(away)]);
        }
        skirmish::Stream stir(s.seed, "balance-sectors");
        const double budget = Budgets[std::clamp(s.size, 0, 2)];
        SkirmishResearch(s);
        makingSkirmish = true;
        int held[3] = { 0, 0, 0 };
        // (round 509, V034-PLAN.md 2.13) each sector's lean first, drawn in the same order as before (so a line
        // without neutral= makes the same war map), then which are no one's: under 0.15 either way as before, or with
        // neutral= that share of the sectors that aren't a home, those leaning least (the front) first
        std::array<double, warmap::SectorCapacity + 1> lean{};
        std::array<bool, warmap::SectorCapacity + 1> noOne{};
        for (int sector = 1; sector <= warmap::Count(); sector++)
        {
            const double a = dHome[size_t(sector)], b = dAway[size_t(sector)];
            double v = a + b > 0 ? (b - a) / (a + b) : 0.0;
            if (s.balance == 1) v += 0.35;
            else if (s.balance == 2) v -= 0.35;
            v += (double(stir.Below(1001)) / 1000.0 - 0.5) * 0.6;
            if (s.balance == 3) v = b <= 1 ? -1.0 : std::max(v, 0.2);
            if (sector == home) v = 1.0;
            if (sector == away) v = -1.0;
            v = std::clamp(v, -1.0, 1.0);
            // (round 509) with every sector held, one leaning neither way goes to the side whose home is nearer
            if (s.neutral >= 0 && v == 0.0) v = a <= b ? 0.01 : -0.01;
            lean[size_t(sector)] = v;
            noOne[size_t(sector)] = s.neutral < 0 && std::fabs(v) <= 0.15;
        }
        if (s.neutral >= 0)
        {
            std::vector<int> others;
            for (int sector = 1; sector <= warmap::Count(); sector++) if (sector != home && sector != away) others.push_back(sector);
            std::stable_sort(others.begin(), others.end(), [&](int x, int y) { return std::fabs(lean[size_t(x)]) < std::fabs(lean[size_t(y)]); });
            const size_t count = std::min(others.size(), (others.size() * size_t(s.neutral) + 50) / 100);
            for (size_t i = 0; i < count; i++) noOne[size_t(others[i])] = true;
        }
        for (int sector = 1; sector <= warmap::Count(); sector++)
        {
            ClearSide(sector, true);
            ClearSide(sector, false);
            const double v = lean[size_t(sector)];
            if (noOne[size_t(sector)]) { held[2]++; RecomputeOwner(sector); continue; }
            // (round 509) a sector held though it leans little (neutral=0) still has the smallest garrison a lean of 0.15 would
            const double firm = std::max(std::fabs(v), s.neutral >= 0 ? 0.16 : 0.0);
            const bool players = v > 0;
            const int g = std::clamp(s.generation[players ? 0 : 1], 1, 3);
            const bool capital = sector == home || sector == away;
            const int level = capital ? 2 : firm > 0.75 ? 2 : firm > 0.45 ? 1 : 0;
            SkirmishBase(sector, players, level, g);
            const std::string name = "garrison-" + std::to_string(sector);
            SkirmishForces(s.seed, name.c_str(), sector, players, budget * (capital ? 1.0 : firm), 0, g, s.perObject);
            RecomputeOwner(sector);
            RefreshSector(sector);
            held[players ? 0 : 1]++;
        }
        // (round 369, docs/MULTIVERSE.md) on a Multiverse earth of fewer sectors the start file's own past its last are
        // emptied: they aren't on its map
        for (int sector = warmap::Count() + 1; sector <= warmap::SectorCount; sector++)
        {
            ClearSide(sector, true);
            ClearSide(sector, false);
            RecomputeOwner(sector);
        }
        makingSkirmish = false;
        SetHour(s.hour);
        pathsBuilt = false;
        ShadeSectors();
        if (warmap::Geo().generated) CentreOnSector(home);
        SDL_Log("Skirmish campaign: %d sectors the player's, %d the other side's, %d no one's", held[0], held[1], held[2]);
        return held[0] > 0 && held[1] > 0;
    }
}
