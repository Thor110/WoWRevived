// The hooks (src/core/Hooks, docs/HOOKS.md): the manifest, the save check, padding maps. No game files needed.
#include "Test.h"
#include "core/Campaign.h"
#include "core/Hooks.h"
#include "core/SaveFile.h"
#include "install/Installer.h"
#include "install/Shrink.h"
#include "core/Flac.h"
#include <cmath>
#include <filesystem>

#include <cstring>
#include <fstream>
#include <iterator>
#include <string>

using namespace wow;

namespace
{
    std::vector<uint8_t> SectorRest(uint32_t owner)
    {
        std::vector<uint8_t> rest(20, 0);
        std::memcpy(&rest[0], &owner, 4);
        std::memcpy(&rest[4], "DMGL", 4);
        rest.insert(rest.end(), { 1, 2, 3, 4 });
        return rest;
    }
    std::vector<uint8_t> MakeSaveBytes(int vehicles = 3)
    {
        SaveFile s;
        s.SetName("Hooks test");
        s.sector0.rest = SectorRest(2);
        for (int i = 1; i <= 30; i++) s.Sector(i).rest = SectorRest(2);
        s.Sector(30).lists[0].push_back(SaveObject::MakeUnit(12, 0, 30, vehicles, 100, false));
        s.Sector(30).lists[2].push_back(SaveObject::MakeBuilding(35, 2, 30, 89, true, SaveObject::BuildingClass::Plain));
        return s.Write();
    }
}

TEST("hooks: the manifest reads back, and a file beyond this build is told why")
{
    const hooks::Manifest ours = hooks::CurrentManifest("0.3.3", 316);
    const auto back = hooks::Manifest::Parse(ours.Text());
    REQUIRE(back.has_value());
    CHECK_EQ(back->Text(), ours.Text());
    CHECK(hooks::Beyond(ours, ours).empty());
    hooks::Manifest theirs = ours;
    for (auto& [k, v] : theirs.fields) { if (k == "hooks") v = "2"; if (k == "sectors") v = "60"; }
    const auto why = hooks::Beyond(theirs, ours);
    CHECK_EQ(why.size(), size_t(2));
}

TEST("hooks: the save check sorts saves by what the original loads")
{
    const std::vector<uint8_t> save = MakeSaveBytes();
    CHECK(hooks::CheckSave("SaveGame/Human.003", save).verdict == hooks::Verdict::Original);
    const auto past = hooks::CheckSave("Martian.012", save);
    CHECK(past.verdict == hooks::Verdict::Renamed);
    CHECK_EQ(past.renameTo, std::string("Martian.001"));
    CHECK(hooks::CheckSave("Custom.002", save).verdict == hooks::Verdict::Renamed);
    std::vector<uint8_t> tagged(EngineSaveTag, EngineSaveTag + 4);
    tagged.resize(EngineSaveHeader, 0);
    tagged[4] = uint8_t(EngineSaveVersion);     // the engine's header: its version, then the campaign (a Human civil war)
    tagged[8] = uint8_t(Campaign::HumanCivilWar);
    tagged.insert(tagged.end(), save.begin(), save.end());
    CHECK(hooks::CheckSave("HumanCW.001", tagged).verdict == hooks::Verdict::EngineOnly);
    // (update 324, wave 1) a header the engine can't load isn't "WoWEngine only": its version, or no campaign
    std::vector<uint8_t> newer = tagged;
    newer[4] = 99;
    CHECK(hooks::CheckSave("HumanCW.009", newer).verdict == hooks::Verdict::NotASave);
    std::vector<uint8_t> none = tagged;
    none[8] = 0;
    CHECK(hooks::CheckSave("HumanCW.009", none).verdict == hooks::Verdict::NotASave);
    // (and a slot as the original writes it: three digits)
    CHECK(hooks::CheckSave("Human.1abc", save).verdict == hooks::Verdict::Renamed);
    CHECK(hooks::CheckSave("Human.01", save).verdict == hooks::Verdict::Renamed);
    CHECK(hooks::CheckSave("Human.001", std::vector<uint8_t>{ 1, 2, 3 }).verdict == hooks::Verdict::NotASave);
    CHECK(!hooks::CheckSave("Human.001", MakeSaveBytes(12)).cautions.empty());     // more than the original's 5
}

