#include "core/Railways.h"
#include <cstdio>
#include <cstdlib>
// The war map's rules and tables (warmap/WarMapData.h, core/AStar.h), read from the original executable: checks
// that they agree with each other, and the calendar and route search the war map uses.
#include "core/ProcMap.h"
#include "warmap/Generate.h"
#include "warmap/EarthPaint.h"
#include "warmap/RealEarth.h"
#include <iterator>
#include <set>
#include "Test.h"
#include "core/AStar.h"
#include "core/ObjOjd.h"
#include "core/Archive.h"
#include "core/Fractal.h"
#include "core/StateSpace.h"
#include "core/SeedKeys.h"
#include <algorithm>
#include "core/LandMaker.h"
#include "core/Scenery.h"
#include "core/AiTable.h"
#include "core/AiOjd.h"
#include "core/OjdFile.h"
#include "core/TextOjd.h"
#include "core/Sprite.h"
#include "core/Bmp.h"
#include "core/Png.h"
#include <array>
#include "core/Campaign.h"
#include "warmap/WarMapData.h"

#include <filesystem>
#include <fstream>
#include <set>
#include <string>
#include <vector>

using namespace wow;
using namespace wow::warmap;

TEST("war map: every sector's waypoint is inside its bounds")
{
    for (int s = 1; s <= SectorCount; s++)
    {
        const auto p = Waypoint(s);
        const SectorInfo& b = Bounds(s);
        CHECK(p.x >= b.left && p.x <= b.right && p.y >= b.top && p.y <= b.bottom);
        CHECK(b.left < b.right && b.top < b.bottom && b.right <= MapWidth && b.bottom <= MapHeight);
    }
}

TEST("war map: sectors that share a border are neighbours both ways")
{
    for (int a = 1; a <= SectorCount; a++)
    {
        CHECK(!Adjacent(a, a));
        for (int b = 1; b <= SectorCount; b++) CHECK_EQ(Adjacent(a, b), Adjacent(b, a));
    }
    CHECK(!Adjacent(0, 1));
    CHECK(!Adjacent(1, 31));
}

TEST("war map: every land link joins two neighbours")
{
    for (int a = 1; a <= SectorCount; a++)
        for (int b = 1; b <= SectorCount; b++)
            if (LandLink(a, b)) CHECK(Adjacent(a, b));
}

TEST("war map: sector map values")
{
    CHECK_EQ(SectorOfValue(0), 0);
    CHECK_EQ(SectorOfValue(30), 30);
    CHECK_EQ(SectorOfValue(31), 0);
    CHECK_EQ(BorderOfValue(32), 1);
    CHECK_EQ(BorderOfValue(117), 86);
    CHECK_EQ(BorderOfValue(5), 0);
    CHECK_EQ(NameText(30), 0x020);          // "London"
}

TEST("calendar: hours carry into days, months and years (no leap years, as the game)")
{
    uint16_t d[6] = { 0, 0, 23, 27, 1, 1898 };    // 28 February 1898, 23:00
    AdvanceDate(d, 1);
    CHECK_EQ(d[2], uint16_t(0));
    CHECK_EQ(d[3], uint16_t(0));
    CHECK_EQ(d[4], uint16_t(2));                  // 1 March
    CHECK_EQ(d[0], uint16_t(1));
    uint16_t e[6] = { 0, 0, 12, 30, 11, 1898 };   // 31 December 1898, noon
    AdvanceDate(e, 24);
    CHECK_EQ(e[3], uint16_t(0));
    CHECK_EQ(e[4], uint16_t(0));
    CHECK_EQ(e[5], uint16_t(1899));
}

TEST("calendar: route arrival labels, each side's way")
{
    const uint16_t now[6] = { 0, 0, 9, 3, 8, 1898 };   // 4 September 1898, 09:00
    auto month = [](int m) { const char* names[] = { "Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec" }; return std::string(names[m]); };
    CHECK_EQ(ArrivalText(now, 6.0f, true, month), std::string("03pm"));
    CHECK_EQ(ArrivalText(now, 30.0f, true, month), std::string("03pm 5 Sep"));
    CHECK_EQ(ArrivalText(now, 36.0f, false, month), std::string("1.50"));
}

TEST("route search: the shortest way on a small graph")
{
    // 1 - 2 - 3 - 4 in a line, and a costly shortcut 1 - 4
    auto next = [](int id) { std::vector<int> n; if (id > 1) n.push_back(id - 1); if (id < 4) n.push_back(id + 1); if (id == 1) n.push_back(4); if (id == 4) n.push_back(1); return n; };
    auto cost = [](int a, int b) { return (a == 1 && b == 4) || (a == 4 && b == 1) ? 100 : 10; };
    auto goal = [](int id, int) { return id == 4; };
    const std::vector<int> path = AStarSearch(1, 4, cost, next, goal, 1000);
    const std::vector<int> want = { 1, 2, 3, 4 };
    CHECK(path == want);
}

TEST("route search: nothing when there's no way")
{
    auto next = [](int id) { return id == 1 ? std::vector<int>{ 2 } : std::vector<int>{ 1 }; };
    auto cost = [](int, int) { return 1; };
    auto goal = [](int id, int) { return id == 9; };
    CHECK(AStarSearch(1, 9, cost, next, goal, 1000).empty());
}

TEST("route search: every sector reaches London over its neighbours")
{
    auto next = [](int s) { std::vector<int> n; for (int b = 1; b <= SectorCount; b++) if (Adjacent(s, b)) n.push_back(b); return n; };
    auto cost = [](int, int) { return 1; };
    auto goal = [](int s, int) { return s == 30; };
    std::set<int> islands;
    for (int s = 1; s <= SectorCount; s++)
        if (AStarSearch(s, 30, cost, next, goal, 1000).empty()) islands.insert(s);
    // by land, only the sectors the sea cuts off can't: the islands (Landlocked() is false and they have no land way)
    for (int s : islands) CHECK(next(s).empty() || s == 30);
}

TEST("campaign: each side's faction")
{
    // the regular game: the other side the other faction
    CHECK(FactionOf(Campaign::Regular, true, 0) == Faction::Human);
    CHECK(FactionOf(Campaign::Regular, true, 1) == Faction::Martian);
    CHECK(FactionOf(Campaign::Regular, false, 1) == Faction::Human);
    // a civil war: both the player's
    CHECK(OtherFaction(Campaign::HumanCivilWar, true) == Faction::Human);
    CHECK(OtherFaction(Campaign::MartianCivilWar, false) == Faction::Martian);
    // owner codes as the regular game keeps them
    CHECK_EQ(OwnerCode(true, 0), 0);
    CHECK_EQ(OwnerCode(true, 1), 1);
    CHECK_EQ(OwnerCode(false, 0), 1);
    CHECK_EQ(OwnerCode(false, 1), 0);
    CHECK(!IsCivilWar(Campaign::Regular) && IsCivilWar(Campaign::HumanCivilWar));
}

TEST("unit table: the other side's copy takes the Enemy armour modifiers")
{
    ObjOjd::UnitData human, martian;
    human.armourFaction = 0;
    martian.armourFaction = 1;
    human.armourRaw = martian.armourRaw = 100;
    ObjOjd::ArmourModifiers m;
    m.humanFriend = 2.0f; m.humanEnemy = 1.0f; m.martianFriend = 3.0f; m.martianEnemy = 1.5f;
    const auto other = ObjOjd::OtherSideUnits({ { 1, human }, { 2, martian } });
    // the regular game: the copy gives what the one table did for the other side's faction
    CHECK_EQ(ObjOjd::Armour(martian, true, m), 150);
    CHECK_EQ(ObjOjd::Armour(other.at(2), true, m), 150);
    CHECK_EQ(ObjOjd::Armour(human, false, m), 100);
    CHECK_EQ(ObjOjd::Armour(other.at(1), false, m), 100);
    // a civil war: the player's faction on the other side is the enemy
    CHECK_EQ(ObjOjd::Armour(human, true, m), 200);
    CHECK_EQ(ObjOjd::Armour(other.at(1), true, m), 100);
    CHECK_EQ(ObjOjd::Armour(martian, false, m), 300);
    CHECK_EQ(ObjOjd::Armour(other.at(2), false, m), 150);
}

// (round 369, docs/MULTIVERSE.md) a Multiverse earth: the same from the same seed, and its tables whole
TEST("multiverse: an earth from a seed is the same each time, each sector whole, its graph one piece")
{
    auto a = wow::warmap::GenerateEarth(0x4F2A91C300002ull, 7), b = wow::warmap::GenerateEarth(0x4F2A91C300002ull, 7);
    REQUIRE(a->count == 7);
    CHECK(a->sectorMap == b->sectorMap);
    CHECK(a->links.size() == b->links.size());
    CHECK(a->humanHome != a->martianHome);
    CHECK(a->land[size_t(a->humanHome)] == 30);
    CHECK(a->land[size_t(a->martianHome)] == 3);
    std::set<int> lands;
    for (int s = 1; s <= a->count; s++)
    {
        lands.insert(a->land[size_t(s)]);
        // the waypoint inside its own sector, the bounds round it
        const auto& w = a->info[size_t(s - 1)];
        CHECK_EQ(int(a->sectorMap[size_t(w.ay) * MapWidth + size_t(w.ax)]), s);
        const auto& r = a->info[size_t(s)];
        CHECK(r.left <= w.ax && w.ax <= r.right && r.top <= w.ay && w.ay <= r.bottom);
        CHECK(!a->names[size_t(s)].empty());
        for (int n : a->neighbours[size_t(s)]) if (n > 0) CHECK(n <= a->count);
        for (int t = 1; t <= a->count; t++) CHECK_EQ(a->adjacent[size_t(s)][size_t(t)], a->adjacent[size_t(t)][size_t(s)]);
    }
    CHECK(int(lands.size()) == a->count);
    // every sector reached from the first, by the ways the route finder knows
    std::set<int> seen{ 1 };
    std::vector<int> q{ 1 };
    for (size_t i = 0; i < q.size(); i++)
        for (const auto& l : a->routeLinks)
            for (auto [x, y] : { std::pair{ l.a, l.b }, std::pair{ l.b, l.a } })
                if (x == q[i] && seen.insert(y).second) q.push_back(y);
    CHECK(int(seen.size()) == a->count);
    // the original's earth when none is set
    CHECK(Count() == SectorCount);
    CHECK(!Geo().generated);
}

// (round 371) an earth of islands on a wider canvas: every sector still reached (by land or by sea), the canvas and
// the mini-map's fit as asked, and the line that makes it read back the same
TEST("multiverse: islands on a wide canvas are joined by sea, the earth's size and mini-map kept")
{
    wow::warmap::EarthSettings e;
    e.seed = 0x77AA00112233ull;
    e.sectors = 16;
    e.width = 2600;
    e.height = 1400;
    e.islands = 80;
    e.land = 30;
    auto a = wow::warmap::GenerateEarth(e);
    CHECK_EQ(a->width, 2600);
    CHECK_EQ(a->height, 1400);
    CHECK(a->sectorMap.size() == size_t(2600) * 1400);
    CHECK(a->miniScale >= 26.0 && a->miniX == 0 && a->miniY > 0);
    std::set<int> seen{ 1 };
    std::vector<int> q{ 1 };
    for (size_t i = 0; i < q.size(); i++)
        for (const auto& l : a->routeLinks)
            for (auto [x, y] : { std::pair{ l.a, l.b }, std::pair{ l.b, l.a } })
                if (x == q[i] && seen.insert(y).second) q.push_back(y);
    CHECK(int(seen.size()) == a->count);
    auto line = wow::skirmish::Parse("v3 seed=0000-0000-0000-1 kind=multiverse sectors=16 width=2600 height=1400 land=30 islands=80 rough=70");
    REQUIRE(line.has_value());
    const auto back = wow::warmap::EarthOf(*line);
    CHECK(back.width == 2600 && back.height == 1400 && back.land == 30 && back.islands == 80 && back.rough == 70 && back.sectors == 16);
    CHECK(wow::skirmish::Describe(*line).find("islands=80") != std::string::npos);
}

// (round 372, docs/MULTIVERSE.md "Battle maps") a made battle map reads back as the game's own files: its heights,
// every half cell a patch inside the file, and its patches drawable rows
#include "core/LandMaker.h"
#include "core/TerrainView.h"
// (round 621, core/MapRepairs.h) sector 22's hole: the nine sunken vertices raised to the ridge's, once
#include "core/MapRepairs.h"
TEST("maprepairs: land22's hole filled once, other maps untouched")
{
    std::vector<uint8_t> cls(0x44 + size_t(176) * 176 + 64, 0);
    cls[0] = 176;
    cls[4] = 176;
    for (size_t i = 0; i < size_t(176) * 176; i++) cls[0x44 + i] = 240;
    const int hole[9][2] = { { 73, 149 }, { 74, 149 }, { 75, 148 }, { 75, 149 }, { 76, 148 }, { 76, 149 }, { 77, 148 }, { 78, 148 }, { 80, 148 } };
    for (const auto& v : hole) cls[0x44 + size_t(v[0]) * 176 + size_t(v[1])] = 1;
    const std::vector<uint8_t> atm;
    auto other = cls;
    CHECK(wow::maprepairs::Repair("LAND21.CLS", other, atm).empty());
    CHECK(other == cls);
    auto fixed = cls;
    CHECK(!wow::maprepairs::Repair("maps\\land22.cls", fixed, atm).empty());
    for (const auto& v : hole) CHECK_EQ(int(fixed[0x44 + size_t(v[0]) * 176 + size_t(v[1])]), 253);
    size_t changed = 0;
    for (size_t i = 0; i < cls.size(); i++) changed += cls[i] != fixed[i];
    CHECK_EQ(changed, size_t(9));
    auto again = fixed;
    CHECK(wow::maprepairs::Repair("LAND22.CLS", again, atm).empty());
    CHECK(again == fixed);
}

#include "core/LargerMinimaps.h"
#include "core/Ffuh.h"

