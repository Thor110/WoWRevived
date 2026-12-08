// The save format (core/SaveFile): a save made here, written, read back and written again, byte for byte. The
// owner's 24 saves are checked the same way by `wowdump --resave`; these need no game files.
#include "Test.h"
#include "core/SaveFile.h"
#include "core/SaveGame.h"
#include "core/CivilWar.h"
#include "core/CustomCampaign.h"
#include "core/BuildList.h"
#include "core/Hooks.h"

#include <iterator>
#include <filesystem>
#include <fstream>
#include <optional>

#include <algorithm>
#include <cstring>
#include <string>
#include <vector>

using namespace wow;

namespace
{
    // a sector's data after its lists: the owner, an empty Damage Layer ("DMGL", width 0, height 0, size 0) and
    // a few bytes of its own
    std::vector<uint8_t> SectorRest(uint32_t owner)
    {
        std::vector<uint8_t> rest(20, 0);
        std::memcpy(&rest[0], &owner, 4);
        std::memcpy(&rest[4], "DMGL", 4);
        rest.insert(rest.end(), { 1, 2, 3, 4 });
        return rest;
    }

    SaveFile MakeSave()
    {
        SaveFile s;
        s.SetName("Test campaign");
        s.warMap[0] = 803; s.warMap[1] = 1805; s.warMap[2] = 30; s.warMap[3] = 1;
        s.hours = 12.5f;
        s.dateTime[2] = 9; s.dateTime[3] = 0; s.dateTime[4] = 8; s.dateTime[5] = 1898;
        s.messages.push_back({ "Game Loaded", 100, 0, 12 });
        s.podHours = 48;
        s.pods = 2;
        s.sector0.rest = SectorRest(2);
        for (int i = 1; i <= 30; i++) s.Sector(i).rest = SectorRest(i == 3 ? 1 : i % 3 == 0 ? 2 : 0);
        return s;
    }
}

TEST("save: written, read and written again, the same bytes")
{
    const SaveFile s = MakeSave();
    const std::vector<uint8_t> first = s.Write();
    const SaveFile back = SaveFile::Parse(first);
    CHECK_EQ(back.Name(), std::string("Test campaign"));
    CHECK_EQ(back.warMap[2], 30u);
    CHECK_EQ(back.hours, 12.5f);
    CHECK_EQ(back.dateTime[5], uint16_t(1898));
    REQUIRE(back.messages.size() == 1);
    CHECK_EQ(back.messages[0].text, std::string("Game Loaded"));
    CHECK_EQ(back.pods, 2u);
    CHECK_EQ(back.Sector(3).Owner(), 1);
    CHECK_EQ(back.Sector(1).Owner(), 0);
    CHECK(back.Write() == first);
}

TEST("save: new units and buildings in the sectors' lists, read back the same")
{
    SaveFile s = MakeSave();
    s.Sector(30).lists[0].push_back(SaveObject::MakeUnit(12, 0, 30, 3, 100, false));
    s.Sector(30).lists[0].push_back(SaveObject::MakeUnit(30, 0, 30, 1, 80, true));
    // the lists: Human units, Martian units, Human constructions, Martian constructions, Human resources, Martian
    // resources (SaveFile.cpp, ListTags)
    s.Sector(5).lists[2].push_back(SaveObject::MakeBuilding(47, 2, 5, 200, false, SaveObject::BuildingClass::Plain));
    const std::vector<uint8_t> first = s.Write();
    const SaveFile back = SaveFile::Parse(first);
    REQUIRE(back.Sector(30).lists[0].size() == 2);
    CHECK_EQ(back.Sector(30).lists[0][0].Type(), 12);
    CHECK_EQ(back.Sector(30).lists[0][1].Type(), 30);
    CHECK_EQ(back.Sector(30).lists[0][0].BattleUnitCount(), size_t(3));
    REQUIRE(back.Sector(5).lists[2].size() == 1);
    CHECK_EQ(back.Sector(5).lists[2][0].Type(), 47);
    CHECK(back.Write() == first);
}

TEST("save: a sector's Damage Layer packed and read back")
{
    SaveFile s = MakeSave();
    std::vector<uint8_t> grid(64 * 48);
    for (size_t i = 0; i < grid.size(); i++) grid[i] = uint8_t((i / 64 + i % 64) % 5);
    s.Sector(7).SetDamage(64, 48, grid);
    int w = 0, h = 0;
    std::vector<uint8_t> got;
    REQUIRE(s.Sector(7).Damage(w, h, got));
    CHECK_EQ(w, 64);
    CHECK_EQ(h, 48);
    CHECK(got == grid);
    const SaveFile back = SaveFile::Parse(s.Write());
    got.clear();
    REQUIRE(back.Sector(7).Damage(w, h, got));
    CHECK(got == grid);
    CHECK(!back.Sector(8).Damage(w, h, got));       // an empty layer
}

TEST("save: object ids, the lowest free one first")
{
    SaveFile s = MakeSave();
    std::vector<bool> used = s.UsedIds();
    CHECK_EQ(used.size(), size_t(32768));
    const int a = SaveFile::TakeId(used), b = SaveFile::TakeId(used);
    CHECK(a >= 0 && b == a + 1);
}

TEST("save: the name is 36 bytes at most")
{
    SaveFile s = MakeSave();
    s.SetName(std::string(50, 'x'));
    CHECK_EQ(s.Name().size(), size_t(36));
}

TEST("save: data that isn't a save throws")
{
    const std::vector<uint8_t> junk = { 5, 0, 0, 0, 'N', 'O', 'P', 'E' };
    CHECK_THROWS(SaveFile::Parse(junk));
}

TEST("save: a civil war's save carries the engine's tag and reads back as one")
{
    SaveFile s = MakeSave();
    s.campaign = Campaign::HumanCivilWar;
    const std::vector<uint8_t> bytes = s.Write();
    REQUIRE(bytes.size() > EngineSaveHeader);
    CHECK(std::memcmp(bytes.data(), EngineSaveTag, 4) == 0);
    const SaveFile back = SaveFile::Parse(bytes);
    CHECK(back.campaign == Campaign::HumanCivilWar);
    CHECK_EQ(back.Name(), std::string("Test campaign"));
    CHECK(back.Write() == bytes);
    // the original's layout follows the tag unchanged: the same save as a regular one, but for the 12 bytes
    SaveFile regular = back;
    regular.campaign = Campaign::Regular;
    const std::vector<uint8_t> plain = regular.Write();
    CHECK(std::vector<uint8_t>(bytes.begin() + EngineSaveHeader, bytes.end()) == plain);
    CHECK(SaveFile::Parse(plain).campaign == Campaign::Regular);
}

