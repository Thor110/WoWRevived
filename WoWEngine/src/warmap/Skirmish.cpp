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
#include <cstdlib>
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
                for (const Research::Item& item : r.Items()) if (item.kind == Research::EnhancementItem && !r.Own(item)) enhancements++;
                const int enhanceDone = (enhancements * (g - 1) + 1) / 2;
                int seen = 0;
                r.CompleteWhere([&](const Research::Item& item) {
                    if (r.Own(item)) return false;      // (round 576: the engine's own, as the original's generations knew them not)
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

    // (round 511, V034-PLAN.md 2.17) the nearest place to a site where the type fits: the site itself, else rings round it
    // a building's width apart, the closest first (SiteRoom: the sector's landscape under the type's footprint, and
    // nothing standing too near). The original's sites were drawn for the buildings the sector had; a larger one put on
    // a site (a capital's HQ where a command post stood) moves only as far as its ground needs
    bool WarMap::FitSite(int sector, AiSite& site, int type, bool loose) const
    {
        if (SiteRoom(sector, site, type, loose)) return true;
        const Landscape* land = sectorLand ? sectorLand(sector) : nullptr;
        // (round 554) the battle map's measure, as its deployment takes it (world units across, the rows' length down);
        // the world's width was read as 16.16 (always 0 then, and no ring of places ever inside it)
        const int wide = land ? int(land->WorldWidth()) : 0, high = land ? int((int64_t(land->Height()) * land->Cell()) >> 16) : 0;
        for (int r = 16; r <= 1024; r += 16)
        {
            const int steps = std::max(8, r / 8);
            for (int k = 0; k < steps; k++)
            {
                const double a = 6.283185307179586 * k / steps;
                AiSite t = site;
                t.x = site.x + int(std::lround(r * std::cos(a)));
                t.y = site.y + int(std::lround(r * std::sin(a)));
                if (t.x <= 0 || t.y <= 0 || (land && (t.x >= wide || t.y >= high))) continue;
                if (SiteRoom(sector, t, type, loose)) { site = t; return true; }
            }
        }
        return false;
    }

    int WarMap::SkirmishBase(int sector, bool players, int level, int generation, const int* spot)
    {
        const int f = (players ? PlayersHuman() : OtherIsHuman()) ? 0 : 1;
        auto it = factionSites[f].find(sector);
        if (it == factionSites[f].end()) return 0;
        std::vector<AiSite> plan;
        // (round 625) the plan's own command building: a made earth's sector takes the plan of the map it borrows
        // (LandOf), London's with Parliament's sites (on the original's earth LandOf is the sector itself)
        const int hq = f == 0 ? deploy::HumanHq(warmap::LandOf(sector)) : deploy::MartianHq(warmap::LandOf(sector));
        // (round 654) a made earth's home has its capital's own plan (FrontEnd's ByLand), its HQ the capital's form
        const int capitalHq = f == 0 ? 278 : 830;
        auto isHq = [&](int type) { return type == hq || (warmap::Geo().generated && type == capitalHq); };
        for (const AiSite& site : it->second) if (isHq(site.type) && site.x && site.y) plan.push_back(site);
        for (const AiSite& site : it->second) if (!isHq(site.type) && site.x && site.y) plan.push_back(site);
        // (round 511, V034-PLAN.md 2.17, the owner: "convert each map and make the pieces used fit the terrain") the
        // original's earth with its homes moved (homes=): the side's home has the capital's HQ (278 London's, 830 the
        // Grampians') on its command post's site, the sector it was in a command post (58, 120) like any other; each
        // piece of a moved home's plan fitted to its ground, the capital's larger footprint first
        const warmap::Geography& G = warmap::Geo();
        const bool moved = !G.generated && (G.humanHome != 30 || G.martianHome != 3);
        const int capital = f == 0 ? 278 : 830, post = f == 0 ? 58 : 120, ownHome = f == 0 ? G.humanHome : G.martianHome;
        // (round 625, a player's report: no Command Post could be built in a made earth's sector on London's map) a
        // made earth's the same way: the capital in the side's own home, a command post in any other sector whose
        // borrowed plan is London's or the Grampians'
        if (moved || G.generated)
        {
            const bool hasPost = !plan.empty() && isHq(plan.front().type);
            // one capital a home (London's plan has two HQ sites): the first, any other a command post
            bool first = true;
            for (AiSite& site : plan)
                if (site.type == capital || site.type == post) { site.type = sector == ownHome && first ? capital : post; first = false; }
            // a home whose plan has no command post's site: the capital put where it fits nearest the plan's first site
            if (sector == ownHome && !hasPost && !plan.empty())
            {
                AiSite c = plan.front();
                c.type = capital;
                plan.insert(plan.begin(), c);
            }
        }
        // (round 654) a made earth's home too: its capital's plan moved onto another map, each piece fitted to the ground
        bool fitting = (moved || G.generated) && sector == ownHome;
        // (round 554, V034-PLAN.md 5.2) a base of several on the map: the plan moved to its spot, drawn together round
        // its middle, every piece fitted to the ground there (the fences' ends moved with it)
        if (spot && !plan.empty())
        {
            double mx = 0, my = 0;
            for (const AiSite& site : plan) { mx += site.x; my += site.y; }
            mx /= double(plan.size()); my /= double(plan.size());
            const double k = std::clamp(spot[2], 10, 100) / 100.0;
            auto to = [&](int& x, int& y) {
                x = std::max(1, spot[0] + int(std::lround((x - mx) * k)));
                y = std::max(1, spot[1] + int(std::lround((y - my) * k)));
            };
            for (AiSite& site : plan) { to(site.x, site.y); if (site.type >= 451 && site.type <= 456) to(site.x2, site.y2); }
            fitting = true;
        }
        int shifted = 0;     // (round 554) a moved base's pieces fitted, counted
        const size_t take = level >= 2 ? plan.size() : (plan.size() * size_t(std::max(0, level) + 1) + 2) / 3;
        int made = 0;
        for (size_t i = 0; i < plan.size() && i < take; i++)
        {
            const int type = SkirmishType(plan[i].type, generation);
            auto u = unitData.find(type);
            if (u == unitData.end() || u->second.category < 2) continue;
            AiSite at = plan[i];
            if (fitting && !(at.type >= 451 && at.type <= 456) && !FitSite(sector, at, type))
            {
                // the capital's HQ (the Martians' 830 is 512 world units across, drawn for the Grampians alone): on
                // ground too steep or marked no-build, the nearest place clear of water and impassable ground; then,
                // with none, the sector's own command post in its place (the home is the sector, the war's end its
                // battle, whichever building stands)
                if (at.type != capital || spot) continue;
                at = plan[i];
                if (!FitSite(sector, at, type, true))
                {
                    at = plan[i];
                    const int own = SkirmishType(post, generation);
                    auto pu = unitData.find(own);
                    if (pu == unitData.end() || !FitSite(sector, at, own))
                    {
                        SDL_Log("Skirmish: sector %d has no room for the home's HQ", sector);
                        continue;
                    }
                    SDL_Log("Skirmish: sector %d has no room for the capital's HQ: its command post (%d) stands for it", sector, own);
                    plan[i].type = post;
                    const size_t before = table.size();
                    if (AddObject(own, sector, players, 2) >= 0 && table.size() != before)
                    {
                        FinishConstruction(int(table.size()) - 1);
                        table.back().SetBattlePosition(float(at.x), float(at.y));
                        made++;
                    }
                    continue;
                }
            }
            if (fitting && at.type == capital)
                SDL_Log("Skirmish: sector %d is the %s' home, its capital's HQ (%d) at %d,%d", sector, f == 0 ? "Humans" : "Martians", type, at.x, at.y);
            if (fitting && spot && (at.x != plan[i].x || at.y != plan[i].y)) shifted++;
            else if (fitting && (at.x != plan[i].x || at.y != plan[i].y))
                SDL_Log("Skirmish: sector %d, type %d moved from %d,%d to %d,%d to fit the ground", sector, type, plan[i].x, plan[i].y, at.x, at.y);
            const size_t before = table.size();
            if (AddObject(type, sector, players, u->second.category == 3 ? 4 : 2) < 0 || table.size() == before) continue;
            const int ref = int(table.size()) - 1;
            FinishConstruction(ref);
            table[size_t(ref)].SetBattlePosition(float(at.x), float(at.y));
            if (at.type >= 451 && at.type <= 456)
            {
                const int line[4] = { at.x, at.y, at.x2, at.y2 };
                table[size_t(ref)].SetLinePoints(line);
            }
            made++;
        }
        if (spot) SDL_Log("Skirmish: sector %d, a base moved to %d,%d at %d%%: %d buildings, %d of them moved to fit the ground", sector, spot[0], spot[1], spot[2], made, shifted);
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
                                      const SkirmishForceChoices& choices, int roomCap)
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
        while (room < std::min(256, roomCap) && HasRoom(true, sector, room + 1, players)) room++;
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

    // (round 554, V034-PLAN.md 5.2, the owner: "the dual fortress version of skirmish ... two or more defending bases as
    // per players or bots up to 4 on battlemap") bases=2-4: every side a base and its army on one battle map. Side 0
    // the player's, the rest the computer's (each its own side on the battle map, sides=, teams= as before). The
    // bases stand apart: two at opposite corners, three round the map, four in its quarters, which corner each side's
    // drawn from the seed; each its faction's site plan for the sector moved there and drawn together to fit its part
    // of the map, every piece fitted to the ground. Each side's army is the attackers' budget (attack=), made on the
    // war map in the sector and deployed round its own base; the computer's sides share the sector's room for war
    // map objects (15 a side, the original's), each object standing for more units as the stacked forces do
    bool WarMap::MakeSkirmishBases(const skirmish::Settings& s)
    {
        const int sector = s.sector, n = std::clamp(s.bases, 2, 4);
        auto generationOf = [&](bool players) { return std::clamp(players ? s.generation[0] : s.generation[1], 1, 3); };
        const Landscape* land = sectorLand ? sectorLand(sector) : nullptr;
        // (round 554) the battle map's measure, as its deployment takes it (world units across, the rows' length down);
        // the world's width was read as 16.16 (always 0 then, and no ring of places ever inside it)
        const int wide = land ? int(land->WorldWidth()) : 0, high = land ? int((int64_t(land->Height()) * land->Cell()) >> 16) : 0;
        skirmishSides.clear();
        for (auto& h : skirmishHomes) h[0] = h[1] = 0;
        makingSkirmish = true;
        ClearSide(sector, true);
        ClearSide(sector, false);
        SkirmishResearch(s);
        // the spots: places on the map where a command post stands on its own ground (SiteRoom: land, not too
        // steep, clear), a grid of them a building or two apart kept off the edges; of those the two farthest apart,
        // then each next the one farthest from those taken, so the bases stand as far apart as the land lets them
        // (on a map with a coast they're along the land, not in the sea); which side has which spot the seed's
        std::vector<std::pair<int, int>> spots;
        {
            const int f0 = PlayersHuman() ? 0 : 1;
            const int hqType = SkirmishType(f0 == 0 ? deploy::HumanHq(sector) : deploy::MartianHq(sector), generationOf(true));
            std::vector<std::pair<int, int>> fits;
            const int step = 160, inset = 320;
            for (int y = inset; y < high - inset; y += step)
                for (int x = inset; x < wide - inset; x += step)
                {
                    AiSite site;
                    site.type = hqType; site.x = x; site.y = y;
                    if (SiteRoom(sector, site, hqType)) fits.push_back({ x, y });
                }
            auto d2 = [](std::pair<int, int> a, std::pair<int, int> b) { const int64_t dx = a.first - b.first, dy = a.second - b.second; return dx * dx + dy * dy; };
            if (fits.size() >= size_t(n))
            {
                size_t bi = 0, bj = 1;
                int64_t best = -1;
                for (size_t i = 0; i < fits.size(); i++)
                    for (size_t j = i + 1; j < fits.size(); j++)
                        if (const int64_t d = d2(fits[i], fits[j]); d > best) { best = d; bi = i; bj = j; }
                spots = { fits[bi], fits[bj] };
                while (int(spots.size()) < n)
                {
                    size_t pick = 0;
                    int64_t far = -1;
                    for (size_t i = 0; i < fits.size(); i++)
                    {
                        int64_t nearest = INT64_MAX;
                        for (const auto& t : spots) nearest = std::min(nearest, d2(fits[i], t));
                        if (nearest > far) { far = nearest; pick = i; }
                    }
                    spots.push_back(fits[pick]);
                }
            }
            else
            {
                // too little room found: the map's quarters (two across a diagonal, three round)
                static const double Quarters[3][4][2] = {
                    { { 0.25, 0.25 }, { 0.75, 0.75 } },
                    { { 0.25, 0.25 }, { 0.75, 0.30 }, { 0.45, 0.78 } },
                    { { 0.25, 0.25 }, { 0.75, 0.25 }, { 0.75, 0.75 }, { 0.25, 0.75 } } };
                for (int i = 0; i < n; i++) spots.push_back({ std::max(64, int(Quarters[n - 2][i][0] * wide)), std::max(64, int(Quarters[n - 2][i][1] * high)) });
            }
            SDL_Log("Skirmish: %zu places a command post fits on the map (%d x %d); the bases' spots taken from %s", fits.size(), wide, high,
                    fits.size() >= size_t(n) ? "them" : "the quarters");
        }
        // how far apart the nearest two are: each plan drawn together to under half of it
        int64_t apart = INT64_MAX;
        for (size_t i = 0; i < spots.size(); i++)
            for (size_t j = i + 1; j < spots.size(); j++)
            {
                const double dx = spots[i].first - spots[j].first, dy = spots[i].second - spots[j].second;
                apart = std::min(apart, int64_t(std::sqrt(dx * dx + dy * dy)));
            }
        // a faction's plan's reach from its middle (the farthest site)
        auto reach = [&](bool players) {
            const int f = (players ? PlayersHuman() : OtherIsHuman()) ? 0 : 1;
            auto it = factionSites[f].find(sector);
            if (it == factionSites[f].end() || it->second.empty()) return 1.0;
            double mx = 0, my = 0, r = 1;
            int k = 0;
            for (const AiSite& site : it->second) if (site.x && site.y) { mx += site.x; my += site.y; k++; }
            if (!k) return 1.0;
            mx /= k; my /= k;
            for (const AiSite& site : it->second) if (site.x && site.y) r = std::max(r, std::hypot(site.x - mx, site.y - my));
            return r;
        };
        const int turn = skirmish::Stream(s.seed, "bases").Below(n);
        const double budget = Budgets[std::clamp(s.size, 0, 2)];
        SkirmishForceChoices own{ skirmish::UnitChoices(s.defendUnits), s.builders }, others{ skirmish::UnitChoices(s.attackUnits), s.builders };
        // the room the computer's sides share, dealt out among them
        int computerRoom = 0;
        while (computerRoom < 256 && HasRoom(true, sector, computerRoom + 1, false)) computerRoom++;
        int made = 0, armies = 0;
        for (int side = 0; side < n; side++)
        {
            const bool players = side == 0;
            const auto& at = spots[size_t((side + turn) % n)];
            int spot[3] = { at.first, at.second, 100 };
            spot[2] = int(std::clamp(100.0 * 0.45 * double(apart) / reach(players), 30.0, 100.0));
            const size_t before = table.size();
            const int buildings = land ? SkirmishBase(sector, players, s.base, generationOf(players), spot) : 0;
            const std::string stream = "side-" + std::to_string(side);
            const int cap = players ? 256 : std::max(1, computerRoom / (n - 1));
            const int units = SkirmishForcesStacked(s.seed, stream.c_str(), sector, players, budget * s.attack / 100.0, 0, generationOf(players), s.perObject,
                                                    StackMost(s.attack), players ? own : others, cap);
            for (size_t r = before; r < table.size(); r++) skirmishSides[int(r)] = side;
            // its home: the base's first building's place (its HQ), else the spot
            skirmishHomes[side][0] = spot[0];
            skirmishHomes[side][1] = spot[1];
            for (size_t r = before; r < table.size(); r++)
                if (auto pos = table[r].BattlePositions(); !pos.empty() && pos[0].first + pos[0].second != 0.0f)
                {
                    skirmishHomes[side][0] = int(pos[0].first);
                    skirmishHomes[side][1] = int(pos[0].second);
                    break;
                }
            SDL_Log("Skirmish: base %d, side %d (%s): %d buildings round %d,%d, %d war map objects in its army", side + 1, side,
                    players ? "the player's" : "the computer's", buildings, skirmishHomes[side][0], skirmishHomes[side][1], units);
            made += buildings;
            if (units > 0) armies++;
        }
        makingSkirmish = false;
        RecomputeOwner(sector);
        SetHour(s.hour);
        RefreshSector(sector);
        pendingBattle = sector;
        battleSector = sector;
        SDL_Log("Skirmish: sector %d, %d bases (the map %d x %d), %d buildings, %d sides with an army", sector, n, wide, high, made, armies);
        return armies >= 2;
    }

    std::map<int, int> WarMap::SkirmishSidesAsSaved() const
    {
        struct Kept { int sector, list, ref; };
        std::vector<Kept> kept;
        for (size_t i = 0; i < table.size(); i++)
        {
            const int sector = table[i].Sector();
            if (sector < 1 || sector > warmap::Count() || std::find(destroyed.begin(), destroyed.end(), int(i)) != destroyed.end()) continue;
            kept.push_back({ sector, int(table[i].list), int(i) });
        }
        std::stable_sort(kept.begin(), kept.end(), [](const Kept& a, const Kept& b) { return a.sector != b.sector ? a.sector < b.sector : a.list < b.list; });
        std::map<int, int> out;
        for (size_t n = 0; n < kept.size(); n++)
            if (auto it = skirmishSides.find(kept[n].ref); it != skirmishSides.end()) out[int(n)] = it->second;
        return out;
    }

    bool WarMap::MakeSkirmishBattle(const skirmish::Settings& s)
    {
        if (s.sector < 1 || s.sector > warmap::Count()) return false;
        skirmishSides.clear();
        for (auto& h : skirmishHomes) h[0] = h[1] = 0;
        if (s.bases >= 2) return MakeSkirmishBases(s);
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
        // (round 580, V034-PLAN.md 5.10) the draws leave boats out (they need a coast), so the Humans' one carrier, the
        // Ironclad, never came into a skirmish battle: one named in attackunits= comes in when carry= gives boats a load
        // and the sector isn't landlocked, past the land force (a line that names none makes the forces as before)
        if (s.carryBoats > 0 && !warmap::Landlocked(sector))
        {
            const int f = (!defenders ? PlayersHuman() : OtherIsHuman()) ? 0 : 1;
            const auto named = skirmish::UnitChoices(s.attackUnits);
            for (const auto& [base, count] : named)
            {
                auto u = unitData.find(base);
                if (u == unitData.end() || u->second.moveClass != 3 || u->second.faction != f || u->second.category != 1) continue;
                const int type = SkirmishType(base, generationOf(!defenders));
                for (int i = 0; i < count; i++)
                {
                    if (!HasRoom(false, sector, 1, !defenders)) break;
                    const int k = AddObject(type, sector, !defenders, 0, s.perObject);
                    if (k < 0) break;
                    counters[size_t(k)].previous = s.from;
                }
            }
        }
        makingSkirmish = false;
        // (round 574, V034-PLAN.md 5.10, carry=) the attackers came in as one carried group: their carriers carrying,
        // their land units riding, on one route of their own, so the battle seats them as a war map arrival's are
        if (s.carryFliers || s.carryBoats)
        {
            const int route = ++nextRoute;
            int riders = 0, carriers = 0;
            for (Counter& k : counters)
            {
                if (k.kind != 0 || k.sector != sector || k.players == defenders) continue;
                auto u = unitData.find(k.type);
                const int mc = u == unitData.end() ? 0 : u->second.moveClass;
                k.route = route;
                (mc > 2 ? k.cameCarrying : k.cameCarried) = true;
                (mc > 2 ? carriers : riders)++;
            }
            SDL_Log("Skirmish: carry=%d:%d, the attackers' %d land and %d carrier counter(s) come in together", s.carryFliers, s.carryBoats, riders, carriers);
        }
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
    // (round 510) the leans and owners from warmap::SkirmishOwners, which the menus' previews show too
    bool WarMap::MakeSkirmishCampaign(const skirmish::Settings& s)
    {
        const int home = PlayerHome(), away = OtherHome();
        const warmap::SkirmishStart start = warmap::SkirmishOwners(warmap::Geo(), s, home, away);
        {
            // (round 441) the homes' neighbours in the log: a home none reaches can't start a war
            auto count = [](int from) { int n = 0; for (const int* p = warmap::Neighbours(from); *p >= 0; p++) n++; return n; };
            SDL_Log("Skirmish campaign: homes %d (%d neighbours) and %d (%d neighbours), %d apart", home, count(home), away, count(away), start.apart);
        }
        const double budget = Budgets[std::clamp(s.size, 0, 2)];
        SkirmishResearch(s);
        makingSkirmish = true;
        int held[3] = { 0, 0, 0 };
        for (int sector = 1; sector <= warmap::Count(); sector++)
        {
            ClearSide(sector, true);
            ClearSide(sector, false);
            const double v = start.lean[size_t(sector)];
            if (start.owner[size_t(sector)] == 2) { held[2]++; RecomputeOwner(sector); continue; }
            // (round 509) a sector held though it leans little (neutral=0) still has the smallest garrison a lean of 0.15 would
            const double firm = std::max(std::fabs(v), s.neutral >= 0 ? 0.16 : 0.0);
            const bool players = v > 0;
            const int g = std::clamp(s.generation[players ? 0 : 1], 1, 3);
            const bool capital = sector == home || sector == away;
            // (round 569, V034-PLAN.md 5.7) a home's own strength (homestrength=, the Humans' first): its forces scaled,
            // its base smaller under 60% and 35%
            const bool humans = players == PlayersHuman();
            const double strength = capital ? std::clamp(s.homeStrength[humans ? 0 : 1], 25, 300) / 100.0 : 1.0;
            const int level = capital ? (strength >= 0.6 ? 2 : strength >= 0.35 ? 1 : 0) : firm > 0.75 ? 2 : firm > 0.45 ? 1 : 0;
            SkirmishBase(sector, players, level, g);
            const std::string name = "garrison-" + std::to_string(sector);
            SkirmishForces(s.seed, name.c_str(), sector, players, budget * (capital ? strength : firm), 0, g, s.perObject);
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
        // (round 511) the view on the player's home wherever it is: a made earth's, or the original's moved (homes=)
        if (warmap::Geo().generated || home != (PlayersHuman() ? 30 : 3))
        {
            // (the start file's selected sector, London or the Grampians, would take a loaded game's view back there)
            SelectSector(home);
            CentreOnSector(home);
        }
        SDL_Log("Skirmish campaign: %d sectors the player's, %d the other side's, %d no one's", held[0], held[1], held[2]);
        return held[0] > 0 && held[1] > 0;
    }
}