TEST("hooks: a save's padding map trims and expands back byte for byte")
{
    const std::vector<uint8_t> save = MakeSaveBytes();
    const hooks::PadMap map = hooks::MapSave("Human.001", save);
    CHECK_EQ(map.Padding(), size_t(8 * 4));     // each battle object's two unset values: the 3 vehicles and the building's one
    const auto parsed = hooks::PadMap::Parse(map.Text());
    REQUIRE(parsed.has_value());
    const std::vector<uint8_t> content = hooks::Trim(save, *parsed);
    CHECK_EQ(content.size(), save.size() - map.Padding());
    const auto back = hooks::Expand(content, *parsed);
    REQUIRE(back.has_value());
    CHECK(*back == save);
    std::vector<uint8_t> wrong = content;
    wrong[0] ^= 1;
    CHECK(!hooks::Expand(wrong, *parsed).has_value());     // its hash refuses anything else
}

TEST("hooks: a KAT! archive's padding map trims and expands back byte for byte")
{
    // two entries: the table (44 bytes each), then each entry's 32-byte '*'-padded name and its data
    std::vector<uint8_t> a = { 'K', 'A', 'T', '!', 2, 0, 0, 0 };
    const size_t table = a.size();
    a.resize(table + 2 * 44, 0xCD);
    auto put = [&](size_t at, uint32_t v) { for (int b = 0; b < 4; b++) a[at + size_t(b)] = uint8_t(v >> (8 * b)); };
    const char* names[2] = { "ONE.SPR", "TWO.DAT" };
    const std::vector<uint8_t> data[2] = { { 1, 2, 3, 4, 5 }, { 9, 8, 7 } };
    for (int e = 0; e < 2; e++)
    {
        const size_t at = table + size_t(e) * 44;
        put(at, 0);
        const size_t offset = a.size() + 32;
        put(at + 4, uint32_t(offset));
        put(at + 8, uint32_t(data[e].size()));
        std::memcpy(&a[at + 12], names[e], std::strlen(names[e]) + 1);
        std::vector<uint8_t> head(32, '*');
        std::memcpy(head.data(), names[e], std::strlen(names[e]));
        a.insert(a.end(), head.begin(), head.end());
        a.insert(a.end(), data[e].begin(), data[e].end());
    }
    const hooks::PadMap map = hooks::MapKat("TEST.WoW", a);
    CHECK(map.Padding() > 2 * 20);
    const auto back = hooks::Expand(hooks::Trim(a, map), map);
    REQUIRE(back.has_value());
    CHECK(*back == a);
}

TEST("hooks: the start files load in the original as they are")
{
    CHECK(hooks::CheckSave("Human.000", MakeSaveBytes()).verdict == hooks::Verdict::Original);
}

TEST("hooks: a padding map with spaces or a long name in its file name reads back; a bad map is refused")
{
    const std::vector<uint8_t> save = MakeSaveBytes();
    for (const std::string& name : { std::string("My Save.000"), std::string(150, 'a') + ".000" })
    {
        const hooks::PadMap m = hooks::MapSave(name, save);
        const auto back = hooks::PadMap::Parse(m.Text());
        CHECK(back.has_value());
        if (!back) continue;
        CHECK_EQ(back->file, name);
        const auto again = hooks::Expand(hooks::Trim(save, m), *back);
        CHECK(again.has_value() && *again == save);
    }
    // a range far past the file, and a size the content can't make: refused, not allocated
    hooks::PadMap bad = hooks::MapSave("x.000", save);
    bad.ranges.push_back({ 0, size_t(-1), "fill", 0xCD });
    CHECK(!hooks::Expand(save, bad).has_value());
    hooks::PadMap big = hooks::MapSave("x.000", save);
    big.size = size_t(-1);
    CHECK(!hooks::Expand(save, big).has_value());
}