// (round 622, core/LargerMinimaps.h) the original game's Larger Minimaps: a mini-map doubled pixel for pixel, swapped
// into a KAT! archive and back to the same bytes, and an entry that is neither copy (a mod's) left alone
TEST("minimaps: larger ones swapped into the archive and back, byte for byte")
{
    wow::IndexedImage small;
    small.width = 5;
    small.height = 3;
    for (int i = 0; i < 15; i++) small.pixels.push_back(uint8_t(i % 4 == 0 ? 0 : 10 + i));
    const std::vector<uint8_t> regular = wow::ffuh::Compress(wow::EncodeSprite(small));
    const std::vector<uint8_t> big = wow::minimaps::Doubled(regular);
    CHECK(wow::ffuh::IsCompressed(big));
    const wow::IndexedImage two = wow::Sprite(wow::ffuh::Decompress(big)).Decode();
    CHECK_EQ(two.width, 10);
    CHECK_EQ(two.height, 6);
    for (int y = 0; y < 6; y++)
        for (int x = 0; x < 10; x++) CHECK_EQ(int(two.pixels[size_t(y * 10 + x)]), int(small.pixels[size_t(y / 2 * 5 + x / 2)]));
    CHECK(wow::minimaps::IsMinimap("maps\\hmin07.spr"));
    CHECK(!wow::minimaps::IsMinimap("HMINXX.SPR"));
    CHECK(!wow::minimaps::IsMinimap("LAND07.CLS"));

    namespace fs = std::filesystem;
    const fs::path dir = fs::temp_directory_path() / "wow-minimaps-test";
    fs::remove_all(dir);
    fs::create_directories(dir);
    wow::IndexedImage changed = small;
    changed.pixels[7] = 99;
    const std::vector<uint8_t> mod = wow::ffuh::Compress(wow::EncodeSprite(changed));
    const std::vector<uint8_t> other = { 1, 2, 3, 4 };
    const std::vector<uint8_t> archive = wow::WriteKat({ { "HMIN01.SPR", regular }, { "MMIN01.SPR", mod }, { "LAND01.ATM", other } });
    {
        std::ofstream f(dir / "MAPS.WoW", std::ios::binary);
        f.write(reinterpret_cast<const char*>(archive.data()), std::streamsize(archive.size()));
    }
    // the loose regular copies, as a release has them in MAPS; MMIN01's archive entry is a mod's, not its regular
    auto write = [&](const fs::path& p, const std::vector<uint8_t>& bytes) {
        std::ofstream o(p, std::ios::binary);
        o.write(reinterpret_cast<const char*>(bytes.data()), std::streamsize(bytes.size()));
    };
    write(dir / "HMIN01.SPR", regular);
    write(dir / "MMIN01.SPR", regular);
    const wow::minimaps::Swap on = wow::minimaps::SwapArchive(dir / "MAPS.WoW", true, dir, dir / "extra" / "larger");
    CHECK_EQ(on.swapped, 1);
    CHECK_EQ(on.left, 1);
    CHECK_EQ(on.kept, 0);
    {
        wow::Archive a(dir / "MAPS.WoW");
        CHECK(a.Read(0, true) == big);
        CHECK(a.Read(1, true) == mod);
        CHECK(a.Read(2, true) == other);
    }
    CHECK(fs::exists(dir / "extra" / "larger" / "HMIN01.SPR"));
    CHECK_EQ(wow::minimaps::SwapArchive(dir / "MAPS.WoW", true, dir, dir / "extra" / "larger").swapped, 0);
    CHECK_EQ(wow::minimaps::SwapArchive(dir / "MAPS.WoW", false, dir, dir / "extra" / "larger").swapped, 1);
    std::ifstream f(dir / "MAPS.WoW", std::ios::binary);
    const std::vector<uint8_t> back((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
    f.close();
    CHECK(back == archive);
    // (round 623) no loose regular copy left and the archive holding the larger one: put back halved, the same picture
    fs::remove(dir / "HMIN01.SPR");
    write(dir / "MAPS.WoW", wow::WriteKat({ { "HMIN01.SPR", big } }));
    CHECK_EQ(wow::minimaps::SwapArchive(dir / "MAPS.WoW", false, dir, dir / "extra" / "larger").swapped, 1);
    {
        wow::Archive a(dir / "MAPS.WoW");
        const wow::IndexedImage again = wow::Sprite(wow::ffuh::Decompress(a.Read(0, true))).Decode();
        CHECK_EQ(again.width, 5);
        CHECK(again.pixels == small.pixels);
    }
    CHECK(fs::exists(dir / "HMIN01.SPR"));
    fs::remove_all(dir);
}

#include "core/Package.h"
#include "core/Skirmish.h"
// (round 649, docs/PROCEDURAL-MAPS.md phase 13) Pack for the original game with a lands=5 line: each sector's map
// made from the seed (the sector's sub-seed, the line's generator), the original's size and ways in, and written back
// into MAPS.WoW with its own scenery list
TEST("package: procedural maps packed for the original game (round 649)")
{
    wow::landmaker::Land land = wow::landmaker::MakeLand(0x649ull, 61, 61, 0);
    wow::landmaker::Ground ground;
    ground.width = ground.height = 1200;
    ground.texels.assign(size_t(1200) * 1200, 40);
    ground.water.assign(ground.texels.size(), 0);
    const auto cls = wow::landmaker::WriteCls(land, ground, 7, 1);
    const auto atm = wow::landmaker::WriteAtm(land);
    const wow::Terrain src = wow::Terrain::Load(cls, atm);
    const uint64_t earth = 0xE649ull;
    wow::package::Procedural p;
    // the request: the original's size and cell, the sector's seed, the coast as the war map's, its ways in
    wow::procmap::Request q = wow::package::ProceduralRequest(earth, 3, src, false, p);
    CHECK_EQ(q.width, 61);
    CHECK_EQ(q.height, 61);
    CHECK_EQ(q.cell, int32_t(src.header[9]));
    CHECK_EQ(q.seed, wow::package::SectorSeed(earth, 3));
    CHECK(q.coastal);
    CHECK_EQ(q.version, wow::procmap::Version);
    CHECK(q.sites.empty());                                 // no AI.ojd, no sites
    CHECK(!wow::package::ProceduralRequest(earth, 3, src, true, p).coastal);
    CHECK(wow::package::ProceduralRequest(earth, 3, src, true, p).boatEntries.empty());
    // mapgen= clamped to the generators there are; sectorseed= changes only its own sector's seed
    p.version = 99;
    CHECK_EQ(wow::package::ProceduralRequest(earth, 3, src, false, p).version, wow::procmap::Version);
    p.version = 1;
    CHECK_EQ(wow::package::ProceduralRequest(earth, 3, src, false, p).version, 1);
    p.version = 0;
    p.sectorSeeds = "3:2";
    CHECK_EQ(wow::package::ProceduralRequest(earth, 3, src, false, p).seed, wow::skirmish::WithSubSeed(wow::package::SectorSeed(earth, 3), 2));
    CHECK_EQ(wow::package::ProceduralRequest(earth, 4, src, false, p).seed, wow::package::SectorSeed(earth, 4));
    // a broken AI.ojd keeps no sites and doesn't stop the pack
    p.aiOjd = { 1, 2, 3 };
    CHECK(wow::package::ProceduralRequest(earth, 3, src, false, p).sites.empty());
    p.aiOjd.clear();
    p.sectorSeeds.clear();
    // the pack: every sector on the one map (made once, the first's), packed again; the same both times
    std::vector<std::pair<std::string, std::vector<uint8_t>>> entries{
        { "LAND01.CLS", wow::ffuh::Compress(cls) }, { "LAND01.ATM", wow::ffuh::Compress(atm) }, { "OTHER.BIN", { 1, 2, 3 } } };
    auto pack = [&] {
        return wow::package::PackMaps(entries, earth, [](int) { return std::string("maps\\land01.cls"); },
                                      [](int) { return false; }, {}, {}, &p);
    };
    const wow::package::Result a = pack(), b = pack();
    CHECK_EQ(a.sectors, 1);
    CHECK(a.notes.empty());
    CHECK(a.maps == b.maps);
    CHECK_EQ(a.scenery.size(), size_t(1));
    CHECK(a.scenery.count(1));
    // MAPS.WoW holds the map made from sector 1's seed
    const wow::procmap::Made made = wow::procmap::Make(wow::package::ProceduralRequest(earth, 1, src, false, p));
    namespace fs = std::filesystem;
    const fs::path file = fs::temp_directory_path() / "wowtests-procpack.wow";
    {
        std::ofstream out(file, std::ios::binary);
        out.write(reinterpret_cast<const char*>(a.maps.data()), std::streamsize(a.maps.size()));
    }
    {
        wow::Archive arc(file);
        CHECK(wow::ffuh::Decompress(arc.Read(0, true)) == made.cls);
        CHECK(wow::ffuh::Decompress(arc.Read(1, true)) == made.atm);
        CHECK(made.cls != cls);
    }
    fs::remove(file);
    CHECK(a.scenery.at(1) == wow::WriteScenery(made.scenery));
}

// (round 619, core/MapRepairs.h) a map's own patches repainted in place: the texels asked for changed where they're
// drawn, everything else in the file as it was, and a second pass that changes nothing changes no byte
TEST("landmaker: RepaintCls changes the texels asked for and nothing else")
{
    wow::landmaker::Land land = wow::landmaker::MakeLand(0x619ull, 41, 33, 0);
    wow::landmaker::Ground ground;
    ground.width = 800;
    ground.height = 800;
    ground.texels.resize(size_t(800) * 800);
    ground.water.assign(ground.texels.size(), 0);
    uint32_t r = 12345;
    for (auto& v : ground.texels) { r = r * 1103515245u + 12345u; v = uint8_t(20 + ((r >> 16) % 50)); }
    const auto cls = wow::landmaker::WriteCls(land, ground, 7, 1);
    const auto atm = wow::landmaker::WriteAtm(land);
    const wow::Terrain t = wow::Terrain::Load(cls, atm);
    const wow::landmaker::Ground before = wow::landmaker::GroundImage(t);
    auto inside = [](int x, int y) { return x >= 200 && x < 400 && y >= 100 && y < 300; };
    int changed = 0, shared = 0;
    const auto out = wow::landmaker::RepaintCls(cls, t, [&](int x, int y, uint8_t was) -> uint8_t {
        return inside(x, y) && was == 30 ? uint8_t(200) : was;
    }, &changed, &shared);
    CHECK(changed > 0);
    CHECK(out.size() > cls.size());
    CHECK(std::equal(cls.begin(), cls.begin() + 0x44 + std::ptrdiff_t(t.header[15]), out.begin()));     // header, heights, patch map
    const wow::Terrain u = wow::Terrain::Load(out, atm);
    const wow::landmaker::Ground after = wow::landmaker::GroundImage(u);
    CHECK_EQ(after.width, before.width);
    CHECK_EQ(after.height, before.height);
    size_t wrong = 0, turned = 0;
    for (int y = 0; y < before.height; y++)
        for (int x = 0; x < before.width; x++)
        {
            const size_t i = size_t(y) * size_t(before.width) + size_t(x);
            const uint8_t want = inside(x, y) && before.texels[i] == 30 ? 200 : before.texels[i];
            if (after.texels[i] != want) wrong++;
            turned += after.texels[i] == 200;
        }
    CHECK(turned > 0);
    if (shared == 0) CHECK_EQ(wrong, size_t(0));
    int again = 0;
    const auto twice = wow::landmaker::RepaintCls(out, u, [&](int x, int y, uint8_t was) -> uint8_t {
        return inside(x, y) && was == 30 ? uint8_t(200) : was;
    }, &again);
    CHECK_EQ(again, 0);
    CHECK(twice == out);
}

TEST("landmaker: a made land's CLS reads back whole, its patches inside the file")
{
    wow::landmaker::Land land = wow::landmaker::MakeLand(0x51EEDull, 61, 47, 25);
    // a tiny ground to paint from: land texels 5, water texels 9, half and half
    wow::landmaker::Ground ground;
    ground.width = 400;
    ground.height = 400;
    ground.texels.assign(size_t(400) * 400, 5);
    ground.water.assign(ground.texels.size(), 0);
    for (size_t i = 0; i < ground.texels.size(); i++) if ((i % 400) >= 200) { ground.texels[i] = 9; ground.water[i] = 1; }
    const auto cls = wow::landmaker::WriteCls(land, ground, 7);
    const auto atm = wow::landmaker::WriteAtm(land);
    const wow::Terrain t = wow::Terrain::Load(cls, atm);
    CHECK_EQ(t.width, 61);
    CHECK_EQ(t.height, 47);
    CHECK(t.heights == land.heights);
    const wow::TerrainTiles tiles = wow::TerrainTiles::Load(t);
    CHECK(tiles.map.size() == size_t(60 * 2) * 46);
    size_t drawn = 0;
    bool inside = true;
    for (uint16_t m : tiles.map)
    {
        if (m == 0xFFFF) continue;
        drawn++;
        if (m >= tiles.offsets.size() || tiles.offsets[m] + 4 > tiles.patches.size()) inside = false;
    }
    CHECK(inside);
    CHECK(drawn > tiles.map.size() * 9 / 10);
    // a water cell's texels are the water's, a land cell's the land's
    bool water = false, landT = false;
    for (size_t k = 0; k < tiles.offsets.size(); k++)
    {
        const uint8_t* p = &tiles.patches[tiles.offsets[k]];
        if (p[1] && p[5] > 0) { if (p[6] == 9) water = true; if (p[6] == 5) landT = true; }
    }
    CHECK(water && landT);
}

// (round 376, the package for the original game) the writers it uses read back as they were written
TEST("package: a KAT! archive, a sprite and a scenery list written read back the same")
{
    namespace fs = std::filesystem;
    std::vector<wow::KatEntry> entries{ { "HMIN01.SPR", { 1, 2, 3 } }, { "LAND01.ATM", std::vector<uint8_t>(100, 7) }, { "ABCDEFGHIJKL", { 9 } } };
    const std::vector<uint8_t> kat = wow::WriteKat(entries);
    const fs::path file = fs::temp_directory_path() / "wowtests-package.wow";
    {
        std::ofstream out(file, std::ios::binary);
        out.write(reinterpret_cast<const char*>(kat.data()), std::streamsize(kat.size()));
    }
    {
        wow::Archive a(file);
        CHECK_EQ(int(a.Entries().size()), 3);
        CHECK(a.Read("LAND01.ATM") == entries[1].bytes);
        CHECK(a.Read("hmin01.spr") == entries[0].bytes);
        CHECK(a.Read("ABCDEFGHIJKL") == entries[2].bytes);
        CHECK_EQ(int(a.Entries()[0].offset), 8 + 44 * 3 + 32);
    }
    std::error_code ec;
    fs::remove(file, ec);

    wow::IndexedImage image;
    image.width = 300;
    image.height = 4;
    image.pixels.assign(1200, 0);
    for (size_t i = 0; i < image.pixels.size(); i++) image.pixels[i] = uint8_t(i < 600 ? 12 : (i % 7) * 30);
    const wow::IndexedImage back = wow::Sprite(wow::EncodeSprite(image)).Decode();
    CHECK_EQ(back.width, 300);
    CHECK(back.pixels == image.pixels);

    std::vector<wow::SceneryObject> objects(3);
    objects[0].type = 0xD5; objects[0].x = 100; objects[0].y = 200;
    objects[1].type = 0xCF; objects[1].x = 5; objects[1].y = 6; objects[1].extra[0] = 1234;
    objects[2].type = 446; objects[2].x = 1; objects[2].y = 2; objects[2].extra[3] = 99;
    const auto read = wow::LoadScenery(wow::WriteScenery(objects));
    CHECK_EQ(int(read.size()), 3);
    CHECK_EQ(read[1].extra[0], 1234);
    CHECK_EQ(read[2].extra[3], 99);
    CHECK_EQ(read[0].y, 200);
}

// (round 378, docs/FRACTALS.md) Sieve's rulesets read and drawn: each family, and the earth made with one the same twice
TEST("fractal: every family reads and draws, and an earth with one is made the same each time")
{
    const char* const rulesets[] = {
        "sieve-fractal-v1\nlsystem 60\naxiom F\nrule F F+F--F+F\n",
        "sieve-fractal-v1\nsubstitution\naxiom 1\nrule 0 000\nrule 1 101\n",
        "sieve-fractal-v3\nlsystem 90\nscale 0.707107\naxiom [A]|A\nrule A F\"[+A][-A]\n",
        "sieve-fractal-v4\nifs\nmap 0.5 0 0 0.5 0 0\nmap 0.5 0 0 0.5 0.5 0\nmap 0.5 0 0 0.5 0.25 0.5\n",
        "sieve-fractal-v4\nescape + ^ z 2 c\nview -0.5 0 4\n",
        "sieve-fractal-v5\nelementary 90\n",
        "sieve-fractal-v5\nlife B3/S23\nstart 010/001/111\n",
        "sieve-fractal-v6\nattractor\nx + - 1 * 1.4 ^ x 2 y\ny * 0.3 x\n",
        "sieve-fractal-v6\naggregate 7\n",
    };
    for (const char* text : rulesets)
    {
        std::string why;
        auto r = wow::fractal::Parse(text, &why);
        CHECK(r.has_value());
        if (!r) continue;
        const auto f = wow::fractal::Draw(*r, 64, 64);
        size_t lit = 0;
        for (uint8_t v : f.v) lit += v ? 1 : 0;
        CHECK(lit > 20);
        CHECK(wow::fractal::Draw(*r, 64, 64).v == f.v);
    }
    CHECK(!wow::fractal::Parse("sieve-fractal-v9\nifs\n").has_value());
    CHECK(!wow::fractal::Parse("not a fractal").has_value());
    // the Koch curve, grown twice: 4 x 4 drawn steps
    auto koch = wow::fractal::Parse(rulesets[0]);
    const std::string w = wow::fractal::Grow(*koch, 2);
    CHECK_EQ(int(std::count(w.begin(), w.end(), 'F')), 16);

    wow::fractal::SetTemplates({ { "koch", "Koch curve", "", rulesets[0] } });
    wow::warmap::EarthSettings e;
    e.seed = 0xF4AC7A1ull;
    e.sectors = 8;
    e.width = e.height = 800;
    e.fractal = "koch";
    e.fractalPower = 80;
    const auto a = wow::warmap::GenerateEarth(e), b = wow::warmap::GenerateEarth(e);
    CHECK(a->sectorMap == b->sectorMap);
    e.fractal.clear();
    CHECK(wow::warmap::GenerateEarth(e)->sectorMap != a->sectorMap);
    wow::fractal::SetTemplates({});
}

// (round 382) a sector's pull: grow= read and written back, and a grown sector taking more of the land
TEST("earth: a grown sector takes more land, and grow= reads back")
{
    const auto grow = wow::warmap::ParseGrow("3:150,7:60,x,2:999");
    CHECK_EQ(int(grow.size()), 3);
    CHECK_EQ(grow[2].percent, 400);
    CHECK(wow::warmap::GrowText(grow) == "3:150,7:60,2:400");
    wow::warmap::EarthSettings e;
    e.seed = 0x6E0Bull;
    e.sectors = 10;
    e.width = e.height = 800;
    const auto plain = wow::warmap::GenerateEarth(e);
    // the sector point 4 makes, and its pixels, plain and grown
    auto pixelsOf = [](const wow::warmap::Geography& g, int point) {
        int sector = 0;
        for (int s = 1; s <= g.count; s++) if (g.pointOf[size_t(s)] == point) sector = s;
        size_t n = 0;
        for (uint8_t l : g.labels) n += l == sector ? 1 : 0;
        return n;
    };
    e.grow = { { 4, 250 } };
    const auto grown = wow::warmap::GenerateEarth(e);
    CHECK(pixelsOf(*grown, 4) > pixelsOf(*plain, 4) * 2);
}

// (round 383) a sector dragged out to sea becomes an island of its own; the land's pull changes the shares
TEST("earth: a point moved to sea raises an island that is wholly its sector; landpull changes the shares")
{
    wow::warmap::EarthSettings e;
    e.seed = 0x15A4Dull;
    e.sectors = 10;
    e.width = e.height = 900;
    e.moves = { { 3, 60, 840 } };       // (the far corner: deep sea)
    const auto g = wow::warmap::GenerateEarth(e);
    int sector = 0;
    for (int s = 1; s <= g->count; s++) if (g->pointOf[size_t(s)] == 3) sector = s;
    CHECK(sector > 0);
    size_t mine = 0, round = 0;
    for (int y = 790; y < 890; y++)
        for (int x = 10; x < 110; x++)
        {
            const int l = g->labels[size_t(y) * 900 + size_t(x)];
            if (l > 0 && l <= 30) { round++; mine += l == sector ? 1 : 0; }
        }
    CHECK(round > 500);
    CHECK(mine == round);
    wow::warmap::EarthSettings p;
    p.seed = 0x15A4Dull;
    p.sectors = 10;
    p.width = p.height = 900;
    const auto plain = wow::warmap::GenerateEarth(p);
    p.landPull = 100;
    CHECK(wow::warmap::GenerateEarth(p)->labels != plain->labels);
}

// (round 390, Phase 1) a border's own roughness: edges= read and written back, a straightened border changing only
// the pixels near it
TEST("earth: edges= sets one border's roughness and reads back")
{
    const auto edges = wow::warmap::ParseEdges("3:7:90,x,2:2:5,4:1:999");
    CHECK_EQ(int(edges.size()), 2);
    CHECK_EQ(edges[1].rough, 100);
    CHECK(wow::warmap::EdgesText(edges) == "3:7:90,4:1:100");
    wow::warmap::EarthSettings e;
    e.seed = 0xED6Eull;
    e.sectors = 10;
    e.width = e.height = 800;
    e.rough = 100;
    const auto plain = wow::warmap::GenerateEarth(e);
    // two sectors that meet: the first land-to-land border the plain earth has
    int a = 0, b = 0;
    for (size_t i = 0; i + 1 < plain->labels.size() && !a; i++)
    {
        const int l = plain->labels[i], r = plain->labels[i + 1];
        if (l > 0 && l <= 30 && r > 0 && r <= 30 && l != r) { a = plain->pointOf[size_t(l)]; b = plain->pointOf[size_t(r)]; }
    }
    CHECK(a != b);
    e.edges = { { a, b, 0 } };
    const auto straight = wow::warmap::GenerateEarth(e);
    CHECK(straight->labels != plain->labels);
    // (round 392) a:b:r:f, the earth's fractal along that border alone
    const auto bent = wow::warmap::ParseEdges("3:7:90:50,2:5:10");
    CHECK_EQ(bent[0].fractal, 50);
    CHECK_EQ(bent[1].fractal, 0);
    CHECK(wow::warmap::EdgesText(bent) == "3:7:90:50,2:5:10");
    wow::fractal::SetTemplates({ { "koch", "Koch curve", "", "sieve-fractal-v1\nlsystem 60\naxiom F\nrule F F+F--F+F\n" } });
    e.fractal = "koch";
    e.fractalUse = 0;
    e.fractalPower = 1;     // (the land barely raised, so the bend is what changes)
    e.edges = { { a, b, 100, 0 } };
    const auto withFractal = wow::warmap::GenerateEarth(e);
    e.edges = { { a, b, 100, 100 } };
    CHECK(wow::warmap::GenerateEarth(e)->labels != withFractal->labels);
    wow::fractal::SetTemplates({});
}

// (round 393, the owner: "translate to new format") shape=original: the land the original's sector map's, a point in
// each of its sectors, the line read and written back
TEST("earth: shape=original takes the land and sectors from the original's map")
{
    auto line = wow::skirmish::Parse("v3 seed=1 kind=multiverse sectors=30 shape=original");
    CHECK(line.has_value() && line->shape == 1);
    CHECK(wow::skirmish::Describe(*line).find("shape=original") != std::string::npos);
    // a stand-in for the original's: 800 x 900, two sectors side by side on a rectangle of land
    const int w = 800, h = 900;
    std::vector<uint8_t> labels(size_t(w) * h, 0);
    for (int y = 200; y < 700; y++)
        for (int x = 150; x < 650; x++) labels[size_t(y) * w + size_t(x)] = x < 400 ? 1 : 2;
    wow::warmap::SetOriginalShape(w, h, labels);
    wow::warmap::EarthSettings e = wow::warmap::EarthOf(*line);
    const auto g = wow::warmap::GenerateEarth(e);
    CHECK_EQ(g->width, w);
    CHECK_EQ(g->height, h);
    size_t same = 0, landHere = 0;
    for (size_t i = 0; i < labels.size(); i++)
    {
        const bool l = g->labels[i] > 0 && g->labels[i] <= 30;
        landHere += l ? 1 : 0;
        same += (l == (labels[i] > 0)) ? 1 : 0;
    }
    CHECK(landHere > 0);
    CHECK(same > labels.size() * 99 / 100);
    // the points of sectors 1 and 2 in their own halves
    CHECK(g->points[0].first < 400 && g->points[1].first >= 400);
}

// (round 394, TASKLIST A5) every key a seed line can carry is explained (the earth editor's This seed, explained), in
// all five languages
TEST("seed keys: every key of a full line has its explanation")
{
    auto s = wow::skirmish::Parse("v3 seed=1 kind=multiverse sectors=12 width=900 height=900 land=40 islands=5 rough=60 lands=1 "
                                  "moves=1:2:3 cut=2 grow=3:150 landpull=50 shape=original edges=1:2:30:25 fractal=koch fpower=60 fuse=2 paint=100:120:30:0 drawn=ABC-12ef");
    CHECK(s.has_value());
    const std::string line = wow::skirmish::Describe(*s, true);
    size_t keys = 0;
    for (size_t at = 0; at < line.size();)
    {
        const size_t end = std::min(line.find(' ', at), line.size());
        const std::string token = line.substr(at, end - at);
        const size_t eq = token.find('=');
        const std::string key = eq == std::string::npos ? token.substr(0, 1) : token.substr(0, eq);
        const wow::seedkeys::Key* k = wow::seedkeys::Find(key.c_str());
        CHECK(k != nullptr);
        if (k) for (const char* t : k->text) CHECK(t && *t);
        keys++;
        at = end + 1;
    }
    CHECK(keys >= 30);
}

// (round 423, TASKLIST R1b: the seeds fine-tuned before the release) every key of a battle's and a war map's full
// line explained too, in all five languages; and every number pushed past its range, both ways, read back inside the
// range its explanation gives (or left to the seed, -1, or the original's 0), so no hand-edited line reaches the game
// out of bounds
TEST("seed keys: every kind's keys explained; every number kept to its range")
{
    for (const char* text : { "v2 seed=7 kind=battle faction=1 civil=1 defends=0 sector=12 from=3 hour=5 size=2 base=1 gen=2,3 per=4 attack=150 garrison=80",
                              "v2 seed=7 kind=warmap faction=0 civil=0 hour=9 size=1 gen=1,2 balance=3" })
    {
        auto s = wow::skirmish::Parse(text);
        CHECK(s.has_value());
        if (!s) continue;
        const std::string line = wow::skirmish::Describe(*s, true);
        for (size_t at = 0; at < line.size();)
        {
            const size_t end = std::min(line.find(' ', at), line.size());
            const std::string token = line.substr(at, end - at);
            const size_t eq = token.find('=');
            const std::string key = eq == std::string::npos ? token.substr(0, 1) : token.substr(0, eq);
            const wow::seedkeys::Key* k = wow::seedkeys::Find(key.c_str());
            if (!k) std::printf("    unexplained key: %s\n", key.c_str());
            CHECK(k != nullptr);
            at = end + 1;
        }
    }
    struct Range { const char* key; const char* kind; int lo, hi; int (*get)(const wow::skirmish::Settings&); };
    using S = wow::skirmish::Settings;
    const Range ranges[] = {
        { "faction", "battle", 0, 1, [](const S& s) { return s.faction; } },
        { "civil", "battle", 0, 1, [](const S& s) { return s.civilWar; } },
        { "defends", "battle", 0, 1, [](const S& s) { return s.defends; } },
        { "sector", "battle", 1, 30, [](const S& s) { return s.sector; } },
        { "from", "battle", 0, 30, [](const S& s) { return s.from; } },
        { "hour", "battle", 0, 23, [](const S& s) { return s.hour; } },
        { "size", "battle", 0, 2, [](const S& s) { return s.size; } },
        { "base", "battle", 0, 2, [](const S& s) { return s.base; } },
        { "gen", "battle", 1, 3, [](const S& s) { return s.generation[0]; } },
        { "per", "battle", 1, 256, [](const S& s) { return s.perObject; } },
        { "balance", "warmap", 0, 3, [](const S& s) { return s.balance; } },
        { "attack", "battle", 25, 1000, [](const S& s) { return s.attack; } },
        { "garrison", "battle", 0, 1000, [](const S& s) { return s.garrison; } },
        { "sectors", "multiverse", wow::skirmish::MinSectors, wow::skirmish::MaxSectors, [](const S& s) { return s.sectors; } },
        { "width", "multiverse", 600, 4096, [](const S& s) { return s.width; } },
        { "height", "multiverse", 600, 4096, [](const S& s) { return s.height; } },
        { "land", "multiverse", 10, 80, [](const S& s) { return s.land; } },
        { "islands", "multiverse", 0, 100, [](const S& s) { return s.islands; } },
        { "rough", "multiverse", 1, 100, [](const S& s) { return s.rough; } },
        { "lands", "multiverse", 0, 5, [](const S& s) { return s.lands; } },   // (round 539: 3 its towns moved; round 640: 5 procedural)
        { "landmatch", "multiverse", 0, 1, [](const S& s) { return s.landMatch; } },     // (round 640)
        { "mapgen", "multiverse", 0, wow::procmap::Version, [](const S& s) { return s.mapGen; } },
        { "landpull", "multiverse", 0, 100, [](const S& s) { return s.landPull; } },
        { "fpower", "multiverse", 1, 100, [](const S& s) { return s.fractalPower; } },
        { "fuse", "multiverse", 0, 2, [](const S& s) { return s.fractalUse; } },
    };
    for (const Range& r : ranges)
    {
        CHECK(wow::seedkeys::Find(r.key) != nullptr);
        for (const char* value : { "99999", "-99999", "1000000000" })
        {
            const std::string text = std::string("v3 seed=7 kind=") + r.kind + " " + r.key + "=" + value;
            auto s = wow::skirmish::Parse(text);
            CHECK(s.has_value());
            if (!s) continue;
            const int v = r.get(*s);
            // inside the range, or the "drawn"/"the original's" values the key's explanation names
            const bool ok = (v >= r.lo && v <= r.hi) || v == -1 || v == 0;
            if (!ok) std::printf("    %s=%s read as %d (range %d-%d)\n", r.key, value, v, r.lo, r.hi);
            CHECK(ok);
        }
    }
}

// (round 404, TASKLIST A6) the sea and land brush: paint= read and written back; sea painted into the land and land into
// the sea, a painted island kept however small
TEST("earth: paint= paints sea into land and land into sea")
{
    const auto paints = wow::warmap::ParsePaints("100:120:30:0,x,50:60:20:1");
    CHECK_EQ(int(paints.size()), 2);
    CHECK(wow::warmap::PaintsText(paints) == "100:120:30:0,50:60:20:1");
    wow::warmap::EarthSettings e;
    e.seed = 0x9A1D7ull;
    e.sectors = 8;
    e.width = e.height = 800;
    const auto plain = wow::warmap::GenerateEarth(e);
    auto landAt = [](const wow::warmap::Geography& g, int x, int y) { const int l = g.labels[size_t(y) * 800 + size_t(x)]; return l > 0 && l <= 30; };
    CHECK(landAt(*plain, 400, 400));        // (the middle is land, the corner sea)
    CHECK(!landAt(*plain, 40, 40));
    e.paints = { { 400, 400, 25, 0 }, { 40, 40, 15, 1 } };
    const auto painted = wow::warmap::GenerateEarth(e);
    CHECK(!landAt(*painted, 400, 400));
    CHECK(landAt(*painted, 40, 40));
}

// (round 390) the README's banner shows the state space's two numbers: kept the same as the count, so when the
// possibilities change the banner is brought up to date with them
TEST("statespace: the README's banner has the counted numbers")
{
    double o = 0, e = 0;
    wow::statespace::Totals(wow::statespace::Rows(), o, e);
    auto grouped = [](long long n) {
        std::string d = std::to_string(n), out;
        for (size_t i = 0; i < d.size(); i++) { if (i && (d.size() - i) % 3 == 0) out += ','; out += d[i]; }
        return out;
    };
    std::ifstream in(std::string(WOWENGINE_SOURCE_DIR) + "/../README.md", std::ios::binary);
    const std::string readme((std::istreambuf_iterator<char>(in)), {});
    REQUIRE(!readme.empty());
    CHECK(readme.find("**10^" + grouped((long long)(o + 0.5)) + "**") != std::string::npos);
    CHECK(readme.find("**10^" + grouped((long long)(e + 0.5)) + "**") != std::string::npos);
    // (round 397) and the numbers written out in docs/statespace (tools/statespace_chart.py) have as many digits as the
    // count says: made again when the rows change
    for (const auto& [file, total] : { std::pair<const char*, double>{ "original.txt", o }, { "engine.txt", e } })
    {
        std::ifstream f(std::string(WOWENGINE_SOURCE_DIR) + "/docs/statespace/" + file);
        std::string title, digits;
        std::getline(f, title);
        std::getline(f, digits);
        CHECK(digits.rfind(grouped((long long)std::floor(total) + 1) + " digits", 0) == 0);
    }
    // (round 444) and docs/statespace/history.txt's last line is the count as it is now (and with 999 sectors)
    {
        std::ifstream h(std::string(WOWENGINE_SOURCE_DIR) + "/docs/statespace/history.txt");
        std::string line, last;
        while (std::getline(h, line)) if (!line.empty() && line[0] != '#') last = line;
        REQUIRE(!last.empty());
        long long round = 0, lo = 0, le = 0, le999 = 0;
        REQUIRE(std::sscanf(last.c_str(), "%lld %lld %lld %lld", &round, &lo, &le, &le999) == 4);
        double o999 = 0, e999 = 0;
        wow::statespace::Totals(wow::statespace::Rows(999), o999, e999);
        CHECK_EQ(lo, (long long)(o + 0.5));
        CHECK_EQ(le, (long long)(e + 0.5));
        CHECK_EQ(le999, (long long)(e999 + 0.5));
    }
    // the rows' exact factors and their powers of ten agree
    for (const auto& r : wow::statespace::Rows())
    {
        CHECK(std::abs(wow::statespace::LogOf(r.originalFactors) - r.original) < 1e-9);
        CHECK(std::abs(wow::statespace::LogOf(r.engineFactors) - r.engine) < 1e-9);
    }
}

TEST("pods: a made earth's landing sectors lie round its Martian home, a Multiverse game's only with the flag (round 437)")
{
    for (int sectors : { 2, 3, 7, 30 })
    {
        auto g = wow::warmap::GenerateEarth(0x4F2A91C300002ull, sectors);
        for (int s : g->podSectors)
        {
            CHECK(s >= 1 && s <= g->count);
            if (sectors > 2) CHECK(s != g->humanHome && s != g->martianHome);
        }
    }
    CHECK(wow::warmap::OriginalGeography().podSectors[0] == 2 && wow::warmap::OriginalGeography().podSectors[7] == 11);
    using namespace wow;
    CHECK(!HasPods(Campaign::Regular, CampaignFlags::Multiverse));
    CHECK(HasPods(Campaign::Regular, CampaignFlags::Multiverse | CampaignFlags::MultiversePods));
    CHECK(HasPods(Campaign::Regular, 0));
}

// (round 438, the owner: "the new map generation ... might all need looking over") many earths, every sector count:
// each the same twice, its homes apart, every sector whole, named, borrowing a battle map, reached by the route
// finder's ways, its neighbours and borders inside it, its pods' sectors its own
TEST("multiverse: a sweep of earths, every sector count, all whole and reachable")
{
    // four earths each run (an earth takes seconds); WOW_LONG_TESTS=1 sweeps four seeds over every count, 2-9 then 10-30
    // by fours (some 4 minutes)
    const bool longRun = std::getenv("WOW_LONG_TESTS") != nullptr;
    std::vector<std::pair<uint64_t, int>> cases{ { 0x1ull, 2 }, { 0xDEADBEEFCAFEull, 3 }, { 0x123456789ABCDEFull, 13 }, { 0x4F2A91C300002ull, 30 } };
    if (longRun)
    {
        cases.clear();
        for (uint64_t seed : { 0x1ull, 0x4F2A91C300002ull, 0xDEADBEEFCAFEull, 0x123456789ABCDEFull })
            for (int sectors = 2; sectors <= 30; sectors += (sectors < 10 ? 1 : 4)) cases.push_back({ seed, sectors });
    }
    int earths = 0;
    for (const auto& [seed, sectors] : cases)
        {
            auto a = wow::warmap::GenerateEarth(seed, sectors);
            REQUIRE(a->count == sectors);
            earths++;
            if (sectors == 3) CHECK(wow::warmap::GenerateEarth(seed, sectors)->sectorMap == a->sectorMap);
            CHECK(a->humanHome != a->martianHome);
            CHECK(a->humanHome >= 1 && a->humanHome <= sectors && a->martianHome >= 1 && a->martianHome <= sectors);
            std::vector<int> pixels(size_t(sectors) + 1, 0);
            for (uint8_t v : a->sectorMap) if (v >= 1 && v <= sectors) pixels[v]++;
            for (int s = 1; s <= sectors; s++)
            {
                CHECK(pixels[size_t(s)] > 0);                                   // every sector has ground
                CHECK(a->land[size_t(s)] >= 1 && a->land[size_t(s)] <= SectorCount);   // and a battle map to borrow
                CHECK(!a->names[size_t(s)].empty());
                const auto& w = a->info[size_t(s - 1)];
                CHECK_EQ(int(a->sectorMap[size_t(w.ay) * size_t(a->width) + size_t(w.ax)]), s);
                for (int n : a->neighbours[size_t(s)]) if (n > 0) CHECK(n <= sectors && n != s);
                for (int b : a->borders[size_t(s)]) if (b) CHECK(b + 31 <= 255);   // a border line's number, drawn as b + 31
            }
            for (int p : a->podSectors) CHECK(p >= 1 && p <= sectors);
            std::set<int> seen{ 1 };
            std::vector<int> q{ 1 };
            for (size_t i = 0; i < q.size(); i++)
                for (const auto& l : a->routeLinks)
                    for (auto [x, y] : { std::pair{ l.a, l.b }, std::pair{ l.b, l.a } })
                        if (x == q[i] && seen.insert(y).second) q.push_back(y);
            CHECK_EQ(int(seen.size()), sectors);
        }
    CHECK(earths == int(cases.size()));
}

// (round 438) made land is one piece for the ground units: every dry cell reached from every other, side to side
TEST("landmaker: made land is one piece for vehicles, pockets the water cuts off drowned or joined")
{
    for (uint64_t seed : { 1ull, 0xBAC6ull, 0x9E3779B97F4A7C15ull, 0x1234567ull })
        for (int water : { 18, 35, 55 })
        {
            const wow::landmaker::Land l = wow::landmaker::MakeLand(seed, 201, 251, water);
            const int cw = l.width - 1, ch = l.height - 1;
            // (crossable ground: dry and no steeper than the ATM's 5, as JoinLand counts it)
            auto ground = [&](int i) { const int t = l.atm[size_t(i)] & 15; return (t < 1 || t > 3) && (l.atm[size_t(i)] >> 4) <= 5; };
            // (and three cells wide, a vehicle's block)
            auto dry = [&](int i) {
                const int x = i % cw, y = i / cw;
                for (int dy = -1; dy <= 1; dy++)
                    for (int dx = -1; dx <= 1; dx++)
                        if (!ground(std::clamp(y + dy, 0, ch - 1) * cw + std::clamp(x + dx, 0, cw - 1))) return false;
                return true;
            };
            int total = 0;
            for (int i = 0; i < cw * ch; i++) if (dry(i)) total++;
            if (total == 0) continue;
            // the pieces: the largest holds nearly all; every other is a small hilltop among steep slopes (under 40
            // cells, kept as it is), never a pocket the water cut off of any size
            std::vector<char> seen(size_t(cw * ch), 0);
            int largest = 0, bigOthers = 0;
            for (int s0 = 0; s0 < cw * ch; s0++)
            {
                if (!dry(s0) || seen[size_t(s0)]) continue;
                std::vector<int> q{ s0 };
                seen[size_t(s0)] = 1;
                for (size_t k = 0; k < q.size(); k++)
                {
                    const int x = q[k] % cw, y = q[k] / cw;
                    for (auto [dx, dy] : { std::pair{ 1, 0 }, std::pair{ -1, 0 }, std::pair{ 0, 1 }, std::pair{ 0, -1 } })
                    {
                        const int nx = x + dx, ny = y + dy, j = ny * cw + nx;
                        if (nx >= 0 && ny >= 0 && nx < cw && ny < ch && !seen[size_t(j)] && dry(j)) { seen[size_t(j)] = 1; q.push_back(j); }
                    }
                }
                const int size = int(q.size());
                if (size > largest) { if (largest >= 40) bigOthers++; largest = size; }
                else if (size >= 40) bigOthers++;
            }
            // (what's left apart is at most one plateau the cliffs wall in, too steep for a short ramp, as the original's
            // own maps have: TASKLIST D2)
            CHECK(bigOthers <= 1);
            CHECK(largest * 100 > total * 85);
        }
}

// (round 441) the British Isles made again (shape=original, its 30 sectors): the original's homes, each sector its own
// battle map, the original's pod sectors and names, the borders its own
TEST("earth: shape=original keeps the original's homes, battle maps, pod sectors and names")
{
    const auto& o = wow::warmap::OriginalGeography();
    const bool standIn = true;      // (its own stand-in always, whatever an earlier test set)
    {
        // (the original's sector map comes from the game's files: a made stand-in, 6 columns of 5, numbered down each
        // column so the numbers don't run from the north, with border lines of 255 between the sectors as the
        // original's have)
        std::vector<uint8_t> labels(size_t(300) * 300, 0);
        for (int y = 20; y < 280; y++)
            for (int x = 20; x < 280; x++)
            {
                const int col = (x - 20) / 44, row = (y - 20) / 52;
                const bool line = (x - 20) % 44 == 0 || (y - 20) % 52 == 0;
                labels[size_t(y) * 300 + size_t(x)] = line ? uint8_t(255) : uint8_t(1 + col * 5 + row);
            }
        wow::warmap::SetOriginalShape(300, 300, labels);
    }
    wow::warmap::EarthSettings e;
    e.seed = 0x4F2A91C300002ull;
    e.sectors = 30;
    e.originalShape = true;
    const auto g = wow::warmap::GenerateEarth(e);
    CHECK_EQ(g->humanHome, 30);
    CHECK_EQ(g->martianHome, 3);
    for (int s = 1; s <= 30; s++) { CHECK_EQ(g->land[size_t(s)], s); CHECK(g->names[size_t(s)].empty()); }
    CHECK(g->podSectors == o.podSectors);
    // (round 441) the numbers the original's: each sector's waypoint in its own stand-in sector, and every sector
    // joined to its neighbours by land (the border lines are land)
    if (standIn)
        for (int s = 1; s <= 30; s++)
        {
            const auto& w = g->info[size_t(s - 1)];
            const int sx = w.ax * 300 / g->width, sy = w.ay * 300 / g->height;
            const int col = (sx - 20) / 44, row = (sy - 20) / 52;
            CHECK_EQ(1 + col * 5 + row, s);
            int n = 0;
            for (int b = 1; b <= 30; b++) n += g->adjacent[size_t(s)][size_t(b)];
            CHECK(n >= 2);
        }
}

// (round 451, the owner: "a simple drawing program ... the original untextured colour to sector map") an earth drawn
// by hand is made exactly as drawn: its sectors' pixels, their numbers, the borders between them; its picture read
// back from the colours it's saved in
TEST("drawn earth: made as drawn, its numbers kept, its picture read back")
{
    const int W = 700, H = 640;
    wow::warmap::DrawnShape d{ W, H, std::vector<uint8_t>(size_t(W) * H, 0) };
    for (int y = 60; y < H - 60; y++)
        for (int x = 60; x < W - 60; x++)
            d.labels[size_t(y) * W + size_t(x)] = y < 220 ? 3 : x < W / 2 ? 1 : 2;
    // the picture as the editor saves it, read back
    std::vector<uint32_t> picture(d.labels.size());
    for (size_t i = 0; i < picture.size(); i++) picture[i] = wow::warmap::DrawnColour(d.labels[i]);
    CHECK(wow::warmap::DrawnFromPicture(picture.data(), W, H).labels == d.labels);
    std::set<uint32_t> colours;
    for (int s = 0; s <= 30; s++) colours.insert(wow::warmap::DrawnColour(s));
    CHECK_EQ(colours.size(), size_t(31));
    // written as the editor writes it (paletted, its runs deflated) and read back the same, and small
    {
        std::array<uint32_t, 256> palette{};
        for (int v = 0; v < 256; v++) palette[size_t(v)] = wow::warmap::DrawnColour(std::min(v, 30)) & 0xFFFFFFu;
        const std::filesystem::path file = std::filesystem::temp_directory_path() / "wowengine-drawn-test.png";
        wow::WriteIndexedPng(file, d.labels.data(), W, H, palette.data(), false, true);
        std::ifstream in(file, std::ios::binary);
        const std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(in)), {});
        const wow::PngImage img = wow::DecodePng(bytes);
        CHECK_EQ(img.width, W);
        CHECK(wow::warmap::DrawnFromPicture(img.rgba.data(), img.width, img.height).labels == d.labels);
        CHECK(bytes.size() < size_t(W) * H / 20);
        std::error_code ec;
        std::filesystem::remove(file, ec);
    }
    wow::warmap::SetDrawnLoader([d](const std::string& name) -> std::optional<wow::warmap::DrawnShape> {
        if (name == "test-drawn") return d;
        return std::nullopt;
    });
    wow::warmap::EarthSettings e;
    e.seed = 77;
    e.sectors = 12;
    e.drawn = "test-drawn";
    e.moves = { { 0, 10, 10 } };     // (a made earth's edit: left out of a drawn one)
    auto g = wow::warmap::GenerateEarth(e);
    CHECK_EQ(g->count, 3);
    CHECK_EQ(g->width, W);
    CHECK_EQ(g->height, H);
    int wrong = 0;
    for (size_t i = 0; i < d.labels.size(); i++) if (g->labels[i] != d.labels[i]) wrong++;
    CHECK_EQ(wrong, 0);
    CHECK(g->adjacent[1][2] && g->adjacent[1][3] && g->adjacent[2][3]);
    // the same line twice, the same earth; the line keeps its picture's name
    auto again = wow::warmap::GenerateEarth(e);
    CHECK(again->labels == g->labels);
    auto s = wow::skirmish::Parse("v3 seed=7 kind=multiverse sectors=3 drawn=test-drawn");
    CHECK(s && s->drawn == "test-drawn");
    CHECK(wow::skirmish::Describe(*s).find("drawn=test-drawn") != std::string::npos);
    wow::warmap::SetDrawnLoader(nullptr);
    // without its picture, an earth made as any other
    CHECK(wow::warmap::GenerateEarth(e)->count >= 2);
}

