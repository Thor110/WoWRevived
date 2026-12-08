// (round 590, V034-PLAN.md 7.3, TASKLIST F8b) One place for the install's tidying, the game's and the launcher's alike:
// what the programs leave behind, found by name in the install's own folders (never in DAT, where the launcher keeps the
// original's screen backgrounds aside, and never deeper than a mod's own folder).
//
// Taken away:  WoWEngine.previous.log and any other ".previous.log", Skirmish.previous.rec and any other ".previous.rec"
//              (the log and record before last), a ".part" (half a file a mod's zip or an update was writing when it
//              stopped), a ".tmp" (the same, from the agent's state)
// Left, and said in the log: a ".zip.part" (an HD movie download paused, carried on next time), a ".old" or ".oldN"
//              (the copy kept before a save was fixed, or a file replaced: a player's own to throw away), any other
//              ".previous" (a file of the original game the launcher kept aside, such as its smackw32.dll)
#pragma once
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace wow::tidy
{
    // (round 601, the owner: "if we ever add new tidy options, it can be gated behind a version number check and then
    // it can check again at startup") raised by one whenever a new kind of leftover is taken away; an install records the
    // version it was last found tidy at ([Install] "Tidied"), and the launcher looks for leftovers only while that's older
    constexpr int Version = 1;

    enum class Kind
    {
        None,           // not a leftover
        KeptLog,        // the log before last
        KeptRecord,     // the skirmish record before last
        HalfWritten,    // .part, .tmp
        Download,       // .zip.part: left
        KeptCopy,       // .old, .oldN: left
        OriginalKept,   // any other .previous: left
    };

    // the kind a file's name says it is
    Kind Classify(const std::string& fileName);
    bool Removable(Kind kind);
    const char* Describe(Kind kind);

    struct Item
    {
        std::filesystem::path path;
        Kind kind = Kind::None;
        std::uintmax_t bytes = 0;
    };

    // the install's folders to look in: the programs' own, the game's, its SaveGame and GameSave, Mods and each mod's own
    // folder (each once, those that are there)
    std::vector<std::filesystem::path> Folders(const std::filesystem::path& game, const std::filesystem::path& programs,
                                               const std::filesystem::path& saves);
    // every leftover in those folders (not their subfolders), by folder then name
    std::vector<Item> Find(const std::vector<std::filesystem::path>& folders);

    struct Result
    {
        int removed = 0, left = 0;
        std::uintmax_t bytes = 0;   // freed
        std::vector<std::string> lines;     // for the log: each removed, each left with why, then the counts
    };
    // the removable ones taken away
    Result Clean(const std::vector<Item>& items);
}
