// The players' orders on the war map as commands (docs/NETWORK.md Phase 1, update 280), as the battle map's
// (battlemap/Orders.cpp): a send, a retreat, the Build List, suspending and resuming, and the clock (time on and
// off, the speed, an hour on). Each is issued where the click is and carried out here at the start of an update.
#include "warmap/WarMap.h"

#include <algorithm>
#include <cstring>

#include <SDL3/SDL_log.h>

namespace wow
{
    void WarMap::Issue(game::Command c)
    {
        c.player = uint8_t(localPlayer);
        issued.push_back(std::move(c));
    }

    bool WarMap::AnySetOff(const std::vector<std::array<int, 2>>& sent) const
    {
        for (const auto& [ref, from] : sent)
        {
            const int at = CounterOf(ref);
            if (at < 0 || size_t(at) >= counters.size()) return true;
            const Counter& k = counters[size_t(at)];
            if (k.Travelling() ? k.hoursOn > 0 : k.sector != from) return true;
        }
        return false;
    }

    int WarMap::BuildAction(int action, int ref, int value, bool fromBattle)
    {
        switch (action)
        {
        case 1: AddType(ref, value); break;
        case 2: OrderFromMap(ref, value); break;   // (update 294: OrderConstruction, or placed on a preset site)
        // (update 310, the review: a match's machines diverged here when only one had the battle's window open)
        case 3: { const int gone = SlotClicked(ref, value, fromBattle); return fromBattle ? gone : -1; }
        case 4: PromoteEntry(ref, value); break;
        case 5: RequestPod(ref, value); break;     // (round 476) a pod requested, value its sector (0 drawn)
        default: break;
        }
        return -1;
    }

    void WarMap::Apply(const game::Command& c)
    {
        const int a = c.args[0], b = c.args[1];
        applyingPlayer = c.player;
        // a counter the player gave the order for is theirs (0 the host's side, the single player's `players`)
        auto counterOf = [&](int k) {
            return k >= 0 && size_t(k) < counters.size() && (counters[size_t(k)].players ? 0 : 1) == c.player;
        };
        switch (c.code)
        {
        case game::MapTime: ApplyTime(c.player, a != 0); break;
        case game::MapSpeed:
            SetSpeed(a);
            if (warmap::Speeds[speed] == 0.0f) ApplyTime(c.player, false);
            else if (b) ApplyTime(c.player, true);
            if (c.player == localPlayer) requestedSpeed = speed;
            break;
        case game::MapAdvance:
            // 0x427987: time off, then the hour (+0x30) and the calendar's tick at once
            if (!SpeedChangeAllowed()) break;
            ApplyTime(c.player, false);
            forcedHours++;
            ClockTick();
            if (hoursPassed > 0) Hourly(hoursPassed);
            hoursPassed = 0;
            break;
        case game::MapSend:
        {
            // each route (0x424160) its counters, each an entry of it, then the routes made to arrive together
            size_t at = 0;
            bool sent = false;
            for (int r = 0; r < a && at < c.ids.size(); r++)
            {
                const size_t n = size_t(std::max(0, c.ids[at++]));
                if (at + n >= c.ids.size()) break;
                std::vector<int> group(c.ids.begin() + std::ptrdiff_t(at), c.ids.begin() + std::ptrdiff_t(at + n));
                at += n;
                const size_t m = size_t(std::max(0, c.ids[at++]));
                if (at + m > c.ids.size()) break;
                std::vector<int> path(c.ids.begin() + std::ptrdiff_t(at), c.ids.begin() + std::ptrdiff_t(at + m));
                at += m;
                if (path.size() < 2) continue;
                const int route = ++nextRoute;
                for (size_t k = 0; k < group.size(); k++)
                    if (counterOf(group[k])) { StartRoute(group[k], path, int(k), route); sent = true; }
                // (round 564, V034-PLAN.md 5.10) carried land units ride their carriers' way: a boat's sea curve
                if (GroupCarried(group))
                {
                    bool naval = false;
                    for (int g : group) if (g >= 0 && size_t(g) < counters.size()) naval = naval || counters[size_t(g)].naval;
                    for (int g : group)
                        if (g >= 0 && size_t(g) < counters.size() && CarrierCounter(g) && counters[size_t(g)].Travelling())
                            counters[size_t(g)].carrying = true;    // (round 573; round 575: by the carrier table)
                    for (int g : group)
                        if (g >= 0 && size_t(g) < counters.size() && counters[size_t(g)].moveClass <= 2 && !CarrierCounter(g) && counters[size_t(g)].Travelling())
                        {
                            Counter& k = counters[size_t(g)];
                            k.carried = true;
                            if (k.naval != naval) { k.naval = naval; k.arrow = RouteCurve(path, naval); }
                        }
                    SDL_Log("War map: %d counter(s) carried to sector %d", int(group.size()), path.back());
                }
            }
            if (sent) ArriveTogether();
            break;
        }
        case game::MapRetreat: if (counterOf(a)) Retreat(a); break;
        case game::MapBusy: SetBusy(a, b != 0); break;
        case game::MapPlaces:
            // (update 303) the places a player's look at a sector left their vehicles in, for both machines at once
            for (size_t k = 0; k + 3 < c.ids.size(); k += 4)
            {
                const int ref = c.ids[k], slot = c.ids[k + 1];
                if (ref < 0 || size_t(ref) >= table.size()) continue;
                const int at = CounterOf(ref);
                if (at < 0 || !counterOf(at)) continue;      // (the giver's own)
                float x, y;
                std::memcpy(&x, &c.ids[k + 2], 4);
                std::memcpy(&y, &c.ids[k + 3], 4);
                if (slot < 0) SetUnitGoal(ref, -1 - slot, x, y);     // (round 628) its route's end, after its place
                else SetUnitPlace(ref, slot, x, y);
            }
            break;
        case game::MapBuild: BuildAction(a, b, c.args[2], false); break;
        // (update 283) the building orders from a paused match's look at a sector's battle map
        case game::BattlePlace:
            if (auto g = PlaceConstruction(a, b, c.args[2], c.args[3], c.args[4], c.args[5]); g && c.player == localPlayer) visitPlaced.push_back(*g);
            break;
        case game::BattleBuild:
            // (update 307) a look at a sector's Build List: a cancelled construction is taken out of the sector on
            // both machines (it went on counting, and only on the other player's, where no battle window is open),
            // and off the battle map of the player looking
            if (a == 3)
            {
                if (const int gone = SlotClicked(b, c.args[2], false); gone >= 0 && c.player == localPlayer) visitKilled.push_back(gone);
                break;
            }
            BuildAction(a, b, c.args[2], false);
            break;
        case game::BattleSuspend: ToggleSuspend(a); break;
        case game::MapBattle:
            // (update 282) the battle box answered by either player: the battle waiting, or the box's sector
            if (ending) break;      // (round 654: none once the war is over)
            if (!pendingBattle) pendingBattle = a;
            if (!pendingBattle) break;
            battleSector = pendingBattle;
            infoBox.reset();
            sent = ::wow::Command{ BattleCommand, 0x8019 };
            break;
        case game::MapResearch:
            if (auto& r = research[c.player == 1 ? 1 : 0])
            {
                const bool ok = r->Choose(a);
                SDL_Log("Research: player %d picks item %d%s", int(c.player), a, ok ? "" : " (not available)");
            }
            break;
        default: break;
        }
    }
}