TEST("save: an engine save of an unknown version or campaign throws")
{
    SaveFile s = MakeSave();
    s.campaign = Campaign::MartianCivilWar;
    std::vector<uint8_t> bytes = s.Write();
    bytes[4] = 9;                         // the tag's version
    CHECK_THROWS(SaveFile::Parse(bytes));
    bytes = s.Write();
    bytes[8] = 7;                         // the campaign
    CHECK_THROWS(SaveFile::Parse(bytes));
}

TEST("save slots: civil war saves have their own names, and their names read past the tag")
{
    namespace fs = std::filesystem;
    const fs::path root = fs::temp_directory_path() / "wowtests-slots";
    std::error_code ec;
    fs::remove_all(root, ec);
    fs::create_directories(root / "SaveGame");
    CHECK_EQ(SaveSlot::GamePath(true, 1), std::string("SaveGame\\Human.001"));
    CHECK_EQ(SaveSlot::GamePath(true, 1, true), std::string("SaveGame\\HumanCW.001"));
    CHECK_EQ(SaveSlot::GamePath(false, 12, true), std::string("SaveGame\\MartianCW.012"));
    auto write = [&](const char* name, const SaveFile& s) {
        const std::vector<uint8_t> b = s.Write();
        std::ofstream(root / "SaveGame" / name, std::ios::binary).write(reinterpret_cast<const char*>(b.data()), std::streamsize(b.size()));
    };
    SaveFile regular = MakeSave();
    regular.SetName("Regular");
    SaveFile civil = MakeSave();
    civil.SetName("Rebels of the North");
    civil.campaign = Campaign::HumanCivilWar;
    write("Human.001", regular);
    write("HumanCW.001", civil);
    const GameFiles files(root);
    CHECK(SaveSlot::Name(files, true, 1) == std::optional<std::string>("Regular"));
    CHECK(SaveSlot::Name(files, true, 1, true) == std::optional<std::string>("Rebels of the North"));
    CHECK(!SaveSlot::Exists(files, true, 2, true));
    CHECK(!SaveSlot::Exists(files, false, 1, true));
    std::vector<uint8_t> data(fs::file_size(root / "SaveGame" / "HumanCW.001"));
    std::ifstream(root / "SaveGame" / "HumanCW.001", std::ios::binary).read(reinterpret_cast<char*>(data.data()), std::streamsize(data.size()));
    CHECK_EQ(SaveInfo::Read(data).name, std::string("Rebels of the North"));
    fs::remove_all(root, ec);
}

namespace
{
    // a start file like Human.000 (human) or Martian.000 in miniature. Its H lists (even) are the player's
    // faction: Human.000's Humans in Edinburgh (8), Liverpool (15) and London (30), Martian.000's Martians in the
    // Grampian Mountains (3); the other faction in the A lists. Owners are faction codes. A research blob of an
    // HRSH and an MRSH block.
    SaveFile MiniStart(bool human)
    {
        SaveFile s = MakeSave();
        s.research = { 'H', 'R', 'S', 'H', 1, 1, 1, 1, 'M', 'R', 'S', 'H', 2, 2 };
        auto unit = [](int type, int list, int sector, int x, int y) { SaveObject o = SaveObject::MakeUnit(type, list, sector, 1, 100, false); o.SetPosition(x, y); return o; };
        auto building = [](int type, int list, int sector, int x, int y) { SaveObject o = SaveObject::MakeBuilding(type, list, sector, 100, false, SaveObject::BuildingClass::Plain); o.SetPosition(x, y); return o; };
        std::vector<bool> used = s.UsedIds();
        auto add = [&](int sector, SaveObject o) { o.Renumber(used); s.Sector(sector).lists[size_t(o.list)].push_back(std::move(o)); };
        const int h = human ? 0 : 1, m = human ? 1 : 0;   // the Humans' and the Martians' lists' side
        add(8, unit(12, h, 8, 700, 800));
        add(15, unit(12, h, 15, 500, 1300));
        add(30, building(58, 2 + h, 30, 1100, 2030));     // London's HQ
        add(30, unit(13, h, 30, 1120, 2040));
        add(3, unit(89, m, 3, 468, 540));                  // the Martians
        add(3, building(96, 2 + m, 3, 468, 540));
        for (int i = 1; i <= 30; i++) s.Sector(i).SetOwner(2);
        for (int i : { 8, 15, 30 }) s.Sector(i).SetOwner(0);
        s.Sector(3).SetOwner(1);
        s.pods = 3;
        return s;
    }
    size_t Count(const SaveFile& s, int sector, int list) { return s.Sector(sector).lists[size_t(list)].size(); }
}

TEST("civil war start: the Human Civil War from Human.000")
{
    const SaveFile s = MakeCivilWarStart(MiniStart(true), Campaign::HumanCivilWar);
    CHECK(s.campaign == Campaign::HumanCivilWar);
    CHECK_EQ(s.pods, 0u);
    CHECK(s.messages.empty());
    // Scotland's Human objects stay the player's (H lists), England's go to the other side (A lists)
    CHECK_EQ(Count(s, 8, 0), size_t(1));
    CHECK_EQ(Count(s, 15, 0), size_t(0));
    CHECK_EQ(Count(s, 15, 1), size_t(1));
    CHECK_EQ(Count(s, 30, 3), size_t(1));       // London's HQ, now in the other side's constructions
    CHECK_EQ(s.Sector(8).Owner(), 0);           // the player's code (Human)
    CHECK_EQ(s.Sector(15).Owner(), 1);          // the other side's
    CHECK_EQ(s.Sector(30).Owner(), 1);
    // the Martians gone; the player's home in the Grampians a copy of London's, with new ids
    CHECK_EQ(Count(s, 3, 1) + Count(s, 3, 3), size_t(0));
    REQUIRE(Count(s, 3, 2) == 1 && Count(s, 3, 0) == 1);
    CHECK_EQ(s.Sector(3).lists[2][0].Type(), 58);
    CHECK_EQ(s.Sector(3).lists[2][0].Sector(), 3);
    CHECK(s.Sector(3).lists[2][0].Id() != s.Sector(30).lists[3][0].Id());
    CHECK_EQ(s.Sector(3).Owner(), 0);
    CHECK_EQ(s.warMap[2], 3u);
    const std::vector<uint8_t> want = { 'H', 'R', 'S', 'H', 1, 1, 1, 1, 'H', 'R', 'S', 'H', 1, 1, 1, 1 };
    CHECK(s.research == want);
    const std::vector<uint8_t> bytes = s.Write();
    CHECK(SaveFile::Parse(bytes).Write() == bytes);
}

