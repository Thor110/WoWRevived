// The battle AI (the computer player's battle part, 0x445010-0x445E30) and the groups' periodic stance work
// (0x483B70). See docs/BATTLEMAP.md "The battle AI".
#include "battlemap/BattleMap.h"
#include "core/Random.h"
#include <SDL3/SDL_log.h>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <string>

namespace wow
{
    namespace
    {
        int Octagonal(int x0, int y0, int x1, int y1)
        {
            const int a = std::abs(x1 - x0), b = std::abs(y1 - y0);
            return b - (std::min(a, b) >> 1) + a;
        }

        // (update 350, REVIEW-341 item 8) the AI's lists' limits, as the original's: 16 threats, 32 tasks
        constexpr size_t MaxThreats = 16, MaxTasks = 32;

        // the first unit (in the units' order) of a group, or none
        template <class Units> auto FirstUnitOf(Units& units, int group) -> decltype(&units[0])
        {
            for (auto& u : units) if (u.group == group) return &u;
            return nullptr;
        }
    }

    // 0x80B1 to the AI player (0x445D60), one of its units having seen an unarmed object of the other side
    // (0x49668B): the object's war map object (+0x48) becomes a threat, active, unless there are 16 already or
    // it is one. Nothing is planned there and then; the planner takes it up when it next runs.
    void BattleMap::AiThreatSeen(int group, int side)
    {
        if (side < 0 || side > 3 || !(setup.aiSides & (1 << std::min(side, 1)))) return;     // (round 556: 2-3 the bots' own)
        aiCur = side;
        if (Ai().on && group >= 0 && size_t(group) < setup.groups.size() && AiThreatCount() < int(MaxThreats) &&
            std::none_of(Ai().threats.begin(), Ai().threats.end(), [&](const AiThreat& t) { return t.group == group; }))
            AiThreatAdd(group);
        aiCur = 1;
    }

    // (update 306, the AI review) the threats are the player's 16 slots (+0x47C): one gone leaves its slot empty
    // (0x445B90), a new one takes the first empty slot (0x445D60, 0x445210), and the planner goes through them in slot
    // order; the count (+0x474) is of the slots in use
    int BattleMap::AiThreatCount() const
    {
        int n = 0;
        for (const AiThreat& t : Ai().threats) if (t.group >= 0) n++;
        return n;
    }

    void BattleMap::AiThreatAdd(int group)
    {
        for (AiThreat& t : Ai().threats)
            if (t.group < 0) { t = { group, true }; return; }
        if (Ai().threats.size() < MaxThreats) Ai().threats.push_back({ group, true });
    }

    // 0x441E70: an object's strength, its battle units (0x4216D0) times its type's weight (word_518B10)
    int BattleMap::AiValue(int group) const
    {
        int n = 0, own = group;
        for (const Unit& u : units) if (u.group == group) { n++; if (u.ref >= 0) own = u.ref; }
        // (round 359: a group made on the battle map has no war map group of its own; its members' is used)
        if (group >= 0 && size_t(group) < setup.groups.size()) own = group;
        return own >= 0 && size_t(own) < setup.groups.size() ? n * setup.groups[size_t(own)].aiWeight : 0;
    }

