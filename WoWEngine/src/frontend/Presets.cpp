// (round 369, the owner: "a switch in the settings or a new button that resets everything to be as if it was the
// original game, bar maybe the resolution ... and various presets or toggle all on or off ... bound such that any new
// options automatically find their place by type of option")
// Game Options, Presets (from the main menu): the whole of WoWRevived.ini's gameplay set at once, by the settings
// table (core/SettingsTable.h) and each setting's type, so a setting added later takes its place without a line here:
//   As the original game   every [Modern] switch (an example of 0 or 1) off, but those whose names say "original",
//                          which are on; the multiplayer clock as the original's; the colours the original's; no
//                          mods. The screen, the window, the language, the keys and the sound are left as they are.
//   WoW Engine's defaults  every [Modern] setting, the multiplayer clock, the colours and the mods to the table's own
//   Every modern option on every [Modern] switch on, but the "original" ones, off
// Numbers (the scales, the computer player's depth, the difficulty) are each preset's default; [Modern] "Discord rich
// presence" is the player's own and left alone.
#include "frontend/FrontEnd.h"

#include <algorithm>

#include <cstring>
#include <string>

#include <SDL3/SDL_log.h>

#include "core/EngineText.h"
#include "core/SettingsTable.h"

namespace wow
{
    namespace
    {
        constexpr int CmdPresets = 0x9052;      // the menu
        constexpr int CmdRestoreKeep = 0x9066;  // (round 383) what Restore every setting keeps: the menu
        constexpr int CmdRestoreToggle = 0x9067; // param: the section's place in Chainable
        // the sections a restore can keep or reset, in the order shown; [Restore] Keep holds the kept ones
        constexpr const char* Chainable[] = { "Screen", "WoW Engine", "Keys", "Colours", "Mods", "Skirmish", "Modern",
                                              "Sound\\Volume", "Sound", "Options", "Event", "Multiplayer" };
        constexpr int CmdPresetApply = 0x9053;  // param: 0 the original, 1 the defaults, 2 every modern option on
        constexpr int CmdOptions = 0x8E;

    }

    std::unique_ptr<Screen> FrontEnd::PresetsMenu()
    {
        auto m = NewMenu(CmdPresets);
        m->AddHeadingText(res.String(enginetext::PrMenu));
        m->AddTextBlock(m->WrapBlock(res.String(enginetext::PrAbout)));
        m->AddButtonText(CmdPresetApply, res.String(enginetext::PrOriginal), 0);
        m->AddButtonText(CmdPresetApply, res.String(enginetext::PrDefaults), 1);
        m->AddButtonText(CmdPresetApply, res.String(enginetext::PrAllModern), 2);
        // (round 382) every setting to its default, the file made again; a second click to do it
        m->AddButtonText(CmdPresetApply, res.String(restoreArmed ? enginetext::PrRestoreSure : enginetext::PrRestore), 3);
        if (restoreArmed) m->WarnLast();
        m->AddButtonText(CmdRestoreKeep, res.String(enginetext::PrKeepMenu));
        // (round 398, TASKLIST Q3) the kept copies cleared (the log and the skirmish record before last, every
        // .previous file): a second click to do it
        m->AddButtonText(CmdPresetApply, res.String(cleanArmed ? enginetext::PrCleanSure : enginetext::PrClean), 4);
        if (cleanArmed) m->WarnLast();
        // (round 387) the original game only: every new option off and hidden, one button in Game Options back
        m->AddButtonText(CmdModernMaster, res.String(enginetext::MoMasterTurnOff), 0);
        if (!presetDone.empty()) m->AddTextBlock(m->WrapBlock(presetDone));
        m->AddBottomButton(CmdOptions, 0x40F);
        m->SetPrevious(CmdOptions);
        return m;
    }

    // (round 383, the owner: resets "attached to other reset chains") each section a restore can keep: a click turns it
    // between kept and reset; the list is [Restore] Keep, which the restore reads
    std::unique_ptr<Screen> FrontEnd::RestoreKeepMenu()
    {
        auto m = NewMenu(CmdRestoreKeep);
        m->AddHeadingText(res.String(enginetext::PrKeepMenu));
        const std::string keep = "|" + ini.GetString("Restore", "Keep", Settings::DefaultKeep) + "|";
        for (size_t i = 0; i < std::size(Chainable); i++)
        {
            const bool kept = keep.find(std::string("|") + Chainable[i] + "|") != std::string::npos;
            m->AddButtonText(CmdRestoreToggle, enginetext::FillText(res.String(kept ? enginetext::PrKept : enginetext::PrReset), Chainable[i]), int(i));
        }
        m->AddBottomButton(CmdPresets, 0x40F);
        m->SetPrevious(CmdPresets);
        return m;
    }

