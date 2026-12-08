// (round 559, TASKLIST U2, README section 15 "Menus file", core/MenuLayout.h) WoWEngine.ini, the menus' layouts:
// each menu, as it is shown, laid out as the file's section for it says (rows hidden, moved, the file's own rows
// added, the whole put on pages where it's taller than the room the screen gives the menus, as the lists are), and
// the section written the first time a menu is shown, if the file has none, so the file comes to list every menu
// the player has opened. A mod's own WoWEngine.ini (in its folder) is used in its place while the mod is on, and
// never written. [Modern] "Menus file": 0 not read, 1 read and written (the default), 2 read only; [Modern]
// "Menus file pages" 0 lets a layout run past the room instead of going on pages.
#include "frontend/FrontEnd.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>

#include <SDL3/SDL_keyboard.h>
#include <SDL3/SDL_log.h>
#include <SDL3/SDL_timer.h>

#include "core/EngineText.h"
#include "core/GameFiles.h"
#include "core/MenuLayout.h"
#include "frontend/Menu.h"

namespace wow
{
    namespace fs = std::filesystem;

    // the file: a mod's first (read only), else the game folder's (none yet: nullopt, own)
    std::optional<fs::path> FrontEnd::MenuFilePath(bool& own) const
    {
        own = true;
        for (const fs::path& overlay : files.Overlays())
            if (auto found = GameFiles::ResolveIn(overlay, "WoWEngine.ini"))
            {
                std::error_code ec;
                own = fs::equivalent(overlay, files.Root(), ec);
                return found;
            }
        return GameFiles::ResolveIn(files.Root(), "WoWEngine.ini");
    }