TEST("civil war start: the Martian Civil War from Martian.000")
{
    const SaveFile s = MakeCivilWarStart(MiniStart(false), Campaign::MartianCivilWar);
    // the Humans (the A lists in Martian.000) gone everywhere
    for (int sector = 1; sector <= 30; sector++)
        for (int list : { 0, 2, 4, 1, 3, 5 })
            if (sector != 3 && sector != 30) CHECK_EQ(Count(s, sector, list), size_t(0));
    // the base in the north the other side's (A lists), a copy of it the player's in London (H lists)
    CHECK_EQ(Count(s, 3, 1), size_t(1));
    CHECK_EQ(Count(s, 3, 3), size_t(1));
    CHECK_EQ(Count(s, 3, 0) + Count(s, 3, 2), size_t(0));
    CHECK_EQ(s.Sector(3).Owner(), 0);           // the other side's code (the player is Martian, 1)
    REQUIRE(Count(s, 30, 0) == 1 && Count(s, 30, 2) == 1);
    CHECK_EQ(s.Sector(30).lists[0][0].Type(), 89);
    CHECK_EQ(s.Sector(30).Owner(), 1);
    CHECK_EQ(s.Sector(15).Owner(), 2);
    const std::vector<uint8_t> want = { 'M', 'R', 'S', 'H', 2, 2, 'M', 'R', 'S', 'H', 2, 2 };
    CHECK(s.research == want);
    const std::vector<uint8_t> bytes = s.Write();
    CHECK(SaveFile::Parse(bytes).Write() == bytes);
}

TEST("civil war start: the copied HQ takes its new sector's type")
{
    SaveFile start = MiniStart(true);
    // London's HQ as Human.000 has it: the London Command Post, 278
    start.Sector(30).lists[2][0].Retype(58, 278);
    REQUIRE(start.Sector(30).lists[2][0].Type() == 278);
    const SaveFile s = MakeCivilWarStart(start, Campaign::HumanCivilWar);
    REQUIRE(Count(s, 3, 2) == 1);
    CHECK_EQ(s.Sector(3).lists[2][0].Type(), 58);           // a Command Post in the Grampians
    CHECK_EQ(s.Sector(3).lists[2][0].BattleType(), 58);
    CHECK_EQ(s.Sector(30).lists[3][0].Type(), 278);         // London's stays London's
}

TEST("civil war layout: the shipped dat\\CivilWar.txt reads as the built-in draft")
{
    std::ifstream in(std::filesystem::path(WOWENGINE_SOURCE_DIR) / "dat" / "CivilWar.txt", std::ios::binary);
    REQUIRE(bool(in));
    const std::string text((std::istreambuf_iterator<char>(in)), {});
    for (Campaign c : { Campaign::HumanCivilWar, Campaign::MartianCivilWar })
    {
        std::vector<std::string> warnings;
        const CivilWarLayout file = CivilWarLayout::Parse(text, c, warnings);
        CHECK(warnings.empty());
        const CivilWarLayout draft = CivilWarLayout::Default(c);
        for (int sector = 1; sector <= 30; sector++) CHECK(file.Where(sector) == draft.Where(sector));
        CHECK_EQ(file.copyFrom, draft.copyFrom);
        CHECK_EQ(file.copyX, draft.copyX);
        CHECK_EQ(file.copyY, draft.copyY);
        CHECK(MakeCivilWarStart(MiniStart(c == Campaign::HumanCivilWar), c, file).Write() ==
              MakeCivilWarStart(MiniStart(c == Campaign::HumanCivilWar), c).Write());
    }
}

TEST("civil war layout: sectors moved between sides, no copy, and lines it can't read")
{
    const std::string text =
        "[Martian Civil War]\nplayer = 1\n"
        "[Human Civil War]   # this one\n"
        "player = 8 15\n"
        "neutral = rest\n"
        "copy = none\n"
        "copy at = 5\n"
        "colour = red\n"
        "other = 99\n";
    std::vector<std::string> warnings;
    const CivilWarLayout l = CivilWarLayout::Parse(text, Campaign::HumanCivilWar, warnings);
    CHECK_EQ(warnings.size(), size_t(3));       // copy at, colour, 99
    CHECK(l.Where(15) == CivilWarLayout::To::Player);
    CHECK(l.Where(30) == CivilWarLayout::To::Neutral);
    CHECK_EQ(l.copyFrom, 0);
    const SaveFile s = MakeCivilWarStart(MiniStart(true), Campaign::HumanCivilWar, l);
    CHECK_EQ(Count(s, 15, 0), size_t(1));       // Liverpool the player's
    CHECK_EQ(s.Sector(15).Owner(), 0);
    CHECK_EQ(Count(s, 30, 2) + Count(s, 30, 3) + Count(s, 30, 0) + Count(s, 30, 1), size_t(0));   // London emptied
    CHECK_EQ(s.Sector(30).Owner(), 2);
    CHECK_EQ(Count(s, 3, 0) + Count(s, 3, 2), size_t(0));      // no copy in the Grampians
    std::vector<std::string> none;
    CivilWarLayout::Parse("[Elsewhere]\nplayer = 1\n", Campaign::HumanCivilWar, none);
    CHECK_EQ(none.size(), size_t(1));           // no section: the draft, noted
}

