// (round 510, V034-PLAN.md 2.12) a random campaign's start from its earth: WarMap::MakeSkirmishCampaign's leans and owners,
// here on their own so the menus' previews and the tests work them out the same way
#include "warmap/SkirmishStart.h"

#include <algorithm>
#include <cmath>
#include <deque>
#include <string>
#include <vector>

namespace wow
{
    warmap::SkirmishStart warmap::SkirmishOwners(const Geography& g, const skirmish::Settings& s, int home, int away)
    {
        auto distances = [&](int from) {
            std::array<int, SectorCapacity + 1> d;
            d.fill(99);
            std::deque<int> q{ from };
            if (from >= 0 && from <= SectorCapacity) d[size_t(from)] = 0;
            while (!q.empty())
            {
                const int a = q.front(); q.pop_front();
                if (a < 1 || a > g.count) continue;
                for (const int* n = g.neighbours[size_t(a)].data(); *n >= 0; n++)
                    if (*n >= 1 && *n <= g.count && d[size_t(*n)] > d[size_t(a)] + 1) { d[size_t(*n)] = d[size_t(a)] + 1; q.push_back(*n); }
            }
            return d;
        };
        const auto dHome = distances(home), dAway = distances(away);
        skirmish::Stream stir(s.seed, "balance-sectors");
        SkirmishStart out;
        out.apart = away >= 0 && away <= SectorCapacity ? dHome[size_t(away)] : 99;
        // (round 509, V034-PLAN.md 2.13) each sector's lean first, drawn in the same order as before (so a line
        // without neutral= makes the same war map), then which are no one's: under 0.15 either way as before, or with
        // neutral= that share of the sectors that aren't a home, those leaning least (the front) first
        std::array<bool, SectorCapacity + 1> noOne{};
        for (int sector = 1; sector <= g.count; sector++)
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
            out.lean[size_t(sector)] = v;
            noOne[size_t(sector)] = s.neutral < 0 && std::fabs(v) <= 0.15;
        }
        if (s.neutral >= 0)
        {
            std::vector<int> others;
            for (int sector = 1; sector <= g.count; sector++) if (sector != home && sector != away) others.push_back(sector);
            std::stable_sort(others.begin(), others.end(), [&](int x, int y) { return std::fabs(out.lean[size_t(x)]) < std::fabs(out.lean[size_t(y)]); });
            const size_t count = std::min(others.size(), (others.size() * size_t(s.neutral) + 50) / 100);
            for (size_t i = 0; i < count; i++) noOne[size_t(others[i])] = true;
        }
        // (round 563) the sectors leaned by hand (leans=, the Humans' way positive): over the draw and neutral=, the
        // homes left as they are
        for (const auto& [sector, percent] : skirmish::ParseLeans(s.leans))
        {
            if (sector < 1 || sector > g.count || sector == home || sector == away) continue;
            const double v = percent / 100.0 * (s.faction == 1 ? -1.0 : 1.0);
            out.lean[size_t(sector)] = v;
            noOne[size_t(sector)] = std::fabs(v) <= 0.15;
        }
        for (int sector = 1; sector <= g.count; sector++)
        {
            const int o = noOne[size_t(sector)] ? 2 : out.lean[size_t(sector)] > 0 ? 0 : 1;
            out.owner[size_t(sector)] = int8_t(o);
            out.held[o]++;
        }
        return out;
    }


    std::shared_ptr<warmap::Geography> warmap::OriginalWithHomes(int human, int martian)
    {
        if (human < 1 || human > SectorCount || martian < 1 || martian > SectorCount || human == martian) return nullptr;
        if (human == 30 && martian == 3) return nullptr;
        auto g = std::make_shared<Geography>(OriginalGeography());
        g->humanHome = human;
        g->martianHome = martian;
        g->line = "homes=" + std::to_string(human) + ":" + std::to_string(martian);
        // the pods' sectors: nearest the Martians' home first (by steps, then the sector's number), never a home
        std::array<int, SectorCapacity + 1> d;
        d.fill(99);
        d[size_t(martian)] = 0;
        std::deque<int> q{ martian };
        while (!q.empty())
        {
            const int a = q.front(); q.pop_front();
            for (const int* n = g->neighbours[size_t(a)].data(); *n >= 0; n++)
                if (*n >= 1 && *n <= g->count && d[size_t(*n)] > d[size_t(a)] + 1) { d[size_t(*n)] = d[size_t(a)] + 1; q.push_back(*n); }
        }
        std::vector<int> closest;
        for (int s = 1; s <= g->count; s++) if (s != martian && s != human) closest.push_back(s);
        std::stable_sort(closest.begin(), closest.end(), [&](int a, int b) { return d[size_t(a)] < d[size_t(b)]; });
        for (size_t i = 0; i < 8 && !closest.empty(); i++) g->podSectors[i] = closest[i % std::min<size_t>(closest.size(), 8)];
        return g;
    }
}
