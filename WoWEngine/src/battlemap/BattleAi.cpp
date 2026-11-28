// The battle AI (the computer player's battle part, 0x445010-0x445E30) and the groups' periodic stance work
// (0x483B70). See docs/BATTLEMAP.md "The battle AI".
#include "battlemap/BattleMap.h"
#include "core/Random.h"
#include <algorithm>
#include <cmath>

namespace wow
{
    namespace
    {
        int Octagonal(int x0, int y0, int x1, int y1)
        {
            const int a = std::abs(x1 - x0), b = std::abs(y1 - y0);
            return b - (std::min(a, b) >> 1) + a;
        }
    }

    // 0x80B1 to the AI player (0x445D60), one of its units having seen an unarmed object of the other side
    // (0x49668B): the object's war map object (+0x48) becomes a threat, active, unless there are 16 already or
    // it is one. Nothing is planned there and then; the planner takes it up when it next runs.
    void BattleMap::AiThreatSeen(int group)
    {
        if (!aiOn || group < 0 || size_t(group) >= setup.groups.size() || aiThreats.size() >= 16) return;
        for (const AiThreat& t : aiThreats)
            if (t.group == group) return;
        aiThreats.push_back({ group, true });
    }

    // 0x441E70: an object's strength, its battle units (0x4216D0) times its type's weight (word_518B10)
    int BattleMap::AiValue(int group) const
    {
        int n = 0;
        for (const Unit& u : units) if (u.group == group) n++;
        return n * setup.groups[size_t(group)].aiWeight;
    }

    // 0x8075 to the AI player (0x445210): the counts and lists cleared; +0x450 whether it holds the sector (0x43CA30
    // against its side). Holding it, its own constructions and then its own resources in the sector (0x446370(2,0)
    // and (3,0): the sector's +0x58 and +0x60, lists 3 and 5) become threats, active, up to 16: what it defends.
    // Then each of its own units (list 1) goes in (0x445500, AiRegister): one with no battle units is passed over.
    // (Before update 102 the engine took lists 2 and 3, the player's constructions and its own, and no stance 2.)
    void BattleMap::AiStart()
    {
        aiThreats.clear();
        aiOwn.clear();
        aiTasks.clear();
        // 0x439DF4-0x439E8D: 0x8075 goes only when both sides have something: each side's vehicles in its unit list
        // (0x422860, category 1) and buildings in its construction list (0x4228B0, category 2 or 3), by war map object
        {
            int side[2] = {};
            for (const BattleGroup& g : setup.groups)
            {
                auto t = setup.units->find(g.type);
                const int category = t == setup.units->end() ? -1 : t->second.category;
                if ((g.list <= 1 && category == 1) || ((g.list == 2 || g.list == 3) && (category == 2 || category == 3)))
                    side[g.Players() ? 0 : 1]++;
            }
            aiOn = side[0] != 0 && side[1] != 0;
        }
        if (!aiOn) return;
        const int aiFaction = setup.human ? 1 : 0;
        aiHolder = setup.ownerFaction == aiFaction;
        if (aiHolder)
            for (int list : { 3, 5 })   // its own constructions, then its own resources (0x446370(2,0) / (3,0))
                for (size_t g = 0; g < setup.groups.size() && aiThreats.size() < 16; g++)
                    if (setup.groups[g].list == list) aiThreats.push_back({ int(g), true });
        for (size_t g = 0; g < setup.groups.size(); g++)
        {
            if (setup.groups[g].list != 1) continue;
            if (AiValue(int(g)) == 0 && std::none_of(units.begin(), units.end(), [&](const Unit& u) { return u.group == int(g); })) continue;
            AiRegister(int(g));
        }
    }

    // 0x445500, an own object put in the AI's list: one of AI class 2 is set to stance 0 (Avoid, 0x80B2) and left
    // out; the rest are told 0x80B2 with 2 (Attack, 0x4455B5) and added
    void BattleMap::AiRegister(int g)
    {
        if (setup.groups[size_t(g)].aiClass == 2) { SetStance(g, 0); return; }
        SetStance(g, 2);
        if (std::find(aiOwn.begin(), aiOwn.end(), g) == aiOwn.end()) aiOwn.push_back(g);
    }

    // 0x4455D0, each update: +0x45C counts up; with no tasks the planner runs (0x4456B0); otherwise the cursor
    // (+0x470) moves on, round the 32 slots, to the next task (the tasks act when they're made, 0x445010)
    void BattleMap::AiUpdate()
    {
        if (!aiOn || setup.network) return;     // (a network match: both sides are players, update 281)
        if (aiTasks.empty()) AiPlan();
    }