TEST("command building: the capital's form in the side's own home only (round 625)")
{
    namespace wm = wow::warmap;
    // the original earth: as the game (0x43C990, 0x45F970), London's Parliament and the Martian Base in 30 and 3
    CHECK_EQ(wm::CommandBuilding(30, true), 278);
    CHECK_EQ(wm::CommandBuilding(3, false), 830);
    CHECK_EQ(wm::CommandBuilding(12, true), 58);
    CHECK_EQ(wm::CommandBuilding(30, false), 120);     // (the Martians in London build their own)
    CHECK_EQ(wm::CommandBuilding(3, true), 58);
    // a player's report: a sector on London's battle map that isn't the Humans' home offered only Parliament, which
    // nothing builds; a made earth's home elsewhere, sector 30 an ordinary one borrowing London's map
    auto g = std::make_shared<wm::Geography>(wm::OriginalGeography());
    g->generated = true;
    g->humanHome = 7; g->martianHome = 21;
    g->land[7] = 30; g->land[21] = 3; g->land[12] = 30; g->land[5] = 3; g->land[30] = 14; g->land[3] = 9;
    wm::SetGeography(g);
    CHECK_EQ(wm::CommandBuilding(12, true), 58);       // London's map, not the home: the Command Post
    CHECK_EQ(wm::CommandBuilding(30, true), 58);       // the number 30, not the home
    CHECK_EQ(wm::CommandBuilding(5, false), 120);      // the Grampians' map, not the home
    CHECK_EQ(wm::CommandBuilding(3, false), 120);
    CHECK_EQ(wm::CommandBuilding(7, true), 278);       // the homes keep their capitals
    CHECK_EQ(wm::CommandBuilding(21, false), 830);
    // a Parliament put on sector 12 before round 625 (London's plan copied) still counts there; not on a sector of
    // another map
    CHECK(wm::IsCommandBuilding(278, 12, true) && wm::IsCommandBuilding(58, 12, true));
    CHECK(!wm::IsCommandBuilding(278, 30, true) && wm::IsCommandBuilding(830, 5, false));
    CHECK(!wm::IsCommandBuilding(120, 21, false) && wm::IsCommandBuilding(830, 21, false));
    // the earth's capitals, whose loss ends the war, are its homes, not the numbers 30 and 3
    CHECK(wm::IsHome(7) && wm::IsHome(21) && !wm::IsHome(30) && !wm::IsHome(3));
    wm::SetGeography(nullptr);
    CHECK(wm::IsHome(30) && wm::IsHome(3) && !wm::IsHome(12) && !wm::IsHome(0));
    // the original earth: exactly the game's test (0x43C990), so a Communications Centre in sector 3 isn't the
    // Martians' command building there, nor a Command Post in London the Humans'
    CHECK(wm::IsCommandBuilding(830, 3, false) && !wm::IsCommandBuilding(120, 3, false));
    CHECK(wm::IsCommandBuilding(278, 30, true) && !wm::IsCommandBuilding(58, 30, true));
    CHECK(wm::IsCommandBuilding(58, 3) && wm::IsCommandBuilding(120, 30) && !wm::IsCommandBuilding(59, 12));
}