    void FrontEnd::LayOutMenu(Menu& menu)
    {
        menu.KeepEngineRows();      // (round 586: for the menu editor to lay it out again)
        const int mode = ini.GetInt("Modern", "Menus file", 1);
        const bool pages = ini.GetBool("Modern", "Menus file pages", true);
        // (round 592, V034-PLAN.md 7.4: every menu fits 640x480 in each language) a menu taller than the room is put on
        // pages whether the file has its section or not (or isn't read): its own rows, as the engine made them
        menulayout::File fit;
        auto fitOnly = [&]() {
            if (!pages || menu.Buttons().empty()) return;
            int top = menu.Buttons()[0].rect.y, bottom = top;
            for (const Button& b : menu.Buttons()) { top = std::min(top, b.rect.y); bottom = std::max(bottom, b.rect.y + b.rect.h); }
            const int room = MenuRoom("Menus file", true);
            if (bottom - top <= room - 16) return;
            fit = menulayout::Parse(menulayout::Section(menu.Id(), "Menu", menu.RowKeys()));
            const menulayout::MenuSpec* own = fit.Find(menu.Id());
            if (!own) return;
            MenuSpecRef ref;
            ref.spec = own;
            ref.command = CmdMenuFileRow;
            ref.room = room;
            ref.pageCommand = CmdMenuFilePage;
            ref.nextPage = res.String(enginetext::NextPage);
            menuFileRows.clear();
            menu.ApplyLayout(ref);
            if (auto page = menuFilePage.find(menu.Id()); page != menuFilePage.end()) menu.ToLayoutPage(page->second);
        };
        if (mode <= 0) { fitOnly(); return; }
        bool own = true;
        const std::optional<fs::path> path = MenuFilePath(own);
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
            // the menu's section written as the engine has it: its heading (the first row, if it takes no input) its name
            const auto rows = menu.RowKeys();
            if (mode == 1 && own && !rows.empty())
            {
                std::string name = menu.Buttons().empty() || menu.Buttons()[0].focusable ? "Menu" : rows[0].second;
                for (char& c : name) if (c == '[' || c == ']' || c == '\n') c = ' ';
                const fs::path out = path ? *path : files.Root() / "WoWEngine.ini";
                std::ofstream write(out, std::ios::binary | std::ios::app);
                if (write)
                {
                    if (!path) write << menulayout::Header();
                    write << menulayout::Section(menu.Id(), name, rows);
                    SDL_Log("Menus file: menu 0x%X written to %s", menu.Id(), out.string().c_str());
                }
            }
            fitOnly();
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
        if (pages)
        {
            ref.room = MenuRoom("Menus file", true);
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

    // (round 586, V034-PLAN.md 5.11, the owner's "menu editor": README section 15 "Menu editor") Ctrl+F11 on any menu:
    // the menu edited where it is shown. A click picks a row (Up and Down the one before or after), a drag onto another
    // row or Shift+Up / Down moves it, Delete hides it, Insert shows the hidden again, F2 gives it a caption of its own
    // (typed; Enter keeps it, an empty one or the engine's own takes it off), R puts the engine's menu back; Escape or
    // Ctrl+F11 ends. Each change is WoWEngine.ini's section for the menu, written (the rest of the file as it was) and
    // the menu laid out again from it, so the editor and the file are one. [Editor] "Menu editor" 0 leaves Ctrl+F11 alone.
    namespace
    {
        // the section's line of a row of the menu, and the reverse (-1: the layout's Next Page row, or a row not shown)
        int LineOfRow(const Menu& menu, const menulayout::MenuSpec& spec, int row)
        {
            const auto keys = menu.EngineRowKeys();
            if (row < 0) return -1;
            if (size_t(row) < keys.size())
            {
                for (size_t i = 0; i < spec.lines.size(); i++) if (spec.lines[i].key == keys[size_t(row)].first) return int(i);
                return -1;
            }
            int k = row - int(keys.size());
            for (size_t i = 0; i < spec.lines.size(); i++)
                if (spec.lines[i].added() && !spec.lines[i].hidden && k-- == 0) return int(i);
            return -1;
        }

        int RowOfLine(const Menu& menu, const menulayout::MenuSpec& spec, int line)
        {
            if (line < 0 || size_t(line) >= spec.lines.size()) return -1;
            const auto keys = menu.EngineRowKeys();
            const menulayout::Line& l = spec.lines[size_t(line)];
            if (!l.added())
            {
                for (size_t r = 0; r < keys.size(); r++) if (keys[r].first == l.key) return l.hidden ? -1 : int(r);
                return -1;
            }
            if (l.hidden) return -1;
            int k = 0;
            for (int i = 0; i < line; i++) if (spec.lines[size_t(i)].added() && !spec.lines[size_t(i)].hidden) k++;
            return int(keys.size()) + k;
        }

        std::string ReadAll(const std::optional<fs::path>& path)
        {
            if (!path) return {};
            std::ifstream in(*path, std::ios::binary);
            std::ostringstream all;
            all << in.rdbuf();
            return all.str();
        }

        std::string Unquoted(std::string text)
        {
            if (text.size() >= 2 && text.front() == '"' && text.back() == '"') text = text.substr(1, text.size() - 2);
            return text;
        }

        // the darkened band the editor's lines are drawn on (as the war map's tally is)
        void Shade(Canvas& canvas, int x0, int y0, int w, int h)
        {
            uint32_t* px = canvas.Pixels();
            const int W = canvas.Width(), H = canvas.Height();
            for (int yy = std::max(0, canvas.OriginY() + y0); yy < std::min(H, canvas.OriginY() + y0 + h); yy++)
                for (int xx = std::max(0, canvas.OriginX() + x0); xx < std::min(W, canvas.OriginX() + x0 + w); xx++)
                {
                    uint32_t& c = px[size_t(yy) * size_t(W) + size_t(xx)];
                    c = (c & 0xFF000000u) | (((c >> 16 & 0xFF) / 4) << 16) | (((c >> 8 & 0xFF) / 4) << 8) | ((c & 0xFF) / 4);
                }
        }

        void Frame(Canvas& canvas, const Rect& r, uint32_t colour)
        {
            uint32_t* px = canvas.Pixels();
            const int W = canvas.Width(), H = canvas.Height();
            auto put = [&](int x, int y) {
                x += canvas.OriginX();
                y += canvas.OriginY();
                if (x >= 0 && y >= 0 && x < W && y < H) px[size_t(y) * size_t(W) + size_t(x)] = colour;
            };
            for (int t = 0; t < 2; t++)
            {
                for (int x = r.x - 2; x < r.x + r.w + 2; x++) { put(x, r.y - 2 + t); put(x, r.y + r.h + 1 - t); }
                for (int y = r.y - 2; y < r.y + r.h + 2; y++) { put(r.x - 2 + t, y); put(r.x + r.w + 1 - t, y); }
            }
        }
    }

    void FrontEnd::MenuEditNote(std::string text)
    {
        SDL_Log("Menu editor: %s", text.c_str());
        menuEditNote = std::move(text);
        menuEditNoteUntil = SDL_GetTicks() + 4000;
    }

    bool FrontEnd::MenuEditable(std::string& why) const
    {
        if (ini.GetInt("Modern", "Menus file", 1) != 1) { why = res.String(enginetext::MeCant); return false; }
        bool own = true;
        MenuFilePath(own);
        if (!own) { why = res.String(enginetext::MeMod); return false; }
        const auto* menu = dynamic_cast<const Menu*>(screen.get());
        if (!menu || menu->EngineRowCount() == 0) { why = res.String(enginetext::MeNone); return false; }
        return true;
    }

    // the menu's section as it stands, every row the engine has in it; the engine's rows (none: nothing to edit)
    std::vector<std::pair<std::string, std::string>> FrontEnd::MenuEditSpec(const Menu& menu, menulayout::MenuSpec& spec) const
    {
        bool own = true;
        const menulayout::File file = menulayout::Parse(ReadAll(MenuFilePath(own)));
        auto rows = menu.EngineRowKeys();
        std::string name = menu.Buttons().empty() || menu.Buttons()[0].focusable || rows.empty() ? "Menu" : rows[0].second;
        for (char& c : name) if (c == '[' || c == ']' || c == '\n') c = ' ';
        spec = menulayout::Complete(file.Find(menu.Id()), menu.Id(), name, rows);
        return rows;
    }

    // the section written in the file (the rest as it was), the menu laid out again from it
    void FrontEnd::MenuEditWrite(Menu& menu, const menulayout::MenuSpec* spec)
    {
        bool own = true;
        const auto path = MenuFilePath(own);
        if (!own) return;
        std::string text = path ? ReadAll(path) : menulayout::Header();
        text = menulayout::ReplaceSection(text, menu.Id(), spec ? menulayout::WriteSection(*spec) : std::string());
        const fs::path out = path ? *path : files.Root() / "WoWEngine.ini";
        {
            std::ofstream w(out, std::ios::binary | std::ios::trunc);
            w << text;
        }
        SDL_Log("Menu editor: menu 0x%X %s in %s", unsigned(menu.Id()), spec ? "written" : "taken out", out.string().c_str());
        menu.ResetLayout();
        LayOutMenu(menu);
    }

    void FrontEnd::ToggleMenuEditor()
    {
        if (menuEditing) { menuEditing = menuEditNaming = false; SDL_Log("Menu editor: ended"); return; }
        std::string why;
        if (!MenuEditable(why)) { MenuEditNote(why); return; }
        menuEditing = true;
        menuEditScreen = screen.get();
        menuEditLine = menuEditDown = -1;
        menuEditNaming = false;
        menuEditNote.clear();
        SDL_Log("Menu editor: menu 0x%X", screen->Id());
    }

    bool FrontEnd::MenuEditKey(int key)
    {
        const SDL_Keymod mods = SDL_GetModState();
        auto* menu = dynamic_cast<Menu*>(screen.get());
        if (menuEditing && (!menu || screen.get() != menuEditScreen)) { menuEditing = menuEditNaming = false; menuEditLine = -1; }
        if (key == int(SDLK_F11) && (mods & SDL_KMOD_CTRL) && ini.GetBool("Editor", "Menu editor", true) && !netMatch)
        {
            ToggleMenuEditor();
            return true;
        }
        if (!menuEditing || !menu) return false;

        menulayout::MenuSpec spec;
        const auto rows = MenuEditSpec(*menu, spec);
        if (rows.empty()) return true;
        auto write = [&](bool reset) { MenuEditWrite(*menu, reset ? nullptr : &spec); };
        const int n = int(spec.lines.size());
        if (menuEditLine >= n) menuEditLine = -1;
        auto shownLine = [&](int from, int step)
        {
            for (int i = from + step; i >= 0 && i < n; i += step) if (!spec.lines[size_t(i)].hidden) return i;
            return -1;
        };

        if (menuEditNaming)
        {
            if (key == int(SDLK_ESCAPE)) menuEditNaming = false;
            else if (key == int(SDLK_BACKSPACE)) { while (!menuEditName.empty() && (menuEditName.back() & 0xC0) == 0x80) menuEditName.pop_back(); if (!menuEditName.empty()) menuEditName.pop_back(); }
            else if ((key == int(SDLK_RETURN) || key == int(SDLK_KP_ENTER)) && menuEditLine >= 0)
            {
                menulayout::Line& l = spec.lines[size_t(menuEditLine)];
                std::string engine;
                for (const auto& [k, caption] : rows) if (k == l.key) engine = caption.substr(0, caption.find(": "));
                std::string typed = menuEditName;
                for (char& c : typed) if (c == '"' || c == '\n' || c == '|') c = ' ';
                while (!typed.empty() && typed.back() == ' ') typed.pop_back();
                while (!typed.empty() && typed.front() == ' ') typed.erase(0, 1);
                if (l.added()) { if (!typed.empty()) l.text = typed; }
                else l.text = typed.empty() || typed == engine ? engine : "\"" + typed + "\"";
                menuEditNaming = false;
                SDL_Log("Menu editor: %s named \"%s\"", l.key.c_str(), l.text.c_str());
                write(false);
            }
            return true;
        }

        switch (key)
        {
        case SDLK_ESCAPE:
            menuEditing = false;
            SDL_Log("Menu editor: ended");
            return true;
        case SDLK_UP:
        case SDLK_DOWN:
        {
            const int step = key == int(SDLK_UP) ? -1 : 1;
            if (menuEditLine < 0) { menuEditLine = shownLine(step < 0 ? n : -1, step); return true; }
            const int other = shownLine(menuEditLine, step);
            if (other < 0) return true;
            if (mods & SDL_KMOD_SHIFT)
            {
                const menulayout::Line l = spec.lines[size_t(menuEditLine)];
                spec.lines.erase(spec.lines.begin() + menuEditLine);
                spec.lines.insert(spec.lines.begin() + other, l);
                menuEditLine = other;
                SDL_Log("Menu editor: %s moved %s", l.key.c_str(), step < 0 ? "up" : "down");
                write(false);
            }
            else menuEditLine = other;
            return true;
        }
        case SDLK_DELETE:
        {
            if (menuEditLine < 0) return true;
            menulayout::Line& l = spec.lines[size_t(menuEditLine)];
            // the menu's way back (the engine's last row, with a command) stays
            const size_t last = rows.size() - 1;
            if (!l.added() && l.key == rows[last].first) { MenuEditNote(res.String(enginetext::MeBack)); return true; }
            l.hidden = true;
            const int next = shownLine(menuEditLine, 1) >= 0 ? shownLine(menuEditLine, 1) : shownLine(menuEditLine, -1);
            SDL_Log("Menu editor: %s hidden", l.key.c_str());
            write(false);
            menuEditLine = next >= 0 ? next : -1;
            return true;
        }
        case SDLK_INSERT:
        {
            bool any = false;
            for (menulayout::Line& l : spec.lines) if (l.hidden) { l.hidden = false; any = true; }
            if (any) write(false);
            return true;
        }
        case SDLK_F2:
            if (menuEditLine < 0) return true;
            menuEditNaming = true;
            {
                const menulayout::Line& l = spec.lines[size_t(menuEditLine)];
                std::string caption = Unquoted(l.text);
                if (!l.added()) for (const auto& [k, c] : rows) if (k == l.key && (l.text.empty() || l.text.front() != '"')) caption = c.substr(0, c.find(": "));
                menuEditName = caption;
            }
            return true;
        case SDLK_R:
            write(true);
            menuEditLine = -1;
            MenuEditNote(res.String(enginetext::MeReset));
            return true;
        case SDLK_PAGEDOWN:
        case SDLK_PAGEUP:
            menu->TurnPage(key == int(SDLK_PAGEDOWN) ? 1 : -1);
            menuFilePage[menu->Id()] = menu->LayoutPage();
            return true;
        default:
            return true;        // (every other key held while the menu's being edited)
        }
    }

    bool FrontEnd::MenuEditMouse(int x, int y, bool down)
    {
        auto* menu = dynamic_cast<Menu*>(screen.get());
        if (!menuEditing) return false;
        if (!menu || screen.get() != menuEditScreen) { menuEditing = menuEditNaming = false; return false; }
        const int row = menu->RowAt(x, y);
        // the layout's Next Page row turns the page as it does
        if (row >= 0 && menu->Buttons()[size_t(row)].command.id == CmdMenuFilePage) return false;
        if (menuEditNaming) return true;
        menulayout::MenuSpec spec;
        if (MenuEditSpec(*menu, spec).empty()) return true;
        const int line = LineOfRow(*menu, spec, row);
        if (down) { menuEditDown = line; return true; }
        if (menuEditDown >= 0 && line >= 0 && line != menuEditDown && size_t(menuEditDown) < spec.lines.size())
        {
            // the row dropped on another: put in its place, the rows between moving up or down one
            const menulayout::Line moved = spec.lines[size_t(menuEditDown)];
            spec.lines.erase(spec.lines.begin() + menuEditDown);
            spec.lines.insert(spec.lines.begin() + line, moved);
            SDL_Log("Menu editor: %s moved to line %d", moved.key.c_str(), line);
            MenuEditWrite(*menu, &spec);
        }
        if (line >= 0) menuEditLine = line;
        menuEditDown = -1;
        return true;
    }

    bool FrontEnd::MenuEditText(const char* utf8)
    {
        if (!menuEditing) return false;
        if (screen.get() != menuEditScreen) { menuEditing = menuEditNaming = false; return false; }
        if (menuEditNaming && utf8 && menuEditName.size() < 60)
            for (const char* c = utf8; *c; c++) if (static_cast<unsigned char>(*c) >= 0x20) menuEditName += *c;
        return true;        // (typing goes nowhere else while the menu's being edited)
    }

    // the editor's band (at the top, at the foot when the row picked is under it) and the row picked framed; a note
    // (why the editor didn't start) on its own for a few seconds
    void FrontEnd::DrawMenuEditor(Canvas& canvas) const
    {
        const bool noting = !menuEditNote.empty() && SDL_GetTicks() < menuEditNoteUntil;
        const auto* menu = dynamic_cast<const Menu*>(screen.get());
        const bool editing = menuEditing && menu && screen.get() == menuEditScreen;
        if (!editing && !noting) return;
        const int level = settings.colours.items;
        if (!editing)
        {
            Shade(canvas, 0, 0, 640, 20);
            canvas.DrawString(0x72, menuEditNote, { 6, 3, 628, 14 }, TextCentreX, level);
            return;
        }
        menulayout::MenuSpec spec;
        const auto rows = MenuEditSpec(*menu, spec);
        int hidden = 0;
        for (const menulayout::Line& l : spec.lines) if (l.hidden) hidden++;
        char id[16];
        std::snprintf(id, sizeof id, "0x%X", unsigned(menu->Id()));
        std::string title = enginetext::FillText(res.String(enginetext::MeTitle), spec.name + " (" + id + ")");
        if (hidden) title += "   " + enginetext::FillText(res.String(enginetext::MeHidden), std::to_string(hidden));
        std::string second;
        const int row = RowOfLine(*menu, spec, menuEditLine);
        if (menuEditNaming) second = enginetext::FillText(res.String(enginetext::MeName), menuEditName + "_");
        else if (noting) second = menuEditNote;
        else if (menuEditLine >= 0 && size_t(menuEditLine) < spec.lines.size())
        {
            std::string caption = row >= 0 ? menu->Buttons()[size_t(row)].text : Unquoted(spec.lines[size_t(menuEditLine)].text);
            while (!caption.empty() && caption.front() == ' ') caption.erase(0, 1);
            std::replace(caption.begin(), caption.end(), '\n', ' ');
            if (caption.size() > 60) caption = caption.substr(0, 57) + "...";
            second = enginetext::FillText(res.String(enginetext::MeRow), caption + "  [" + spec.lines[size_t(menuEditLine)].key + "]");
        }
        const std::vector<std::string> lines = { title, second, res.String(enginetext::MeKeys1), res.String(enginetext::MeKeys2) };
        const int h = int(lines.size()) * 14 + 6;
        const Rect* picked = row >= 0 && menu->Buttons()[size_t(row)].visible ? &menu->Buttons()[size_t(row)].rect : nullptr;
        const int y0 = picked && picked->y < h + 4 ? 480 - h : 0;
        Shade(canvas, 0, y0, 640, h);
        for (size_t i = 0; i < lines.size(); i++)
            canvas.DrawString(0x72, lines[i], { 6, y0 + 3 + int(i) * 14, 628, 14 }, TextCentreX, level);
        if (picked) Frame(canvas, Rect{ picked->x + menu->RowShift(), picked->y, picked->w, picked->h }, 0xFFFFD84Au);
    }
}
