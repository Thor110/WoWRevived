// (round 366, the owner: "a mods folder too and mods menu to load in and out of mods that change up the entire game")
// A mod is a folder in Mods (the main folder's), laid out as the reskin dump writes the game (README-RESKIN.txt):
// dat\, MAPS\, SFX\, VOX\ (the files that replace the game's, and dat's sprite pictures), TEXTURES\ (a texture
// pack), and an optional mod.txt ("name =", "author =", "about =" lines). Game Options, Mods (from the main menu)
// turns each on or off ([Mods] "Enabled": their folder names, a "|" apart, in the order listed); the game takes them
// as it starts: each on mod's folder looked in before every other (main.cpp, GameFiles::AddOverlayFirst), the first
// listed first; their sprite pictures and textures used whether or not Enhanced assets is on.
// (round 367) The movies (FMV, FMV-Human, FMV-Martian) and the music (Music-Human, Music-Martian) too, sounds and
// music in WAV, OGG, MP3 or FLAC; WoWEngine --mod <folder> (any number) starts with those in place of the list here.
// README-MODS.txt.
#include "frontend/FrontEnd.h"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <sstream>

#include <SDL3/SDL.h>
#include <SDL3/SDL_log.h>
#include "platform/Launch.h"

#include "core/EngineText.h"
#include "core/GameFiles.h"

namespace wow
{
    namespace
    {
        constexpr int CmdMods = 0x904F;         // the menu: param the page
        constexpr int CmdModToggle = 0x9050;    // a mod on or off: param its place in the list
        constexpr int PerPageBase = 6;
        constexpr int CmdModHd = 0x9078;     // (round 431) the HD movies fetched by the launcher
        constexpr int CmdOptions = 0x8E;     // (the main menu's Options)

        struct Mod { std::string folder, name, author; };

        std::vector<std::string> Split(const std::string& line)
        {
            std::vector<std::string> out;
            std::string part;
            std::istringstream in(line);
            while (std::getline(in, part, '|')) if (!part.empty()) out.push_back(part);
            return out;
        }

        // every folder in Mods, its mod.txt read: the ones on first (in their order), then the rest by name
        std::vector<Mod> FindMods(const std::filesystem::path& root, const std::vector<std::string>& on)
        {
            std::vector<Mod> all;
            auto folder = GameFiles::ResolveIn(root, "Mods");
            std::error_code ec;
            if (!folder || !std::filesystem::is_directory(*folder, ec)) return all;
            for (const auto& entry : std::filesystem::directory_iterator(*folder, ec))
            {
                if (!entry.is_directory(ec)) continue;
                Mod m;
                m.folder = entry.path().filename().string();
                m.name = m.folder;
                std::ifstream txt(entry.path() / "mod.txt");
                std::string line;
                while (std::getline(txt, line))
                {
                    if (auto hash = line.find('#'); hash != std::string::npos) line.erase(hash);
                    const size_t eq = line.find('=');
                    if (eq == std::string::npos) continue;
                    auto trim = [](std::string s) {
                        while (!s.empty() && (s.back() == ' ' || s.back() == '\r' || s.back() == '\t')) s.pop_back();
                        while (!s.empty() && (s.front() == ' ' || s.front() == '\t')) s.erase(s.begin());
                        return s;
                    };
                    std::string key = trim(line.substr(0, eq)), value = trim(line.substr(eq + 1));
                    for (char& c : key) c = char(std::tolower(static_cast<unsigned char>(c)));
                    if (key == "name" && !value.empty()) m.name = value;
                    else if (key == "author") m.author = value;
                }
                all.push_back(m);
            }
            auto rank = [&](const Mod& m) {
                auto at = std::find(on.begin(), on.end(), m.folder);
                return at == on.end() ? int(on.size()) : int(at - on.begin());
            };
            std::sort(all.begin(), all.end(), [&](const Mod& a, const Mod& b) {
                const int ra = rank(a), rb = rank(b);
                return ra != rb ? ra < rb : a.name < b.name;
            });
            return all;
        }
    }

    std::vector<std::filesystem::path> FrontEnd::EnabledMods(const std::filesystem::path& root, const std::string& enabled)
    {
        std::vector<std::filesystem::path> out;
        auto folder = GameFiles::ResolveIn(root, "Mods");
        if (!folder) return out;
        for (const std::string& name : Split(enabled))
        {
            std::error_code ec;
            const std::filesystem::path p = *folder / name;
            if (std::filesystem::is_directory(p, ec)) out.push_back(p);
        }
        return out;
    }