// (round 408, TASKLIST Q5) CivilWar.txt's add and remove lines
TEST("civil war start: add and remove lines change a sector's objects")
{
    const std::string text =
        "[Human Civil War]\n"
        "remove = 8 12\n"
        "add = 15 player 13 2\n"
        "add = 15 sideways 13\n";
    std::vector<std::string> warnings;
    const CivilWarLayout l = CivilWarLayout::Parse(text, Campaign::HumanCivilWar, warnings);
    CHECK_EQ(warnings.size(), size_t(1));       // "sideways"
    CHECK_EQ(l.changes.size(), size_t(2));
    const SaveFile plain = MakeCivilWarStart(MiniStart(true), Campaign::HumanCivilWar);
    const SaveFile s = MakeCivilWarStart(MiniStart(true), Campaign::HumanCivilWar, l);
    CHECK_EQ(Count(s, 8, 0) + Count(s, 8, 1), size_t(0));                         // Edinburgh's unit removed
    CHECK_EQ(Count(s, 15, 0), Count(plain, 15, 0) + 2);                            // two of type 13 in Liverpool, the player's
    size_t added = 0;
    for (const auto& o : s.Sector(15).lists[0]) added += o.Type() == 13 ? 1 : 0;
    CHECK_EQ(added, size_t(2));
}

TEST("custom campaign: a save's kind and flags in the tag, read back; a regular kind without the custom flag throws")
{
    SaveFile s = MakeSave();
    s.campaign = Campaign::Regular;
    s.campaignFlags = CampaignFlags::Custom | CampaignFlags::NoPods | CampaignFlags::Martian;
    std::vector<uint8_t> bytes = s.Write();
    REQUIRE(bytes.size() > EngineSaveHeader);
    CHECK(std::memcmp(bytes.data(), EngineSaveTag, 4) == 0);
    CHECK_EQ(int(bytes[8]), 0);
    CHECK_EQ(int(bytes[9]), 7);
    const SaveFile back = SaveFile::Parse(bytes);
    CHECK(back.campaign == Campaign::Regular);
    CHECK_EQ(back.campaignFlags, s.campaignFlags);
    CHECK(!HasPods(back.campaign, back.campaignFlags));
    CHECK(back.Write() == bytes);
    bytes[9] = 0;                         // a tagged regular save that isn't a custom one
    CHECK_THROWS(SaveFile::Parse(bytes));
    bytes[9] = 0x81;                      // a flag this engine doesn't know
    CHECK_THROWS(SaveFile::Parse(bytes));
    // the pods: the regular game's on, a civil war's off, a custom campaign's as it says
    CHECK(HasPods(Campaign::Regular, 0));
    CHECK(!HasPods(Campaign::HumanCivilWar, 0));
    CHECK(HasPods(Campaign::Regular, CampaignFlags::Custom));
    CHECK_EQ(SaveSlot::CustomPath(7), std::string("SaveGame\\Custom.007"));
}

TEST("custom campaign: the definition's keys, a civil war's layout, and lines it can't read")
{
    std::vector<std::string> warnings;
    bool ok = false;
    CustomCampaign c = CustomCampaign::Parse("name = Quiet Skies  # a comment\nkind = Human\npods = off\n", "Quiet.txt", warnings, ok);
    CHECK(ok);
    CHECK(warnings.empty());
    CHECK_EQ(c.name, std::string("Quiet Skies"));
    CHECK(c.kind == Campaign::Regular && c.human && !c.pods);
    CHECK_EQ(c.Flags(), CampaignFlags::Custom | CampaignFlags::NoPods);

    // (round 437) its own pods: how many and how often, held to their ranges; a number it can't read noted
    warnings.clear();
    c = CustomCampaign::Parse("kind = human\npod count = 2000\npod hours = 6\n", "Many.txt", warnings, ok);
    CHECK(ok && warnings.empty() && c.pods);
    CHECK(c.podCount && *c.podCount == 999 && c.podHours && *c.podHours == 6);
    c = CustomCampaign::Parse("kind = human\npod hours = often\n", "Bad.txt", warnings, ok);
    CHECK(ok && warnings.size() == 1 && !c.podHours);

    warnings.clear();
    c = CustomCampaign::Parse("kind = martian civil war\npods = on\nother = rest\ncopy = none\nstart = ../x\ncolour = red\n", "Split.txt", warnings, ok);
    CHECK(ok);
    CHECK_EQ(c.name, std::string("Split"));                 // the file's name without .txt
    CHECK(c.kind == Campaign::MartianCivilWar && !c.human && !c.pods);
    CHECK_EQ(c.layout.copyFrom, 0);
    CHECK(c.start.empty());
    CHECK_EQ(warnings.size(), size_t(3));                   // pods on, the start's folder, colour
    CHECK_EQ(c.Flags(), CampaignFlags::Custom | CampaignFlags::NoPods | CampaignFlags::Martian);

    warnings.clear();
    c = CustomCampaign::Parse("kind = human\nplayer = 1 2\n", "x.txt", warnings, ok);
    CHECK(ok);
    CHECK_EQ(warnings.size(), size_t(1));                   // a layout line in a regular kind

    warnings.clear();
    CustomCampaign::Parse("name = Nothing\nkind = venusian\n", "n.txt", warnings, ok);
    CHECK(!ok);
}

TEST("save: a factory's queue written after the object lost a vehicle goes where the tail is now")
{
    // (update 256, a tester's crash: the tail's place was kept from before a battle took a vehicle out)
    SaveObject o = SaveObject::MakeUnit(17, 1, 12, 3, 100, true);
    std::optional<ObjectTail> tail = ReadTail(o);
    REQUIRE(tail && tail->hasFactory);
    REQUIRE(o.RemoveBattleUnit(0));
    CHECK(tail->end > o.bytes.size());                       // the old place is past the end now
    BuildEntry e;
    e.type = 35;
    e.repeat = 1;
    e.hours = 12.0f;
    tail->queue.entries.push_back(e);
    tail->queue.busy = true;
    WriteTail(o, *tail);
    const std::optional<ObjectTail> back = ReadTail(o);
    REQUIRE(back && back->hasFactory);
    REQUIRE(back->queue.entries.size() == 1);
    CHECK_EQ(back->queue.entries[0].type, 35);
    CHECK_EQ(o.BattleUnitCount(), size_t(2));
    CHECK(back->end + 4 == o.bytes.size());                 // (the closing VEHU after it)
}

