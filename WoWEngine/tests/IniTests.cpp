// WoWRevived.ini (WoWPatches/Common/IniStore.h), shared by the engine, WoWLauncher and the patch DLLs: values kept
// as text, names matched without regard to case, as the registry it stands in for.
#include "Test.h"
#include "IniStore.h"
#include "core/SettingsTable.h"

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>

namespace fs = std::filesystem;

namespace
{
    std::string TempIni(const char* name)
    {
        const fs::path p = fs::temp_directory_path() / name;
        std::error_code ec;
        fs::remove(p, ec);
        return p.string();
    }
}

TEST("ini: set, save, load back")
{
    const std::string path = TempIni("wowtests-a.ini");
    {
        wow::IniStore ini;
        CHECK(!ini.Load(path));                       // not there yet
        ini.Set("Modern", "Menu scale", "200");
        ini.Set("Sound\\Volume", "Master", "0.750000");
        ini.Set("Main", "Full Screen", "1");
        CHECK(ini.Save());
    }
    wow::IniStore back;
    REQUIRE(back.Load(path));
    std::string v;
    CHECK(back.Get("Modern", "Menu scale", v) && v == "200");
    CHECK(back.Get("sound\\volume", "MASTER", v) && v == "0.750000");     // either case
    CHECK(back.Get("Main", "Full Screen", v) && v == "1");
    CHECK(!back.Get("Modern", "Nothing here", v));
    std::error_code ec;
    fs::remove(path, ec);
}

TEST("ini: a value set again replaces the old one; delete takes it out")
{
    const std::string path = TempIni("wowtests-b.ini");
    {
        std::ofstream f(path);
        f << "; comment\n[Modern]\nHUD scale=100\n";
    }
    wow::IniStore ini;
    REQUIRE(ini.Load(path));
    std::string v;
    CHECK(ini.Get("Modern", "HUD scale", v) && v == "100");
    ini.Set("modern", "hud scale", "150");
    CHECK(ini.Get("Modern", "HUD scale", v) && v == "150");
    CHECK(ini.IsDirty());
    CHECK(ini.Delete("Modern", "HUD scale"));
    CHECK(!ini.Get("Modern", "HUD scale", v));
    std::error_code ec;
    fs::remove(path, ec);
}

namespace
{
    std::string ReadAll(const std::string& path)
    {
        std::ifstream in(path, std::ios::binary);
        return std::string((std::istreambuf_iterator<char>(in)), {});
    }
    void WriteAll(const std::string& path, const std::string& text)
    {
        std::ofstream out(path, std::ios::binary);
        out << text;
    }
}

TEST("ini: a file in the old form is written back as it was")
{
    const std::string path = TempIni("wowtests-old.ini");
    const std::string text =
        "; WoW Revived settings, used instead of the registry key\r\n"
        "; HKLM\\SOFTWARE\\Rage\\Jeff Wayne's 'The War Of The Worlds'\\1.00.000 so the installation is portable.\r\n"
        "; [Main] is that key itself, the other sections are its subkeys. Every value is plain text.\r\n"
        "\r\n[Main]\r\nFull Screen=1\r\n"
        "\r\n[Sound\\Volume]\r\nMaster=0.750000\r\n";
    WriteAll(path, text);
    wow::IniStore ini;
    REQUIRE(ini.Load(path));
    CHECK(ini.Serialize() == text);
    // and a new store's file has the header and a blank line before each section
    wow::IniStore fresh;
    fresh.Set("Main", "Full Screen", "1");
    fresh.Set("Sound\\Volume", "Master", "0.750000");
    CHECK(fresh.Serialize() == text);
}

