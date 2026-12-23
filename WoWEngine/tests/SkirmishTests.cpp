// Skirmish seeds and settings (src/core/Skirmish, docs/SKIRMISH.md): no game files are needed.
#include "warmap/SkirmishStart.h"
#include "warmap/Generate.h"
#include "warmap/Carrying.h"
#include "Test.h"
#include "core/Skirmish.h"
#include "core/ProcMap.h"
#include "core/Deployment.h"

#include <algorithm>
#include <fstream>
#include <iterator>
#include <set>

using namespace wow;

namespace
{
    std::vector<int> TwoNeighbours(int sector) { return { sector % 30 + 1, (sector + 1) % 30 + 1 }; }
}

TEST("skirmish: a seed's code reads back as the seed")
{
    for (uint64_t seed : { uint64_t(0), uint64_t(1), uint64_t(0xFFFFFFFFFFFFFFFFull), uint64_t(0x0123456789ABCDEFull) })
    {
        const std::string code = skirmish::Code(seed);
        CHECK_EQ(code.size(), size_t(16));
        CHECK(skirmish::ParseCode(code) == seed);
    }
    CHECK(!skirmish::ParseCode("not a code!"));
    CHECK(skirmish::ParseCode("0000-0000-000l-1") == skirmish::ParseCode("0000-0000-0001-1"));   // (l read as 1)
}

TEST("skirmish: the same seed resolves the same, every draw from its own stream")
{
    skirmish::Settings a;
    a.seed = 0x5EED;
    const skirmish::Settings r1 = skirmish::Resolve(a, TwoNeighbours), r2 = skirmish::Resolve(a, TwoNeighbours);
    CHECK_EQ(skirmish::Describe(r1), skirmish::Describe(r2));
    // fixing one setting leaves the others' draws as they were
    skirmish::Settings b = a;
    b.size = 2;
    const skirmish::Settings r3 = skirmish::Resolve(b, TwoNeighbours);
    CHECK_EQ(r3.sector, r1.sector);
    CHECK_EQ(r3.hour, r1.hour);
    CHECK_EQ(r3.size, 2);
}

TEST("skirmish: the draws cover their ranges")
{
    std::set<int> sectors, hours, factions;
    for (uint64_t seed = 1; seed <= 2000; seed++)
    {
        skirmish::Settings s;
        s.seed = seed * 0x9E3779B97F4A7C15ull;
        const skirmish::Settings r = skirmish::Resolve(s, TwoNeighbours);
        sectors.insert(r.sector);
        hours.insert(r.hour);
        factions.insert(r.faction);
        CHECK(r.sector >= 1 && r.sector <= 30);
        CHECK(r.from == r.sector % 30 + 1 || r.from == (r.sector + 1) % 30 + 1);
        CHECK(r.generation[0] >= 1 && r.generation[0] <= 3);
    }
    CHECK_EQ(sectors.size(), size_t(30));
    CHECK_EQ(hours.size(), size_t(24));
    CHECK_EQ(factions.size(), size_t(2));
}

TEST("skirmish: the settings' line reads back")
{
    skirmish::Settings s;
    s.seed = 0xABCDEF;
    s.sector = 12;
    s.generation[0] = 3;
    s.generation[1] = 1;
    s.perObject = 256;
    const auto back = skirmish::Parse(skirmish::Describe(s));
    CHECK(back.has_value());
    CHECK_EQ(skirmish::Describe(*back), skirmish::Describe(s));
}

TEST("skirmish: attack= and garrison= (update 355): v1's values keep a v1 line, others make it v2")
{
    skirmish::Settings s;
    s.seed = 0xABCDEF;
    const std::string v1 = skirmish::Describe(s);
    CHECK(v1.rfind("v1 ", 0) == 0);
    CHECK(v1.find("attack=") == std::string::npos);
    const auto old = skirmish::Parse("v1 seed=0000-0000-0ABC-1 kind=battle");
    CHECK(old.has_value() && old->attack == 100 && old->garrison == 60);
    s.attack = 300;
    s.garrison = 0;
    const std::string v2 = skirmish::Describe(s);
    CHECK(v2.rfind("v2 ", 0) == 0);
    const auto back = skirmish::Parse(v2);
    CHECK(back.has_value() && back->attack == 300 && back->garrison == 0);
    CHECK(skirmish::Describe(skirmish::Settings{}, true).find("attack=100 garrison=60") != std::string::npos);
    CHECK(skirmish::Parse("v1 seed=0000-0000-0ABC-1 attack=5")->attack == 25);   // (kept to its range)
}

TEST("skirmish: builders=, attackunits= and defendunits= (round 478): written only when set, read back")
{
    skirmish::Settings s;
    s.seed = 0xABCDEF;
    const std::string plain = skirmish::Describe(s);
    CHECK(plain.find("builders=") == std::string::npos);
    CHECK(plain.find("units=") == std::string::npos);
    CHECK(skirmish::Parse(plain)->builders == skirmish::OldBuilders);       // (an older line plays as it did)
    s.builders = 10;
    s.attackUnits = "65:3,62:0";
    s.defendUnits = "28:0";
    const auto back = skirmish::Parse(skirmish::Describe(s));
    CHECK(back.has_value());
    CHECK_EQ(back->builders, 10);
    CHECK_EQ(back->attackUnits, std::string("62:0,65:3"));                  // (kept in type order)
    CHECK_EQ(back->defendUnits, std::string("28:0"));
    CHECK_EQ(skirmish::Parse("v2 seed=1 builders=250")->builders, 100);
    CHECK_EQ(skirmish::Parse("v2 seed=1 attackunits=65:500,x:2,7")->attackUnits, std::string("65:99"));
    const auto list = skirmish::UnitChoices("1:4,10:0");
    CHECK(list.size() == 2 && list.at(1) == 4 && list.at(10) == 0);
}

