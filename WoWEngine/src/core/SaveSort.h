#pragma once
// (round 518, V034-PLAN.md 2.15) Saves always fixed, updated and sorted. The owner (round 457): "with all the save
// fixing stuff and save scaling stuff for the launcher, it should always work and be able to fix or update saves, even
// old game ones etc ... plus the detection system can try to make sure it always knows what game or campaign it is for
// and keep things organised".
//
// Each save in a folder: what it is (the game that loads it, the campaign, the side, the earth), worked out from its
// bytes, its name and the files beside it (.campaign, .multiverse, .homes); what's wrong with it that can be put
// right (two objects with one id, a sector held by no side the game knows) and what can't (an object filed under one
// sector that says it's in another); and the same save written in the current form. A fix never writes over the
// save without keeping the old one beside it (<save>.old, .old2, ...).
#include <cstdint>
#include <functional>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace wow
{
    struct SaveFile;

    struct SaveIdentity
    {
        std::string file;           // its name, no folder
        bool readable = false;      // core/SaveFile reads it exactly
        std::string game;           // "WoW.exe and WoW Engine" or "WoW Engine"
        std::string campaign;       // "Human campaign", "Martian Civil War", "custom: <file>", "Multiverse", "start file"
        std::string side;           // "Human", "Martian" or "" (can't tell)
        std::string earth;          // "the original's", "the original's, homes moved", "made, 45 sectors"
        std::string name;           // the save's own name (GAME)
        int year = 0, month = 0, day = 0, hour = 0;
        std::vector<std::string> fixable, notes;    // what a fix puts right; what it can't
        bool upToDate = true;       // written again in the current form it's the same bytes
        // the key the lists sort by: game, campaign, earth, then the save's date
        std::string SortKey() const;
    };

    // sidecar: the text of a file beside the save ("<save>.campaign" ...), or nothing
    using SidecarReader = std::function<std::optional<std::string>(const std::string& suffix)>;
    SaveIdentity IdentifySave(const std::string& fileName, std::span<const uint8_t> bytes, const SidecarReader& sidecar);

    // the repairs a save can take, made to it; a line for each (empty: nothing to put right)
    std::vector<std::string> RepairSave(SaveFile& save);
    // what's wrong that a repair can't put right
    std::vector<std::string> SaveNotes(const SaveFile& save);

    // a folder's saves identified and sorted (SortKey); fix: each one that a repair or the current form changes is
    // written again, the old kept as <save>.old (then .old2 ...); lines saying what was done go to `log`
    std::vector<SaveIdentity> ScanSaves(const std::string& folder, bool fix, std::vector<std::string>& log);
    // whether a file name is a save's (Human.001, MartianCW.002, Custom.010, Network.001, Multiverse.003, .000 start files)
    bool LooksLikeSave(const std::string& fileName);
}