TEST("homes: each side's home put by hand, kept in the line")
{
    wow::warmap::EarthSettings e;
    e.seed = 4242;
    e.sectors = 10;
    auto plain = wow::warmap::GenerateEarth(e);
    CHECK(plain->humanHome != plain->martianHome);
    // both put by hand
    e.humanHome = 4; e.martianHome = 9;
    auto g = wow::warmap::GenerateEarth(e);
    CHECK_EQ(g->humanHome, 4);
    CHECK_EQ(g->martianHome, 9);
    CHECK_EQ(int(g->land[4]), 30);     // (the Humans' home borrows London's battle map, as the generator's did)
    CHECK_EQ(int(g->land[9]), 3);
    // only the Humans', on the generator's Martian home: the Martians take the one left
    e.humanHome = plain->martianHome; e.martianHome = 0;
    g = wow::warmap::GenerateEarth(e);
    CHECK_EQ(g->humanHome, plain->martianHome);
    CHECK_EQ(g->martianHome, plain->humanHome);
    // a number the earth hasn't: the generator's
    e.humanHome = 25; e.martianHome = 0;
    g = wow::warmap::GenerateEarth(e);
    CHECK_EQ(g->humanHome, plain->humanHome);
    // the line
    auto s = wow::skirmish::Parse("v3 seed=7 kind=multiverse sectors=10 homes=4:9");
    CHECK(s && s->humanHome == 4 && s->martianHome == 9);
    CHECK(wow::skirmish::Describe(*s).find("homes=4:9") != std::string::npos);
    CHECK_EQ(wow::warmap::EarthOf(*s).martianHome, 9);
    auto same = wow::skirmish::Parse("v3 seed=7 kind=multiverse sectors=10 homes=5:5");
    CHECK(same && same->humanHome == 5 && same->martianHome == 0);
    CHECK(wow::skirmish::Describe(*wow::skirmish::Parse("v3 seed=7 kind=multiverse sectors=10")).find("homes") == std::string::npos);
}