TEST("skirmish: neutral= (round 509): a war map's only, written only when set, 0-100")
{
    skirmish::Settings s;
    s.seed = 0x1234;
    s.kind = skirmish::Kind::WarMap;
    CHECK(skirmish::Describe(s).find("neutral=") == std::string::npos);    // (as before: the balance's own)
    CHECK_EQ(skirmish::Parse(skirmish::Describe(s))->neutral, -1);
    for (int n : { 0, 25, 100 })
    {
        s.neutral = n;
        CHECK_EQ(skirmish::Parse(skirmish::Describe(s))->neutral, n);
    }
    CHECK_EQ(skirmish::Parse("v2 seed=1 kind=warmap neutral=400")->neutral, 100);
    CHECK_EQ(skirmish::Parse("v2 seed=1 kind=warmap neutral=-5")->neutral, -1);
    s.kind = skirmish::Kind::Battle;                                          // (a battle has no sectors to leave)
    CHECK(skirmish::Describe(s).find("neutral=") == std::string::npos);
}

TEST("skirmish: pods= and podhours= (round 588): a war map's own pods, written only when set, clamped")
{
    skirmish::Settings s;
    s.seed = 0x1234;
    s.kind = skirmish::Kind::WarMap;
    CHECK(skirmish::Describe(s).find("pods=") == std::string::npos);      // (as before: the player's own settings)
    CHECK_EQ(skirmish::Parse(skirmish::Describe(s))->pods, -1);
    CHECK_EQ(skirmish::Parse(skirmish::Describe(s))->podHours, -1);
    s.pods = 0;                                                             // (none at all)
    CHECK_EQ(skirmish::Parse(skirmish::Describe(s))->pods, 0);
    s.pods = 20; s.podHours = 6;
    const auto back = skirmish::Parse(skirmish::Describe(s));
    CHECK_EQ(back->pods, 20);
    CHECK_EQ(back->podHours, 6);
    CHECK_EQ(skirmish::Parse("v2 seed=1 kind=warmap pods=5000 podhours=9999")->pods, 999);
    CHECK_EQ(skirmish::Parse("v2 seed=1 kind=warmap pods=5000 podhours=9999")->podHours, 720);
    CHECK_EQ(skirmish::Parse("v2 seed=1 kind=warmap podhours=0")->podHours, -1);
    s.kind = skirmish::Kind::Battle;                                        // (a battle has no war map's pods)
    CHECK(skirmish::Describe(s).find("pods=") == std::string::npos);
}

TEST("skirmish: a random campaign's start from its earth alone (round 510): the preview's, as the game makes it")
{
    const auto& g = wow::warmap::OriginalGeography();
    skirmish::Settings s;
    s.seed = *skirmish::ParseCode("4F2A-91C3-0000-2");
    s.kind = skirmish::Kind::WarMap;
    s.balance = 0;
    // (the game's own log for this line: 13 the player's, 12 the other side's, 5 no one's; homes 30 and 3, 6 apart)
    auto start = wow::warmap::SkirmishOwners(g, s, 30, 3);
    CHECK_EQ(start.held[0], 13); CHECK_EQ(start.held[1], 12); CHECK_EQ(start.held[2], 5);
    CHECK_EQ(start.apart, 6);
    CHECK_EQ(int(start.owner[30]), 0); CHECK_EQ(int(start.owner[3]), 1);
    s.neutral = 0;
    start = wow::warmap::SkirmishOwners(g, s, 30, 3);
    CHECK_EQ(start.held[2], 0);
    s.neutral = 50;
    start = wow::warmap::SkirmishOwners(g, s, 30, 3);
    CHECK_EQ(start.held[2], 14);                      // (half the 28 that aren't a home)
    s.neutral = 100;
    start = wow::warmap::SkirmishOwners(g, s, 30, 3);
    CHECK_EQ(start.held[0], 1); CHECK_EQ(start.held[1], 1); CHECK_EQ(start.held[2], 28);
}

TEST("skirmish: the original's earth with its homes moved (round 511): homes, pods and the line")
{
    CHECK(!wow::warmap::OriginalWithHomes(30, 3));      // (the original's own: nothing moved)
    CHECK(!wow::warmap::OriginalWithHomes(12, 12));
    CHECK(!wow::warmap::OriginalWithHomes(0, 3));
    CHECK(!wow::warmap::OriginalWithHomes(12, 99));
    const auto g = wow::warmap::OriginalWithHomes(12, 20);
    CHECK(g != nullptr);
    CHECK_EQ(g->humanHome, 12); CHECK_EQ(g->martianHome, 20);
    CHECK(g->line == "homes=12:20");
    CHECK(!g->generated);
    const auto& o = wow::warmap::OriginalGeography();
    CHECK_EQ(g->count, o.count);
    for (int p : g->podSectors)
    {
        CHECK(p != 12 && p != 20);
        CHECK(p >= 1 && p <= g->count);
    }
    // the first pod a neighbour of the Martians' home
    bool adjacent = false;
    for (const int* n = g->neighbours[20].data(); *n >= 0; n++) adjacent |= *n == g->podSectors[0];
    CHECK(adjacent);
    // the line keeps the homes for a war map of the original's earth, not for a battle's
    skirmish::Settings s;
    s.seed = *skirmish::ParseCode("4F2A-91C3-0000-2");
    s.kind = skirmish::Kind::WarMap;
    s.humanHome = 12; s.martianHome = 20;
    const auto back = skirmish::Parse(skirmish::Describe(s));
    CHECK(back.has_value());
    CHECK_EQ(back->humanHome, 12); CHECK_EQ(back->martianHome, 20);
    s.kind = skirmish::Kind::Battle;
    CHECK(skirmish::Describe(s).find("homes=") == std::string::npos);
}