    std::string FrontEnd::ShownPath(const std::string& path) const
    {
        std::error_code ec;
        const std::filesystem::path p(path), root = std::filesystem::weakly_canonical(files.Root(), ec);
        const std::filesystem::path full = std::filesystem::weakly_canonical(p, ec);
        if (ec || root.empty()) return path;
        std::filesystem::path rel = full.lexically_relative(root);
        if (rel.empty() || *rel.begin() == "..") return path;
        return rel.make_preferred().string();
    }

    // (round 431, the owner: the HD movies "accessible in game as well ... in case people skip past it") the link for
    // this install's release in HD-MOVIES.txt beside the programs (the launcher's own list), while no .mp4 is in
    // FMV-Human yet; "" otherwise
    std::string FrontEnd::HdMoviesLink(std::string& language) const
    {
        language = ini.GetString("WoW Engine", "Human disc language", "");
        if (language.empty()) language = ini.GetString("WoW Engine", "Language", "English");
        std::error_code ec;
        for (const auto& e : std::filesystem::directory_iterator(files.Root() / "FMV-Human", ec))
        {
            std::string ext = e.path().extension().string();
            for (char& c : ext) c = char(std::tolower(static_cast<unsigned char>(c)));
            if (ext == ".mp4") return {};
        }
        const char* base = SDL_GetBasePath();
        std::ifstream in(std::filesystem::path(base ? base : ".") / "HD-MOVIES.txt");
        std::string line;
        while (std::getline(in, line))
        {
            while (!line.empty() && (line.back() == '\r' || line.back() == ' ')) line.pop_back();
            const size_t eq = line.find('=');
            if (line.empty() || line[0] == '#' || eq == std::string::npos) continue;
            std::string key = line.substr(0, eq), value = line.substr(eq + 1);
            while (!key.empty() && key.back() == ' ') key.pop_back();
            while (!value.empty() && value.front() == ' ') value.erase(value.begin());
            if (SDL_strcasecmp(key.c_str(), language.c_str()) == 0 && (value.rfind("https://", 0) == 0 || value.rfind("http://", 0) == 0)) return value;
        }
        return {};
    }

    std::unique_ptr<Screen> FrontEnd::ModsMenu(int page)
    {
        const std::vector<std::string> on = Split(ini.GetString("Mods", "Enabled", ""));
        const std::vector<Mod> mods = FindMods(files.Root(), on);
        auto m = NewMenu(CmdMods);
        m->AddHeadingText(res.String(enginetext::MoMenu));
        m->AddTextBlock(m->WrapBlock(res.String(mods.empty() ? enginetext::MoNone : enginetext::MoAbout)));
        // (round 432, the owner: offered "only from the advanced options ... not otherwise") off by default: the
        // launcher's Options offer it; the game only when [Modern] "Downloads in the game" is on
        if (std::string language; ini.GetBool("Modern", "Downloads in the game", false) && !netMatch && !InGame() && !HdMoviesLink(language).empty())
            m->AddButtonText(CmdModHd, enginetext::FillText(res.String(enginetext::MoHdGet), language));
        const int pages = std::max(1, int((mods.size() + PageRows(PerPageBase, "Mods") - 1) / PageRows(PerPageBase, "Mods")));
        page = std::clamp(page, 0, pages - 1);
        modsPage = page;
        for (size_t i = size_t(page) * PageRows(PerPageBase, "Mods"); i < mods.size() && i < size_t(page + 1) * PageRows(PerPageBase, "Mods"); i++)
        {
            const bool isOn = std::find(on.begin(), on.end(), mods[i].folder) != on.end();
            const std::string label = mods[i].name + (mods[i].author.empty() ? "" : " (" + mods[i].author + ")") + ": " +
                                      res.String(isOn ? enginetext::MoOn : enginetext::MoOff);
            m->AddButtonText(CmdModToggle, label, int(i));
        }
        if (pages > 1) m->AddButtonText(CmdMods, res.String(enginetext::MoNext), (page + 1) % pages);
        // (round 559) WoWEngine.ini, the menus' layouts (a mod's own used while it's on): not read, read and written,
        // read only; each click the next
        m->AddButtonText(CmdMenuFileMode, res.String(enginetext::MenuFile) + ": " +
            res.String(enginetext::MenuFileOff + std::clamp(ini.GetInt("Modern", "Menus file", 1), 0, 2)));
        m->SetLastTip(res.String(enginetext::MenuFileTip));
        m->AddBottomButton(CmdOptions, 0x40F);
        m->SetPrevious(0x8E);
        return m;
    }