TEST("ini: comments and blank lines stay; a set value replaces its commented example")
{
    const std::string path = TempIni("wowtests-comments.ini");
    WriteAll(path,
        "; my settings\n"
        "\n[Modern]\n"
        "; The menus' size\n"
        "; Menu scale=100\n"
        "\n"
        "# a note\n"
        "Battle zoom=1\n"
        "\n[Sound]\n"
        "; Search Libraries First=0\n");
    {
        wow::IniStore ini;
        REQUIRE(ini.Load(path));
        ini.Set("Modern", "Menu scale", "150");          // replaces its example, where it was
        ini.Set("Modern", "Battle zoom", "0");           // changed in its own line
        ini.Set("Modern", "Selection keys", "1");        // new: after the last value
        ini.Set("Sound", "Search Libraries First", "1");
        CHECK(ini.Save());
    }
    const std::string back = ReadAll(path);
    CHECK(back ==
        "; my settings\r\n"
        "\r\n[Modern]\r\n"
        "; The menus' size\r\n"
        "Menu scale=150\r\n"
        "\r\n"
        "# a note\r\n"
        "Battle zoom=0\r\n"
        "Selection keys=1\r\n"
        "\r\n[Sound]\r\n"
        "Search Libraries First=1\r\n");
    wow::IniStore again;
    REQUIRE(again.Load(path));
    std::string v;
    CHECK(again.Get("Modern", "Menu scale", v) && v == "150");
    CHECK(!again.Get("Modern", "The menus' size", v));   // a comment isn't a value
}

TEST("ini: documenting adds comments and examples once, and keeps values that are set")
{
    wow::IniStore ini;
    ini.Set("Modern", "Battle zoom", "0");
    CHECK(ini.Document("Modern", { "The engine's options" }, "Battle zoom", "1", { "Zoom on the battle map." }));
    CHECK(ini.Document("Modern", { "The engine's options" }, "Menu scale", "100", { "The menus' size." }));
    CHECK(ini.Document("Sound", {}, "Search Libraries First", "0", { "Libraries first." }));
    const std::string once = ini.Serialize();
    CHECK(!ini.Document("Modern", { "The engine's options" }, "Battle zoom", "1", { "Zoom on the battle map." }));
    CHECK(!ini.Document("Modern", { "The engine's options" }, "Menu scale", "100", { "The menus' size." }));
    CHECK(!ini.Document("Sound", {}, "Search Libraries First", "0", { "Libraries first." }));
    CHECK(ini.Serialize() == once);
    std::string v;
    CHECK(ini.Get("Modern", "Battle zoom", v) && v == "0");
    CHECK(!ini.Get("Modern", "Menu scale", v));       // documented, not set
    CHECK(once.find("[Modern]\r\n; The engine's options\r\n\r\n; Zoom on the battle map.\r\nBattle zoom=0\r\n") != std::string::npos);
    CHECK(once.find("; The menus' size.\r\n; Menu scale=100\r\n") != std::string::npos);
    ini.Set("Modern", "Menu scale", "125");             // and setting it takes its example's place
    CHECK(ini.Serialize().find("; The menus' size.\r\nMenu scale=125\r\n") != std::string::npos);
}

TEST("settings table: a retired setting's lines leave an ini that has them, and nothing else does (round 627)")
{
    // an ini as round 485 onwards wrote it: the setting live under its comment, between two others
    wow::IniStore ini;
    ini.Parse("[Modern]\r\n; Downloads.\r\nDownloads in the game=0\r\n\r\n; 1: small touches on their days\r\n; (Santa hats).\r\n"
              "Seasonal touches=1\r\n\r\n; Pods.\r\nPods on made earths=0\r\n");
    CHECK(wow::settingstable::Document(ini));
    const std::string out = ini.Serialize();
    CHECK(out.find("Seasonal") == std::string::npos);
    CHECK(out.find("Santa") == std::string::npos);
    CHECK(out.find("; Downloads.\r\nDownloads in the game=0\r\n") != std::string::npos);
    CHECK(out.find("; Pods.\r\nPods on made earths=0\r\n") != std::string::npos);
    CHECK(out.find("Downloads in the game=0\r\n\r\n\r\n") == std::string::npos);     // (one blank line left, not two)
    // a commented example (an ini from before round 485) goes the same way; a second pass changes nothing more
    wow::IniStore old;
    old.Parse("[Modern]\r\n; 1: small touches.\r\n; Seasonal touches=0\r\n");
    wow::settingstable::Document(old);
    CHECK(old.Serialize().find("Seasonal") == std::string::npos);
    const std::string once = old.Serialize();
    CHECK(!wow::settingstable::Document(old));
    CHECK(old.Serialize() == once);
    CHECK(wow::settingstable::IsRetired("modern", "SEASONAL TOUCHES") && !wow::settingstable::IsRetired("Modern", "Menu scale"));
}