// ---- (round 455) the drawing's tools as functions (warmap/Drawing.h) and drawing scripts (warmap/DrawScript.h) ----
#include "warmap/Drawing.h"
#include "warmap/DrawScript.h"

namespace
{
    // an oval island cut into a 4 x 3 grid of sectors, 1-12, numbered in rows from the top left; the sea round it
    draw::Picture TestIsland()
    {
        draw::Picture p;
        p.w = 240; p.h = 180;
        p.labels.assign(size_t(p.w) * size_t(p.h), 0);
        for (int y = 0; y < p.h; y++)
            for (int x = 0; x < p.w; x++)
            {
                const double dx = (x - 120) / 110.0, dy = (y - 90) / 82.0;
                if (dx * dx + dy * dy <= 1) p.labels[size_t(y) * size_t(p.w) + size_t(x)] = uint8_t(1 + (x * 4 / p.w) + 4 * (y * 3 / p.h));
            }
        return p;
    }
    std::vector<bool> LandOf(const draw::Picture& p) { std::vector<bool> l; for (uint8_t v : p.labels) l.push_back(v != 0); return l; }
}

TEST("drawing: Add sector drops in one more, keeps the coast, and undoes exactly")
{
    draw::Picture p = TestIsland();
    const auto start = p.labels;
    const auto land = LandOf(p);
    draw::Jelly j;
    CHECK(j.StartAdd(p, 120, 90) == draw::Jelly::Started);
    CHECK(j.StartAdd(p, 2, 2) == draw::Jelly::NotLand);     // (refused; the earlier start is replaced by nothing)
    CHECK(j.StartAdd(p, 120, 90) == draw::Jelly::Started);
    draw::Stroke s;
    j.Run(p, s);
    CHECK(p.Count() == 13);
    CHECK(LandOf(p) == land);
    const auto mid = draw::Middles(p);
    double total = 0;
    for (int l = 1; l <= 13; l++) total += mid[size_t(l)].area;
    CHECK(mid[13].area > total / 13 * 0.5 && mid[13].area < total / 13 * 1.6);
    CHECK(draw::StrayPieces(p) <= 2);
    p.Swap(s);
    CHECK(p.labels == start);
}

TEST("drawing: Remove, Even out and Grow keep the land and the count they should")
{
    draw::Picture p = TestIsland();
    const auto land = LandOf(p);
    draw::Stroke s;
    draw::Jelly j;
    CHECK(j.StartRemove(p, 6) == draw::Jelly::Started);
    j.Run(p, s);
    CHECK(p.Count() == 11 && LandOf(p) == land);
    CHECK(j.StartEven(p) == draw::Jelly::Started);
    j.Run(p, s);
    const auto mid = draw::Middles(p);
    double most = 0, least = 1e9, total = 0;
    for (int l = 1; l <= 12; l++) if (mid[size_t(l)].area > 0) { most = std::max(most, mid[size_t(l)].area); least = std::min(least, mid[size_t(l)].area); total += mid[size_t(l)].area; }
    CHECK(most < total / 11 * 1.3 && least > total / 11 * 0.7);
    const double before = mid[1].area;
    CHECK(j.StartGrow(p, 1, 1.6) == draw::Jelly::Started);
    j.Run(p, s);
    CHECK(draw::Middles(p)[1].area > before * 1.3);
    CHECK(j.StartGrow(p, 6, 2) == draw::Jelly::NoSector);
}

TEST("drawing: a locked sector stays as it was through the jelly")
{
    draw::Picture p = TestIsland();
    p.locked[5] = true;
    std::vector<size_t> five;
    for (size_t i = 0; i < p.labels.size(); i++) if (p.labels[i] == 5) five.push_back(i);
    draw::Jelly j;
    draw::Stroke s;
    CHECK(j.StartAdd(p, 120, 90) == draw::Jelly::Started);
    j.Run(p, s);
    CHECK(j.StartEven(p) == draw::Jelly::Started);
    j.Run(p, s);
    size_t still = 0, now = 0;
    for (size_t i : five) still += p.labels[i] == 5;
    for (uint8_t v : p.labels) now += v == 5;
    CHECK(still == five.size() && now == five.size());
    CHECK(j.StartRemove(p, 5) == draw::Jelly::Locked);
}

TEST("drawing: MoveSector moves a sector's outline, its old place filled, undone exactly (round 484)")
{
    draw::Picture p = TestIsland();
    const std::vector<uint8_t> before = p.labels;
    const auto mid = draw::Middles(p);
    draw::Stroke s;
    CHECK(draw::MoveSector(p, s, 6, 6, 3));
    const auto after = draw::Middles(p);
    CHECK(after[6].area > 0);
    CHECK(std::abs(after[6].x - mid[6].x - 6) < 3);          // (moved about as far as asked)
    CHECK(p.Count() == 12);                                   // (every sector still drawn)
    int sea = 0, seaBefore = 0;
    for (size_t i = 0; i < before.size(); i++) { sea += p.labels[i] == 0; seaBefore += before[i] == 0; }
    CHECK(sea == seaBefore);                                  // (the coast as it was)
    p.Swap(s);
    CHECK(p.labels == before);
    p.locked[6] = true;
    draw::Stroke t;
    CHECK(!draw::MoveSector(p, t, 6, 4, 0));                  // (locked)
    CHECK(!draw::MoveSector(p, t, 40, 4, 0));                 // (not drawn)
    CHECK(t.empty());
}

TEST("drawing: Split halves a sector, Merge joins one with its home, Renumber goes by rows")
{
    draw::Picture p = TestIsland();
    draw::Stroke s;
    const int v = draw::Split(p, s, 6);
    CHECK(v == 13);
    const auto mid = draw::Middles(p);
    CHECK(std::abs(mid[6].area - mid[13].area) <= 1);
    p.homes = { 3, 7 };
    CHECK(draw::Merge(p, s, 3, 2));
    CHECK(p.homes[0] == 2 && p.Count() == 12);
    CHECK(!draw::Merge(p, s, 3, 2));      // (3 is gone)
    draw::Renumber(p, s);
    const auto after = draw::Middles(p);
    int highest = 0;
    for (int l = 1; l < 256; l++) if (after[size_t(l)].area > 0) highest = l;
    CHECK(highest == 12);                // (1-12, no gaps)
    CHECK(after[1].y < after[12].y);
    CHECK(p.homes[0] >= 1 && p.homes[0] <= 12);
}

// (round 567, V034-PLAN.md 5.9, the owner: "make sure that battle map to war map scales and ratios all make sense
// unless otherwise specified") mapscale=1 deals the borrowed battle maps by size; off, the earth is as it was
TEST("map scale (round 567, 5.9): mapscale=1 deals battle maps by sector size, the line kept, off as before")
{
    auto line = wow::skirmish::Parse("v3 seed=91 kind=multiverse sectors=24 mapscale=1");
    CHECK(line.has_value() && line->mapScale == 1);
    CHECK(wow::skirmish::Describe(*line).find("mapscale=1") != std::string::npos);
    wow::warmap::EarthSettings on = wow::warmap::EarthOf(*line);
    wow::warmap::EarthSettings off = on;
    off.mapScale = false;
    CHECK(on.mapScale);
    const auto a = wow::warmap::GenerateEarth(on), b = wow::warmap::GenerateEarth(off);
    // the same land and sectors, the homes the same; only which map each borrows
    CHECK(a->labels == b->labels);
    CHECK_EQ(a->humanHome, b->humanHome);
    CHECK_EQ(a->land[size_t(a->humanHome)], 30);
    // by size, the maps' areas follow the sectors' far closer: the summed distance from in proportion smaller
    auto spread = [](const wow::warmap::Geography& g) {
        double sum = 0;
        const auto r = wow::warmap::MapScales(g);
        for (size_t s = 1; s < r.size(); s++) if (r[s] > 0) sum += std::abs(std::log(r[s]));
        return sum;
    };
    CHECK(spread(*a) < spread(*b));
    CHECK(wow::warmap::FarFromScale(*a).size() <= wow::warmap::FarFromScale(*b).size());
    // the larger sector of any two (by a clear margin) never borrows the clearly smaller map, the homes aside
    const auto area = wow::warmap::SectorAreas(*a);
    int wrongWay = 0;
    for (int x = 1; x <= a->count; x++)
        for (int y = 1; y <= a->count; y++)
            if (x != a->humanHome && x != a->martianHome && y != a->humanHome && y != a->martianHome &&
                a->landlocked[size_t(x)] == a->landlocked[size_t(y)] && area[size_t(x)] > area[size_t(y)] * 2 &&
                wow::warmap::OriginalMapArea(a->land[size_t(x)]) * 2 < wow::warmap::OriginalMapArea(a->land[size_t(y)]))
                wrongWay++;
    CHECK_EQ(wrongWay, 0);
    // the sizes table is the original's: 30 maps, the smallest 7 and 28, the homes' the largest
    CHECK(wow::warmap::OriginalMapArea(7) == wow::warmap::OriginalMapArea(28));
    for (int o = 1; o <= 30; o++) CHECK(wow::warmap::OriginalMapArea(o) <= wow::warmap::OriginalMapArea(30) * 1.1 + 1);
}

// (round 566, V034-PLAN.md 5.8, the owner: "if you choose the original british isles map and try to pump it up with
// more sectors it tries to subdivide the original sectors accordingly to sub sectors, retaining the overall original
// shape"; "should be a new brush or button for breaking sectors down")
TEST("original shape past 30: sectors broken into parts inside the original's borders; Break up on the drawing")
{
    // Break up: a sector into 3, every part inside it, undone whole
    {
        draw::Picture p = TestIsland();
        const std::vector<uint8_t> before = p.labels;
        draw::Stroke s;
        CHECK_EQ(draw::BreakUp(p, s, 6, 3), 2);
        const auto mid = draw::Middles(p);
        CHECK(mid[13].area > 0 && mid[14].area > 0);
        size_t outside = 0;
        for (size_t i = 0; i < p.labels.size(); i++)
        {
            const bool part = p.labels[i] == 13 || p.labels[i] == 14 || p.labels[i] == 6;
            if (part ? before[i] != 6 : p.labels[i] != before[i]) outside++;
        }
        CHECK_EQ(outside, size_t(0));
        p.Swap(s);
        CHECK(p.labels == before);
        p.locked[6] = true;
        draw::Stroke t;
        CHECK_EQ(draw::BreakUp(p, t, 6, 2), 0);
    }
    // the stand-in for the original's (as the round 441 test's): 6 columns of 5
    std::vector<uint8_t> labels(size_t(300) * 300, 0);
    for (int y = 20; y < 280; y++)
        for (int x = 20; x < 280; x++)
        {
            const int col = (x - 20) / 44, row = (y - 20) / 52;
            const bool line = (x - 20) % 44 == 0 || (y - 20) % 52 == 0;
            labels[size_t(y) * 300 + size_t(x)] = line ? uint8_t(255) : uint8_t(1 + col * 5 + row);
        }
    wow::warmap::SetOriginalShape(300, 300, labels);
    wow::warmap::EarthSettings e;
    e.seed = 0x4F2A91C300002ull;
    e.sectors = 40;
    e.originalShape = true;
    const auto g = wow::warmap::GenerateEarth(e);
    CHECK_EQ(g->count, 40);
    CHECK_EQ(g->humanHome, 30);
    CHECK_EQ(g->martianHome, 3);
    for (int s = 1; s <= 30; s++) { CHECK_EQ(g->land[size_t(s)], s); CHECK(g->names[size_t(s)].empty()); }
    // every part's pixels inside the stand-in sector whose battle map it borrows (the border lines aside)
    std::array<int, 64> wrong{};
    for (int y = 0; y < g->height; y++)
        for (int x = 0; x < g->width; x++)
        {
            const int l = g->labels[size_t(y) * size_t(g->width) + size_t(x)];
            if (l < 1 || l > 40) continue;
            const int was = labels[size_t(y * 300 / g->height) * 300 + size_t(x * 300 / g->width)];
            if (was >= 1 && was <= 30 && was != g->land[size_t(l)]) wrong[size_t(l)]++;
        }
    for (int s = 31; s <= 40; s++)
    {
        CHECK(g->land[size_t(s)] >= 1 && g->land[size_t(s)] <= 30);
        CHECK(!g->names[size_t(s)].empty());
    }
    for (int s = 1; s <= 40; s++) CHECK_EQ(wrong[size_t(s)], 0);
    // the same line, the same earth
    CHECK(wow::warmap::GenerateEarth(e)->labels == g->labels);
}

TEST("drawing scripts: the same script and seed make the same earth; bad lines are named; one undo")
{
    const std::string script =
        "# a test\n"
        "keep 25\n"
        "add 50% 50%\n"
        "repeat 2 add random\n"
        "split random\n"
        "merge 1 2\n"
        "fly to the moon\n"
        "shake\n"
        "renumber\n"
        "home martian 4\n";
    draw::Picture a = TestIsland(), b = TestIsland();
    const auto start = a.labels;
    const auto ra = draw::RunScript(a, script, 7), rb = draw::RunScript(b, script, 7);
    CHECK(a.labels == b.labels);
    CHECK(ra.bad.size() == 1 && ra.bad[0] == 7);
    CHECK(ra.run == 8);
    CHECK(a.homes[1] == 4);
    CHECK(LandOf(a) == LandOf(TestIsland()));
    draw::Stroke undo = ra.stroke;
    a.Swap(undo);
    CHECK(a.labels == start && a.homes[1] == 0);
    CHECK(std::string(draw::ScriptWords()).find("repeat") != std::string::npos);
}

TEST("drawing: Smooth and Roughen keep the land; Mirror makes the halves alike (round 456)")
{
    draw::Picture p = TestIsland();
    const auto land = LandOf(p);
    draw::Stroke s;
    draw::Roughen(p, s, 120, 90, 60, 3);
    CHECK(LandOf(p) == land);
    CHECK(!s.empty());
    draw::Smooth(p, s, 120, 90, 60);
    CHECK(LandOf(p) == land);
    draw::RaggedDab(p, s, 120, 10, 12, 0, false);       // (the coast brush: sea, ragged)
    CHECK(p.At(120, 10) == 0);
    draw::Picture m = TestIsland();
    m.homes = { 1, 0 };
    draw::Stroke ms;
    CHECK(draw::Mirror(m, ms, false));
    bool alike = true;
    for (int y = 0; y < m.h; y++)
        for (int x = 0; x < m.w / 2; x++)
            alike &= (m.At(x, y) == 0) == (m.At(m.w - 1 - x, y) == 0);
    CHECK(alike);
    // the grid's left two columns of sectors (1, 2, 5, 6, 9, 10): 2, 6 and 10 touch the middle and stay one; 1, 5, 9
    // get mirrored copies, the right two columns' numbers given out again
    CHECK(m.Count() == 9);
    CHECK(m.homes[1] != 0 && m.homes[1] != 1);
    const auto one = draw::Middles(m)[1];
    CHECK(m.At(m.w - 1 - int(one.x), int(one.y)) == m.homes[1]);     // (the Martians' home the Humans' mirror)
    m.Swap(ms);
    CHECK(m.labels == TestIsland().labels && m.homes[1] == 0);
}

