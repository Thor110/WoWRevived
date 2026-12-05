// (round 559, TASKLIST U2, README section 15 "Menus file", core/MenuLayout.h) WoWEngine.ini, the menus' layouts:
// each menu, as it is shown, laid out as the file's section for it says (rows hidden, moved, the file's own rows
// added, the whole put on pages where it's taller than the room the screen gives the menus, as the lists are), and
// the section written the first time a menu is shown, if the file has none, so the file comes to list every menu
// the player has opened. A mod's own WoWEngine.ini (in its folder) is used in its place while the mod is on, and
// never written. [Modern] "Menus file": 0 not read, 1 read and written (the default), 2 read only; [Modern]
// "Menus file pages" 0 lets a layout run past the room instead of going on pages.
#include "frontend/FrontEnd.h"

#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>

#include <SDL3/SDL_log.h>

#include "core/EngineText.h"
#include "core/GameFiles.h"
#include "core/MenuLayout.h"

namespace wow
{
    namespace fs = std::filesystem;

    void FrontEnd::LayOutMenu(Menu& menu)
    {
        const int mode = ini.GetInt("Modern", "Menus file", 1);
        if (mode <= 0) return;
        // the file: a mod's first (read only), else the game folder's
        std::optional<fs::path> path;
        bool own = true;
        for (const fs::path& overlay : files.Overlays())
            if (auto found = GameFiles::ResolveIn(overlay, "WoWEngine.ini"))
            {
                std::error_code ec;
                own = fs::equivalent(overlay, files.Root(), ec);
                path = found;
                break;
            }
        if (!path) path = GameFiles::ResolveIn(files.Root(), "WoWEngine.ini");
        std::string text;
        if (path)
        {
            std::ifstream in(*path, std::ios::binary);
            std::ostringstream all;
            all << in.rdbuf();
            text = all.str();
        }
        const menulayout::File file = menulayout::Parse(text);
        const menulayout::MenuSpec* spec = file.Find(menu.Id());
        if (!spec)
        {
            if (mode != 1 || !own) return;
            // the menu's section written as the engine has it: its heading (the first row, if it takes no input) its name
            const auto rows = menu.RowKeys();
            if (rows.empty()) return;
            std::string name = menu.Buttons().empty() || menu.Buttons()[0].focusable ? "Menu" : rows[0].second;
            for (char& c : name) if (c == '[' || c == ']' || c == '\n') c = ' ';
            const fs::path out = path ? *path : files.Root() / "WoWEngine.ini";
            std::ofstream write(out, std::ios::binary | std::ios::app);
            if (!write) return;
            if (!path) write << menulayout::Header();
            write << menulayout::Section(menu.Id(), name, rows);
            SDL_Log("Menus file: menu 0x%X written to %s", menu.Id(), out.string().c_str());
            return;
        }
        MenuSpecRef ref;
        ref.spec = spec;
        ref.command = CmdMenuFileRow;
        menuFileRows.clear();
        for (const menulayout::Line& l : spec->lines)
        {
            if (!l.added()) continue;
            menuFileRows.push_back({ l.text, l.action });
            ref.added.push_back({ MenuFileCaption(menuFileRows.back()), int(menuFileRows.size() - 1) });
        }
        if (ini.GetBool("Modern", "Menus file pages", true))
        {
            ref.room = MenuRoom("Menus file");
            ref.pageCommand = CmdMenuFilePage;
            ref.nextPage = res.String(enginetext::NextPage);
        }
        menu.ApplyLayout(ref);
        if (auto page = menuFilePage.find(menu.Id()); page != menuFilePage.end()) menu.ToLayoutPage(page->second);
    }

    // a toggle's row says where its setting stands
    std::string FrontEnd::MenuFileCaption(const MenuFileRow& row) const
    {
        if (row.action.rfind("toggle ", 0) != 0) return row.caption;
        const std::string what = row.action.substr(7);
        const size_t slash = what.find('/');
        if (slash == std::string::npos) return row.caption;
        const bool on = ini.GetBool(what.substr(0, slash).c_str(), what.substr(slash + 1).c_str(), false);
        return row.caption + ": " + res.String(on ? enginetext::DsOn : enginetext::DsOff);
    }

    bool FrontEnd::MenuFileCommand(const Command& command)
    {
        if (command.id == CmdMenuFilePage)
        {
            if (auto* menu = dynamic_cast<Menu*>(screen.get()))
            {
                menu->TurnPage(1);
                menuFilePage[menu->Id()] = menu->LayoutPage();
            }
            return true;
        }
        if (command.id == CmdMenuFileMode)
        {
            ini.SetInt("Modern", "Menus file", (std::clamp(ini.GetInt("Modern", "Menus file", 1), 0, 2) + 1) % 3);
            ShowMenu(ModsMenu(modsPage), 0x8E);   // (Game Options its way back)
            return true;
        }
        if (command.id != CmdMenuFileRow) return false;
        if (command.param < 0 || size_t(command.param) >= menuFileRows.size()) return true;
        const MenuFileRow row = menuFileRows[size_t(command.param)];
        const std::string& a = row.action;
        const size_t space = a.find(' ');
        const std::string verb = a.substr(0, space);
        const std::string rest = space == std::string::npos ? std::string() : a.substr(space + 1);
        SDL_Log("Menus file: \"%s\" (%s)", row.caption.c_str(), a.c_str());
        if (verb == "open" || verb == "command")
        {
            char* end = nullptr;
            const int id = int(std::strtol(rest.c_str(), &end, 0));
            const int param = end && *end ? int(std::strtol(end, nullptr, 0)) : 0;
            if (id) Execute({ id, param });
        }
        else if (verb == "skirmish")
        {
            SetSkirmishChoices(rest);
            Execute({ 0x902A, 0 });
        }
        else if (verb == "toggle" || verb == "set")
        {
            std::string key = rest, value;
            if (verb == "set")
            {
                // "Section/Key value": the value after the last space
                const size_t last = rest.rfind(' ');
                if (last == std::string::npos) return true;
                key = rest.substr(0, last);
                value = rest.substr(last + 1);
            }
            const size_t slash = key.find('/');
            if (slash == std::string::npos) return true;
            const std::string section = key.substr(0, slash), name = key.substr(slash + 1);
            if (verb == "toggle") ini.SetBool(section.c_str(), name.c_str(), !ini.GetBool(section.c_str(), name.c_str(), false));
            else ini.SetString(section.c_str(), name.c_str(), value);
            ApplyModernOptions();
            if (auto* menu = dynamic_cast<Menu*>(screen.get()))
                menu->SetCommandText(CmdMenuFileRow, command.param, MenuFileCaption(row));
        }
        else SDL_Log("Menus file: \"%s\" isn't something a row can do (open, skirmish, toggle, set)", a.c_str());
        return true;
    }
}