TEST("settings table: a missing WoWRevived.ini is made whole from the table, and made again the same")
{
    // (round 381: no default copy shipped; the game and the launcher write it from the table)
    wow::IniStore ini;
    CHECK(wow::settingstable::Document(ini));
    const std::string made = ini.Serialize();
    CHECK(!made.empty());
    CHECK(!wow::settingstable::Document(ini));      // (nothing more to add)
    CHECK(ini.Serialize() == made);
    wow::IniStore again;
    wow::settingstable::Document(again);
    CHECK(again.Serialize() == made);
    // every name once in its section, and each section described
    for (size_t i = 0; i < std::size(wow::settingstable::Settings); i++)
    {
        const auto& a = wow::settingstable::Settings[i];
        bool described = false;
        for (const auto& s : wow::settingstable::Sections) described |= std::string(s.name) == a.section;
        CHECK(described);
        for (size_t j = i + 1; j < std::size(wow::settingstable::Settings); j++)
        {
            const auto& b = wow::settingstable::Settings[j];
            CHECK(!(std::string(a.section) == b.section && std::string(a.name) == b.name));
        }
    }
}

TEST("settings table: documenting an install's ini keeps what's set, writes the rest as live lines, and adds nothing twice")
{
    const std::string path = TempIni("wowtests-doc.ini");
    WriteAll(path,
        "; WoW Revived settings, used instead of the registry key\r\n"
        "\r\n[Main]\r\nFull Screen=1\r\n"
        "\r\n[Sound\\Volume]\r\nMaster=0.500000\r\n"
        "\r\n[WoW Engine]\r\nLanguage=Italian\r\n");
    {
        wow::IniStore ini;
        REQUIRE(ini.Load(path));
        CHECK(wow::settingstable::Document(ini));
        CHECK(ini.Save());
    }
    wow::IniStore back;
    REQUIRE(back.Load(path));
    std::string v;
    CHECK(back.Get("Main", "Full Screen", v) && v == "1");             // (the original's, not in the table: kept)
    CHECK(back.Get("Sound\\Volume", "Master", v) && v == "0.500000");
    CHECK(back.Get("WoW Engine", "Language", v) && v == "Italian");
    CHECK(back.Get("Modern", "Battle zoom", v));                        // (round 485) written live, so an edit works
    CHECK(!back.Get("Screen", "Size", v));                              // (so the first start still takes the desktop's)
    const std::string once = back.Serialize();
    CHECK(once.find("; The CD music. 1 on, 0 off.\r\nCD=1\r\n") != std::string::npos);
    CHECK(once.find("; CD=1") == std::string::npos);
    CHECK(!wow::settingstable::Document(back));
    CHECK(back.Serialize() == once);
}

// (round 485, a player's report: their edits to the commented examples did nothing) an old ini's commented
// example comes out a live line, with what the player wrote in it
TEST("settings table: an old ini's commented examples become live lines, keeping the player's values")
{
    const std::string path = TempIni("wowtests-doc-old.ini");
    WriteAll(path,
        "\r\n[BattleMap]\r\n; EnableFogOfWar=0\r\n");
    {
        wow::IniStore ini;
        REQUIRE(ini.Load(path));
        CHECK(wow::settingstable::Document(ini));
        CHECK(ini.Save());
    }
    wow::IniStore back;
    REQUIRE(back.Load(path));
    std::string v;
    CHECK(back.Get("BattleMap", "EnableFogOfWar", v) && v == "0");
    CHECK(back.Serialize().find("; EnableFogOfWar=") == std::string::npos);
}