    bool FrontEnd::ModsCommand(const Command& command)
    {
        if (command.id == CmdMods)
        {
            ShowMenu(ModsMenu(command.param), CmdOptions);
            return true;
        }
        if (command.id == CmdModHd)
        {
            // the launcher fetches them (its bar, speed and time left), the game closing so the files can be written
            const char* base = SDL_GetBasePath();
            const std::filesystem::path launcher = std::filesystem::path(base ? base : ".") /
#ifdef _WIN32
                "WoWLauncher.exe";
#else
                "WoWLauncher";
#endif
            const std::u8string root = files.Root().u8string();
            if (LaunchDetached({ launcher.string(), "--target", std::string(root.begin(), root.end()), "--get-hd-movies" }))
            {
                SDL_Log("HD movies: WoWLauncher started to fetch them; the game closes");
                quit = true;
            }
            else SDL_Log("HD movies: WoWLauncher couldn't be started (%s)", launcher.string().c_str());
            return true;
        }
        if (command.id == CmdModToggle)
        {
            std::vector<std::string> on = Split(ini.GetString("Mods", "Enabled", ""));
            const std::vector<Mod> mods = FindMods(files.Root(), on);
            if (command.param >= 0 && size_t(command.param) < mods.size())
            {
                const std::string& folder = mods[size_t(command.param)].folder;
                auto at = std::find(on.begin(), on.end(), folder);
                const bool wasOn = at != on.end();
                if (wasOn) on.erase(at);
                else on.push_back(folder);       // (a mod turned on goes below the others: they keep winning)
                std::string line;
                for (const std::string& f : on) line += (line.empty() ? "" : "|") + f;
                ini.SetString("Mods", "Enabled", line);
                SDL_Log("Mods: %s %s (from the next start)", folder.c_str(), wasOn ? "off" : "on");
            }
            ShowMenu(ModsMenu(modsPage), CmdOptions);
            return true;
        }
        return false;
    }

    // (round 486, docs/MODERN.md "Unit records") a mod's units.txt changes OBJ.ojd's records ("<type> <name> <value>"
    // a line, ObjOjd::ApplyUnitEdits), the first mod's last so it's the one that stays; session: the battle map
    // editor's Unit records instead
    void FrontEnd::ApplyUnitEdits(std::map<int, ObjOjd::UnitData>& units, bool session) const
    {
        if (session)
        {
            for (const auto& [type, fields] : unitEdits)
                if (auto u = units.find(type); u != units.end())
                    for (const auto& [name, value] : fields) ObjOjd::SetUnitField(u->second, name, value);
            return;
        }
        for (auto folder = modFolders.rbegin(); folder != modFolders.rend(); ++folder)
        {
            std::ifstream in(*folder / "units.txt", std::ios::binary);
            if (!in) continue;
            std::stringstream text;
            text << in.rdbuf();
            const int applied = ObjOjd::ApplyUnitEdits(units, text.str());
            SDL_Log("Mod %s: %d unit records changed (units.txt)", folder->filename().string().c_str(), applied);
        }
    }

    // the session's Unit records written as a mod, Mods\Unit records\units.txt (with its mod.txt and a README), each
    // change a line with the type's name in a note; Game Options, Mods turns it on for any game
    bool FrontEnd::SaveUnitEditsMod(std::string& where) const
    {
        namespace fs = std::filesystem;
        const fs::path mod = files.Root() / "Mods" / "Unit records";
        std::error_code ec;
        fs::create_directories(mod, ec);
        where = mod.string();
        std::ofstream out(mod / "units.txt", std::ios::binary);
        if (!out) { where = "can't write " + where; return false; }
        out << "; WoW Engine unit records: <type> <name> <value> a line, over OBJ.ojd's (docs/MODERN.md \"Unit records\").\r\n"
               "; Names: health, sight, speed, build (days), research (days), most (in a sector).\r\n";
        for (const auto& [type, fields] : unitEdits)
        {
            std::string name;
            if (auto u = unitBase.find(type); u != unitBase.end() && u->second.nameText) name = res.String(u->second.nameText);
            for (const auto& [field, value] : fields)
            {
                char line[160];
                std::snprintf(line, sizeof line, "%d %s %g", type, field.c_str(), value);
                out << line << (name.empty() ? "" : "    ; " + name) << "\r\n";
            }
        }
        if (!fs::exists(mod / "mod.txt"))
        {
            std::ofstream about(mod / "mod.txt", std::ios::binary);
            about << "name = Unit records\r\nabout = Unit records changed in the battle map editor\r\n";
        }
        SDL_Log("Unit records saved as a mod: %s", where.c_str());
        return bool(out);
    }