TEST("skirmish: a known seed draws what it always has (the format is fixed)")
{
    // (update 310: a review's suggestion to hash the names with core/Hash.h would have changed every seed; see Fnv)
    skirmish::Settings s;
    s.seed = *skirmish::ParseCode("4F2A-91C3-0000-2");
    const skirmish::Settings r = skirmish::Resolve(s, TwoNeighbours);
    CHECK_EQ(r.sector, 12);
    CHECK_EQ(r.hour, 1);
    CHECK_EQ(r.faction, 1);     // (its own draw; the run in the docs had it fixed to 0)
}

TEST("skirmish: a 13-digit code's first digit is at most F; newer lines are refused (wave 1, update 324)")
{
    CHECK(!skirmish::ParseCode("G000-0000-0000-0").has_value());
    CHECK(!skirmish::ParseCode("Z000-0000-0000-1").has_value());
    CHECK(skirmish::ParseCode("F000-0000-0000-1").has_value());
    CHECK(!skirmish::Parse("v4 seed=0000-0000-0000-1 kind=battle").has_value());   // (v3 this build's from round 369)
    const auto w = skirmish::Parse("v1 kind=WarMap");
    CHECK(w.has_value() && w->kind == skirmish::Kind::WarMap);
    // a fixed neighbour that isn't one of the sector's is drawn again from the sector's own
    skirmish::Settings s;
    s.seed = 7;
    s.sector = 5;
    s.from = 29;
    const skirmish::Settings r = skirmish::Resolve(s, TwoNeighbours);
    const auto n = TwoNeighbours(5);
    CHECK(std::find(n.begin(), n.end(), r.from) != n.end());
}

// (round 415) a Multiverse line kept with its sectors left to the seed reads back that way, not as the minimum
TEST("skirmish: sectors=-1 (random) reads back as random")
{
    auto s = wow::skirmish::Parse("v3 seed=9WDV-SQ5Z-MMZ0-N kind=multiverse sectors=-1");
    CHECK(s.has_value());
    if (!s) return;
    CHECK_EQ(s->sectors, -1);
    auto again = wow::skirmish::Parse(wow::skirmish::Describe(*s, true));
    CHECK(again.has_value());
    if (again) CHECK_EQ(again->sectors, -1);
    const auto r = wow::skirmish::Resolve(*s, [](int) { return std::vector<int>{ 1 }; });
    CHECK(r.sectors >= wow::skirmish::MinSectors && r.sectors <= wow::skirmish::MaxSectors);
}

TEST("skirmish: the enemy of the player's own faction (round 450) only when asked for, and only in a battle")
{
    skirmish::Settings s;
    s.seed = 0x1234567;
    s.kind = skirmish::Kind::Battle;
    CHECK(skirmish::Resolve(s, TwoNeighbours).civilWar == 0);        // left to the seed: the other faction, as before
    s.civilWar = 1;
    const skirmish::Settings r = skirmish::Resolve(s, TwoNeighbours);
    CHECK(r.civilWar == 1);
    CHECK(skirmish::Parse(skirmish::Describe(r))->civilWar == 1);   // and its line keeps it
    s.kind = skirmish::Kind::WarMap;
    CHECK(skirmish::Resolve(s, TwoNeighbours).civilWar == 0);        // a random campaign is the regular one
}

TEST("skirmish: sides= (round 552, V034-PLAN.md 5.1): a battle's 2-4 sides, written only past 2, read back, kept to its range")
{
    skirmish::Settings s;
    s.seed = 0x1234;
    s.kind = skirmish::Kind::Battle;
    CHECK(skirmish::Describe(s).find("sides=") == std::string::npos);
    CHECK_EQ(skirmish::Parse(skirmish::Describe(s))->sides, 2);
    s.sides = 4;
    const auto back = skirmish::Parse(skirmish::Describe(s));
    CHECK(back.has_value());
    CHECK_EQ(back->sides, 4);
    CHECK_EQ(skirmish::Parse("v2 seed=0000-0000-0ABC-1 kind=battle sides=9")->sides, 4);
    CHECK_EQ(skirmish::Parse("v2 seed=0000-0000-0ABC-1 kind=battle sides=1")->sides, 2);
    // the battle's sides: a group's own, else its list's
    BattleGroup g;
    g.list = 1;
    CHECK_EQ(g.Side(), 1);
    g.list = 0;
    CHECK_EQ(g.Side(), 0);
    g.side = 3;
    CHECK_EQ(g.Side(), 3);
    CHECK(!deploy::EntriesInto(11).empty());
}

TEST("skirmish: teams= (round 553, 5.1): a team digit a side, written only when set, read back, kept to 0-3 and four sides")
{
    skirmish::Settings s;
    s.seed = 0x1234;
    s.kind = skirmish::Kind::Battle;
    s.sides = 4;
    CHECK(skirmish::Describe(s).find("teams=") == std::string::npos);
    s.teams = "0101";
    const auto back = skirmish::Parse(skirmish::Describe(s));
    CHECK(back.has_value());
    CHECK_EQ(back->teams, std::string("0101"));
    CHECK_EQ(skirmish::Parse("v2 seed=0000-0000-0ABC-1 kind=battle sides=3 teams=0x19102")->teams, std::string("0110"));     // (0, 1, 1, 0: the rest left out)
}