// (round 369, Presets.cpp) the presets by each setting's type: every [Modern] switch has its place in each, without a
// line of its own
TEST("presets: the original game turns every modern switch off (the \"original\" ones on), the defaults are the table's")
{
    using namespace wow::settingstable;
    int switches = 0;
    for (const Setting& s : Settings)
    {
        const std::string section = s.section, name = s.name, example = s.example;
        const char* original = PresetValue(0, s);
        const char* defaults = PresetValue(1, s);
        const char* modern = PresetValue(2, s);
        if (section == "Modern" && name != "Discord rich presence" && name != "Modern options"     // (round 387: the master switch, its own button)
            && name != "Menus file" && name != "Menus file pages")                                    // (round 559: the player's own file, no preset's)
        {
            REQUIRE(original && defaults && modern);
            CHECK_EQ(std::string(defaults), example);
            if (example == "0" || example == "1")
            {
                switches++;
                const bool saysOriginal = name.find("riginal") != std::string::npos;
                CHECK_EQ(std::string(original), std::string(saysOriginal ? "1" : "0"));
                CHECK_EQ(std::string(modern), std::string(saysOriginal ? "0" : "1"));
            }
        }
        if (section == "Multiplayer" && name == "Speed control") CHECK_EQ(std::string(original), std::string("0"));
        // (round 560) the demo battles: on after 3 minutes with WoW Engine's options, none in the original's preset
        if (section == "Modern" && name == "Demo battle after") { CHECK_EQ(std::string(original), std::string("0")); CHECK_EQ(std::string(modern), std::string("3")); }
        if (section == "Mods") CHECK_EQ(std::string(original), std::string(""));
        if (section == "Screen" || section == "Keys" || section == "WoW Engine" || section.rfind("Sound", 0) == 0) CHECK(!original && !defaults && !modern);
    }
    CHECK(switches >= 15);
}

// (round 559, README section 15 "Menus file") WoWEngine.ini, the menus' layouts
#include "core/MenuLayout.h"

TEST("menus file: rows hidden by commenting out, moved, added; rows it doesn't name keep their place")
{
    using namespace wow::menulayout;
    // the keys a row gets
    CHECK(RowKey(1036, 0x9003, 0, "x") == "t1036");
    CHECK(RowKey(0, 0x9021, 14, "Enemy: random") == "c9021.14");
    CHECK(RowKey(0, 0x80B6, 0, "Exit Game") == "c80B6");
    CHECK(RowKey(0, 0, 0, "Attackers come from") == "nattackers-come-from");
    std::vector<std::string> used;
    CHECK(Unique("t5", used) == "t5" && Unique("t5", used) == "t5#2");

    const File file = Parse(Header() +
        "\n[Main Menu 0x90]\n"
        "t1019 = Main Menu\n"
        "c9020 = Skirmish\n"            // moved up
        "t1030 = Resume Campaign\n"
        ";t1036 = Start New Campaign\n" // hidden
        "add = Quick battle | skirmish kind=battle seed=7\n"
        ";add = Not this one | open 0x9001\n"
        "c80B6 = \"Leave\"\n"
        "; a note of the reader's own\n"
        "[Nothing 0xZZ]\nt1 = x\n");
    REQUIRE(file.menus.size() == 1);
    const MenuSpec* spec = file.Find(0x90);
    REQUIRE(spec != nullptr);
    CHECK(spec->name == "Main Menu");
    CHECK(spec->lines.size() == 7);
    CHECK(spec->lines[4].added() && spec->lines[4].text == "Quick battle" && spec->lines[4].action == "skirmish kind=battle seed=7");
    CHECK(spec->lines[5].added() && spec->lines[5].hidden);
    CHECK(spec->Find("c80B6")->text == "\"Leave\"");

    // the engine's rows: heading, Resume, Start New, Skirmish, Custom (the file doesn't name it), Exit
    const std::vector<std::string> keys = { "t1019", "t1030", "t1036", "c9020", "c9005", "c80B6" };
    const std::vector<int> order = Order(*spec, keys);
    // heading, Skirmish, Resume, the added row, Exit; Custom after Skirmish, the row before it in the engine's order
    const std::vector<int> want = { 0, 3, 4, 1, -1, 5 };
    CHECK(order == want);
    // no section: nothing found, the engine's own menu
    CHECK(file.Find(0x8E) == nullptr);
    // a section written out reads back as every row shown, in order
    const File again = Parse(Section(0x8E, "Game Options", { { "t1025", "Game Options" }, { "c74", "Previous Menu" } }));
    REQUIRE(again.Find(0x8E) != nullptr);
    const std::vector<int> same = Order(*again.Find(0x8E), { "t1025", "c74" });
    CHECK(same == std::vector<int>({ 0, 1 }));
}

