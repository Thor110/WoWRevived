// (round 559, TASKLIST U2, README section 15 "Menus file") WoWEngine.ini: every menu's rows laid out in a file of its
// own, beside WoWRevived.ini (the settings), as WoWLauncher.ini will be the launcher's. Each menu a section named by
// its id ("[Main Menu 0x9001]": the hex number is what counts, the words are for reading); each row a line,
//   t1234 = New Campaign          (a row: its key, then its caption, for reading only)
//   ;t1235 = Load Game            (commented out: the row hidden)
//   add = Quick battle | skirmish kind=battle seed=7     (a row of the file's own: its caption and what it does)
// in the order they're shown. A row the file never names (a newer engine's) stays where the engine put it; a menu
// the file has no section for is the engine's own. The engine writes a menu's section the first time it is shown, if
// the file hasn't one, so the file comes to list every menu the player has opened.
//
// A row's key: t<id> for a row whose caption is TEXT.ojd's (or the engine's own text table's) string <id>, the
// same in every language; c<command hex>[.<param>] for a button of the engine's own caption; n<caption> otherwise;
// a second row of the same key gets "#2" after it.
#pragma once
#include <string>
#include <string_view>
#include <vector>

namespace wow::menulayout
{
    struct Line
    {
        std::string key;        // a row's key ("add" for a row of the file's)
        std::string text;       // its caption (an added row's), or the caption written for reading
        std::string action;     // an added row's: "open 0x9020", "skirmish <line>", "toggle Section/Key", "set Section/Key value"
        bool hidden = false;    // commented out
        bool added() const { return key == "add"; }
    };

    struct MenuSpec
    {
        int id = 0;
        std::string name;
        std::vector<Line> lines;
        const Line* Find(std::string_view key) const;
    };

    struct File
    {
        std::vector<MenuSpec> menus;
        const MenuSpec* Find(int id) const;
    };

    File Parse(std::string_view text);

    // A row's key from what the menu knows of it; Unique adds "#2", "#3" to keys already used
    std::string RowKey(int textId, int command, int param, std::string_view caption);
    std::string Unique(const std::string& key, std::vector<std::string>& used);

    // A menu's section, every row active, ready to append to the file
    std::string Section(int id, std::string_view name, const std::vector<std::pair<std::string, std::string>>& rows);
    // The file's opening comment (written when the engine makes the file)
    std::string Header();

    // The order a menu's rows are shown in, given each row's key in the engine's order: indexes into keys, and -1 - n
    // for the n-th added line; hidden rows are left out. Rows the file doesn't name follow the row before them.
    std::vector<int> Order(const MenuSpec& spec, const std::vector<std::string>& keys);

    // (round 586, the menu editor, Ctrl+F11) a menu's section with every row the engine has in it: the file's lines
    // (spec may be null: the engine's own menu), each engine row the file doesn't name put after the row before it, as
    // Order shows it; rows are (key, caption) in the engine's order
    MenuSpec Complete(const MenuSpec* spec, int id, std::string_view name, const std::vector<std::pair<std::string, std::string>>& rows);
    // a section as the file has it: hidden lines commented out, added rows "add = Caption | action"
    std::string WriteSection(const MenuSpec& spec);
    // the file's text with menu id's section put in place of the one there (added at the end if none); an empty
    // section takes it out
    std::string ReplaceSection(std::string_view file, int id, std::string_view section);
}