TEST("skirmish: bases= (round 554, 5.2): 0 or 2-4, a battle's only, the sides at least as many, written only when set")
{
    skirmish::Settings s;
    s.seed = 0x1234;
    s.kind = skirmish::Kind::Battle;
    CHECK(skirmish::Describe(s).find("bases=") == std::string::npos);
    s.bases = 3;
    s.sides = 3;
    const auto back = skirmish::Parse(skirmish::Describe(s));
    CHECK(back.has_value());
    CHECK_EQ(back->bases, 3);
    CHECK_EQ(back->sides, 3);
    // the sides raised to the bases; 1 is the original's one base (none written); past 4 kept to 4
    CHECK_EQ(skirmish::Parse("v2 seed=0000-0000-0ABC-1 kind=battle bases=4")->sides, 4);
    CHECK_EQ(skirmish::Parse("v2 seed=0000-0000-0ABC-1 kind=battle bases=1")->bases, 0);
    CHECK_EQ(skirmish::Parse("v2 seed=0000-0000-0ABC-1 kind=battle bases=9")->bases, 4);
    // a war map skirmish has none
    CHECK_EQ(skirmish::Parse("v2 seed=0000-0000-0ABC-1 kind=warmap bases=3")->bases, 0);
    // a battle group's start round its base, 0, 0 none
    BattleGroup g;
    CHECK_EQ(g.startX + g.startY, 0);
}

TEST("skirmish: a network match's (round 555): the host's whole line read back the same by the joining player")
{
    // the rules carry Describe(all) after the skirmish marker; the joining player makes nothing from it but must
    // read the same settings back (sides, bases, teams), every key written
    for (const char* line : { "v3 seed=4F2A-91C3-0004-1 kind=battle sector=11 bases=2",
                              "v3 seed=4F2A-91C3-0004-1 kind=battle sector=11 sides=4 bases=4 teams=0101",
                              "v3 seed=4F2A-91C3-0004-1 kind=battle sector=11 sides=3 teams=011",
                              "v3 seed=4F2A-91C3-0004-1 kind=warmap" })
    {
        const auto s = skirmish::Parse(line);
        CHECK(s.has_value());
        if (!s) continue;
        const std::string all = skirmish::Describe(*s, true);
        const auto back = skirmish::Parse(all);
        CHECK(back.has_value());
        if (!back) continue;
        CHECK_EQ(back->sides, s->sides);
        CHECK_EQ(back->bases, s->bases);
        CHECK_EQ(back->teams, s->teams);
        CHECK_EQ(back->sector, s->sector);
        CHECK(back->kind == s->kind);
        CHECK_EQ(skirmish::Describe(*back, true), all);
    }
}