// (round 586, the menu editor, Ctrl+F11) a section completed with the engine's rows, written, put in the file
TEST("menus file: the menu editor's section completed, written and replaced in the file")
{
    using namespace wow::menulayout;
    const File file = Parse("; head\n\n[A 0x10]\nt2 = Two\n;t1 = One\n\n[B 0x20]\nt9 = Nine\n");
    // the engine has One, Two, Three: Three (unnamed) goes straight after Two, the row before it, as Order shows it
    MenuSpec spec = Complete(file.Find(0x10), 0x10, "A", { { "t1", "One" }, { "t2", "Two" }, { "t3", "Three\nlines" } });
    REQUIRE(spec.lines.size() == 3);
    CHECK(spec.lines[0].key == "t2" && spec.lines[1].key == "t3" && spec.lines[2].key == "t1" && spec.lines[2].hidden);
    CHECK(spec.lines[1].text == "Three lines");
    // a menu the file hasn't: the engine's rows as they are
    const MenuSpec fresh = Complete(nullptr, 0x30, "C", { { "t5", "Five" } });
    CHECK(fresh.name == "C" && fresh.lines.size() == 1);
    // renamed, an added row: written and read back the same
    spec.lines[0].text = "\"Deux\"";
    Line add;
    add.key = "add";
    add.text = "Mine";
    add.action = "open 0x9001";
    spec.lines.push_back(add);
    const std::string section = WriteSection(spec);
    CHECK(section == "[A 0x10]\nt2 = \"Deux\"\nt3 = Three lines\n;t1 = One\nadd = Mine | open 0x9001\n");
    const std::string text = ReplaceSection("; head\n\n[A 0x10]\nt2 = Two\n;t1 = One\n\n[B 0x20]\nt9 = Nine\n", 0x10, section);
    CHECK(text == "; head\n\n" + section + "\n[B 0x20]\nt9 = Nine\n");
    const File back = Parse(text);
    REQUIRE(back.Find(0x10) != nullptr && back.Find(0x20) != nullptr);
    CHECK(back.Find(0x10)->lines.size() == 4 && back.Find(0x10)->lines[3].action == "open 0x9001");
    // the last section replaced, a new one added at the end, one taken out
    CHECK(ReplaceSection(text, 0x20, "[B 0x20]\nt9 = Nueve\n").find("t9 = Nueve") != std::string::npos);
    CHECK(ReplaceSection("[A 0x10]\nt1 = x", 0x40, "[D 0x40]\nt4 = y\n") == "[A 0x10]\nt1 = x\n\n[D 0x40]\nt4 = y\n");
    const std::string gone = ReplaceSection(text, 0x10, "");
    CHECK(Parse(gone).Find(0x10) == nullptr && Parse(gone).Find(0x20) != nullptr && gone.rfind("; head", 0) == 0);
}