    // 0x8075 to the AI player (0x445210): the counts and lists cleared; +0x450 whether it holds the sector (0x43CA30
    // against its side). Holding it, its own constructions and then its own resources in the sector (0x446370(2,0)
    // and (3,0): the sector's +0x58 and +0x60, lists 3 and 5) become threats, active, up to 16: what it defends.
    // Then each of its own units (list 1) goes in (0x445500, AiRegister): one with no battle units is passed over.
    // (Before update 102 the engine took lists 2 and 3, the player's constructions and its own, and no stance 2.)
    void BattleMap::AiStart()
    {
        for (AiSide& a : aiSide) a = AiSide{};
        if (setup.botsOwn) { AiStartOwn(); return; }
        // 0x439DF4-0x439E8D: 0x8075 goes only when both sides have something: each side's vehicles in its unit list
        // (0x422860, category 1) and buildings in its construction list (0x4228B0, category 2 or 3), by war map object
        bool both = false;
        {
            int side[2] = {};
            for (const BattleGroup& g : setup.groups)
            {
                auto t = setup.units->find(g.type);
                const int category = t == setup.units->end() ? -1 : t->second.category;
                if ((g.list <= 1 && category == 1) || ((g.list == 2 || g.list == 3) && (category == 2 || category == 3)))
                    side[g.Players() ? 0 : 1]++;
            }
            both = side[0] != 0 && side[1] != 0;
        }
        if (!both) return;
        // (update 329) each side the AI plays, the computer's first, as the original's one: its faction, whether it
        // holds the sector, and its lists (the computer's: units 1, constructions 3, resources 5; the player's side
        // in the arena: 0, 2, 4)
        for (int side : { 1, 0 })
        {
            if (!(setup.aiSides & (1 << side))) continue;
            aiCur = side;
            Ai().on = true;
            const int aiFaction = (side == 1) == setup.human ? 1 : 0;
            Ai().holder = setup.ownerFaction == aiFaction;
            const int unitList = side == 1 ? 1 : 0;
            // (round 555) in a network match only the bots' (sides 2-3): the other player's own are that player's
            auto bots = [&](size_t g) { return !setup.network || setup.groups[g].Side() >= 2; };
            if (setup.network && (side != 1 || !setup.networkBots)) { Ai().on = false; continue; }
            if (Ai().holder)
                for (int list : { unitList + 2, unitList + 4 })   // its own constructions, then its own resources (0x446370(2,0) / (3,0))
                    for (size_t g = 0; g < setup.groups.size() && AiThreatCount() < int(MaxThreats); g++)
                        if (setup.groups[g].list == list && bots(g)) AiThreatAdd(int(g));
            for (size_t g = 0; g < setup.groups.size(); g++)
            {
                if (setup.groups[g].list != unitList || !bots(g)) continue;
                if (AiValue(int(g)) == 0 && std::none_of(units.begin(), units.end(), [&](const Unit& u) { return u.group == int(g); })) continue;
                AiRegister(int(g));
            }
        }
        aiCur = 1;
        if (setup.network && setup.networkBots)
        {
            int lists[4][6] = {};
            for (const BattleGroup& g : setup.groups) if (g.Side() >= 0 && g.Side() < 4 && g.list >= 0 && g.list < 6) lists[g.Side()][g.list]++;
            SDL_Log("Battle AI: a network match's bots (sides 2-3) on both machines, %zu groups of theirs registered (side 2 lists %d %d %d %d, side 3 %d %d %d %d)",
                    aiSide[1].own.size(), lists[2][0], lists[2][1], lists[2][2], lists[2][3], lists[3][0], lists[3][1], lists[3][2], lists[3][3]);
        }
    }

    // (round 556, V034-PLAN.md 5.3, SKIRMISH.md "Bots") bots=own: each computer side (1-3; a network match's 2-3, the
    // other player's side 1 its own) and the arena's player's side its own computer player, as the original's one in
    // all but what it knows: a side's units (list 1, or 0) are its own groups; a side holds the sector when it has
    // constructions of its own there; its threats are first each other team's key building (its HQ, else its first
    // construction: the base it goes out to take), then, holding, its own constructions and resources (what it
    // defends), up to 16; what its units see adds to them as before. Nothing drawn: the same on every machine
    void BattleMap::AiStartOwn()
    {
        auto sideOf = [&](size_t g) { return AiIndexOf(int(g)); };
        auto isKey = [&](int type) { return type == (setup.sector == 3 ? 0x33E : 0x78) || type == (setup.sector == 30 ? 0x116 : 0x3A); };
        // the sides with something to fight with or for, by team: two teams at least, as the original's both sides
        bool present[4] = {};
        for (size_t g = 0; g < setup.groups.size(); g++)
            if (setup.groups[g].list >= 0 && setup.groups[g].list <= 3) present[sideOf(g)] = true;
        int firstTeam = -1;
        bool two = false;
        for (int s = 0; s < 4; s++)
            if (present[s]) { if (firstTeam < 0) firstTeam = setup.teams[s]; else if (setup.teams[s] != firstTeam) two = true; }
        if (!two) return;
        std::string line;
        for (int side : { 1, 2, 3, 0 })
        {
            if (!present[side]) continue;
            if (side == 0 ? !(setup.aiSides & 1) || setup.network : !(setup.aiSides & 2)) continue;
            if (setup.network && (side < 2 || !setup.networkBots)) continue;
            aiCur = side;
            Ai().on = true;
            const int unitList = side == 0 ? 0 : 1;
            auto own = [&](size_t g, int list) { return setup.groups[g].list == list && sideOf(g) == side; };
            for (size_t g = 0; g < setup.groups.size(); g++) if (own(g, unitList + 2)) { Ai().holder = true; break; }
            // each other team's base: its key building, else its first construction
            for (int other = 0; other < 4; other++)
            {
                if (!present[other] || setup.teams[other] == setup.teams[side]) continue;
                int pick = -1;
                for (size_t g = 0; g < setup.groups.size(); g++)
                {
                    if (sideOf(g) != other || (setup.groups[g].list != 2 && setup.groups[g].list != 3)) continue;
                    if (isKey(setup.groups[g].type)) { pick = int(g); break; }
                    if (pick < 0) pick = int(g);
                }
                if (pick >= 0 && AiThreatCount() < 16) AiThreatAdd(pick);
            }
            if (Ai().holder)
                for (int list : { unitList + 2, unitList + 4 })
                    for (size_t g = 0; g < setup.groups.size() && AiThreatCount() < 16; g++)
                        if (own(g, list)) AiThreatAdd(int(g));
            for (size_t g = 0; g < setup.groups.size(); g++)
            {
                if (!own(g, unitList)) continue;
                if (AiValue(int(g)) == 0 && std::none_of(units.begin(), units.end(), [&](const Unit& u) { return u.group == int(g); })) continue;
                AiRegister(int(g));
            }
            line += " side " + std::to_string(side) + ": " + std::to_string(Ai().own.size()) + " groups, " +
                    std::to_string(AiThreatCount()) + " threats" + (Ai().holder ? " (holds)" : "") + ";";
        }
        aiCur = 1;
        SDL_Log("Battle AI: each bot its own computer player (bots=own):%s", line.c_str());
    }