// (round 486, V034-PLAN.md 1.7j, docs/MODERN.md "Unit records") the battle map editor's Unit records and a mod's
// units.txt: a type's records changed by name, notes and unknown types or names left out
TEST("unit records: units.txt lines change a type's records by name")
{
    std::map<int, wow::ObjOjd::UnitData> units;
    wow::ObjOjd::UnitData tripod;
    tripod.faction = 1;
    tripod.armourRaw = 200;
    tripod.armourFaction = 1;
    tripod.visionRaw = 50;
    tripod.buildDays = 4.0f;
    units[12] = tripod;
    wow::ObjOjd::UnitData shed;     // no record 34: health is 100 until set, then its faction's
    shed.faction = 0;
    units[40] = shed;
    const int applied = wow::ObjOjd::ApplyUnitEdits(units,
        "; a note\r\n12 health 450   ; the tripod\r\n12 Sight 75\r\n12 build 2.5\r\n99 health 1\r\n12 wings 3\r\n40 health 300\r\n");
    CHECK_EQ(applied, 4);
    CHECK_EQ(units[12].armourRaw, 450);
    CHECK_EQ(units[12].visionRaw, 75);
    CHECK(units[12].buildDays == 2.5f);
    CHECK_EQ(units[40].armourRaw, 300);
    CHECK_EQ(units[40].armourFaction, 0);
    double v = 0;
    CHECK(wow::ObjOjd::GetUnitField(units[12], "health", v) && v == 450);
    CHECK(!wow::ObjOjd::GetUnitField(units[12], "wings", v));
    CHECK_EQ(int(wow::ObjOjd::UnitFieldNames().size()), 6);
}

// (round 487, V034-PLAN.md 1.9) the scenery the battle map editor placed, kept beside the save as text
TEST("placed scenery: written as type x y lines and read back, notes and bad lines left out")
{
    std::vector<wow::PlacedObject> placed(2);
    placed[0].type = 213; placed[0].x = 1200; placed[0].y = 860;
    placed[1].type = 272; placed[1].x = 40.7f; placed[1].y = 3000;
    const std::string text = wow::PlacedSceneryText(placed) + "; a note\r\nnonsense\r\n0 5 5\r\n";
    const auto back = wow::ParsePlacedScenery(text);
    REQUIRE(back.size() == 2);
    CHECK_EQ(back[0].type, 213);
    CHECK(back[0].x == 1200.0f && back[0].y == 860.0f);
    CHECK_EQ(back[1].type, 272);
    CHECK(back[1].x == 40.0f && back[1].y == 3000.0f);
}

TEST("AI tables: ai.txt's tweaks and weights written and read back, notes and bad lines left out")
{
    wow::AiEdits edits;
    edits.tweaks["AI Eff Threshold"] = 0.9;
    edits.tweaks["AI Frontline Attractor for Defences"] = 3;
    edits.weights[1] = 135;
    edits.weights[39] = 0;
    const std::string text = wow::AiEditsText(edits) + "; a note\r\nweight 0 5\r\ntweak no value\r\nnonsense\r\n";
    const wow::AiEdits back = wow::ParseAiEdits(text);
    REQUIRE(back.tweaks.size() == 2);
    CHECK(back.tweaks.at("AI Eff Threshold") == 0.9);
    CHECK(back.tweaks.at("AI Frontline Attractor for Defences") == 3.0);
    REQUIRE(back.weights.size() == 2);
    CHECK_EQ(back.weights.at(1), 135);
    CHECK_EQ(back.weights.at(39), 0);
}

TEST("texts: texts.txt's lines written and read back, new lines and backslashes kept, notes and bad lines left out")
{
    std::map<int, std::string> edits;
    edits[21] = "Heavy Lorry";
    edits[1500] = "Two\nlines\twith a \\ in";
    const std::string text = wow::TextEditsText(edits) + "; a note\r\nnonsense\r\n0 zero\r\n12\r\n";
    const auto back = wow::ParseTextEdits(text);
    REQUIRE(back.size() == 2);
    CHECK(back.at(21) == "Heavy Lorry");
    CHECK(back.at(1500) == "Two\nlines\twith a \\ in");
    CHECK(wow::TextUnescaped(wow::TextEscaped("a\\nb\n")) == "a\\nb\n");
}

TEST("AI editor: AI.ojd's records written back the same, sites and types added and taken away, the original's limits")
{
    wow::AiOjd doc;
    doc.records = { { 13, 0, { 1 } }, { 14, 1, { 1 } }, { 15, 2, { 31 } }, { 17, 0, { 50 } }, { 18, 1, { 7 } }, { 19, 2, { 40 } },
                    { 21, 3, { 0 } }, { 22, 4, { 1 } }, { 23, 5, { 50, 1000, 1200 } }, { 24, 6, { 451, 10, 20, 30, 40 } },
                    { 30, 3, { 1 } }, { 31, 4, { 2 } }, { 32, 5, { 52, 500, 600 } } };
    const std::vector<uint8_t> bytes = doc.Write();
    REQUIRE(bytes.size() == 13 * 5 + 2 * 10 + 6 + 10 + 6);
    const wow::AiOjd back = wow::AiOjd::Parse(bytes);
    CHECK(back.Write() == bytes);
    CHECK(back.Bytes(0) == "FF 0D 00 | 00 00 | 01 00");
    const auto types = back.Types();     // (round 578) kept: a check holding into a temporary failed on macOS
    REQUIRE(types.size() == 2);
    CHECK_EQ(types[1].type, 50);
    CHECK_EQ(types[1].strengthRecord, 5);
    CHECK_EQ(int(back.Sites(0, 1).size()), 2);
    CHECK_EQ(int(back.Sites(1, 2).size()), 1);
    CHECK(back.Problems(true).empty());

    wow::AiOjd edit = back;
    const size_t at = edit.AddSite(0, 1, 52, 7, 8, false);      // after sector 1's last site
    CHECK_EQ(int(at), 10);
    CHECK_EQ(int(edit.records[at].line), 25);
    CHECK_EQ(int(edit.Sites(0, 1).size()), 3);
    edit.AddSite(1, 9, 52, 1, 2, false);                         // a list it hasn't: its side and sector added
    CHECK_EQ(int(edit.Sites(1, 9).size()), 1);
    CHECK_EQ(int(edit.records.size()), 13 + 1 + 3);
    edit.RemoveSite(at);
    CHECK_EQ(int(edit.Sites(0, 1).size()), 2);
    const size_t t = edit.AddType(60, 3, 0);
    CHECK_EQ(int(t), 6);
    CHECK_EQ(int(edit.Types().size()), 3);
    edit.RemoveType(t);
    CHECK_EQ(int(edit.Types().size()), 2);

    edit.records[2].words[0] = 20000;                          // twice it isn't an i16
    edit.records[8].op = 6; edit.records[8].words = { 50, 1, 2, 3, 4 };   // two points for a turret
    CHECK_EQ(int(edit.Problems(true).size()), 2);
    CHECK(edit.Problems(false).empty());
    CHECK_THROWS(wow::AiOjd::Parse(std::vector<uint8_t>{ 0xFF, 1, 0, 9, 0 }));
}

TEST("TEXT, OBJ and SFX editors: one record core, each file's opcodes, groups, edits that keep the bytes, the limits")
{
    // TEXT.ojd: a text both sides show (id 5, "Hi"), its speech (sound 7), a Martian-only text past the table
    const std::vector<uint8_t> text = { 0xFF, 1, 0, 2, 0, 5, 0, 3, 0, 'H', 'i', 0,
                                        0xFF, 2, 0, 4, 0, 5, 0, 7, 0,
                                        0xFF, 3, 0, 0, 0, 0x40, 0x05, 1, 0, 0 };
    wow::OjdFile t = wow::OjdFile::Parse(wow::OjdFile::Text, text);
    REQUIRE(t.records.size() == 3);
    CHECK(t.Write() == text);
    CHECK(t.Values(0)[1] == "Hi");
    CHECK_EQ(t.Number(1, 1), 7);
    CHECK_EQ(int(t.RecordsOf(wow::OjdFile::TextId, 5).size()), 2);
    CHECK_EQ(int(t.Problems(true).size()), 1);                // id 1344: past 0-1332
    CHECK(t.Problems(false).empty());
    CHECK(t.SetValue(0, 1, "Hello"));                          // a longer string: its length written again
    CHECK_EQ(int(t.records[0].body.size()), 4 + 6);
    CHECK(t.Values(0)[1] == "Hello");
    CHECK(!t.SetValue(0, 0, "70000"));                         // not a u16
    CHECK(!t.SetValue(0, 0, "x"));
    CHECK(t.ProblemOf(1, true).empty());
    CHECK(t.SetValue(1, 1, "450"));                            // past SFX.ojd's sounds
    CHECK(!t.ProblemOf(1, true).empty());

    // SFX.ojd: type 3, sound 2, group 1, six samples (one too many), loops
    std::vector<uint8_t> sfx = { 0xFF, 1, 0, 0, 0, 3, 0, 0xFF, 2, 0, 1, 0, 2, 0, 0xFF, 3, 0, 17, 0, 1, 0 };
    for (int i = 0; i < 6; i++) { const uint8_t s[] = { 0xFF, 4, 0, 2, 0, 2, 0, uint8_t('a' + i), 0 }; sfx.insert(sfx.end(), s, s + 9); }
    const uint8_t loop[] = { 0xFF, 9, 0, 7, 0 };
    sfx.insert(sfx.end(), loop, loop + 5);
    wow::OjdFile f = wow::OjdFile::Parse(wow::OjdFile::Sfx, sfx);
    CHECK(f.Write() == sfx);
    CHECK_EQ(int(f.RecordsOf(wow::OjdFile::Sound, 2).size()), 9);
    CHECK_EQ(int(f.RecordsOf(wow::OjdFile::Setting, 0).size()), 1);
    CHECK_EQ(int(f.Problems(true).size()), 1);                // the sixth sample
    f.Remove(8);
    CHECK(f.Problems(true).empty());
    const size_t added = f.Insert(f.records.size() - 1, 18);   // on screen only: no values
    CHECK(f.records[added].body.empty());
    CHECK_THROWS(wow::OjdFile::Parse(wow::OjdFile::Sfx, std::vector<uint8_t>{ 0xFF, 1, 0, 12, 0 }));

    // OBJ.ojd: a unit type 1009 (past the table), its name text and scale; floats kept bit for bit
    const std::vector<uint8_t> obj = { 0xFF, 1, 0, 15, 0, 0xF1, 0x03, 0xFF, 2, 0, 21, 0, 33, 0, 0xFF, 3, 0, 25, 0, 0xCD, 0xCC, 0x8C, 0x3F };
    wow::OjdFile o = wow::OjdFile::Parse(wow::OjdFile::Obj, obj);
    CHECK(o.Write() == obj);
    CHECK_EQ(int(o.RecordsOf(wow::OjdFile::Unit, 1009).size()), 3);
    CHECK_EQ(int(o.Problems(true).size()), 1);
    CHECK(o.SetValue(2, 0, o.Values(2)[0]));
    CHECK(o.Write() == obj);
    CHECK(wow::OjdFile::Info(wow::OjdFile::Obj, 21).refKind == 'T');
    CHECK(o.Bytes(1) == "FF 02 00 / 15 00 / 21 00");
}

// (round 492, V034-PLAN.md 1.10, the owner: "if you try to draw twice at 30 sectors it can warn and then make a larger
// map than the original could handle") earths past the original's 30: up to the engine's 50, each sector whole, the
// sector map's values a byte (the sectors, then the borders after them), the graph one piece
TEST("multiverse: earths of 45 and 50 sectors, past the original's 30, their sector maps a byte")
{
    for (int n : { 45, 50 })
    {
        auto a = wow::warmap::GenerateEarth(0x51C7A9E200031ull + uint64_t(n), n);
        REQUIRE(a->count == n);
        CHECK_EQ(a->borderBase, n);
        std::set<int> values;
        for (uint8_t v : a->sectorMap) values.insert(v);
        for (int v : values) if (v > n) CHECK(v - a->borderBase <= 255 - n);
        for (int s = 1; s <= n; s++)
        {
            CHECK(values.count(s) == 1);
            const auto& w = a->info[size_t(s - 1)];
            CHECK_EQ(int(a->sectorMap[size_t(w.ay) * size_t(a->width) + size_t(w.ax)]), s);
            CHECK(a->land[size_t(s)] >= 1 && a->land[size_t(s)] <= SectorCount);     // a battle map of the original's each
            CHECK(!a->names[size_t(s)].empty());
            // every border value in the map is one of a sector's own borders
            for (int b : a->borders[size_t(s)]) if (b > 0) CHECK(b + a->borderBase <= 255);
        }
        std::set<int> seen{ 1 };
        std::vector<int> q{ 1 };
        for (size_t i = 0; i < q.size(); i++)
            for (const auto& l : a->routeLinks)
                for (auto [x, y] : { std::pair{ l.a, l.b }, std::pair{ l.b, l.a } })
                    if (x == q[i] && seen.insert(y).second) q.push_back(y);
        CHECK(int(seen.size()) == n);
        CHECK(a->humanHome != a->martianHome);
    }
    // an earth of 30 or fewer keeps the original's border values (HWMHI's, from 32)
    CHECK_EQ(wow::warmap::GenerateEarth(0x51C7A9E200031ull, 30)->borderBase, 31);
    // names past 30 aren't TEXT.ojd's (whose 33 on are other texts)
    CHECK_EQ(NameText(30), 0x002 + 30);
    CHECK(NameText(31) >= WideNameText);
}

// (round 492) the drawing: at the original's 30 a new sector is refused until the drawing has been told it's full
// (the screen's first warning), then it draws on up to the engine's 50
TEST("drawing: 30 sectors the original's most, then on to 50 once told")
{
    wow::warmap::draw::Picture p;
    p.w = 60; p.h = 10;
    p.labels.assign(600, 0);
    for (int s = 1; s <= 30; s++) p.labels[size_t(s)] = uint8_t(s);
    CHECK_EQ(p.Unused(), 0);
    p.most = wow::warmap::draw::MostSectors;
    CHECK_EQ(p.Unused(), 31);
    for (int s = 31; s <= 50; s++) p.labels[size_t(s)] = uint8_t(s);
    CHECK_EQ(p.Unused(), 0);
    CHECK_EQ(p.Count(), 50);
}

// (round 524, V034-PLAN.md 3.1a) a made earth's picture painted from its relief: the side's measured colours kept to
// (land on land, sea on sea, an outlier left out), the same earth the same picture, and the hills shaded (more than a
// handful of the land's colours used)
TEST("earth pictures: painted from the relief, the side's own colours only, the same each time")
{
    // a little "original": land of three greens and an odd red the sector map calls land once; sea of two blues
    wow::IndexedImage map{ 64, 64, std::vector<uint8_t>(64 * 64) }, sectors{ 64, 64, std::vector<uint8_t>(64 * 64) };
    std::array<uint32_t, 256> normal{};
    normal[10] = 0x305020; normal[11] = 0x407030; normal[12] = 0x50A040; normal[13] = 0xFF2020;
    normal[20] = 0x102040; normal[21] = 0x203060; normal[22] = 0xE08020;
    for (int i = 0; i < 64 * 64; i++)
    {
        const bool land = (i % 64) < 32;
        sectors.pixels[size_t(i)] = land ? 1 : 0;
        map.pixels[size_t(i)] = land ? uint8_t(10 + i % 3) : uint8_t(20 + i % 2);
    }
    for (int i = 0; i < 40; i++) { map.pixels[size_t(i * 64)] = 13; map.pixels[size_t(i * 64 + 40)] = 22; }
    const auto c = wow::warmap::MeasureColours(map, sectors, normal.data(), 32, 12, 200);
    CHECK(c.land.size() == 3);
    CHECK(c.sea.size() == 2);
    CHECK(std::find(c.land.begin(), c.land.end(), uint8_t(13)) == c.land.end());
    CHECK(std::find(c.sea.begin(), c.sea.end(), uint8_t(22)) == c.sea.end());
    CHECK(c.land.front() == 10);       // darkest first

    auto g = wow::warmap::GenerateEarth(0x4F2A91C300002ull, 7);
    const auto a = wow::warmap::PaintRelief(*g, c), b = wow::warmap::PaintRelief(*g, c);
    REQUIRE(a.size() == size_t(g->width) * size_t(g->height));
    CHECK(a == b);
    std::set<int> usedLand;
    bool kept = true;
    for (size_t i = 0; i < a.size(); i++)
    {
        const bool land = g->labels[i] != 0;
        const auto& set = land ? c.land : c.sea;
        if (std::find(set.begin(), set.end(), a[i]) == set.end()) kept = false;
        if (land) usedLand.insert(a[i]);
    }
    CHECK(kept);
    CHECK(usedLand.size() == 3);
}

