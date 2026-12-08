// The players' orders as commands (docs/NETWORK.md Phase 1, update 280): what a click or key orders is issued as a
// game::Command naming the groups it's for, and carried out here at the start of an update, the same on every
// machine. The order functions it calls are the original's (the selection's 0x4812B0 cases, each in its file); the
// command's groups stand in for the selection while they run, the player's own selection kept.
#include "battlemap/BattleMap.h"

#include <algorithm>

namespace wow
{
    void BattleMap::Issue(game::Command c)
    {
        // (the local player; a network game's lockstep marks the side; update 310, the review: in the editor, the side
        // H switched to, whose orders were dropped as the other's)
        c.player = !lockstep && viewOther ? 1 : 0;
        issued.push_back(std::move(c));
    }

    std::vector<int32_t> BattleMap::SelectedGroups() const
    {
        // (update 300) a network match's orders name the units; (update 310, the review) so do a recorded or replayed
        // battle's, whose groups made by a selection would otherwise be missing from the record
        if (NamesUnits())
        {
            if (!pendingGroup.empty())
            {
                std::vector<int32_t> out = { UnitIdsMark };
                out.insert(out.end(), pendingGroup.begin(), pendingGroup.end());
                return out;
            }
            std::vector<int32_t> out = { UnitIdsMark };
            for (const Unit& u : units)
                if (Mine(u) && u.group >= 0 && size_t(u.group) < selected.size() && selected[size_t(u.group)]) out.push_back(u.id);
            return out;
        }
        std::vector<int32_t> out;
        for (size_t g = 0; g < selected.size(); g++)
            if (selected[g]) out.push_back(int32_t(g));
        return out;
    }