    // (round 488, docs/MODERN.md "AI tables") a mod's ai.txt changes the war map AI's tweaks and the types' strengths
    // (ParseAiEdits), the first mod's last so it's the one that stays; session: the battle map editor's AI tables
    void FrontEnd::ApplyAiEdits(AiEdits& values, bool session) const
    {
        auto apply = [&](const AiEdits& edits) {
            int applied = 0;
            for (const auto& [name, value] : edits.tweaks)
                if (auto t = values.tweaks.find(name); t != values.tweaks.end()) { t->second = value; applied++; }
            for (const auto& [type, value] : edits.weights) { values.weights[type] = value; applied++; }
            return applied;
        };
        if (session) { apply(aiEdits); return; }
        for (auto folder = modFolders.rbegin(); folder != modFolders.rend(); ++folder)
        {
            std::ifstream in(*folder / "ai.txt", std::ios::binary);
            if (!in) continue;
            std::stringstream text;
            text << in.rdbuf();
            const int applied = apply(ParseAiEdits(text.str()));
            SDL_Log("Mod %s: %d AI table values changed (ai.txt)", folder->filename().string().c_str(), applied);
        }
    }

    // the session's AI tables written as a mod, Mods\AI tables\ai.txt (with its mod.txt)
    bool FrontEnd::SaveAiEditsMod(std::string& where) const
    {
        namespace fs = std::filesystem;
        const fs::path mod = files.Root() / "Mods" / "AI tables";
        std::error_code ec;
        fs::create_directories(mod, ec);
        where = mod.string();
        std::ofstream out(mod / "ai.txt", std::ios::binary);
        if (!out) { where = "can't write " + where; return false; }
        out << AiEditsText(aiEdits);
        if (!fs::exists(mod / "mod.txt"))
        {
            std::ofstream about(mod / "mod.txt", std::ios::binary);
            about << "name = AI tables\r\nabout = The computer player's tables changed in the battle map editor\r\n";
        }
        SDL_Log("AI tables saved as a mod: %s", where.c_str());
        return bool(out);
    }

    // (round 489, docs/MODERN.md "Texts") the mods' texts.txt ("<id> <text>" a line, ParseTextEdits), the first mod's
    // line the one that stays
    void FrontEnd::LoadModTexts()
    {
        modTexts.clear();
        for (auto folder = modFolders.rbegin(); folder != modFolders.rend(); ++folder)
        {
            std::ifstream in(*folder / "texts.txt", std::ios::binary);
            if (!in) continue;
            std::stringstream text;
            text << in.rdbuf();
            const auto edits = ParseTextEdits(text.str());
            for (const auto& [id, t] : edits) modTexts[id] = t;
            SDL_Log("Mod %s: %d texts changed (texts.txt)", folder->filename().string().c_str(), int(edits.size()));
        }
        ApplyTextEdits();
    }

    void FrontEnd::ApplyTextEdits()
    {
        std::map<int, std::string> all = modTexts;
        for (const auto& [id, t] : textEdits) all[id] = t;
        res.SetTextEdits(std::move(all));
    }

    // the session's texts written as a mod, Mods\Texts\texts.txt (with its mod.txt)
    bool FrontEnd::SaveTextEditsMod(std::string& where) const
    {
        namespace fs = std::filesystem;
        const fs::path mod = files.Root() / "Mods" / "Texts";
        std::error_code ec;
        fs::create_directories(mod, ec);
        where = mod.string();
        std::ofstream out(mod / "texts.txt", std::ios::binary);
        if (!out) { where = "can't write " + where; return false; }
        out << TextEditsText(textEdits);
        if (!fs::exists(mod / "mod.txt"))
        {
            std::ofstream about(mod / "mod.txt", std::ios::binary);
            about << "name = Texts\r\nabout = The game's texts changed in the battle map editor\r\n";
        }
        SDL_Log("Texts saved as a mod: %s", where.c_str());
        return bool(out);
    }
}