    bool FrontEnd::PresetsCommand(const Command& command)
    {
        if (command.id == CmdRestoreKeep) { ShowMenu(RestoreKeepMenu(), CmdPresets); return true; }
        if (command.id == CmdRestoreToggle)
        {
            const std::string name = Chainable[size_t(std::clamp(command.param, 0, int(std::size(Chainable)) - 1))];
            std::string keep = ini.GetString("Restore", "Keep", Settings::DefaultKeep), out;
            bool found = false;
            for (size_t at = 0; at <= keep.size();)
            {
                const size_t end = std::min(keep.find('|', at), keep.size());
                const std::string part = keep.substr(at, end - at);
                if (part == name) found = true;
                else if (!part.empty()) out += (out.empty() ? "" : "|") + part;
                at = end + 1;
            }
            if (!found) out += (out.empty() ? "" : "|") + name;
            if (out.find("Restore") == std::string::npos) out += "|Restore";     // (the list itself always kept)
            ini.SetString("Restore", "Keep", out);
            ShowMenu(RestoreKeepMenu(), CmdPresets);
            return true;
        }
        if (command.id == CmdPresets)
        {
            presetDone.clear();
            restoreArmed = cleanArmed = false;
            ShowMenu(PresetsMenu(), CmdOptions);
            return true;
        }
        if (command.id != CmdPresetApply) return false;
        if (command.param == 4)
        {
            restoreArmed = false;
            if (!cleanArmed) { cleanArmed = true; presetDone = res.String(enginetext::PrCleanWarn); }
            else
            {
                cleanArmed = false;
                namespace fs = std::filesystem;
                int removed = 0;
                std::error_code ec;
                std::vector<fs::path> folders{ fs::path(SDL_GetBasePath() ? SDL_GetBasePath() : "."), SaveFolder() };
                for (const fs::path& folder : folders)
                    for (const auto& entry : fs::directory_iterator(folder, ec))
                    {
                        const std::string name = entry.path().filename().string();
                        if (!entry.is_regular_file(ec) || name.find(".previous") == std::string::npos) continue;
                        if (fs::remove(entry.path(), ec)) { removed++; SDL_Log("Clean up: %s removed", entry.path().string().c_str()); }
                    }
                presetDone = enginetext::FillText(res.String(enginetext::PrCleaned), std::to_string(removed));
            }
            ShowMenu(PresetsMenu(), CmdOptions);
            return true;
        }
        cleanArmed = false;
        if (command.param == 3)
        {
            if (!restoreArmed) { restoreArmed = true; presetDone = res.String(enginetext::PrRestoreWarn); }
            else
            {
                restoreArmed = false;
                const bool ok = ini.RestoreDefaults();
                ApplyModernOptions();
                ApplyColours();
                ApplyVolumes();
                std::string keep = ini.GetString("Restore", "Keep", Settings::DefaultKeep);
                std::replace(keep.begin(), keep.end(), '|', ',');
                presetDone = ok ? enginetext::FillText(res.String(enginetext::PrRestored), keep) : "WoWRevived.ini ?";
            }
            ShowMenu(PresetsMenu(), CmdOptions);
            return true;
        }
        restoreArmed = false;
        const int preset = std::clamp(command.param, 0, 2);
        int changed = 0;
        for (const settingstable::Setting& s : settingstable::Settings)
            if (const char* v = settingstable::PresetValue(preset, s))
            {
                if (ini.GetString(s.section, s.name, s.example) != v) changed++;
                ini.SetString(s.section, s.name, v);
            }
        ApplyModernOptions();
        ApplyColours();
        static const int Names[3] = { enginetext::PrOriginal, enginetext::PrDefaults, enginetext::PrAllModern };
        presetDone = enginetext::FillText(res.String(enginetext::PrDone), res.String(Names[preset]));
        SDL_Log("Presets: %s, %d settings changed", res.String(Names[preset]).c_str(), changed);
        ShowMenu(PresetsMenu(), CmdOptions);
        return true;
    }
}