    // 0x445500, an own object put in the AI's list: one of AI class 2 is set to stance 0 (Avoid, 0x80B2) and left
    // out; the rest are told 0x80B2 with 2 (Attack, 0x4455B5) and added
    void BattleMap::AiRegister(int g)
    {
        if (setup.groups[size_t(g)].aiClass == 2) { SetStance(g, 0); return; }
        SetStance(g, 2);
        if (std::find(Ai().own.begin(), Ai().own.end(), g) == Ai().own.end()) Ai().own.push_back(g);
    }

    // 0x4455D0, each update: +0x45C counts up; with no tasks the planner runs (0x4456B0); otherwise the cursor
    // (+0x470) moves on, round the 32 slots, to the next task (the tasks act when they're made, 0x445010)
    void BattleMap::AiUpdate()
    {
        if ((setup.network && !setup.networkBots) || setup.hotseat) return;     // (a network match: both sides are players, update 281, but its bots, round 555; the editor's hotseat, 310)
        // (update 329) each side the AI plays, the computer's first (the original's one alone by default); (round
        // 556) with bots=own each bot's in turn after it
        for (int side : { 1, 2, 3, 0 })
        {
            aiCur = side;
            if (!Ai().on) continue;
            const int depth = AiDepth();
            // (update 341) the engine's own AI re-plans every so often (sooner the deeper it is), its groups back in its
            // list and its threats active again; the original's waits until every task has gone
            if (depth > 0 && !Ai().tasks.empty() && ticks - Ai().lastPlan >= std::max(90, 660 - 60 * depth))
            {
                std::vector<int> back;
                for (const AiTask& t : Ai().tasks) if (t.own >= 0) back.push_back(t.own);
                Ai().tasks.clear();
                for (int g : back)
                    if (std::any_of(units.begin(), units.end(), [&](const Unit& u) { return u.group == g; })) AiRegister(g);
                for (AiThreat& t : Ai().threats) if (t.group >= 0) t.active = true;
            }
            if (Ai().tasks.empty()) { Ai().lastPlan = ticks; AiPlan(); }
        }
        aiCur = 1;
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
        target = FirstUnitOf(units, t.threat);
        if (!target) return;
        if (!Hostile(*target, setup.groups[size_t(g)]))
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
        // (update 306, the AI review) 0x480942: +0x1D8 bit 0 set, so bit 2 cleared, and vt+0x38 at once: the members
        // aim at it now, not an update later
        if (size_t(g) < groupBusy.size()) groupBusy[size_t(g)] = true;          // bit 0
        if (size_t(g) < groupSelfMove.size()) groupSelfMove[size_t(g)] = false;
        Engage(g);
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
        if (Ai().own.empty()) return;
        auto addTask = [&](int threat, int own) {
            if (Ai().tasks.size() >= MaxTasks) return;
            AiTask t{ threat, own };
            Ai().tasks.push_back(t);
            AiRunTask(t);
        };
        auto takeOwn = [&](int g) { Ai().own.erase(std::remove(Ai().own.begin(), Ai().own.end(), g), Ai().own.end()); };
        if (Ai().holder)
        {
            int key = -1;
            for (size_t i = 0; i < Ai().threats.size(); i++)
            {
                if (!Ai().threats[i].active) continue;
                if (setup.botsOwn && AiIndexOf(Ai().threats[i].group) != aiCur) continue;     // (round 556: its own key building, not another's)
                const int type = setup.groups[size_t(Ai().threats[i].group)].type;
                if (type == (setup.sector == 3 ? 0x33E : 0x78) || type == (setup.sector == 30 ? 0x116 : 0x3A)) { key = int(i); break; }
            }
            if (key >= 0)
            {
                Ai().threats[size_t(key)].active = false;
                int best = -1, bestValue = 0;
                for (int g : Ai().own)
                    // (0x44578B-0x4457EE: best from 0, taken only when worth more, so one worth 0 is never chosen)
                    // (update 306: compared unsigned, as the original's fild of the value with a zero high dword)
                    if (const int v = AiValue(g); uint32_t(v) > uint32_t(bestValue)) { best = g; bestValue = v; }
                if (best >= 0)
                {
                    takeOwn(best);
                    addTask(Ai().threats[size_t(key)].group, best);
                }
                else Ai().threats[size_t(key)].active = true;
            }
        }
        const int own = int(Ai().own.size());
        // (round 556) bots=own: what it attacks, the other teams' (its own buildings it defends, above)
        auto aims = [&](const AiThreat& t) { return !setup.botsOwn || (t.group >= 0 && setup.teams[AiIndexOf(t.group)] != setup.teams[aiCur]); };
        int threats = AiThreatCount();
        if (setup.botsOwn) threats = int(std::count_if(Ai().threats.begin(), Ai().threats.end(), aims));
        const float r = threats == 0 ? 1.0f : float(own) / float(threats);
        int send = 0, rest = 0;
        int threat = -1;
        const int depth = AiDepth();
        if (depth <= 0)
        {
            // the original's (0x4456B0)
            if (r > 5.0f) { send = int(unsigned(own) / 3u); rest = own >> 2; }
            else if (r > 3.0f) { rest = int(unsigned(own) / 3u); send = own - rest; }
            else if (r != 0.0f) rest = own;
            for (AiThreat& t : Ai().threats)
                if (t.active && aims(t)) { t.active = false; threat = t.group; break; }
        }
        else
        {
            // (update 341) the engine's own: the threat nearest its forces and least strong, scored by distance plus
            // strength (the deeper, the more strength counts), and a share of its groups sent at once, growing with
            // the depth (four ninths at 1, all of them at 10), the rest roaming; nothing drawn at random
            int64_t cx = 0, cy = 0, n = 0;
            for (int g : Ai().own)
                if (const Unit* u = FirstUnitOf(units, g)) { cx += int64_t(u->x); cy += int64_t(u->y); n++; }
            if (n) { cx /= n; cy /= n; }
            // (update 348, a developer's for the arena only: WOWENGINE_AI_TRY = hold, near or both, variants measured
            // against the original's before one is kept; ARENA.md "Variants")
            static const std::string tryWhat = [] { const char* t = std::getenv("WOWENGINE_AI_TRY"); return std::string(t ? t : ""); }();
            const bool tryHold = tryWhat == "hold" || tryWhat == "both", tryNear = tryWhat == "near" || tryWhat == "both";
            int64_t best = INT64_MAX;
            AiThreat* pick = nullptr;
            for (AiThreat& t : Ai().threats)
            {
                if (!t.active || t.group < 0 || !aims(t)) continue;
                const Unit* first = FirstUnitOf(units, t.group);
                if (!first) continue;
                const int64_t score = Octagonal(int(cx), int(cy), int(first->x), int(first->y)) + (tryNear ? 0 : int64_t(AiValue(t.group)) * 8 * depth);
                if (score < best) { best = score; pick = &t; }
            }
            if (pick) { pick->active = false; threat = pick->group; }
            send = threat >= 0 ? std::max(1, own * (4 + depth / 2) / 9) : 0;
            // (hold: as the original waits for a lead, its own groups at least twice the threats, else all roam and
            // the threat stays for the next plan)
            if (tryHold && threat >= 0 && r <= 2.0f) { if (pick) pick->active = true; threat = -1; send = 0; }
            send = std::min(send, own);
            rest = own - send;
        }
        // (round 556, a developer's) WOWENGINE_BOTS_LOG=1: each plan, which side's, at whom and how many
        static const bool botsLog = std::getenv("WOWENGINE_BOTS_LOG") != nullptr;
        if (botsLog)
            SDL_Log("Bots: tick %d side %d plans: %d groups, threat %d (side %d), %d sent, %d roam", ticks, aiCur, own, threat,
                    threat >= 0 ? AiIndexOf(threat) : -1, threat >= 0 ? std::min(send, own) : 0, rest);
        if (threat >= 0)
            for (int k = 0; k < send; k++)
            {
                if (Ai().tasks.size() >= MaxTasks || Ai().own.empty()) continue;
                const int g = Ai().own.front();
                takeOwn(g);
                addTask(threat, g);
            }
        for (int k = 0; k < rest; k++)
        {
            if (Ai().tasks.size() >= MaxTasks || Ai().own.empty()) continue;
            const int g = Ai().own.front();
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
        if (group < 0 || size_t(group) >= setup.groups.size()) return;
        // (update 329) told to each side the AI plays, the computer's first
        for (int side : { 1, 2, 3, 0 })
        {
            aiCur = side;
            if (Ai().on) AiObjectGoneFor(group, AiIndexOf(group) == side);
        }
        aiCur = 1;
    }

    void BattleMap::AiObjectGoneFor(int group, bool own)
    {
        if (own)
        {
            Ai().tasks.erase(std::remove_if(Ai().tasks.begin(), Ai().tasks.end(), [&](const AiTask& t) { return t.own == group; }), Ai().tasks.end());
            Ai().own.erase(std::remove(Ai().own.begin(), Ai().own.end(), group), Ai().own.end());
            return;
        }
        // each task on it goes; its destructor (0x4451A0) puts its own object back in the list (0x445500), so the
        // planner can use it again once the tasks run out
        std::vector<int> back;
        for (const AiTask& t : Ai().tasks)
            if (t.threat == group && t.own >= 0) back.push_back(t.own);
        Ai().tasks.erase(std::remove_if(Ai().tasks.begin(), Ai().tasks.end(), [&](const AiTask& t) { return t.threat == group; }), Ai().tasks.end());
        for (int g : back)
            if (std::any_of(units.begin(), units.end(), [&](const Unit& u) { return u.group == g; })) AiRegister(g);
        for (AiThreat& t : Ai().threats)
            if (t.group == group) t = { -1, false };     // (its slot left empty, update 306)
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
        // (update 306, the AI review: an empty group goes on to its counter and vt+0x38 as the original does)
        const int n = GroupCount(g);
        if (n == 0) { if (finder.group == g) finder.group = -1; }
        else
        {
            PollRoute(g);       // 0x483B8C, before the chase
            ChaseTarget(size_t(g));
        }
        const int count = groupTicks[size_t(g)]++;
        if (count <= groupInterval[size_t(g)]) return;
        groupTicks[size_t(g)] = 0;
        Engage(g);      // vt+0x38 first
        const int stance = groupStance[size_t(g)];
        // (update 306, the AI review) only +0x1D8 bit 0 (0x483BD7 / 0x483C48): a group that has reached its target
        // (bit 0 cleared on arrival) roams or goes home though it still holds the target; every member counts
        // (+0x24, +0x20), the vehicles alone going on the move
        if (groupBusy[size_t(g)] || n == 0) return;
        std::vector<size_t> vehicles;
        for (size_t i = 0; i < units.size(); i++)
            if (units[i].group == g && units[i].vehicle) vehicles.push_back(i);
        auto move = [&](int x, int y) {
            // 0x482510: bit 0 set, bit 2 cleared, 0x804F; then bit 2 set (0x483DCB)
            groupBusy[size_t(g)] = true;
            OrderGroupMove(g, vehicles, x, y, false);
            groupSelfMove[size_t(g)] = true;
        };
        if (stance == 3)
        {
            const int w = land.WorldWidth(), h = int((int64_t(land.Height()) * land.Cell()) >> 16);
            const int x = random::Rand() % (w - 200) + 100;
            const int y = random::Rand() % (h - 200) + 100;
            move(x, y);
            return;
        }
        if (stance != 1 && stance != 2) return;
        int sx = 0, sy = 0;
        for (const Unit& u : units)
            if (u.group == g) { sx = int(u.x + float(sx)); sy = int(u.y + float(sy)); }
        const int cx = int(unsigned(sx) / unsigned(n)), cy = int(unsigned(sy) / unsigned(n));
        int& hx = groupHomeX[size_t(g)];
        int& hy = groupHomeY[size_t(g)];
        if (hx == 0 && hy == 0) { hx = cx; hy = cy; }
        if (Octagonal(cx, cy, hx, hy) > 400) move(hx, hy);
    }

    // A war map object's last battle unit gone (0x42A0B0: its list's count at 0): the AI player told (0x807A) with the
    // object. (Update 306, the AI review: the engine told it when a battle group emptied, which a player's regrouping
    // made a different thing: a threat that died in a group of the player's making stayed, and the planner, which
    // waits for every task to go, never ran again.)
    void BattleMap::ObjectGone(int ref)
    {
        AiObjectGone(ref);
    }
}