TEST("civil war: the second side chosen swaps the sides, and the save keeps the choice")
{
    // (update 261) a Martian Civil War played as the Imperialists: the player's objects and sectors become the other
    // side's and the other's the player's; the flag and the view on the new home are written and read back
    SaveFile s = MakeSave();
    s.campaign = Campaign::MartianCivilWar;
    s.Sector(30).lists[2].push_back(SaveObject::MakeBuilding(120, 2, 30, 200, false, SaveObject::BuildingClass::Plain));
    s.Sector(30).SetOwner(OwnerCode(false, 0));
    s.Sector(3).lists[3].push_back(SaveObject::MakeBuilding(830, 3, 3, 200, false, SaveObject::BuildingClass::Plain));
    s.Sector(3).SetOwner(OwnerCode(false, 1));
    PlayOtherSide(s);
    const SaveFile back = SaveFile::Parse(s.Write());
    CHECK(back.campaignFlags & CampaignFlags::OtherSide);
    CHECK_EQ(CivilWarPlayerHome(back.campaign, back.campaignFlags), 3);
    CHECK_EQ(int(back.warMap[2]), 3);
    REQUIRE(back.Sector(30).lists[3].size() == 1);      // London's base now the other side's
    CHECK(back.Sector(30).lists[2].empty());
    REQUIRE(back.Sector(3).lists[2].size() == 1);       // the Grampians' the player's
    CHECK_EQ(back.Sector(30).Owner(), OwnerCode(false, 1));
    CHECK_EQ(back.Sector(3).Owner(), OwnerCode(false, 0));
    // the first side's homes, as before there was a choice
    CHECK_EQ(CivilWarPlayerHome(Campaign::MartianCivilWar, 0), 30);
    CHECK_EQ(CivilWarPlayerHome(Campaign::HumanCivilWar, 0), 3);
    CHECK_EQ(CivilWarPlayerHome(Campaign::HumanCivilWar, CampaignFlags::OtherSide), 30);
}

TEST("custom campaign: a save without the engine's tag gives its faction from its objects")
{
    // (update 264) the owners are factions (0 Human, 1 Martian); the H lists the player's side
    SaveFile s = MakeSave();
    s.Sector(30).SetOwner(0);
    s.Sector(30).lists[2].push_back(SaveObject::MakeBuilding(58, 2, 30, 200, false, SaveObject::BuildingClass::Plain));
    s.Sector(3).SetOwner(1);
    s.Sector(3).lists[3].push_back(SaveObject::MakeBuilding(120, 3, 3, 200, false, SaveObject::BuildingClass::Plain));
    CHECK(PlayerHumanIn(s) == std::optional<bool>(true));          // a Human game: the Humans' London in the H lists
    SaveFile m = MakeSave();
    m.Sector(30).SetOwner(0);
    m.Sector(30).lists[3].push_back(SaveObject::MakeBuilding(58, 3, 30, 200, false, SaveObject::BuildingClass::Plain));
    m.Sector(3).SetOwner(1);
    m.Sector(3).lists[2].push_back(SaveObject::MakeBuilding(120, 2, 3, 200, false, SaveObject::BuildingClass::Plain));
    CHECK(PlayerHumanIn(m) == std::optional<bool>(false));         // a Martian game: the Martians' base in the H lists
    CHECK(!PlayerHumanIn(MakeSave()).has_value());                  // nothing to tell by
}

TEST("custom campaign: its own files beside it, found whatever their case")
{
    namespace fs = std::filesystem;
    const fs::path folder = fs::temp_directory_path() / "wowtests-custom-files";
    fs::remove_all(folder);
    fs::create_directories(folder / "my war" / "human" / "units");
    for (const char* name : { "My War.txt", "my war.INTRO.smk", "My War.outro.mp4", "My War.Briefing.txt" }) std::ofstream(folder / name) << "x";
    std::vector<std::string> warnings;
    bool ok = false;
    CustomCampaign c = CustomCampaign::Parse("kind = human\n", "My War.txt", warnings, ok);
    c.folder = folder;
    CHECK_EQ(c.Stem(), std::string("My War"));
    CHECK(c.Movie("intro") && c.Movie("intro")->filename() == "my war.INTRO.smk");
    CHECK(c.Movie("outro") && c.Movie("outro")->filename() == "My War.outro.mp4");
    CHECK(c.Briefing().has_value());
    CHECK(c.Reskins() && c.Reskins()->filename() == "my war");
    CustomCampaign none = CustomCampaign::Parse("kind = human\n", "Other.txt", warnings, ok);
    none.folder = folder;
    CHECK(!none.Movie("intro") && !none.Briefing() && !none.Reskins());
    fs::remove_all(folder);
}

TEST("custom campaign: its own colours (update 333)")
{
    std::vector<std::string> warnings;
    bool ok = false;
    const CustomCampaign c = CustomCampaign::Parse("name = Red Skies\nkind = martian\nhue martians = 200\nhue humans = -30\n", "Red Skies.txt", warnings, ok);
    CHECK(ok);
    CHECK(warnings.empty());
    CHECK(c.hueMartians.has_value() && *c.hueMartians == 200);
    CHECK(c.hueHumans.has_value() && *c.hueHumans == 330);
    CHECK(!c.hueCivilOther.has_value());
    const CustomCampaign civil = CustomCampaign::Parse("kind = human civil war\nhue civil war other side = 90\n", "Rivals.txt", warnings, ok);
    CHECK(civil.hueCivilOther.has_value() && *civil.hueCivilOther == 90);
    warnings.clear();
    CustomCampaign::Parse("kind = human\nhue humans = red\n", "Bad.txt", warnings, ok);
    CHECK(!warnings.empty());
}

// (round 386) a group past the original's most split into groups it knows, every unit kept
TEST("save bridge: a unit's group of 12 split into 5, 5 and 2 for the original, its forces kept")
{
    SaveFile s = MakeSave();
    std::vector<bool> used = s.UsedIds();
    SaveObject big = SaveObject::MakeUnit(12, 0, 30, 12, 100, false);
    big.Renumber(used);
    s.Sector(30).lists[0].push_back(big);
    const size_t before = s.Sector(30).lists[0].size();
    const std::vector<uint8_t> bytes = s.Write();
    const auto c = wow::hooks::ConvertForOriginal("Human.001", bytes, 1, 5);
    REQUIRE(c.ok);
    const SaveFile back = SaveFile::Parse(c.bytes);
    const auto& list = back.Sector(30).lists[0];
    CHECK_EQ(list.size(), before + 2);
    size_t total = 0, most = 0;
    std::vector<size_t> ids;
    for (const SaveObject& o : list)
    {
        if (o.Type() != 12) continue;
        total += o.BattleUnitCount();
        most = std::max(most, o.BattleUnitCount());
        ids.push_back(size_t(o.Id()));
    }
    CHECK_EQ(total, size_t(12));
    CHECK_EQ(most, size_t(5));
    std::sort(ids.begin(), ids.end());
    CHECK(std::adjacent_find(ids.begin(), ids.end()) == ids.end());
    CHECK(c.reason.find("split") != std::string::npos);
    // and nothing split with the limit off
    const auto kept = wow::hooks::ConvertForOriginal("Human.001", bytes, 1, 0);
    CHECK(kept.bytes == bytes);
}