TEST("hooks: a manifest's sizes are compared part by part; what can't be read is beyond")
{
    const hooks::Manifest ours = hooks::CurrentManifest("0.3.3", 324);
    auto with = [&](const char* key, const char* value) {
        hooks::Manifest m = ours;
        for (auto& [k, v] : m.fields) if (k == key) v = value;
        return hooks::Beyond(m, ours).size();
    };
    CHECK_EQ(with("view", "640x480..1920x4000"), size_t(1));
    CHECK_EQ(with("units-per-object", "1..99999999999999999999"), size_t(1));
    CHECK_EQ(with("skirmish-units-per-object", "1.5..256"), size_t(1));
    CHECK_EQ(with("tick-hz", "60"), size_t(1));
    CHECK_EQ(with("view", "800x600..1024x768"), size_t(0));
}

TEST("hooks: the save bridge makes a save the original's (update 327, docs/SAVES.md)")
{
    const std::vector<uint8_t> save = MakeSaveBytes();
    // a tagged custom campaign's save (Martian): the header off, named for the Martians' first slot
    std::vector<uint8_t> tagged(EngineSaveTag, EngineSaveTag + 4);
    tagged.resize(EngineSaveHeader, 0);
    tagged[4] = uint8_t(EngineSaveVersion);
    const uint32_t word = CampaignFlags::Custom | CampaignFlags::Martian;
    for (int k = 0; k < 4; k++) tagged[size_t(8 + k)] = uint8_t(word >> (8 * k));
    tagged.insert(tagged.end(), save.begin(), save.end());
    const auto c = hooks::ConvertForOriginal("Custom.012", tagged);
    CHECK(c.ok);
    CHECK(c.bytes == save);
    CHECK_EQ(c.name, std::string("Martian.001"));
    CHECK(hooks::CheckSave(c.name, c.bytes).verdict == hooks::Verdict::Original);
    // a civil war's isn't (the original can't hold one faction on both sides); an original's stays as it is
    std::vector<uint8_t> civil = tagged;
    civil[8] = uint8_t(Campaign::HumanCivilWar); civil[9] = civil[10] = civil[11] = 0;
    CHECK(!hooks::ConvertForOriginal("HumanCW.001", civil).ok);
    const auto same = hooks::ConvertForOriginal("Human.004", save);
    CHECK(same.ok && same.bytes == save && same.name == "Human.004");
    CHECK_EQ(hooks::ConvertForOriginal("Human.012", save, 3).name, std::string("Human.003"));
}