// (round 587, V034-PLAN.md 4.6) RideCameras.ini: each unit type's seat, auto from its model or numbers of its own
#include "core/RideCamera.h"

TEST("ride cameras: a type's section over [Default], auto and numbers, the seat from a model's top")
{
    using namespace wow::ridecam;
    const File file = Parse(Header() +
        "\n[Fighting Machine 0x2D]\nHeight = auto+6   ; a note\nForward = 12\nPitch = -5\n"
        "[Tank 7]\nheight = 30\nModel = 1\n[Nothing here]\nHeight = 99\n");
    CHECK(file.Has(0x2D) && file.Has(7) && !file.Has(99));
    const Seat a = file.For(0x2D);
    CHECK(a.height.isAuto && a.height.amount == 6 && a.height.Resolve(50) == 56);
    CHECK(!a.forward.isAuto && a.forward.Resolve(3) == 12);
    CHECK(a.pitch == -5 && a.side == 0 && !a.model);
    const Seat b = file.For(7);
    CHECK(!b.height.isAuto && b.height.amount == 30 && b.forward.isAuto && b.model);
    const Seat d = file.For(1234);              // [Default]'s
    CHECK(d.height.isAuto && d.height.amount == 0 && d.forward.isAuto);
    Value fixed3, auto6, autoLess, fixed30;
    fixed3.isAuto = false; fixed3.amount = 3;
    auto6.amount = 6; autoLess.amount = -2.5;
    fixed30.isAuto = false; fixed30.amount = 30;
    CHECK(ParseValue("auto-4", {}).amount == -4);
    CHECK(ParseValue("nonsense", fixed3).amount == 3);
    CHECK(auto6.Text() == "auto+6");
    CHECK(autoLess.Text() == "auto-2.5");
    CHECK(fixed30.Text() == "30");
    // a model: a body low and long, a head on top toward the front; the eye at the head's front, its middle height
    std::vector<Point> model = { { -20, 0, 10 }, { 20, 0, 10 }, { -10, 5, 60 }, { 8, -5, 66 }, { 6, 4, 62 } };
    double forward = 0, height = 0;
    REQUIRE(FromModel(model, forward, height));
    CHECK(forward == 10 && height > 62 && height < 65);
    CHECK(!FromModel({}, forward, height));
    // the section the engine writes reads back as the same seat
    Seat s;
    s.height = auto6;
    s.forward.isAuto = false;
    s.forward.amount = 12;
    s.side = -3;
    s.model = true;
    const File back = Parse(Section(0x2D, "Fighting Machine", s, 10, 63, true));
    const Seat r = back.For(0x2D);
    CHECK(r.height.Text() == "auto+6" && r.forward.Text() == "12" && r.side == -3 && r.model);
}

#include "core/PresetFile.h"

TEST("preset files (round 589): [Preset]'s name in each language, the base, every other section's lines in order")
{
    using namespace wow::presetfile;
    const Preset p = Parse("\xEF\xBB\xBF; a comment\r\n[Preset]\r\nName = Modern game\r\nName.fr = Jeu moderne\r\nAbout = The modern game.\r\n"
                           "Base = Defaults\r\n\r\n[Modern]\r\nBridge control = 1\r\n; Unlimited building = 1\r\nPod requests = 2\r\n"
                           "[Tweak]\r\nPods = 12\r\nno equals sign here\r\n");
    CHECK_EQ(p.Name(0), std::string("Modern game"));
    CHECK_EQ(p.Name(1), std::string("Jeu moderne"));
    CHECK_EQ(p.Name(2), std::string("Modern game"));        // (no German one: the English)
    CHECK_EQ(p.About(4), std::string("The modern game."));
    CHECK(p.base == Base::Defaults);
    CHECK_EQ(p.lines.size(), size_t(3));
    CHECK_EQ(p.lines[0].section, std::string("Modern"));
    CHECK_EQ(p.lines[0].key, std::string("Bridge control"));
    CHECK_EQ(p.lines[1].value, std::string("2"));
    CHECK_EQ(p.lines[2].section, std::string("Tweak"));
    CHECK_EQ(p.lines[2].value, std::string("12"));
    CHECK(Parse("[Preset]\nBase = original\n").base == Base::Original);
    CHECK(Parse("[Preset]\nBase = whatever\n").base == Base::None);
    CHECK(Parse("Bridge control = 1\n").lines.empty());     // (outside any section: skipped)
}