// (round 387) the save editor's group step: one more unit, a copy of the last with an id of its own, and one fewer
TEST("save editor: a group grown by one gets a new id; shrunk by one, the count follows")
{
    SaveFile s = MakeSave();
    std::vector<bool> used = s.UsedIds();
    SaveObject o = SaveObject::MakeUnit(12, 0, 30, 3, 100, false);
    o.Renumber(used);
    REQUIRE(o.DuplicateLastVehicle());
    const auto ids = o.IdOffsets();
    const int id = SaveFile::TakeId(used);
    for (int b = 0; b < 4; b++) o.bytes[ids.back() + size_t(b)] = uint8_t(uint32_t(id) >> (8 * b));
    CHECK_EQ(o.BattleUnitCount(), size_t(4));
    std::vector<uint32_t> seen;
    for (size_t at : o.IdOffsets()) seen.push_back(uint32_t(o.bytes[at]) | uint32_t(o.bytes[at + 1]) << 8 | uint32_t(o.bytes[at + 2]) << 16 | uint32_t(o.bytes[at + 3]) << 24);
    std::sort(seen.begin(), seen.end());
    CHECK(std::adjacent_find(seen.begin(), seen.end()) == seen.end());
    CHECK(o.RemoveBattleUnit(3));
    CHECK_EQ(o.BattleUnitCount(), size_t(3));
    s.Sector(30).lists[0].push_back(o);
    CHECK(SaveFile::Parse(s.Write()).Sector(30).lists[0].back().BattleUnitCount() == 3);
}

// (round 492, V034-PLAN.md 1.10) a made earth of more than 30 sectors: the original's layout for 1-30, then the
// engine's own versioned block for 31 on, found from the end; read back the same, and a save of 30 stays the original's
TEST("save: sectors past 30 in the engine's own block, read back the same")
{
    SaveFile s = MakeSave();
    s.campaignFlags = CampaignFlags::Multiverse;
    const std::vector<uint8_t> thirty = s.Write();
    CHECK(!(SaveFile::Parse(thirty).campaignFlags & CampaignFlags::WideSectors));
    CHECK_EQ(SaveFile::Parse(thirty).SectorCount(), 30);
    s.Sector(45).SetOwner(1);       // (the save grows to it)
    s.Sector(40).rest = SectorRest(0);
    CHECK_EQ(s.SectorCount(), 45);
    CHECK_EQ(s.Sector(44).Owner(), 2);
    const std::vector<uint8_t> first = s.Write();
    REQUIRE(first.size() > thirty.size());
    // the original's part is the 30-sector save's, but for the tag's flag
    CHECK(std::equal(thirty.begin() + 12, thirty.end(), first.begin() + 12));
    const SaveFile back = SaveFile::Parse(first);
    CHECK(back.campaignFlags & CampaignFlags::WideSectors);
    CHECK_EQ(back.SectorCount(), 45);
    CHECK_EQ(back.Sector(45).Owner(), 1);
    CHECK_EQ(back.Sector(40).Owner(), 0);
    CHECK_EQ(back.Sector(3).Owner(), 1);
    CHECK(back.Write() == first);
    // the owners read straight from the bytes (the load menu's) reach past 30 too
    const std::vector<int> owners = SaveInfo::SectorOwners(first);
    REQUIRE(owners.size() >= 46);
    CHECK_EQ(owners[45], 1);
    // the block's version unknown: refused, not misread
    std::vector<uint8_t> later = first;
    const size_t at = 12 + size_t(later[later.size() - 8] | later[later.size() - 7] << 8 | later[later.size() - 6] << 16 | later[later.size() - 5] << 24);
    later[at + 4] = 2;
    bool threw = false;
    try { (void)SaveFile::Parse(later); } catch (const std::exception&) { threw = true; }
    CHECK(threw);
}

// (round 493, the owner: "the original game export should always notify users if it will make automatic changes to
// their files on export") a conversion says what it changed by itself: a 45-sector game made the original's 30, and a
// group past five split; an untouched save says nothing
TEST("save bridge: what a conversion for the original changes by itself is listed, to warn of first")
{
    SaveFile s = MakeSave();
    const auto same = wow::hooks::ConvertForOriginal("Human.001", s.Write(), 1, 5);
    REQUIRE(same.ok);
    CHECK(same.changes.empty());
    s.campaignFlags = CampaignFlags::Multiverse;
    s.Sector(45).SetOwner(1);
    std::vector<bool> used = s.UsedIds();
    SaveObject big = SaveObject::MakeUnit(12, 0, 30, 12, 100, false);
    big.Renumber(used);
    s.Sector(30).lists[0].push_back(big);
    const auto c = wow::hooks::ConvertForOriginal("Human.001", s.Write(), 1, 5);
    REQUIRE(c.ok);
    CHECK_EQ(SaveFile::Parse(c.bytes).SectorCount(), 30);
    bool sectors = false, split = false;
    for (const std::string& line : c.changes)
    {
        if (line.find("31-45") != std::string::npos) sectors = true;
        if (line.find("split") != std::string::npos) split = true;
    }
    CHECK(sectors);
    CHECK(split);
}

#include "core/SaveBlocks.h"

