// The hooks (src/core/Hooks, docs/HOOKS.md): the manifest, the save check, padding maps. No game files needed.
#include "Test.h"
#include "core/Campaign.h"
#include "core/Hooks.h"
#include "core/SaveFile.h"

#include <cstring>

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
    tagged.insert(tagged.end(), save.begin(), save.end());
    CHECK(hooks::CheckSave("HumanCW.001", tagged).verdict == hooks::Verdict::EngineOnly);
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