TEST("battle map: effects walked in the order made, not by slot (round 555, a network match's step)")
{
    // the view's own effects (smoke out of each player's fog) take slots on one machine only; the walk by slot let
    // two machines set the cascading blasts off in other orders. The guard: the walk is by the effects' serials
    std::ifstream f(std::string(WOWENGINE_SOURCE_DIR) + "/src/battlemap/Effects.cpp");
    const std::string text((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
    CHECK(text.find("e.serial = ++effectSerial;") != std::string::npos);
    CHECK(text.find("return effects[a].serial < effects[b].serial;") != std::string::npos);
}

TEST("skirmish: bots=own (round 556, V034-PLAN.md 5.3): each computer side its own computer player, read and written")
{
    const auto own = skirmish::Parse("v2 seed=0000-0000-0ABC-1 kind=battle bases=4 teams=0101 bots=own");
    CHECK(own.has_value());
    if (own)
    {
        CHECK_EQ(own->bots, 1);
        CHECK(skirmish::Describe(*own).find(" bots=own") != std::string::npos);
        CHECK_EQ(skirmish::Parse(skirmish::Describe(*own, true))->bots, 1);
    }
    // as before when not named: not written, so every older line, record and seed reads and plays as it did
    const auto shared = skirmish::Parse("v2 seed=0000-0000-0ABC-1 kind=battle bases=4 teams=0101");
    CHECK(shared.has_value());
    if (shared)
    {
        CHECK_EQ(shared->bots, 0);
        CHECK(skirmish::Describe(*shared, true).find("bots=") == std::string::npos);
    }
    CHECK_EQ(skirmish::Parse("v2 seed=0000-0000-0ABC-1 kind=battle bots=1")->bots, 1);
    CHECK_EQ(skirmish::Parse("v2 seed=0000-0000-0ABC-1 kind=battle bots=shared")->bots, 0);
    CHECK_EQ(skirmish::Parse("v2 seed=0000-0000-0ABC-1 kind=warmap bots=own")->bots, 0);     // a battle's only
    // the battle AI: one player for every computer side unless bots=own, each side's then its own
    std::ifstream f(std::string(WOWENGINE_SOURCE_DIR) + "/src/battlemap/BattleAi.cpp");
    const std::string text((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
    CHECK(text.find("if (setup.botsOwn) { AiStartOwn(); return; }") != std::string::npos);
    CHECK(text.find("for (int side : { 1, 2, 3, 0 })") != std::string::npos);
}

// (round 563) leans= on the Skirmish menu's earth: a sector set by hand is held as set (the Humans' way positive, so a
// Martian player's start reads it the other way round), 0 no one's, the homes as they are; kept in the seed line
TEST("leans: sectors set by hand on the menu's earth hold as set, the homes kept; leans= in the seed line")
{
    const auto& g = wow::warmap::OriginalGeography();
    auto s = wow::skirmish::Parse("v1 seed=ABCDEF kind=warmap faction=0 balance=0 leans=5:-100,6:0,7:75,30:-100");
    CHECK(s.has_value());
    if (!s) return;
    CHECK(s->leans == "5:-100,6:0,7:75,30:-100");
    CHECK(wow::skirmish::Describe(*s).find(" leans=5:-100,6:0,7:75,30:-100") != std::string::npos);
    wow::warmap::SkirmishStart a = wow::warmap::SkirmishOwners(g, *s, 30, 3);
    CHECK(a.owner[5] == 1 && a.lean[5] == -1.0);
    CHECK(a.owner[6] == 2);
    CHECK(a.owner[7] == 0 && a.lean[7] == 0.75);
    CHECK(a.owner[30] == 0 && a.lean[30] == 1.0);       // (the player's home left as it is)
    // the Martians played: the same line, the Humans' way read the other way round
    s->faction = 1;
    wow::warmap::SkirmishStart b = wow::warmap::SkirmishOwners(g, *s, 3, 30);
    CHECK(b.owner[5] == 0 && b.owner[7] == 1 && b.owner[6] == 2);
    CHECK(wow::skirmish::LeansText(wow::skirmish::ParseLeans("9:300,2:-5,x,9:-40")) == "2:-5,9:-40");
}

TEST("homes: never on a lone island (round 563): the original's Isle of Man off the mainland; made earths' homes on the largest land")
{
    const auto main = wow::warmap::Mainland(wow::warmap::OriginalGeography());
    // (the original's own Isle of Man, sector 5, joined to the rest by sea alone: off the mainland, the other 29 on it)
    CHECK(std::count(main.begin() + 1, main.end(), true) == 29 && !main[5]);
    int islandEarths = 0;
    for (uint64_t seed = 1; seed <= 24; seed++)
    {
        wow::warmap::EarthSettings e;
        e.seed = seed * 7919;
        e.sectors = 20;
        e.islands = 60;
        const auto g = wow::warmap::GenerateEarth(e);
        CHECK(g != nullptr);
        if (!g) continue;
        const auto m = wow::warmap::Mainland(*g);
        if (std::count(m.begin() + 1, m.end(), false)) islandEarths++;
        CHECK(m[size_t(g->humanHome)] && m[size_t(g->martianHome)]);
    }
    CHECK(islandEarths > 0);    // (some of them with sectors the sea cuts off, so the rule was tried)
}

TEST("carrying (round 564, 5.10): land units only, a Flying Machine 1 each, an Ironclad 2, never a carrier carried")
{
    using wow::ObjOjd;
    std::map<int, ObjOjd::UnitData> u;
    auto unit = [&](int type, int base, int moveClass, int battleUnits) {
        ObjOjd::UnitData d; d.category = 1; d.baseType = base; d.moveClass = moveClass; d.battleUnits = battleUnits; u[type] = d; };
    unit(77, 77, 4, 3);     // Flying Machine, 3 to a counter
    unit(71, 71, 0, 3);     // Fighting Machine (a Martian group of 3)
    unit(89, 89, 0, 1);     // Handling Machine
    unit(19, 19, 3, 1);     // Ironclad
    unit(22, 22, 3, 1);     // Submersible
    unit(25, 25, 4, 1);     // Observation Balloon
    unit(1, 1, 0, 5);       // Armoured Lorry, 5 to a counter
    wow::warmap::CarryRules off, on;
    on.fliers = on.boats = true;
    using G = std::vector<wow::warmap::CarryItem>;
    CHECK(!wow::warmap::GroupCarried(u, G{ { 77, 1 }, { 71, 1 } }, off));          // off by default
    CHECK(wow::warmap::GroupCarried(u, G{ { 77, 1 }, { 71, 1 } }, on));            // 3 machines carry a group of 3
    CHECK(!wow::warmap::GroupCarried(u, G{ { 77, 1 }, { 71, 2 } }, on));           // not two
    CHECK(wow::warmap::GroupCarried(u, G{ { 77, 1 }, { 89, 2 } }, on));            // a handler and a digger's room
    CHECK(!wow::warmap::GroupCarried(u, G{ { 19, 2 }, { 1, 1 } }, on));            // 2 Ironclads hold 4 of 5 lorries
    CHECK(wow::warmap::GroupCarried(u, G{ { 19, 3 }, { 1, 1 } }, on));             // 3 hold them
    // never a boat, a flier or a carrier, whatever the room
    CHECK(!wow::warmap::Loadable(u, { 77, 1 }) && !wow::warmap::Loadable(u, { 19, 1 }) && !wow::warmap::Loadable(u, { 22, 1 }) && !wow::warmap::Loadable(u, { 25, 1 }));
    CHECK(!wow::warmap::GroupCarried(u, G{ { 77, 3 }, { 77, 1 } }, on));           // a carrier with only carriers carries nothing
    CHECK(!wow::warmap::GroupCarried(u, G{ { 19, 3 }, { 22, 1 } }, on));
    // the load a setting: 2 each, a Flying Machine counter carries 6
    on.flierLoad = 2;
    CHECK(wow::warmap::GroupCarried(u, G{ { 77, 1 }, { 71, 2 } }, on));
}

// (round 575, V034-PLAN.md 5.10) carriers as table entries: the Observation Balloon an option, a mod's own entries
// ("type:load:where") adding, replacing or taking out the base game's, a land carrier whose riders aren't loadable
TEST("carrier table (round 575): the Balloon, [Modern] \"Carriers\" entries, set-down places")
{
    using wow::ObjOjd;
    namespace wm = wow::warmap;
    std::map<int, ObjOjd::UnitData> u;
    auto unit = [&](int type, int base, int moveClass, int battleUnits) {
        ObjOjd::UnitData d; d.category = 1; d.baseType = base; d.moveClass = moveClass; d.battleUnits = battleUnits; u[type] = d; };
    unit(25, 25, 4, 1);     // Observation Balloon
    unit(26, 25, 4, 1);     // its second grade (the base type's entry)
    unit(28, 28, 0, 1);     // Construction Vehicle
    unit(1, 1, 0, 5);       // Armoured Lorry
    unit(17, 17, 0, 1);     // a one-unit land counter
    using G = std::vector<wm::CarryItem>;
    wm::CarryRules r;
    CHECK(wm::CarrierTable(r).empty());                                         // nothing carries by default
    CHECK(!wm::GroupCarried(u, G{ { 25, 1 }, { 17, 1 } }, r));
    r.balloons = true;
    CHECK(wm::GroupCarried(u, G{ { 25, 1 }, { 17, 1 } }, r));                   // a Balloon carries 1
    CHECK(wm::GroupCarried(u, G{ { 26, 1 }, { 17, 1 } }, r));                   // its later grades too
    CHECK(!wm::GroupCarried(u, G{ { 25, 1 }, { 1, 1 } }, r));                   // not 5 lorries
    { const auto t1 = wm::CarrierTable(r); CHECK(wm::FindCarrier(t1, 25) && wm::FindCarrier(t1, 25)->where == wm::SetDownLand); }
    // the entries: type:load:where, apart by commas or spaces; bad ones skipped
    const auto e = wm::ParseCarriers("28:2:any, 25:3:shore 19:0 x:1 30:9 31:1:sky 32:1");
    CHECK_EQ(e.size(), size_t(4));
    if (e.size() == 4)
    {
        CHECK(e[0].base == 28 && e[0].load == 2 && e[0].where == wm::SetDownAnywhere);
        CHECK(e[1].base == 25 && e[1].load == 3 && e[1].where == wm::SetDownShore);
        CHECK(e[2].base == 19 && e[2].load == 0);
        CHECK(e[3].base == 32 && e[3].load == 1 && e[3].where == wm::SetDownLand);
    }
    r.boats = true;
    r.extra = e;
    const auto t = wm::CarrierTable(r);
    CHECK(wm::FindCarrier(t, 19) == nullptr);                                   // load 0 takes the Ironclad out
    CHECK(wm::FindCarrier(t, 25) && wm::FindCarrier(t, 25)->load == 3);         // the entry replaces the menu's
    CHECK(wm::GroupCarried(u, G{ { 25, 1 }, { 17, 3 } }, r));
    // a land carrier: carries, and is never carried itself
    CHECK(!wm::Loadable(u, { 28, 1 }, r) && wm::Loadable(u, { 28, 1 }));
    CHECK(wm::GroupCarried(u, G{ { 28, 1 }, { 17, 2 } }, r));
    CHECK(wm::ParseCarriers("").empty() && wm::ParseCarriers("0:1, 256:1, 5").empty());
}

// (round 573, V034-PLAN.md 5.10) the battle's start: each route's riding groups go aboard its carriers' units in
// order, each up to its load, whole groups only, never another route's carriers or the other side's
TEST("carrying in battle (round 573): riders aboard their own route's carriers, whole groups, up to each load")
{
    using wow::warmap::BoardGroup;
    std::vector<std::pair<size_t, size_t>> seats;
    // group 0: 3 Flying Machines (route 5); group 1: a Martian group of 3 that rode them; group 2: one more
    // group of 3 on route 5 with no room left; group 3: a group on route 6 with no carrier there
    std::vector<BoardGroup> groups = { { 5, false, true }, { 5, true, true }, { 5, true, true }, { 6, true, true } };
    std::vector<int> unitGroup = { 0, 0, 0, 1, 1, 1, 2, 2, 2, 3 };
    std::vector<int> unitLoad = { 1, 1, 1, 0, 0, 0, 0, 0, 0, 0 };
    std::vector<char> riding = wow::warmap::Board(groups, unitGroup, unitLoad, seats);
    CHECK(riding.size() == 4 && !riding[0] && riding[1] && !riding[2] && !riding[3]);
    CHECK_EQ(int(seats.size()), 3);
    CHECK(seats.size() == 3 && seats[0] == std::make_pair(size_t(0), size_t(3)) && seats[1] == std::make_pair(size_t(1), size_t(4)) &&
          seats[2] == std::make_pair(size_t(2), size_t(5)));
    // an Ironclad of load 2 takes two of a group of 2, both on the one boat
    groups = { { 7, false, true }, { 7, true, true } };
    riding = wow::warmap::Board(groups, { 0, 1, 1 }, { 2, 0, 0 }, seats);
    CHECK(riding[1] && seats.size() == 2 && seats[0].first == 0 && seats[1].first == 0);
    // the other side's carrier on the same route number takes none
    groups = { { 7, false, false }, { 7, true, true } };
    riding = wow::warmap::Board(groups, { 0, 1 }, { 2, 0 }, seats);
    CHECK(!riding[1] && seats.empty());
    // nothing carried, nothing aboard
    groups = { { 0, false, true }, { 0, false, true } };
    riding = wow::warmap::Board(groups, { 0, 1 }, { 1, 0 }, seats);
    CHECK(!riding[0] && !riding[1] && seats.empty());
}

// (round 569, V034-PLAN.md 5.7, "the homes' own strength") homestrength=H:M: each home's garrison in percent, 25-300,
// kept in the seed line only when not both 100 (so every line before reads the same)
TEST("homestrength: each home's own strength in the seed line (round 569)")
{
    auto s = wow::skirmish::Parse("v1 seed=ABCDEF kind=warmap faction=0 homestrength=150:50");
    CHECK(s.has_value());
    if (!s) return;
    CHECK_EQ(s->homeStrength[0], 150);
    CHECK_EQ(s->homeStrength[1], 50);
    CHECK(wow::skirmish::Describe(*s).find(" homestrength=150:50") != std::string::npos);
    auto clamped = wow::skirmish::Parse("v1 seed=ABCDEF kind=warmap homestrength=1000:5");
    CHECK(clamped && clamped->homeStrength[0] == 300 && clamped->homeStrength[1] == 25);
    auto plain = wow::skirmish::Parse("v1 seed=ABCDEF kind=warmap faction=0");
    CHECK(plain && plain->homeStrength[0] == 100 && plain->homeStrength[1] == 100);
    CHECK(wow::skirmish::Describe(*plain).find("homestrength") == std::string::npos);
}

// (round 570, V034-PLAN.md 5.5 / 5.9) mapgrow=N: made battle maps N% of the borrowed map's size, 100-200, kept in the
// seed line only with made lands and when not 100 (so every line before reads the same)
TEST("mapgrow: made battle maps larger than the borrowed ones, in the seed line (round 570)")
{
    auto s = wow::skirmish::Parse("v1 seed=ABCDEF kind=battle sector=22 lands=1 mapgrow=150");
    CHECK(s.has_value());
    if (!s) return;
    CHECK_EQ(s->mapGrow, 150);
    CHECK(wow::skirmish::Describe(*s).find(" mapgrow=150") != std::string::npos);
    auto again = wow::skirmish::Parse(wow::skirmish::Describe(*s));
    CHECK(again && again->mapGrow == 150);
    auto clamped = wow::skirmish::Parse("v1 seed=ABCDEF kind=battle sector=22 lands=1 mapgrow=900");
    CHECK(clamped && clamped->mapGrow == 200);
    auto low = wow::skirmish::Parse("v1 seed=ABCDEF kind=battle sector=22 lands=1 mapgrow=50");
    CHECK(low && low->mapGrow == 100);
    auto plain = wow::skirmish::Parse("v1 seed=ABCDEF kind=battle sector=22 lands=1");
    CHECK(plain && plain->mapGrow == 100);
    CHECK(wow::skirmish::Describe(*plain).find("mapgrow") == std::string::npos);
}

// (round 574, V034-PLAN.md 5.10) carry=F:B: a battle skirmish's attackers come carried, the flier's and the boat's
// loads in the seed line (0-5 each), so the record replays the same
TEST("carry: a battle skirmish's carrying loads in the seed line (round 574)")
{
    auto s = wow::skirmish::Parse("v2 seed=ABCDEF kind=battle faction=1 carry=1:2");
    CHECK(s.has_value());
    if (!s) return;
    CHECK_EQ(s->carryFliers, 1);
    CHECK_EQ(s->carryBoats, 2);
    CHECK(wow::skirmish::Describe(*s).find(" carry=1:2") != std::string::npos);
    auto clamped = wow::skirmish::Parse("v2 seed=ABCDEF kind=battle carry=9:-3");
    CHECK(clamped && clamped->carryFliers == 5 && clamped->carryBoats == 0);
    auto plain = wow::skirmish::Parse("v2 seed=ABCDEF kind=battle");
    CHECK(plain && plain->carryFliers == 0 && plain->carryBoats == 0);
    CHECK(wow::skirmish::Describe(*plain).find("carry") == std::string::npos);
    auto warmap = wow::skirmish::Parse("v2 seed=ABCDEF kind=warmap carry=2:2");     // (a battle's only)
    CHECK(warmap && wow::skirmish::Describe(*warmap).find("carry") == std::string::npos);
}

// (round 576, V034-PLAN.md 5.10) [Modern] "Carrying research": each side's Landers and Handling grades gate its
// Ironclads' and Flying Machines' carrying, the Landers' grades add to the boats' load, Handling's lower the drop chance
TEST("carrying research (round 576): grades gate the carriers, add load, lower the drop chance")
{
    namespace wm = wow::warmap;
    wm::CarryRules r;
    r.fliers = r.boats = true;
    CHECK(wm::DropChance(r, true) == 0 && wm::DropChance(r, false) == 0);              // off: no drops
    CHECK_EQ(wm::CarrierTable(r, true).size(), size_t(2));
    r.research = true;
    r.grades[0] = { 0, 0 };                                                            // the player's side: nothing yet
    r.grades[1] = { 3, 2 };                                                            // the other side's
    CHECK(wm::CarrierTable(r, true).empty());
    {
        const auto t = wm::CarrierTable(r, false);
        CHECK(wm::FindCarrier(t, wm::IroncladBase) && wm::FindCarrier(t, wm::IroncladBase)->load == 4);   // 2 + grades II, III
        CHECK(wm::FindCarrier(t, wm::FlyingMachineBase) && wm::FindCarrier(t, wm::FlyingMachineBase)->load == 1);
    }
    r.grades[0] = { 1, 1 };
    {
        const auto t = wm::CarrierTable(r, true);
        CHECK(wm::FindCarrier(t, wm::IroncladBase) && wm::FindCarrier(t, wm::IroncladBase)->load == 2);
    }
    CHECK_EQ(wm::DropChance(r, true), 30);
    CHECK_EQ(wm::DropChance(r, false), 15);
    r.grades[1].handling = 3;
    CHECK_EQ(wm::DropChance(r, false), 5);
    r.boatLoad = 5;
    r.grades[0].lander = 3;
    { const auto t = wm::CarrierTable(r, true); CHECK(wm::FindCarrier(t, wm::IroncladBase)->load == 5); }   // at most 5
    // the war map's room by side: the same counter carries for one side and not the other
    std::map<int, wow::ObjOjd::UnitData> u;
    wow::ObjOjd::UnitData ic; ic.category = 1; ic.baseType = 19; ic.moveClass = 3; ic.battleUnits = 1; u[19] = ic;
    r.grades[0] = { 0, 0 };
    CHECK(wm::CarryRoom(u, { 19, 1, true }, r) == 0 && wm::CarryRoom(u, { 19, 1, false }, r) == 5);
}

// (round 611, TASKLIST A6f) rails=N: a made earth's railways in its seed line, 0-100, written only when set
TEST("rails: a made earth's railways in the seed line (round 611)")
{
    auto s = wow::skirmish::Parse("v3 seed=9WDV-SQ5Z-MMZ0-N kind=multiverse sectors=12 lands=1 rails=50");
    REQUIRE(s.has_value());
    CHECK_EQ(s->rails, 50);
    CHECK(wow::skirmish::Describe(*s).find(" rails=50") != std::string::npos);
    auto again = wow::skirmish::Parse(wow::skirmish::Describe(*s));
    REQUIRE(again.has_value());
    CHECK_EQ(again->rails, 50);
    CHECK_EQ(wow::skirmish::Parse("v3 seed=9WDV-SQ5Z-MMZ0-N kind=multiverse sectors=12 rails=400")->rails, 100);
    auto plain = wow::skirmish::Parse("v3 seed=9WDV-SQ5Z-MMZ0-N kind=multiverse sectors=12");
    REQUIRE(plain.has_value());
    CHECK_EQ(plain->rails, 0);
    CHECK(wow::skirmish::Describe(*plain).find("rails") == std::string::npos);
}

// (round 640, docs/PROCEDURAL-MAPS.md) lands=5: the generator's version written with it (so the line plays the same
// once the generator changes), landmatch= only when off (1 its default), both read back
TEST("seed line: lands=5 with mapgen= and landmatch= (round 640)")
{
    auto b = wow::skirmish::Parse("v1 seed=ABCDEF kind=battle sector=22 lands=5");
    CHECK(b.has_value());
    if (!b) return;
    CHECK_EQ(b->lands, 5);
    CHECK_EQ(b->landMatch, 1);
    const std::string line = wow::skirmish::Describe(*b);
    CHECK(line.find(" lands=5") != std::string::npos);
    CHECK(line.find(" mapgen=" + std::to_string(wow::procmap::Version)) != std::string::npos);   // (round 641: the current generator)
    auto m = wow::skirmish::Parse("v3 seed=ABCDEF kind=multiverse sectors=8 lands=5 landmatch=0 mapgen=1");
    CHECK(m.has_value());
    if (!m) return;
    CHECK_EQ(m->landMatch, 0);
    CHECK_EQ(m->mapGen, 1);
    const std::string ml = wow::skirmish::Describe(*m);
    CHECK(ml.find(" landmatch=0") != std::string::npos);
    CHECK(ml.find(" mapgen=1") != std::string::npos);
    auto old = wow::skirmish::Parse("v3 seed=ABCDEF kind=multiverse sectors=8 lands=4");
    CHECK(old && wow::skirmish::Describe(*old).find("mapgen") == std::string::npos);   // the lines before as they were
}

// (round 655, the owner: "Switch the default") procedural battle maps the menus' default; the menu's own line carries
// mapgen= whatever its battle maps, so a line kept from before (lands=4, no mapgen=) is told from the remixed maps
// chosen since; a record's line (not the menu's) as before
TEST("seed line: procedural battle maps the default; the menu's line marked (round 655)")
{
    CHECK_EQ(wow::skirmish::DefaultLands, wow::skirmish::ProceduralLands);
    CHECK_EQ(wow::skirmish::OldDefaultLands, 4);
    auto four = wow::skirmish::Parse("v3 seed=ABCDEF kind=multiverse sectors=8 lands=4");
    CHECK(four.has_value());
    if (!four) return;
    CHECK(wow::skirmish::Describe(*four, true).find(" mapgen=") != std::string::npos);
    CHECK(wow::skirmish::Describe(*four).find(" mapgen=") == std::string::npos);
    auto battle = wow::skirmish::Parse("v2 seed=ABCDEF kind=battle lands=4");
    CHECK(battle && wow::skirmish::Describe(*battle, true).find(" mapgen=") != std::string::npos);
    auto back = wow::skirmish::Parse(wow::skirmish::Describe(*four, true));
    CHECK(back && back->lands == 4);
}

// (round 648, docs/PROCEDURAL-MAPS.md phase 13, "Make this sector again") sectorseed=: read, cleaned and written back in
// the sectors' order, only on a made earth with procedural battle maps; a sector's sub-seed changes its map's seed and
// no other's, and 0 leaves it as it was
TEST("seed line: sectorseed= makes one procedural sector's map again (round 648)")
{
    auto m = wow::skirmish::Parse("v3 seed=ABCDEF kind=multiverse sectors=8 lands=5 sectorseed=7:15,3:2,99:4,5:0,6:1000");
    CHECK(m.has_value());
    if (!m) return;
    CHECK_EQ(m->sectorSeeds, std::string("3:2,7:15"));
    CHECK_EQ(wow::skirmish::SectorSubSeed(*m, 3), 2);
    CHECK_EQ(wow::skirmish::SectorSubSeed(*m, 7), 15);
    CHECK_EQ(wow::skirmish::SectorSubSeed(*m, 4), 0);
    const std::string line = wow::skirmish::Describe(*m);
    CHECK(line.find(" sectorseed=3:2,7:15") != std::string::npos);
    auto back = wow::skirmish::Parse(line);
    CHECK(back && back->sectorSeeds == m->sectorSeeds);
    // not written on an earth whose battle maps aren't procedural
    auto four = wow::skirmish::Parse("v3 seed=ABCDEF kind=multiverse sectors=8 lands=4 sectorseed=3:2");
    CHECK(four && wow::skirmish::Describe(*four).find("sectorseed") == std::string::npos);
    // the seeds: 0 as before, each sub-seed its own, the same every time
    const uint64_t base = 0x123456789ABCDEFull;
    CHECK_EQ(wow::skirmish::WithSubSeed(base, 0), base);
    CHECK(wow::skirmish::WithSubSeed(base, 1) != base);
    CHECK(wow::skirmish::WithSubSeed(base, 1) != wow::skirmish::WithSubSeed(base, 2));
    CHECK_EQ(wow::skirmish::WithSubSeed(base, 2), wow::skirmish::WithSubSeed(base, 2));
    CHECK_EQ(wow::skirmish::SectorSeedsText(wow::skirmish::ParseSectorSeeds("2:5,2:0")), std::string(""));
}
