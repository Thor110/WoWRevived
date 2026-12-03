// The game's settings, kept in WoWRevived.ini in the game folder like the rest of WoW Revived (the same file and
// format as the launcher and the patch DLLs, through the shared IniStore.h). Section and value names are the ones
// the game itself uses ("Sound\Volume" / "Master", "Options" / "Show lights"...), so existing installs carry over.
// Every change is saved straight away.
#pragma once
#include <cstdint>
#include "core/GameFiles.h"

#include <map>
#include <memory>
#include <string>

namespace wow
{
    class IniStore;

    class Settings
    {
    public:
        explicit Settings(const GameFiles& files);
        ~Settings();

        std::string GetString(const char* section, const char* name, const std::string& fallback) const;
        int GetInt(const char* section, const char* name, int fallback) const;
        float GetFloat(const char* section, const char* name, float fallback) const;
        bool GetBool(const char* section, const char* name, bool fallback) const { return GetInt(section, name, fallback ? 1 : 0) != 0; }

        void SetString(const char* section, const char* name, const std::string& value);
        void SetInt(const char* section, const char* name, int value);
        void SetFloat(const char* section, const char* name, float value);
        void SetBool(const char* section, const char* name, bool value) { SetInt(section, name, value ? 1 : 0); }
        // (update 282, docs/NETWORK.md N0.4) a network match's rules: the host's values of the settings that change
        // the game, read in place of this machine's own for the match and never written to the file
        void SetOverlay(std::map<std::pair<std::string, std::string>, std::string> values) { overlay = std::move(values); generation++; }
        void ClearOverlay() { overlay.clear(); generation++; }
        // (round 431, the performance review) a number that changes whenever any setting may have: what's read every
        // frame is kept and read again only when it moves
        uint64_t Generation() const { return generation; }
        // (round 381, the owner: "generate and regenerate as per procedural rules") every setting's description and
        // default written into the file (made if it isn't there), once, keeping what's set: the file the launcher
        // writes, whichever program starts first. Delete WoWRevived.ini and it's made again, every setting at its
        // default. False if it couldn't be written.
        bool Document();
        // (round 382, the owner: Restore defaults "in chains") every setting back to its default, the file made again
        // from the table, keeping the sections [Restore] "Keep" lists (by default the screen, the language, the keys,
        // the colours, the mods and the skirmish's choices: things with their own resets, or the player's own). The
        // list is the chain: a section added or taken away there is kept or reset with the rest. False if it
        // couldn't be written.
        bool RestoreDefaults();
        // (round 390) whether a section has any value set (not only its documented examples)
        bool HasValues(const char* section) const;
        // (round 485) whether every value set in a section is the table's default (as Document writes them)
        bool OnlyDefaults(const char* section) const;
        static constexpr const char* DefaultKeep = "Screen|WoW Engine|Keys|Colours|Mods|Skirmish|Restore";

    private:
        uint64_t generation = 0;
        std::unique_ptr<IniStore> ini;
        std::map<std::pair<std::string, std::string>, std::string> overlay;
        bool Read(const char* section, const char* name, std::string& value) const;
        // (update 248, a developers' aid for the settings table, core/SettingsTable.h): with WOWENGINE_SETTINGS_LOG
        // set to a file, every setting read and the default it was read with are written there at the end
        void Note(const char* section, const char* name, const char* kind, const std::string& fallback) const;
        mutable std::map<std::pair<std::string, std::string>, std::pair<std::string, std::string>> read;
    };
}