TEST("launcher: the original game's files brought in before every start (round 557, _inmm.dll not found)")
{
    // an ini that had already chosen the original never copied WoW_patched.exe's DLLs into the game's folder; every
    // start now syncs them from resources\original first and names any still missing
    std::ifstream f(std::string(WOWENGINE_SOURCE_DIR) + "/src/launcher/main.cpp");
    const std::string text((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
    const size_t sync = text.find("syncOriginal();\n                        {"), launch = text.find("const fs::path exe = target / \"WoW_patched.exe\";");
    CHECK(sync != std::string::npos);
    CHECK(launch != std::string::npos);
    CHECK(sync < launch);
    CHECK(text.find("{ \"WoW_patched.exe\", \"Smackw32.dll\", \"_inmm.dll\" }") != std::string::npos);
}

TEST("install: the playlist written by the install, only the ripped tracks (round 558)")
{
    namespace fs = std::filesystem;
    const fs::path dir = fs::temp_directory_path() / "wowtests-playlist";
    std::error_code ec;
    fs::remove_all(dir, ec);
    fs::create_directories(dir / "Music-Human", ec);
    // no music: no playlist
    wow::install::WritePlaylist(dir);
    CHECK(!fs::exists(dir / "HumanMartianPlaylist.m3u8"));
    // two tracks ripped (an empty file isn't one): those two, in order
    std::ofstream(dir / "Music-Human" / "02 Track02.wav", std::ios::binary) << "RIFF";
    std::ofstream(dir / "Music-Human" / "04 Track04.wav", std::ios::binary) << "RIFF";
    std::ofstream(dir / "Music-Human" / "05 Track05.wav", std::ios::binary).flush();
    wow::install::WritePlaylist(dir);
    std::ifstream in(dir / "HumanMartianPlaylist.m3u8", std::ios::binary);
    const std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    CHECK_EQ(text, std::string("#EXTM3U\n#HumanMartianPlaylist.m3u8\nMusic-Human\\02 Track02.wav\nMusic-Human\\04 Track04.wav\n"));
    in.close();
    fs::remove_all(dir, ec);
}

// (round 597, V034-PLAN 7.9) the install made smaller: a ripped track becomes FLAC (checked, then the WAV goes), the
// playlist names it, and the tracks are found by either name
TEST("install: the music made FLAC, the playlist with it (round 597)")
{
    namespace fs = std::filesystem;
    const fs::path dir = fs::temp_directory_path() / "wowtests-shrink";
    std::error_code ec;
    fs::remove_all(dir, ec);
    fs::create_directories(dir / "Music-Human", ec);
    std::vector<int16_t> samples;
    for (int i = 0; i < 6000; i++) { samples.push_back(int16_t(9000 * std::sin(i * 0.05))); samples.push_back(int16_t(7000 * std::sin(i * 0.03))); }
    {
        std::ofstream wav(dir / "Music-Human" / "03 Track03.wav", std::ios::binary);
        auto u32 = [&](uint32_t v) { for (int k = 0; k < 4; k++) wav.put(char(v >> (8 * k))); };
        auto u16 = [&](uint16_t v) { wav.put(char(v)); wav.put(char(v >> 8)); };
        const uint32_t bytes = uint32_t(samples.size() * 2);
        wav << "RIFF"; u32(36 + bytes); wav << "WAVEfmt "; u32(16); u16(1); u16(2); u32(44100); u32(44100 * 4); u16(4); u16(16);
        wav << "data"; u32(bytes);
        wav.write(reinterpret_cast<const char*>(samples.data()), std::streamsize(bytes));
    }
    CHECK_EQ(wow::install::TrackFile(dir / "Music-Human", 3).filename().string(), std::string("03 Track03.wav"));
    CHECK_EQ(wow::install::LeftToShrink(dir).wavs, 1);         // (round 598) offered while there's a WAV
    CHECK(!wow::install::LeftToShrink(dir).archives);           // (no Dat.wow here)
    wow::install::ShrinkOptions o;
    o.archives = false;
    const wow::install::ShrinkResult r = wow::install::Shrink(dir, o, [](const std::string&, double) {});
    CHECK(!r.failed);
    CHECK(r.saved > 0);
    CHECK(!fs::exists(dir / "Music-Human" / "03 Track03.wav"));
    CHECK_EQ(wow::install::TrackFile(dir / "Music-Human", 3).filename().string(), std::string("03 Track03.flac"));
    std::ifstream flacFile(dir / "Music-Human" / "03 Track03.flac", std::ios::binary);
    const std::vector<uint8_t> packed((std::istreambuf_iterator<char>(flacFile)), std::istreambuf_iterator<char>());
    CHECK(wow::flac::Verify(packed, samples, 2, 44100));
    std::ifstream in(dir / "HumanMartianPlaylist.m3u8", std::ios::binary);
    const std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    CHECK_EQ(text, std::string("#EXTM3U\n#HumanMartianPlaylist.m3u8\nMusic-Human\\03 Track03.flac\n"));
    in.close();
    flacFile.close();
    CHECK_EQ(wow::install::LeftToShrink(dir).wavs, 0);         // (round 598) done: not offered again
    // (round 598) the rip's way: the samples straight to a checked FLAC, no WAV written
    std::string why;
    CHECK(wow::install::WriteCheckedFlac(dir / "Music-Human" / "04 Track04.flac", samples, 2, 44100, why));
    CHECK(why.empty());
    CHECK(!fs::exists(dir / "Music-Human" / "04 Track04.flac.new"));
    CHECK(!fs::exists(dir / "Music-Human" / "04 Track04.wav"));
    std::ifstream ripped(dir / "Music-Human" / "04 Track04.flac", std::ios::binary);
    const std::vector<uint8_t> rippedBytes((std::istreambuf_iterator<char>(ripped)), std::istreambuf_iterator<char>());
    CHECK(wow::flac::Verify(rippedBytes, samples, 2, 44100));
    ripped.close();
    fs::remove_all(dir, ec);
}

// (round 594, TASKLIST B1, the player's report: Martian units moved in the editor came back the Human player's) the
// original's routes hold no side, so a unit of the other side on a route came back the player's; its id now goes in
// the engine's RTSD block at the end, and a save whose routes hold only the player's is byte for byte the original's
TEST("save: the other side's units on routes stay theirs (round 594)")
{
    SaveFile s = SaveFile::Parse(MakeSaveBytes());
    const std::vector<uint8_t> plain = s.Write();
    auto route = [](SaveObject o) {
        SaveRoute r; r.origin = 30; r.destination = 29; r.flag5F = 1; r.path = { 30, 29 }; r.added = 1;
        SaveRouteEntry e; e.speed = 1; e.remaining = 50; e.hoursLeft = 50; e.segmentLeft = 50; e.segmentLength = 100; e.started = 1;
        r.objects.push_back(o); r.entries.push_back(e);
        return r;
    };
    // the player's on a route: no block, as the original writes it
    // (both made with id 0, as a start file's are: the block says where they are, not their ids)
    s.routes.push_back(route(SaveObject::MakeUnit(12, 0, 30, 2, 200, false)));
    const std::vector<uint8_t> ours = s.Write();
    CHECK(ours.size() > plain.size());
    CHECK(std::memcmp(&ours[ours.size() - 4], "RTSD", 4) != 0);
    // a Martian unit (list 1) on a route: kept the other side's through a write and a read
    SaveObject martian = SaveObject::MakeUnit(89, 1, 30, 3, 300, false);
    s.routes.push_back(route(martian));
    const std::vector<uint8_t> both = s.Write();
    CHECK(std::memcmp(&both[both.size() - 4], "RTSD", 4) == 0);
    const SaveFile back = SaveFile::Parse(both);
    REQUIRE(back.routes.size() == 2);
    CHECK_EQ(back.routes[0].objects[0].list, 0);
    CHECK_EQ(back.routes[1].objects[0].list, 1);
    CHECK_EQ(back.routes[1].objects[0].Type(), 89);
    CHECK(back.Write() == both);        // and again the same
}

// (round 595, TASKLIST B1, the owner: "If you make a sector contested, it is added to the first of a list of battles
// to play out when you actually play the campaign") the contested sectors' order: each new one at the end as the
// editor makes it, one no longer contested dropped, kept through a write and a read beside RTSD
TEST("save: the battles' order, as the editor makes them (round 595)")
{
    SaveFile s = SaveFile::Parse(MakeSaveBytes());
    const std::vector<uint8_t> plain = s.Write();
    s.AddNewBattles();
    CHECK(s.battleOrder.empty());                       // nowhere contested: nothing written
    CHECK(s.Write() == plain);
    s.Sector(30).lists[1].push_back(SaveObject::MakeUnit(89, 1, 30, 1, 300, false));     // London contested
    s.AddNewBattles();
    s.Sector(5).lists[0].push_back(SaveObject::MakeUnit(12, 0, 5, 1, 100, false));
    s.Sector(5).lists[1].push_back(SaveObject::MakeUnit(89, 1, 5, 1, 300, false));       // then sector 5
    s.AddNewBattles();
    CHECK(s.battleOrder == (std::vector<int>{ 30, 5 }));   // in the order made, not by number
    // a Martian on a route as well: both engine blocks, read back
    SaveRoute r; r.origin = 30; r.destination = 29; r.flag5F = 1; r.path = { 30, 29 }; r.added = 1;
    SaveRouteEntry e; e.speed = 1; e.remaining = 50; e.hoursLeft = 50; e.segmentLeft = 50; e.segmentLength = 100; e.started = 1;
    r.objects.push_back(SaveObject::MakeUnit(89, 1, 30, 1, 300, false)); r.entries.push_back(e);
    s.routes.push_back(r);
    const SaveFile back = SaveFile::Parse(s.Write());
    CHECK(back.battleOrder == (std::vector<int>{ 30, 5 }));
    REQUIRE(back.routes.size() == 1);
    CHECK_EQ(back.routes[0].objects[0].list, 1);
    // London no longer contested: dropped, the rest kept in order
    SaveFile later = back;
    later.Sector(30).lists[1].clear();
    later.AddNewBattles();
    CHECK(later.battleOrder == (std::vector<int>{ 5 }));
}