    // 0x445010, a task made: its group the own object's first battle unit's (0x47D600 -> 0x47EB00). With no threat,
    // the group's stance is Roam and Attack (0x80B2 with 3). A threat of the AI's own side (0x4406E0): the group goes
    // to its first battle unit's point (0x482510). Another side's: the group is told 0x80C0 with its first battle unit
    // (0x4807F0's case: 0x80B9 to the members, then 0x482880, the target).
    void BattleMap::AiRunTask(const AiTask& t)
    {
        const int g = t.own;
        if (g < 0) return;
        if (t.threat < 0) { SetStance(g, 3); return; }
        const Unit* target = nullptr;
        for (const Unit& u : units) if (u.group == t.threat) { target = &u; break; }
        if (!target) return;
        if (target->players == setup.groups[size_t(g)].Players())
        {
            std::vector<size_t> members;
            for (size_t i = 0; i < units.size(); i++)
                if (units[i].group == g && units[i].vehicle) members.push_back(i);
            OrderGroupMove(g, members, int(target->x), int(target->y));
            return;
        }
        GroupTarget& gt = groupTargets[size_t(g)];
        gt = GroupTarget{};
        gt.target = target->id;     // (the group's mode as it is: 0x482880 leaves it)
    }

    // 0x4456B0, with its own list not empty:
    //  - holding the sector (+0x450): the first active threat that's the battle's key building (the Martian base 0x33E
    //    in sector 3, else 0x78; Parliament 0x116 in London, else the Command Post 0x3A) is taken (its flag cleared), and its
    //    strongest own object (0x441E70) put on it (taken from the list, 0x445E30); with none to send, the threat's
    //    flag is set again;
    //  - r, its own count over the threats' (+0x474; 1.0 with none): over 5.0, a third of its own go to the next
    //    active threat and a quarter roam; over 3.0, two thirds go and a third roam; over 0.0, none go and all roam;
    //  - the next active threat (its flag cleared) gets that many, each the first in its list, while there are
    //    slots (32); then that many more from the list's front each get a task with no threat (Roam and Attack).
    // *Provisional*: the strongest is taken as the first of the greatest.
    void BattleMap::AiPlan()
    {
        if (aiOwn.empty()) return;
        auto addTask = [&](int threat, int own) {
            if (aiTasks.size() >= 32) return;
            AiTask t{ threat, own };
            aiTasks.push_back(t);
            AiRunTask(t);
        };
        auto takeOwn = [&](int g) { aiOwn.erase(std::remove(aiOwn.begin(), aiOwn.end(), g), aiOwn.end()); };
        if (aiHolder)
        {
            int key = -1;
            for (size_t i = 0; i < aiThreats.size(); i++)
            {
                if (!aiThreats[i].active) continue;
                const int type = setup.groups[size_t(aiThreats[i].group)].type;
                if (type == (setup.sector == 3 ? 0x33E : 0x78) || type == (setup.sector == 30 ? 0x116 : 0x3A)) { key = int(i); break; }
            }
            if (key >= 0)
            {
                aiThreats[size_t(key)].active = false;
                int best = -1, bestValue = 0;
                for (int g : aiOwn)
                    // (0x44578B-0x4457EE: best from 0, taken only when worth more, so one worth 0 is never chosen)
                    if (const int v = AiValue(g); v > bestValue) { best = g; bestValue = v; }
                if (best >= 0)
                {
                    takeOwn(best);
                    addTask(aiThreats[size_t(key)].group, best);
                }
                else aiThreats[size_t(key)].active = true;
            }
        }
        const int own = int(aiOwn.size());
        const float r = aiThreats.empty() ? 1.0f : float(own) / float(aiThreats.size());
        int send = 0, rest = 0;
        if (r > 5.0f) { send = int(unsigned(own) / 3u); rest = own >> 2; }
        else if (r > 3.0f) { rest = int(unsigned(own) / 3u); send = own - rest; }
        else if (r != 0.0f) rest = own;
        int threat = -1;
        for (AiThreat& t : aiThreats)
            if (t.active) { t.active = false; threat = t.group; break; }
        if (threat >= 0)
            for (int k = 0; k < send; k++)
            {
                if (aiTasks.size() >= 32 || aiOwn.empty()) continue;
                const int g = aiOwn.front();
                takeOwn(g);
                addTask(threat, g);
            }
        for (int k = 0; k < rest; k++)
        {
            if (aiTasks.size() >= 32 || aiOwn.empty()) continue;
            const int g = aiOwn.front();
            takeOwn(g);
            addTask(-1, g);
        }
    }

