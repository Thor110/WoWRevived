#include "frontend/Settings.h"

// IniStore.h includes <windows.h> on Windows, so keep that header's macros to a minimum
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#endif
#include "IniStore.h"

#include <cstring>
#include <SDL3/SDL_log.h>

#include "core/SettingsTable.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>

namespace wow
{
    Settings::Settings(const GameFiles& files) : ini(std::make_unique<IniStore>())
    {
        // the file is created on the first change if it isn't there yet
        auto existing = files.Resolve(IniStore::FileName());
        ini->Load((existing ? *existing : files.Root() / IniStore::FileName()).string());
    }

    bool Settings::Document()
    {
        if (!settingstable::Document(*ini)) return true;     // (nothing to add)
        return ini->Save();
    }

    bool Settings::HasValues(const char* section) const { return !ini->Values(section).empty(); }

    bool Settings::OnlyDefaults(const char* section) const
    {
        for (const auto& [name, value] : ini->Values(section))
        {
            bool known = false;
            for (const settingstable::Setting& s : settingstable::Settings)
                if (std::string(s.section) == section && name == s.name)
                {
                    known = true;
                    char* ea = nullptr; char* eb = nullptr;
                    const double x = std::strtod(value.c_str(), &ea), y = std::strtod(s.example, &eb);
                    const bool same = value == s.example || (!value.empty() && *s.example && *ea == 0 && *eb == 0 && std::abs(x - y) < 1e-6);
                    if (!same) return false;
                    break;
                }
            if (!known) return false;
        }
        return true;
    }

    bool Settings::RestoreDefaults()
    {
        generation++;
        std::string keep;
        if (!ini->Get("Restore", "Keep", keep)) keep = DefaultKeep;
        std::vector<std::pair<std::string, std::vector<std::pair<std::string, std::string>>>> kept;
        for (size_t at = 0; at <= keep.size();)
        {
            const size_t end = std::min(keep.find('|', at), keep.size());
            const std::string section = keep.substr(at, end - at);
            if (!section.empty()) kept.emplace_back(section, ini->Values(section));
            at = end + 1;
        }
        // (round 436, the owner: "free flowing compatibility between all tools") every value WoW Engine doesn't own
        // kept as well: the original game's own (Full Screen, Support screen size, Game Memory ...), WoWRevived's old
        // launcher's and the new launcher's records ([Launcher] "Installed update", "Play with", the discs'
        // languages): only the engine's own settings go back to their defaults
        std::vector<std::pair<std::string, std::pair<std::string, std::string>>> foreign;
        for (const std::string& section : ini->SectionNames())
        {
            bool sectionKept = false;
            for (const auto& [k, values] : kept) if (k == section) sectionKept = true;
            if (sectionKept) continue;
            for (const auto& [name, value] : ini->Values(section))
            {
                bool ours = false;
                for (const settingstable::Setting& s : settingstable::Settings)
                    if (section == s.section && name == s.name) { ours = true; break; }
                if (!ours && !settingstable::IsRetired(section, name)) foreign.push_back({ section, { name, value } });     // (round 627: not a retired one)
            }
        }
        const std::string path = ini->Path();
        std::remove(path.c_str());
        auto fresh = std::make_unique<IniStore>();
        fresh->Load(path);
        settingstable::Document(*fresh);
        for (const auto& [section, values] : kept)
            for (const auto& [name, value] : values)
                if (!settingstable::IsRetired(section, name)) fresh->Set(section, name, value);     // (round 627)
        for (const auto& [section, value] : foreign) fresh->Set(section, value.first, value.second);
        if (!fresh->Save()) return false;
        ini = std::move(fresh);
        SDL_Log("Settings: every setting restored to its default, keeping %s", keep.c_str());
        return true;
    }

    Settings::~Settings()
    {
        const char* log = std::getenv("WOWENGINE_SETTINGS_LOG");
        if (!log || !*log) return;
        if (FILE* f = std::fopen(log, "ab"))
        {
            for (const auto& [key, how] : read) std::fprintf(f, "%s\t%s\t%s\t%s\n", key.first.c_str(), key.second.c_str(), how.first.c_str(), how.second.c_str());
            std::fclose(f);
        }
    }

    void Settings::Note(const char* section, const char* name, const char* kind, const std::string& fallback) const
    {
        static const bool on = [] { const char* log = std::getenv("WOWENGINE_SETTINGS_LOG"); return log && *log; }();
        if (on) read[{ section, name }] = { kind, fallback };
    }

    bool Settings::Read(const char* section, const char* name, std::string& value) const
    {
        if (!overlay.empty())
            if (auto it = overlay.find({ section, name }); it != overlay.end()) { value = it->second; return true; }
        return ini->Get(section, name, value);
    }

    std::string Settings::GetString(const char* section, const char* name, const std::string& fallback) const
    {
        Note(section, name, "string", fallback);
        std::string value;
        return Read(section, name, value) ? value : fallback;
    }

    int Settings::GetInt(const char* section, const char* name, int fallback) const
    {
        Note(section, name, "int", std::to_string(fallback));
        std::string value;
        return Read(section, name, value) && !value.empty() ? std::atoi(value.c_str()) : fallback;
    }

    float Settings::GetFloat(const char* section, const char* name, float fallback) const
    {
        char text[32];
        std::snprintf(text, sizeof(text), "%g", double(fallback));
        Note(section, name, "float", text);
        std::string value;
        return Read(section, name, value) && !value.empty() ? float(std::atof(value.c_str())) : fallback;
    }

    void Settings::SetString(const char* section, const char* name, const std::string& value)
    {
        // (round 590, TASKLIST R10b, the owner: "log files are always useful") each touch said in the log, so a sent log
        // holds what was changed and when, not only what the settings were at the start; [Multiplayer] (the players'
        // names and relay addresses) left out as at the start
        {
            // (a value not in the file is its default: writing the default there isn't a change, so a first start
            // or a restore filling the file in says nothing)
            std::string was;
            bool had = ini->Get(section, name, was);
            if (!had)
                for (const settingstable::Setting& st : settingstable::Settings)
                    if (std::strcmp(st.section, section) == 0 && std::strcmp(st.name, name) == 0) { was = st.example; had = true; break; }
            if ((!had || was != value) && std::strcmp(section, "Multiplayer") != 0)
                SDL_Log("Setting: [%s] %s = %s (was %s)", section, name, value.c_str(), had ? was.c_str() : "not set");
        }
        ini->Set(section, name, value);
        generation++;
        if (!ini->Save()) SDL_Log("Couldn't save %s", IniStore::FileName());
    }

    void Settings::SetInt(const char* section, const char* name, int value) { SetString(section, name, std::to_string(value)); }

    void Settings::SetFloat(const char* section, const char* name, float value)
    {
        char text[32];
        std::snprintf(text, sizeof(text), "%f", double(value)); // the same "1.000000" format the game writes
        SetString(section, name, text);
    }
}