TEST("save blocks: each its own version, the width its largest count needs (round 517, V034-PLAN.md 2.16)")
{
    CHECK_EQ(BlockVersion(0), 1);
    CHECK_EQ(BlockVersion(256), 1);         // one lead and 255 more: a byte, stored less one
    CHECK_EQ(BlockVersion(257), 2);
    CHECK_EQ(BlockVersion(65536), 2);
    CHECK_EQ(BlockVersion(65537), 3);
    CHECK_EQ(BlockVersion(uint64_t(1) << 24), 3);
    CHECK_EQ(BlockVersion((uint64_t(1) << 24) + 1), 4);
    SaveFile s = MakeSave();
    auto find = [](const std::vector<SaveBlock>& all, const std::string& name) {
        for (const SaveBlock& b : all) if (b.name == name) return b;
        return SaveBlock{};
    };
    std::vector<SaveBlock> blocks = SaveBlocks(s);
    CHECK_EQ(int(find(blocks, "sectors").most), 30);
    CHECK(find(blocks, "sectors").Original() && find(blocks, "sectors").Version() == 1);
    // a group of 12: still v1, but past what the original makes
    s.Sector(3).lists[0].push_back(SaveObject::MakeUnit(62, 0, 3, 12, 100, false));
    blocks = SaveBlocks(s);
    const SaveBlock group = find(blocks, "a group's battle units");
    CHECK_EQ(int(group.most), 12);
    CHECK_EQ(group.Version(), 1);
    CHECK(!group.Original());
    CHECK(find(blocks, "a sector's list").most >= 1);
    // 45 sectors: v1 (a byte holds them), past the original's 30
    s.Sector(45).SetOwner(1);
    blocks = SaveBlocks(s);
    CHECK_EQ(int(find(blocks, "sectors").most), 45);
    CHECK(!find(blocks, "sectors").Original());
    const std::string line = SaveBlocksLine(blocks);
    CHECK(line.find("sectors 45 (v1, past the original's 30)") != std::string::npos);
    CHECK(line.find("a group's battle units 12 (v1, past the original's 5)") != std::string::npos);
}

#include "core/SaveSort.h"
#include <filesystem>
#include <fstream>

TEST("saves fixed, updated and sorted: what a save is, what's wrong, the fix kept beside the old (round 518, V034-PLAN.md 2.15)")
{
    CHECK(LooksLikeSave("Human.001") && LooksLikeSave("martiancw.002") && LooksLikeSave("Custom.010") && LooksLikeSave("Multiverse.003"));
    CHECK(!LooksLikeSave("Human.001.old") && !LooksLikeSave("Human.001.rules") && !LooksLikeSave("README.txt") && !LooksLikeSave("Human.01"));
    SaveFile s = MakeSave();
    // two units with one id, and a sector held by a side no one knows
    std::vector<bool> used = s.UsedIds();
    SaveObject a = SaveObject::MakeUnit(62, 0, 3, 2, 100, false);
    a.Renumber(used);
    s.Sector(3).lists[0].push_back(a);
    s.Sector(3).lists[0].push_back(a);
    s.Sector(7).SetOwner(5);
    const std::vector<uint8_t> broken = s.Write();
    auto none = [](const std::string&) -> std::optional<std::string> { return std::nullopt; };
    const SaveIdentity id = IdentifySave("Human.004", broken, none);
    CHECK(id.readable);
    CHECK_EQ(id.side, std::string("Human"));
    CHECK_EQ(id.campaign, std::string("Human campaign"));
    CHECK_EQ(id.earth, std::string("the original's"));
    CHECK_EQ(int(id.fixable.size()), 2);
    CHECK(!id.upToDate);
    // repaired: every id once, sector 7 no one's; repaired again, nothing left
    SaveFile fixed = SaveFile::Parse(broken);
    CHECK_EQ(int(RepairSave(fixed).size()), 2);
    CHECK_EQ(fixed.Sector(7).Owner(), 2);
    CHECK(fixed.Sector(3).lists[0].back().Id() != fixed.Sector(3).lists[0][fixed.Sector(3).lists[0].size() - 2].Id());
    CHECK(RepairSave(fixed).empty());
    // the files beside it say the rest: a custom campaign's name, a moved home
    auto beside = [](const std::string& suffix) -> std::optional<std::string> {
        if (suffix == ".campaign") return std::string("Mars Attacks.txt\n");
        if (suffix == ".homes") return std::string("3:12");
        return std::nullopt;
    };
    const SaveIdentity custom = IdentifySave("Custom.010", broken, beside);
    CHECK_EQ(custom.campaign, std::string("custom: Mars Attacks.txt"));
    CHECK_EQ(custom.earth, std::string("the original's, homes moved"));
    // a folder fixed: the save written again, the old kept, a second fix keeps the first old one
    namespace fs = std::filesystem;
    const fs::path dir = fs::temp_directory_path() / "wowtests-savesort";
    fs::remove_all(dir);
    fs::create_directories(dir);
    { std::ofstream o(dir / "Human.004", std::ios::binary); o.write(reinterpret_cast<const char*>(broken.data()), std::streamsize(broken.size())); }
    { std::ofstream o(dir / "notes.txt"); o << "not a save"; }
    std::vector<std::string> log;
    auto saves = ScanSaves(dir.string(), false, log);
    REQUIRE(saves.size() == 1);
    CHECK(log.empty());
    CHECK(!saves[0].fixable.empty());
    saves = ScanSaves(dir.string(), true, log);
    CHECK(fs::exists(dir / "Human.004.old"));
    CHECK(!log.empty());
    std::vector<uint8_t> now;
    {
        // (round 603) closed before the folder is removed: Windows won't remove a file that's open (the CI's failure)
        std::ifstream back(dir / "Human.004", std::ios::binary);
        now.assign(std::istreambuf_iterator<char>(back), {});
    }
    CHECK(RepairSave(*std::make_unique<SaveFile>(SaveFile::Parse(now))).empty());
    log.clear();
    saves = ScanSaves(dir.string(), true, log);
    CHECK(log.empty());                 // nothing left to do: written once
    CHECK(!fs::exists(dir / "Human.004.old2"));
    fs::remove_all(dir);
}

#include "core/StateBrowser.h"