    // 0x807A to the AI player (0x445B90), an object gone, with a battle on: its own (its side the AI's): every task
    // whose own object it was goes, its list loses it, and a task's second object that was it is cleared; another
    // side's: every task whose threat it was goes (its own object back in the list, 0x4451A0), and every threat that
    // was it (+0x474 down).
    void BattleMap::AiObjectGone(int group)
    {
        if (!aiOn || group < 0 || size_t(group) >= setup.groups.size()) return;
        const bool own = !setup.groups[size_t(group)].Players();
        if (own)
        {
            aiTasks.erase(std::remove_if(aiTasks.begin(), aiTasks.end(), [&](const AiTask& t) { return t.own == group; }), aiTasks.end());
            aiOwn.erase(std::remove(aiOwn.begin(), aiOwn.end(), group), aiOwn.end());
            return;
        }
        // each task on it goes; its destructor (0x4451A0) puts its own object back in the list (0x445500), so the
        // planner can use it again once the tasks run out
        std::vector<int> back;
        for (const AiTask& t : aiTasks)
            if (t.threat == group && t.own >= 0) back.push_back(t.own);
        aiTasks.erase(std::remove_if(aiTasks.begin(), aiTasks.end(), [&](const AiTask& t) { return t.threat == group; }), aiTasks.end());
        for (int g : back)
            if (std::any_of(units.begin(), units.end(), [&](const Unit& u) { return u.group == g; })) AiRegister(g);
        aiThreats.erase(std::remove_if(aiThreats.begin(), aiThreats.end(), [&](const AiThreat& t) { return t.group == group; }), aiThreats.end());
    }

    // 0x483B70's periodic part, every group: +0x58 counts up past +0x5C (the members' +0x92 averaged), then (vt+0x38 first):
    //  - Roam and Attack (3), not attacking (+0x1D8 bit 0) and with members: to x = rand() % (the width - 200) + 100,
    //    y = rand() % (the height - 200) + 100 (0x482510);
    //  - Attack or Retaliate (2, 1), not attacking and with members: its centre (each member's whole position summed,
    //    over the count); with no home yet (+0x60 / +0x64 both 0) the centre is home; more than 400 from home
    //    (0x43FF00), bit 0 set and 0x804F home;
    // then bit 2 set; and +0x58 back to 0.
    // *Provisional*: "attacking" is taken as having a target or bit 0 set without one.
    void BattleMap::GroupTick(int g)
    {
        if (size_t(g) >= groupTicks.size()) return;
        // 0x483B70: with members, the chase (0x4826D0) when it has a target, before the counter
        // with none, a search that's still its own is let go (0x494960)
        if (GroupCount(g) == 0) { if (finder.group == g) finder.group = -1; return; }
        PollRoute(g);       // 0x483B8C, before the chase
        ChaseTarget(size_t(g));
        const int count = groupTicks[size_t(g)]++;
        if (count <= groupInterval[size_t(g)]) return;
        groupTicks[size_t(g)] = 0;
        Engage(g);      // vt+0x38 first
        const int stance = groupStance[size_t(g)];
        const bool attacking = groupTargets[size_t(g)].target != 0 || groupBusy[size_t(g)];
        std::vector<size_t> members;
        for (size_t i = 0; i < units.size(); i++)
            if (units[i].group == g && units[i].vehicle) members.push_back(i);
        if (attacking || members.empty()) return;
        if (stance == 3)
        {
            const int w = land.WorldWidth(), h = int((int64_t(land.Height()) * land.Cell()) >> 16);
            const int x = random::Rand() % (w - 200) + 100;
            const int y = random::Rand() % (h - 200) + 100;
            OrderGroupMove(g, members, x, y);
            groupSelfMove[size_t(g)] = true;   // bit 2 (0x483DCB)
            return;
        }
        if (stance != 1 && stance != 2) return;
        int sx = 0, sy = 0;
        for (size_t i : members) { sx += int(units[i].x); sy += int(units[i].y); }
        const int cx = int(unsigned(sx) / unsigned(members.size())), cy = int(unsigned(sy) / unsigned(members.size()));
        int& hx = groupHomeX[size_t(g)];
        int& hy = groupHomeY[size_t(g)];
        if (hx == 0 && hy == 0) { hx = cx; hy = cy; }
        if (Octagonal(cx, cy, hx, hy) > 400)
        {
            OrderGroupMove(g, members, hx, hy);
            groupSelfMove[size_t(g)] = true;   // bit 2 (0x483DCB)
        }
    }

    // A group's last unit gone (0x8057 from its war map object's last battle unit): the AI player told (0x807A)
    void BattleMap::GroupGone(int group)
    {
        AiObjectGone(group);
    }
}