// (round 525, 3.1b) rivers: every pixel of land drains to the sea, a hollow doesn't stop the flow: a valley walled by
// high ridges on three sides drains out through its mouth on the left, all of it, the hollow included
TEST("earth pictures: drainage reaches the sea from every pixel of land, through hollows too")
{
    const int w = 22, h = 7;
    std::vector<float> height(size_t(w * h), 0);
    std::vector<uint8_t> land(size_t(w * h), 0);
    for (int y = 1; y < 6; y++)
        for (int x = 1; x < 21; x++)
        {
            const size_t i = size_t(y * w + x);
            land[i] = 1;
            const bool ridge = y == 1 || y == 5 || x == 20;
            height[i] = ridge ? 1000.0f : float(x) * 2.0f - ((x >= 9 && x <= 11) ? 15.0f : 0.0f);
        }
    const auto acc = wow::warmap::Drainage(height, land, w, h);
    uint64_t mouth = 0;
    for (int y = 2; y <= 4; y++) mouth += acc[size_t(y * w + 1)];
    CHECK(mouth >= 3 * 19);                     // (the valley's 57 pixels leave through its mouth)
    for (int y = 2; y <= 4; y++)
        for (int x = 1; x < 20; x++) CHECK(acc[size_t(y * w + x)] >= 1);
    CHECK(acc[size_t(3 * w + 10)] >= 2);        // (the hollow takes what flows into it, and passes it on)
}

// (round 526, 3.3a) a side's colours as a file: written out and read back the same, a key colour set, a bad line said
TEST("earth pictures: the colours file written, read back and overriding the measured")
{
    wow::warmap::EarthColours c;
    for (int i = 0; i < 256; i++) c.rgb[size_t(i)] = uint32_t(i) * 0x010101u;
    c.land = { 10, 40, 90 }; c.landCount = { 5, 9, 2 };
    c.sea = { 3, 7 }; c.seaCount = { 4, 4 };
    const std::string text = wow::warmap::ColoursText(c);
    wow::warmap::EarthColours d = c;
    d.land = { 1 }; d.sea = { 2 };
    CHECK(wow::warmap::ApplyColoursText(d, text).empty());
    CHECK(d.land == c.land);
    CHECK(d.sea == c.sea);
    CHECK(wow::warmap::KeysOf(d).plains == *d.plains);
    CHECK(wow::warmap::ColoursText(d) == text);
    const std::string why = wow::warmap::ApplyColoursText(d, "# a remark\nhills #123456\nland 0 300\nfog 1\n");
    CHECK(wow::warmap::KeysOf(d).hills == 0x123456u);
    CHECK(why.find("line 3") != std::string::npos);
    CHECK(why.find("line 4") != std::string::npos);
    CHECK(d.land == c.land);        // (the bad line changed nothing)
}

// (round 527, 3.3b) the colour brush: tint= read and written the same, kept by the settings line, and a disc's
// colour reaching only its own pixels
TEST("earth pictures: painted colours kept in the line and only inside their circles")
{
    const auto tints = wow::warmap::ParseTints("100:200:40:3C6E2E,5:6:7:eaeaee,bad,1:2:0:000000");
    REQUIRE(tints.size() == 2);
    CHECK(tints[1].rgb == 0xEAEAEEu);
    CHECK(wow::warmap::TintsText(tints) == "100:200:40:3C6E2E,5:6:7:EAEAEE");
    auto s = wow::skirmish::Parse("v3 seed=4F2A-91C3-0000-2 kind=multiverse sectors=7 tint=100:200:40:3C6E2E");
    REQUIRE(s.has_value());
    CHECK(s->tint == "100:200:40:3C6E2E");
    CHECK(wow::skirmish::Describe(*s).find(" tint=100:200:40:3C6E2E") != std::string::npos);

    wow::warmap::EarthColours c;
    for (int i = 0; i < 256; i++) c.rgb[size_t(i)] = uint32_t(i) * 0x010101u;
    for (int i = 1; i < 255; i += 2) c.land.push_back(uint8_t(i));
    for (int i = 2; i < 255; i += 2) c.sea.push_back(uint8_t(i));
    c.land.push_back(255); c.landCount.assign(c.land.size(), 1); c.seaCount.assign(c.sea.size(), 1);
    c.rgb[255] = 0xFFFFFF;
    auto g = wow::warmap::GenerateEarth(0x4F2A91C300002ull, 7);
    wow::warmap::ReliefLook plain, painted;
    plain.dither = painted.dither = 0;
    const int cx = g->info[1].ax, cy = g->info[1].ay;       // (sector 1's waypoint: on land)
    painted.tints.push_back({ cx, cy, 30, 0xFFFFFF });
    const auto a = wow::warmap::PaintRelief(*g, c, plain), b = wow::warmap::PaintRelief(*g, c, painted);
    size_t inside = 0, outside = 0;
    for (int y = 0; y < g->height; y++)
        for (int x = 0; x < g->width; x++)
        {
            const size_t i = size_t(y) * size_t(g->width) + size_t(x);
            if (a[i] == b[i]) continue;
            ((x - cx) * (x - cx) + (y - cy) * (y - cy) < 30 * 30 ? inside : outside)++;
        }
    CHECK(inside > 500);
    CHECK(outside == 0);
}

// (round 529, 3.2b) the Human map's grid: the original's projection (measured from HWM) puts real places on its
// picture's coasts, goes there and back exactly, and a made earth's grid lines only change its sea
TEST("earth pictures: the Human map's grid, measured, and painted on the sea only")
{
    const auto p = wow::warmap::OriginalProjection();
    double x, y, lon, lat;
    wow::warmap::ToMap(p, -5.715, 50.066, x, y);       // Land's End, the picture's south-west tip
    CHECK(std::abs(x - 99) < 3 && std::abs(y - 2414) < 3);
    wow::warmap::ToMap(p, 1.762, 52.481, x, y);        // Lowestoft, its east
    CHECK(std::abs(x - 1392) < 3 && std::abs(y - 1792) < 3);
    for (double lo : { -8.0, -1.0, 2.5 })
        for (double la : { 49.5, 54.2, 59.0 })
        {
            wow::warmap::ToMap(p, lo, la, x, y);
            wow::warmap::ToEarth(p, x, y, lon, lat);
            CHECK(std::abs(lon - lo) < 1e-9 && std::abs(lat - la) < 1e-9);
        }
    // a degree of latitude 274 pixels; the meridians closer in the north, as cos(latitude)
    double x1, y1, x2, y2;
    wow::warmap::ToMap(p, 0, 58, x1, y1);
    wow::warmap::ToMap(p, 1, 58, x2, y2);
    CHECK(std::abs((x2 - x1) - 274.02 * std::cos(58 * 3.14159265358979 / 180)) < 2);
    // a line where the projection puts it (no folds), nothing half a degree away
    wow::warmap::GridLook straight;
    straight.folds = 0;
    wow::warmap::ToMap(p, -3.5, 55.0, x, y);
    CHECK(wow::warmap::GridWeight(p, straight, x, y) > 0.9);
    wow::warmap::ToMap(p, -3.5, 55.5, x, y);
    CHECK(wow::warmap::GridWeight(p, straight, x, y) == 0.0);

    wow::warmap::EarthColours c;
    for (int i = 0; i < 256; i++) c.rgb[size_t(i)] = uint32_t(i) * 0x010101u;
    for (int i = 1; i < 255; i += 2) c.land.push_back(uint8_t(i));
    for (int i = 2; i < 255; i += 2) c.sea.push_back(uint8_t(i));
    c.landCount.assign(c.land.size(), 1); c.seaCount.assign(c.sea.size(), 1);
    auto g = wow::warmap::GenerateEarth(0x4F2A91C300002ull, 7);
    wow::warmap::ReliefLook plain, grid;
    plain.dither = grid.dither = 0;
    grid.grid = true;
    const auto a = wow::warmap::PaintRelief(*g, c, plain), b = wow::warmap::PaintRelief(*g, c, grid);
    size_t sea = 0, land = 0;
    for (size_t i = 0; i < a.size(); i++)
        if (a[i] != b[i]) (g->labels[i] == 0 ? sea : land)++;
    CHECK(sea > 5000);
    CHECK(land == 0);
}

// (round 530, 3.5) a real earth: an .asc grid read (corner or centre header), laid through the original's projection,
// its land where the heights are above 0 and its highest ground highest in the relief; the generator's sectors on it
TEST("real earths: heights read, laid at the original's scale, made into an earth")
{
    // a degree square of land (54-55 N, 3-2 W) rising to a peak, the sea round it; cells of a tenth of a degree
    std::string text = "ncols 40\nnrows 40\nxllcorner -4.5\nyllcorner 53.0\ncellsize 0.1\nNODATA_value -9999\n";
    for (int r = 0; r < 40; r++)
    {
        for (int c = 0; c < 40; c++)
        {
            const double lon = -4.5 + (c + 0.5) * 0.1, lat = 57.0 - (r + 0.5) * 0.1;
            const bool land = lon > -3.0 && lon < -2.0 && lat > 54.0 && lat < 55.0;
            const double peak = 900.0 - 1500.0 * std::hypot(lon + 2.5, lat - 54.5);
            text += std::to_string(land ? std::max(20, int(peak)) : -50) + (c < 39 ? " " : "\n");
        }
    }
    std::string why;
    auto grid = wow::warmap::ParseAsciiGrid(text, &why);
    REQUIRE(grid.has_value());
    CHECK(grid->cols == 40 && grid->rows == 40);
    float m = 0;
    CHECK(grid->Sample(-2.5, 54.5, m) && m > 700);
    CHECK(grid->Sample(-4.0, 56.0, m) && m < 0);
    CHECK(!grid->Sample(5.0, 54.5, m));
    CHECK(!wow::warmap::ParseAsciiGrid("ncols 4\nnrows 4\ncellsize 1\n1 2 3", &why).has_value());
    auto centred = wow::warmap::ParseAsciiGrid("ncols 2\nnrows 2\nxllcenter 0.5\nyllcenter 10.5\ncellsize 1\n1 2\n3 4\n");
    REQUIRE(centred.has_value());
    CHECK(centred->west == 0.0 && centred->south == 10.0);

    const int W = wow::warmap::OriginalWidth, H = wow::warmap::OriginalHeight;
    wow::warmap::SetRealLoader([&](const std::string& name, const wow::warmap::Projection& pr, int w, int h) -> std::optional<wow::warmap::RealHeights> {
        if (name != "square") return std::nullopt;
        return wow::warmap::ProjectGrid(*grid, pr, w, h);
    });
    wow::warmap::EarthSettings e;
    e.seed = 0x4F2A91C300002ull;
    e.sectors = 4;
    e.real = "square";
    auto g = wow::warmap::GenerateEarth(e);
    wow::warmap::SetRealLoader(nullptr);
    REQUIRE(g != nullptr);
    REQUIRE(g->width == W && g->height == H);
    const auto p = wow::warmap::OriginalProjection();
    double x, y;
    auto at = [&](double lon, double lat) { wow::warmap::ToMap(p, lon, lat, x, y); return size_t(int(y)) * size_t(W) + size_t(int(x)); };
    CHECK(g->labels[at(-2.5, 54.5)] != 0);          // the middle: land, a sector's
    CHECK(g->labels[at(-2.1, 54.9)] != 0);          // near its corner: land
    CHECK(g->labels[at(-3.5, 54.5)] == 0);          // west of it: sea
    CHECK(g->labels[at(-2.5, 55.5)] == 0);          // north of it: sea
    CHECK(g->relief[at(-2.5, 54.5)] > g->relief[at(-2.1, 54.9)]);
    std::set<int> sectors;
    for (uint8_t v : g->labels) if (v >= 1 && v <= 30) sectors.insert(v);
    CHECK(sectors.size() == 4);
    // (round 532) a region by its middle and scale: the square at the canvas's middle, twice as large
    {
        wow::warmap::SetRealLoader([&](const std::string& name, const wow::warmap::Projection& pr, int w, int h) -> std::optional<wow::warmap::RealHeights> {
            if (name != "square") return std::nullopt;
            return wow::warmap::ProjectGrid(*grid, pr, w, h);
        });
        wow::warmap::EarthSettings r = e;
        r.realAt = true; r.realLon = -2.5; r.realLat = 54.5; r.realScale = 200;
        auto gr = wow::warmap::GenerateEarth(r);
        wow::warmap::SetRealLoader(nullptr);
        REQUIRE(gr != nullptr);
        double mx, my;
        wow::warmap::ToMap(gr->projection, -2.5, 54.5, mx, my);
        CHECK(std::abs(mx - W / 2.0) < 1e-6 && std::abs(my - H / 2.0) < 1e-6);
        CHECK(gr->labels[size_t(H / 2) * size_t(W) + size_t(W / 2)] != 0);
        size_t landA = 0, landB = 0;
        for (size_t i = 0; i < g->labels.size(); i++) { landA += g->labels[i] != 0; landB += gr->labels[i] != 0; }
        CHECK(landB > landA * 3 && landB < landA * 5);      // (twice the scale, four times the land)
        CHECK(g->projection.ppd == wow::warmap::OriginalProjection().ppd);
    }
    // a line keeps it
    auto s = wow::skirmish::Parse("v3 seed=4F2A-91C3-0000-2 kind=multiverse sectors=4 real=british-isles");
    REQUIRE(s.has_value());
    CHECK(s->real == "british-isles");
    CHECK(wow::warmap::EarthOf(*s).real == "british-isles");
    CHECK(wow::skirmish::Describe(*s).find(" real=british-isles") != std::string::npos);
    auto t = wow::skirmish::Parse("v3 seed=4F2A-91C3-0000-2 kind=multiverse sectors=4 real=iceland realat=-19:65 realscale=50");
    REQUIRE(t.has_value());
    const auto te = wow::warmap::EarthOf(*t);
    CHECK(te.realAt && te.realLon == -19.0 && te.realLat == 65.0 && te.realScale == 50);
    CHECK(wow::skirmish::Describe(*t).find(" realat=-19:65 realscale=50") != std::string::npos);
}