#include "core/Tidy.h"

TEST("tidy (round 590): only the programs' leftovers taken away; downloads, kept copies and the original's files left")
{
    using namespace wow::tidy;
    namespace fs = std::filesystem;
    CHECK(Classify("WoWEngine.previous.log") == Kind::KeptLog);
    CHECK(Classify("Skirmish.previous.rec") == Kind::KeptRecord);
    CHECK(Classify("units.txt.part") == Kind::HalfWritten);
    CHECK(Classify("state.TMP") == Kind::HalfWritten);
    CHECK(Classify("WoWRevived-HD-movies-EN.zip.part") == Kind::Download);
    CHECK(Classify("Human.001.old") == Kind::KeptCopy);
    CHECK(Classify("Human.001.old3") == Kind::KeptCopy);
    CHECK(Classify("smackw32.dll.previous") == Kind::OriginalKept);
    CHECK(Classify("Human.001") == Kind::None);
    CHECK(Classify("oldmap.txt") == Kind::None);
    CHECK(Classify("Golden.bold") == Kind::None);
    CHECK(Removable(Kind::KeptLog) && Removable(Kind::HalfWritten) && !Removable(Kind::Download) && !Removable(Kind::OriginalKept) && !Removable(Kind::KeptCopy));

    const fs::path game = fs::temp_directory_path() / "wowtests-tidy";
    std::error_code ec;
    fs::remove_all(game, ec);
    fs::create_directories(game / "SaveGame");
    fs::create_directories(game / "Mods" / "Mine");
    fs::create_directories(game / "DAT");
    auto make = [](const fs::path& p) { std::ofstream(p, std::ios::binary) << "x"; };
    make(game / "WoWEngine.previous.log");
    make(game / "smackw32.dll.previous");
    make(game / "WoWRevived-HD-movies-EN.zip.part");
    make(game / "SaveGame" / "Skirmish.previous.rec");
    make(game / "SaveGame" / "Human.001.old");
    make(game / "SaveGame" / "Human.001");
    make(game / "Mods" / "Mine" / "units.txt.part");
    make(game / "DAT" / "humanbd.spr.previous");     // (DAT never looked in)
    const std::vector<fs::path> folders = Folders(game, game, game / "SaveGame");
    CHECK_EQ(folders.size(), size_t(4));             // the game (and programs, the same), SaveGame, Mods, Mods/Mine
    const std::vector<Item> found = Find(folders);
    CHECK_EQ(found.size(), size_t(6));
    const Result r = Clean(found);
    CHECK_EQ(r.removed, 3);
    CHECK_EQ(r.left, 3);
    CHECK(!fs::exists(game / "WoWEngine.previous.log") && !fs::exists(game / "SaveGame" / "Skirmish.previous.rec") && !fs::exists(game / "Mods" / "Mine" / "units.txt.part"));
    CHECK(fs::exists(game / "smackw32.dll.previous") && fs::exists(game / "WoWRevived-HD-movies-EN.zip.part") && fs::exists(game / "SaveGame" / "Human.001.old"));
    CHECK(fs::exists(game / "SaveGame" / "Human.001") && fs::exists(game / "DAT" / "humanbd.spr.previous"));
    CHECK_EQ(r.lines.size(), size_t(7));
    fs::remove_all(game, ec);
}