    void BattleMap::Apply(const game::Command& c)
    {
        // the side that gave it: 0 the host's (the single player's, whose units are `players`), 1 the other
        auto ofPlayer = [&](bool players) { return (players ? 0 : 1) == c.player; };
        orderSide = c.player == 0;
        std::vector<bool> own = std::move(selected);
        selected.assign(own.size(), false);
        if (!c.ids.empty() && c.ids[0] == UnitIdsMark)
        {
            // (update 300) the units named: the groups they're in now, the giver's own
            for (size_t k = 1; k < c.ids.size(); k++)
                for (const Unit& u : units)
                    if (u.id == c.ids[k] && ofPlayer(u.players) && u.group >= 0 && size_t(u.group) < selected.size()) selected[size_t(u.group)] = true;
        }
        else
            for (int32_t g : c.ids)
                if (g >= 0 && size_t(g) < selected.size() && size_t(g) < groupPlayers.size() && ofPlayer(groupPlayers[size_t(g)]))
                    selected[size_t(g)] = true;
        int localGroup = -1;    // (a BattleGroup of this machine's player: their selection becomes it)
        const int a = c.args[0], b = c.args[1];
        switch (c.code)
        {
        case game::BattleMove: OrderMove(a, b); break;
        case game::BattleForceFire: ForceFire(a, b); break;
        case game::BattleAttack: AttackObject(a); break;
        case game::BattleHalt: Halt(); break;
        case game::BattleTakeSide:
            // (round 572, the owner: "press a key and take control of a demo idle game then swap to the side you want")
            // the computer kept on the side not taken, its plans begun again from what is on the field; the view the
            // taken side's (as Side swap's H)
            if (!setup.network && !setup.hotseat)
            {
                setup.aiSides = a ? 1 : 2;
                AiStart();
                viewOther = a != 0;
                std::fill(own.begin(), own.end(), false);
                popup.clear();
                tool.reset();
            }
            break;
        case game::BattleUnload:
            // (round 573, V034-PLAN.md 5.10) each carrier named sets its riders down round it, where it can
        {
            std::vector<int> carriers;
            for (const Unit& u : units)
                if (u.riders > 0 && ofPlayer(u.players) && u.group >= 0 && size_t(u.group) < selected.size() && selected[size_t(u.group)])
                    carriers.push_back(u.id);
            for (int id : carriers) Unload(id);
            break;
        }
        case game::BattleStance:
            if (a >= 0 && a <= 3)
                for (size_t g = 0; g < selected.size() && g < groupStance.size(); g++)
                    if (selected[g]) SetStance(int(g), a);
            break;
        case game::BattleRetreat:
            for (size_t g = 0; g < selected.size(); g++)
                if (selected[g]) Retreat(int(g));
            break;
        case game::BattleAbandon:
            // each member gets 0x8067, which sends itself 0x80A0 at once (0x489FA0)
            for (size_t i = 0; i < units.size();)
                if (units[i].group >= 0 && size_t(units[i].group) < selected.size() && ofPlayer(units[i].players) && selected[size_t(units[i].group)]) Die(i);
                else i++;
            break;
        case game::BattleGroupMode:
            for (size_t g = 0; g < selected.size(); g++)
                if (selected[g]) GroupOrder(int(g), a);
            break;
        case game::BattleToMarker:
            if (a >= 0)
                for (size_t g = 0; g < selected.size(); g++)
                    if (selected[g]) RetreatToMarker(int(g), size_t(a));
            break;
        case game::BattlePlaceScenery:      // (round 583)
            if (setup.visit) { forwarded.push_back(c); break; }
            PlaceBuiltScenery(b, c.args[2], c.args[3]);
            break;
        case game::BattlePlace:
            if (setup.visit) { forwarded.push_back(c); break; }
            if (setup.build)
            {
                // (round 570) a larger made map's place given to the war map on its scale, and the building it makes
                // taken out to this map's
                const int x0 = Scaled() ? BackX(c.args[2]) : c.args[2], y0 = Scaled() ? BackY(c.args[3]) : c.args[3];
                const int x1 = Scaled() ? BackX(c.args[4]) : c.args[4], y1 = Scaled() ? BackY(c.args[5]) : c.args[5];
                if (auto g = setup.build->PlaceConstruction(a, b, x0, y0, x1, y1))
                {
                    if (Scaled())
                    {
                        for (auto& [x, y] : g->places) if (x != 0.0f || y != 0.0f) { x = float(x * setup.scaleX); y = float(y * setup.scaleY); }
                        if (g->hasLine) { g->line[0] = OutX(g->line[0]); g->line[1] = OutY(g->line[1]); g->line[2] = OutX(g->line[2]); g->line[3] = OutY(g->line[3]); }
                        if (g->startX || g->startY) { g->startX = OutX(g->startX); g->startY = OutY(g->startY); }
                    }
                    AddGroup(*g);
                }
            }
            break;
        case game::BattleKill: KillGroupOf(a); break;
        case game::BattleGroup:
        {
            std::vector<size_t> members;
            for (int32_t id : c.ids)
                for (size_t i = 0; i < units.size(); i++)
                    if (units[i].id == id && ofPlayer(units[i].players) && units[i].health > 0) { members.push_back(i); break; }
            if (members.empty()) break;
            const int first = units[members[0]].group;
            const bool same = std::all_of(members.begin(), members.end(), [&](size_t i) { return units[i].group == first; }) &&
                              GroupCount(first) == int(members.size());
            const int g = same ? first : Regroup(members);
            if (Mine(units[members[0]])) localGroup = g;
            break;
        }
        case game::BattleBuild:
            // the Build List's action on the war map (BuildHost::BuildAction); a cancelled construction dies here
            if (setup.visit) { forwarded.push_back(c); break; }
            if (setup.build)
            {
                if (const int kill = setup.build->BuildAction(a, b, c.args[2], true); kill >= 0) KillGroupOf(kill);
                if (setup.editor) EditorPlaceMade(b);
            }
            break;
        // (update 282) a network match's Return to Warmap and Auto Resolve, agreed: the battle map is left on this
        // tick on both machines (param 1: carried out, not asked)
        case game::BattleSuspend:
            if (setup.visit) { forwarded.push_back(c); break; }
            if (setup.build) setup.build->ToggleSuspend(a);
            break;
        case game::BattleReturn: sent = ::wow::Command{ ReturnCommand, 1 }; break;
        case game::BattleResolve: sent = ::wow::Command{ ResolveCommand, 1 }; break;
        default: break;
        }
        // (a placement adds a group: the player's selection grows with it, the new group not selected)
        own.resize(selected.size(), false);
        if (localGroup >= 0)
        {
            std::fill(own.begin(), own.end(), false);
            own[size_t(localGroup)] = true;
            pendingGroup.clear();
        }
        selected = std::move(own);
        orderSide = true;
    }
}