// (round 542, 3.5) a real earth's lakes (its water file) kept as water, and its regions (its regions file) as its
// sectors: four quarters of the square as four sectors, merged to two when two are asked
TEST("real earth: its lakes kept, its sectors following its regions")
{
    auto grid = [](auto value) {
        std::string text = "ncols 40\nnrows 40\nxllcorner -4.5\nyllcorner 53.0\ncellsize 0.1\nNODATA_value -9999\n";
        for (int r = 0; r < 40; r++)
            for (int c = 0; c < 40; c++)
            {
                const double lon = -4.5 + (c + 0.5) * 0.1, lat = 57.0 - (r + 0.5) * 0.1;
                text += std::to_string(value(lon, lat)) + (c < 39 ? " " : "\n");
            }
        return *wow::warmap::ParseAsciiGrid(text);
    };
    auto inSquare = [](double lon, double lat) { return lon > -3.0 && lon < -2.0 && lat > 54.0 && lat < 55.0; };
    const auto heights = grid([&](double lon, double lat) { return inSquare(lon, lat) ? 300 : -50; });
    const auto water = grid([](double lon, double lat) { return lon > -2.4 && lon < -2.1 && lat > 54.6 && lat < 54.9 ? 1 : 0; });
    const auto regions = grid([&](double lon, double lat) { return inSquare(lon, lat) ? (lon < -2.5 ? 1 : 2) + (lat < 54.5 ? 2 : 0) : 0; });
    auto make = [&](int sectors, bool layers) {
        wow::warmap::SetRealLoader([&](const std::string&, const wow::warmap::Projection& pr, int w, int h) -> std::optional<wow::warmap::RealHeights> {
            auto out = wow::warmap::ProjectGrid(heights, pr, w, h);
            if (layers) wow::warmap::ProjectLayers(out, pr, &water, &regions);
            return out;
        });
        wow::warmap::EarthSettings e;
        e.seed = 0x4F2A91C300002ull;
        e.sectors = sectors;
        e.real = "quarters";
        auto g = wow::warmap::GenerateEarth(e);
        wow::warmap::SetRealLoader(nullptr);
        return g;
    };
    const auto p = wow::warmap::OriginalProjection();
    const int W = wow::warmap::OriginalWidth;
    auto at = [&](double lon, double lat) { double x, y; wow::warmap::ToMap(p, lon, lat, x, y); return size_t(int(y)) * size_t(W) + size_t(int(x)); };
    auto plain = make(4, false), four = make(4, true), two = make(2, true);
    REQUIRE(plain != nullptr && four != nullptr && two != nullptr);
    // the lake: land without the file, water with it
    CHECK(plain->labels[at(-2.25, 54.75)] != 0);
    CHECK(four->labels[at(-2.25, 54.75)] == 0);
    CHECK(four->labels[at(-2.25, 54.95)] != 0);        // its shore land still
    // four quarters, four sectors, each one quarter's
    const size_t nw = at(-2.8, 54.8), ne = at(-2.2, 54.55), sw = at(-2.8, 54.2), se = at(-2.2, 54.2);
    const std::set<int> fourLabels = { four->labels[nw], four->labels[ne], four->labels[sw], four->labels[se] };
    CHECK(fourLabels.size() == 4 && !fourLabels.count(0));
    CHECK(four->labels[at(-2.9, 54.9)] == four->labels[nw] && four->labels[at(-2.6, 54.6)] == four->labels[nw]);
    CHECK(four->labels[at(-2.1, 54.1)] == four->labels[se] && four->labels[at(-2.4, 54.4)] == four->labels[se]);
    // two asked: the quarters merged whole into two
    std::set<int> twoLabels;
    for (uint8_t v : two->labels) if (v >= 1 && v <= 30) twoLabels.insert(v);
    CHECK(twoLabels.size() == 2);
    CHECK(two->labels[nw] != 0 && two->labels[se] != 0);
    CHECK(two->labels[at(-2.9, 54.9)] == two->labels[at(-2.6, 54.6)]);
}

// (round 531, 3.2c) the Martian weather: none unless asked, the same picture from the same seed, another from another,
// the sea changed more than the land
TEST("earth pictures: the Martian weather, from the seed, over the sea more than the land")
{
    wow::warmap::EarthColours c;
    for (int i = 0; i < 256; i++) c.rgb[size_t(i)] = uint32_t(i) * 0x010101u;
    for (int i = 1; i < 255; i += 2) c.land.push_back(uint8_t(i));
    for (int i = 2; i < 255; i += 2) c.sea.push_back(uint8_t(i));
    c.landCount.assign(c.land.size(), 1); c.seaCount.assign(c.sea.size(), 1);
    auto g = wow::warmap::GenerateEarth(0x4F2A91C300002ull, 7);
    wow::warmap::ReliefLook plain, weather, other;
    plain.dither = weather.dither = other.dither = 0;
    weather.weather = other.weather = 1.0;
    weather.weatherSeed = 7;
    other.weatherSeed = 8;
    const auto a = wow::warmap::PaintRelief(*g, c, plain), b = wow::warmap::PaintRelief(*g, c, weather);
    CHECK(wow::warmap::PaintRelief(*g, c, weather) == b);
    CHECK(wow::warmap::PaintRelief(*g, c, other) != b);
    size_t sea = 0, seaChanged = 0, land = 0, landChanged = 0;
    for (size_t i = 0; i < a.size(); i++)
    {
        if (g->labels[i] == 0) { sea++; if (a[i] != b[i]) seaChanged++; }
        else { land++; if (a[i] != b[i]) landChanged++; }
    }
    CHECK(seaChanged > sea / 4);
    CHECK(double(seaChanged) / double(sea) > double(landChanged) / double(land));
}

// (round 568, the owner: "counting every setting vs not counting settings can be an option / toggle, off by default")
// the count's three modes: 0 the base game's setups as before, 1 WoW Engine's options added (each on/off a factor of 2),
// 2 every playthrough added; the original's total doesn't move for the options (it has none)
TEST("statespace: counting the options and the playthroughs (round 568)")
{
    using namespace wow::statespace;
    const auto base = Rows(30, 0), options = Rows(30, 1), play = Rows(30, 2);
    CHECK_EQ(options.size(), base.size() + 1);
    CHECK_EQ(play.size(), base.size() + 2);
    double bo = 0, be = 0, oo = 0, oe = 0, po = 0, pe = 0;
    Totals(base, bo, be);
    Totals(options, oo, oe);
    Totals(play, po, pe);
    CHECK(std::abs(oo - bo) < 1e-9);    // the original has no options of WoW Engine's
    CHECK(oe > be + 10 * std::log10(2.0));      // at least ten on/off options counted
    const Row& o = options.back();
    CHECK(o.name.rfind("Options:", 0) == 0);
    bool twos = false;
    for (const auto& [base2, power] : o.engineFactors) if (base2 == 2 && power >= 10) twos = true;
    CHECK(twos);
    CHECK(po > oo + 1000000);       // the playthroughs an absurd number, both sides
    CHECK(pe > po);
}

// (round 646, docs/PROCEDURAL-MAPS.md phase 2) an earth's land cover: the same every time, the sea the sea's and the land
// never, each kind's share of the land about what it's given, no rock or woods on a river, the fields nearer the towns
// than the land on the whole, the rock higher
TEST("warmap: an earth's land cover (round 646)")
{
    const auto g = wow::warmap::GenerateEarth(0x4F2A91C300002ull, 7);
    const std::vector<uint8_t> a = wow::warmap::LandCover(*g), b = wow::warmap::LandCover(*g);
    CHECK(a == b);
    CHECK_EQ(a.size(), g->labels.size());
    std::array<size_t, wow::warmap::CoverKinds> count{};
    size_t land = 0;
    for (size_t i = 0; i < a.size(); i++)
    {
        CHECK((g->labels[i] == 0) == (a[i] == wow::warmap::CoverSea));
        CHECK(a[i] < wow::warmap::CoverKinds);
        count[a[i]]++;
        land += g->labels[i] != 0;
    }
    auto share = [&](int k) { return double(count[size_t(k)]) / double(std::max<size_t>(1, land)); };
    CHECK(share(wow::warmap::CoverRock) > 0.04 && share(wow::warmap::CoverRock) < 0.06);
    CHECK(share(wow::warmap::CoverFields) > 0.14 && share(wow::warmap::CoverFields) < 0.18);
    CHECK(share(wow::warmap::CoverHeath) > 0.08 && share(wow::warmap::CoverHeath) < 0.12);
    CHECK(share(wow::warmap::CoverWoods) > 0.10 && share(wow::warmap::CoverWoods) < 0.14);
    CHECK(share(wow::warmap::CoverGrass) > 0.3);
    const wow::warmap::RiverLayer rivers = wow::warmap::RiverFlow(*g, wow::warmap::BattleRiverArea(*g));
    for (size_t i = 0; i < a.size(); i++)
        if (rivers.flow[i]) CHECK(a[i] != wow::warmap::CoverRock && a[i] != wow::warmap::CoverWoods);
    // the fields by the towns: the mean distance to the nearest place, fields against all the land (a sample)
    const wow::warmap::EarthTowns towns = wow::warmap::TownsOf(*g);
    double fieldsD = 0, landD = 0, rockH = 0, landH = 0;
    int fieldsN = 0, landN = 0, rockN = 0;
    for (size_t i = 0; i < a.size(); i += 7)
    {
        if (!g->labels[i]) continue;
        const int x = int(i % size_t(g->width)), y = int(i / size_t(g->width));
        double d = 1e9;
        for (const auto& p : towns.places) d = std::min(d, std::hypot(double(p.x - x), double(p.y - y)));
        landD += d; landN++; landH += g->relief[i];
        if (a[i] == wow::warmap::CoverFields) { fieldsD += d; fieldsN++; }
        if (a[i] == wow::warmap::CoverRock) { rockH += g->relief[i]; rockN++; }
    }
    CHECK(fieldsN > 0 && rockN > 0);
    if (fieldsN && rockN)
    {
        CHECK(fieldsD / fieldsN < landD / landN * 0.8);
        CHECK(rockH / rockN > landH / landN);
    }
    CHECK(wow::warmap::CoverOf(*g) == a);
}

// (round 656, mapgen=12, the owner: "Carry London river on"; "just make sure things are still fairly random") the
// earth's capital river: the main stream through the Humans' home (flow 4), one course running on to the sea, the
// earth's other rivers as they were; carried on to every battle map whose frame it crosses, cut there as the Thames
// (the home's base on dry land), and a map of mapgen 11 made as before
TEST("warmap: the capital's river through the Humans' home and over its neighbours' maps (round 656)")
{
    for (const uint64_t seed : { 0x4F2A91C300002ull, 0x13572468ABCDull })
    {
        wow::warmap::EarthSettings es;
        es.seed = seed;
        es.sectors = 20;
        const auto g = wow::warmap::GenerateEarth(es);
        CHECK(g->humanHome > 0);
        const int area = wow::warmap::BattleRiverArea(*g);
        const wow::warmap::RiverLayer plain = wow::warmap::RiverFlow(*g, area), with = wow::warmap::RiverFlow(*g, area, nullptr, g->humanHome);
        std::set<int> crossed;
        size_t home = 0, four = 0;
        for (size_t i = 0; i < with.flow.size(); i++)
        {
            if (with.flow[i] != 4) { CHECK_EQ(with.flow[i], plain.flow[i]); continue; }
            four++;
            crossed.insert(g->labels[i]);
            home += g->labels[i] == g->humanHome;
            // each runs on to the next of the course, or into the sea
            const int32_t d = with.down[i];
            CHECK(d >= 0);
            if (d >= 0) CHECK(with.flow[size_t(d)] == 4 || g->labels[size_t(d)] == 0);
        }
        CHECK(home > 0);
        CHECK(four > 40);
        CHECK(crossed.size() >= 2);     // (the home and at least one neighbour)
        // the battle maps: every sector it crosses has the Thames cut, the home's HQ dry
        for (const int sector : crossed)
        {
            wow::procmap::Request q;
            q.seed = 0x5EED656ull + uint64_t(sector);
            q.width = 129;
            q.height = 129;
            q.coastal = true;
            q.frame = wow::procmap::FrameOf(g->labels, g->relief, g->width, g->height, sector, 1.0);
            wow::procmap::AddRivers(q.frame, with.flow, with.down, g->width, g->height);
            const double cw = q.cell / 65536.0;
            const int hx = int(64 * cw), hy = int(64 * cw);
            if (sector == g->humanHome)
            {
                q.sites.push_back({ hx, hy, 278 });
                q.keepDry.push_back({ hx, hy, 4 });
                q.capital = 1;
                q.capitalX = hx;
                q.capitalY = hy;
                q.capitalReach = int(8 * cw);
            }
            q.version = 12;
            const wow::procmap::Made m = wow::procmap::Make(q);
            CHECK(m.capitalRiver > 0);
            if (sector == g->humanHome) CHECK(m.land.heights[size_t(64) * 129 + 64] > 0);
            q.version = 11;
            if (sector != g->humanHome) CHECK_EQ(wow::procmap::Make(q).capitalRiver, 0);
        }
    }
}

// (round 647, docs/PROCEDURAL-MAPS.md phase 2) an earth's railways: the same every time, only between neighbouring
// sectors the seed links, every point on land, each from one sector's chief place to the other's, none at rails=0 and
// all the neighbours at rails=100
TEST("warmap: an earth's railways (round 647)")
{
    const auto g = wow::warmap::GenerateEarth(0x4F2A91C300002ull, 7);
    const uint64_t seed = 0x4F2A91C3ull;
    const auto a = wow::warmap::EarthRailways(*g, seed, 50), b = wow::warmap::EarthRailways(*g, seed, 50);
    CHECK_EQ(a.size(), b.size());
    for (size_t i = 0; i < a.size() && i < b.size(); i++) CHECK(a[i].points == b[i].points);
    CHECK(wow::warmap::EarthRailways(*g, seed, 0).empty());
    const wow::warmap::EarthTowns towns = wow::warmap::TownsOf(*g);
    auto chief = [&](int sector) {
        const wow::warmap::EarthPlace* best = nullptr;
        for (const auto& p : towns.places)
            if (p.sector == sector && (!best || p.kind > best->kind)) best = &p;
        return best;
    };
    auto check = [&](const std::vector<wow::warmap::EarthRailway>& rails, int percent) {
        for (const auto& r : rails)
        {
            CHECK(r.a >= 1 && r.b > r.a && r.b <= g->count);
            CHECK(g->adjacent[size_t(r.a)][size_t(r.b)]);
            CHECK(wow::railways::Linked(seed, r.a, r.b, percent));
            CHECK(r.points.size() >= 2);
            for (const auto& p : r.points)
            {
                const int x = std::clamp(int(p[0]), 0, g->width - 1), y = std::clamp(int(p[1]), 0, g->height - 1);
                CHECK(g->labels[size_t(y) * size_t(g->width) + size_t(x)] != 0);
            }
            const auto* pa = chief(r.a);
            const auto* pb = chief(r.b);
            CHECK(pa && pb);
            if (pa && pb && r.points.size() >= 2)
            {
                CHECK(std::hypot(r.points.front()[0] - (pa->x + 0.5), r.points.front()[1] - (pa->y + 0.5)) < 1.5);
                CHECK(std::hypot(r.points.back()[0] - (pb->x + 0.5), r.points.back()[1] - (pb->y + 0.5)) < 1.5);
            }
        }
    };
    check(a, 50);
    const auto all = wow::warmap::EarthRailways(*g, seed, 100);
    check(all, 100);
    int neighbours = 0;
    for (int s = 1; s <= g->count; s++)
        for (int t = s + 1; t <= g->count; t++) neighbours += g->adjacent[size_t(s)][size_t(t)] && chief(s) && chief(t);
    CHECK(int(all.size()) >= neighbours * 8 / 10);     // (a pair with only the sea between them has none)
    CHECK(all.size() >= a.size());
    CHECK_EQ(wow::warmap::RailwaysOf(*g, seed, 50).size(), a.size());
}

// (round 645, docs/PROCEDURAL-MAPS.md phase 2) an earth's towns and roads: the same every time, every place on dry
// land inside its sector, about three a sector, the best of most sectors a town, every road on land from one place
// to another, every place on a road
TEST("warmap: an earth's towns and the roads between them (round 645)")
{
    const auto g = wow::warmap::GenerateEarth(0x4F2A91C300002ull, 7);
    const wow::warmap::EarthTowns a = wow::warmap::TownsAndRoads(*g), b = wow::warmap::TownsAndRoads(*g);
    CHECK(a.places.size() == b.places.size() && a.roads == b.roads);
    CHECK(a.places.size() >= size_t(g->count));
    CHECK(a.places.size() <= size_t(g->count) * 5);
    int towns = 0;
    std::vector<int> perSector(64, 0);
    for (const auto& p : a.places)
    {
        CHECK(p.x >= 0 && p.y >= 0 && p.x < g->width && p.y < g->height);
        CHECK_EQ(int(g->labels[size_t(p.y) * size_t(g->width) + size_t(p.x)]), p.sector);
        towns += p.kind == 2;
        perSector[size_t(p.sector)]++;
    }
    CHECK(towns >= 1);
    for (int s = 1; s <= g->count; s++) CHECK(perSector[size_t(s)] >= 1);
    CHECK(!a.roads.empty());
    std::vector<uint8_t> end(g->labels.size(), 0);
    for (const auto& road : a.roads)
    {
        CHECK(road.size() >= 2);
        for (const int32_t i : road) CHECK(g->labels[size_t(i)] != 0);
        end[size_t(road.front())] = end[size_t(road.back())] = 1;
    }
    for (const auto& p : a.places) CHECK(end[size_t(p.y) * size_t(g->width) + size_t(p.x)]);
    // kept once for the earth
    CHECK(wow::warmap::TownsOf(*g).roads == a.roads);
}