TEST("state browser: every value of a save with where it's kept, set through the save's own setters (round 520, V034-PLAN.md 2.11)")
{
    SaveFile s = MakeSave();
    std::vector<bool> used = s.UsedIds();
    SaveObject unit = SaveObject::MakeUnit(62, 0, 3, 2, 100, false);
    unit.Renumber(used);
    s.Sector(3).lists[0].push_back(unit);
    auto find = [](const std::vector<StateValue>& all, const std::string& path) {
        for (const StateValue& v : all) if (v.path == path) return v;
        return StateValue{};
    };
    std::vector<StateValue> all = StateValues(s);
    CHECK(find(all, "game.year").editable);
    CHECK(!find(all, "game.hours").editable);
    CHECK(!find(all, "sector.3.HUNI.0.id").where.empty());
    CHECK(!find(all, "sector.3.HUNI.0.id").editable);
    CHECK_EQ(find(all, "sector.3.HUNI.0.type").value, std::string("62"));
    CHECK_EQ(find(all, "sector.3.HUNI.0.unit.1.health").value, std::string("100"));
    CHECK_EQ(find(all, "sector.3.HUNI.0.unit.2.health").path, std::string());       // two units, no third
    // set, written, read back
    CHECK(SetStateValue(s, "game.year", "1899").empty());
    CHECK(SetStateValue(s, "game.month", "12").empty());
    CHECK(SetStateValue(s, "sector.3.owner", "1").empty());
    CHECK(SetStateValue(s, "sector.3.HUNI.0.unit.1.health", "42").empty());
    CHECK(SetStateValue(s, "sector.3.HUNI.0.x", "321").empty());
    CHECK(SetStateValue(s, "view.sector", "3").empty());
    const SaveFile back = SaveFile::Parse(s.Write());
    all = StateValues(back);
    CHECK_EQ(find(all, "game.year").value, std::string("1899"));
    CHECK_EQ(find(all, "game.month").value, std::string("12"));
    CHECK_EQ(back.dateTime[4], uint16_t(11));
    CHECK_EQ(find(all, "sector.3.owner").value, std::string("1"));
    CHECK_EQ(find(all, "sector.3.HUNI.0.unit.1.health").value, std::string("42"));
    CHECK_EQ(find(all, "sector.3.HUNI.0.unit.0.health").value, std::string("100"));
    CHECK_EQ(find(all, "sector.3.HUNI.0.x").value, std::string("321"));
    // refused, with the reason
    CHECK(!SetStateValue(s, "sector.3.owner", "7").empty());
    CHECK(SetStateValue(s, "sector.3.HUNI.0.id", "5").find("kept") == 0);
    CHECK_EQ(SetStateValue(s, "sector.3.HUNI.9.type", "1"), std::string("no such object"));
    CHECK_EQ(SetStateValue(s, "nothing.at.all", "1"), std::string("no such value"));
}

TEST("state browser: the research by its own counts, an item's state and hours set in place (round 521, V034-PLAN.md 2.11)")
{
    SaveFile s = MakeSave();
    std::vector<uint8_t> blob = { 'H', 'R', 'S', 'H' };
    auto u32 = [&](uint32_t v) { for (int b = 0; b < 4; b++) blob.push_back(uint8_t(v >> (8 * b))); };
    u32(0xFFFFFFFF); u32(0xFFFFFFFF); u32(0xFFFFFFFF); blob.push_back(0); blob.push_back(0);
    u32(1);                     // the current item
    u32(1);                     // one plan
    u32(2);                     // two pages
    blob.push_back(1); u32(1); u32(2); u32(0); u32(0);         // page 0: one item, done
    blob.push_back(0); u32(2); u32(1); u32(1); u32(96); u32(0); u32(2); u32(48);   // page 1: available 96 hours, locked 48
    s.research = blob;
    auto find = [](const std::vector<StateValue>& all, const std::string& path) {
        for (const StateValue& v : all) if (v.path == path) return v;
        return StateValue{};
    };
    std::vector<StateValue> all = StateValues(s);
    CHECK_EQ(find(all, "research.HRSH.current").value, std::string("1"));
    CHECK_EQ(find(all, "research.HRSH.selected.plan").value, std::string("-1"));
    CHECK_EQ(find(all, "research.HRSH.plan.0.page.0.item.0.state").value, std::string("2"));
    CHECK_EQ(find(all, "research.HRSH.plan.0.page.1.item.0.hours").value, std::string("96"));
    CHECK_EQ(find(all, "research.HRSH.plan.0.page.1.item.1.state").value, std::string("0"));
    CHECK_EQ(find(all, "research.unread").path, std::string());      // read to the end
    CHECK(SetStateValue(s, "research.HRSH.plan.0.page.1.item.1.state", "1").empty());
    CHECK(SetStateValue(s, "research.HRSH.plan.0.page.1.item.0.hours", "5").empty());
    CHECK(!SetStateValue(s, "research.HRSH.plan.0.page.1.item.0.state", "4").empty());
    CHECK(SetStateValue(s, "research.HRSH.plan.0.page.1.item.0.looked", "1").find("kept") == 0);
    CHECK_EQ(s.research.size(), blob.size());                   // set in place: the block's shape the same
    all = StateValues(SaveFile::Parse(s.Write()));
    CHECK_EQ(find(all, "research.HRSH.plan.0.page.1.item.1.state").value, std::string("1"));
    CHECK_EQ(find(all, "research.HRSH.plan.0.page.1.item.0.hours").value, std::string("5"));
}

// (round 562, V034-PLAN.md 5.5) the battle a game opens on: opening= in a war map's seed line (home, front or a sector),
// and a custom campaign's "opening battle ="
#include "core/Skirmish.h"
TEST("opening battle: opening= kept in a war map's seed line; a custom campaign's opening battle")
{
    for (const char* v : { "home", "front", "7" })
    {
        auto s = wow::skirmish::Parse(std::string("v1 kind=warmap opening=") + v);
        CHECK(s.has_value());
        if (!s) continue;
        CHECK(s->opening == (std::string(v) == "home" ? -1 : std::string(v) == "front" ? -2 : 7));
        CHECK(wow::skirmish::Describe(*s).find(std::string(" opening=") + v) != std::string::npos);
    }
    auto none = wow::skirmish::Parse("v1 kind=warmap");
    CHECK(none && none->opening == 0 && wow::skirmish::Describe(*none).find("opening") == std::string::npos);
    auto battle = wow::skirmish::Parse("v1 kind=battle opening=home");     // (a battle has no opening of its own)
    CHECK(battle && wow::skirmish::Describe(*battle).find("opening") == std::string::npos);
    std::vector<std::string> warnings;
    bool ok = false;
    wow::CustomCampaign c = wow::CustomCampaign::Parse("kind = human\nopening battle = 12\n", "Open.txt", warnings, ok);
    CHECK(ok && c.openingBattle == 12 && warnings.empty());
    c = wow::CustomCampaign::Parse("kind = human\nopening battle = soon\n", "Bad.txt", warnings, ok);
    CHECK(c.openingBattle == 0 && warnings.size() == 1);
}
