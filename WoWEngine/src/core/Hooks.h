// The hooks a game gives Sieve (docs/HOOKS.md "Game Hooks v1", docs/STATESPACE.md; update 316): the version manifest
// (what this build holds, each count's width), the save check (which saves the original game can load, which only
// the engine, and why), and padding maps (which bytes of a save or an archive are fill, so the content can be kept
// without them and the file made again byte for byte). No SDL, no game data: plain bytes in, text out.
#pragma once
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <utility>
#include <vector>

namespace wow { struct SaveFile; }

namespace wow::hooks
{
    // ---- The version manifest ("manifest 1": one "key value" a line, in this order) ----
    struct Manifest
    {
        std::vector<std::pair<std::string, std::string>> fields;
        std::string Get(const std::string& key) const;
        std::string Text() const;
        static std::optional<Manifest> Parse(const std::string& text);
    };
    // this build's: the engine's version and update number, and the ranges docs/STATESPACE.md lists
    Manifest CurrentManifest(const std::string& version, int update);
    // Whether a file made under `theirs` (a record's or a save's manifest) is within what `ours` holds: empty when it
    // is, else the reasons it isn't (each a line), for refusing it gracefully
    std::vector<std::string> Beyond(const Manifest& theirs, const Manifest& ours);

    // ---- The save check (HOOKS.md "Save versions and the original game") ----
    enum class Verdict { Original, Renamed, EngineOnly, NotASave };
    struct SaveCheck
    {
        Verdict verdict = Verdict::NotASave;
        std::string reason;         // why, in a sentence
        std::string renameTo;       // for Renamed: the name it loads under in the original ("Human.001")
        std::vector<std::string> cautions;   // things the original may not take that the check can't prove
    };
    // fileName: the save's file name (any folder; "Human.003", "MartianCW.002", "Custom.010", "Network.001")
    SaveCheck CheckSave(const std::string& fileName, std::span<const uint8_t> bytes);
    const char* VerdictName(Verdict v);

    // ---- (update 327, docs/SAVES.md) the save bridge: a save made into the form a target game loads ----
    // The targets: the original game (WoW.exe, and WoW_patched.exe, the WoWRevived patches, whose saves are the
    // original's), and WoWEngine (which loads every form the check knows). The original's form is the first form:
    // a save is only ever in another where the original has no way to hold it (a civil war).
    struct Conversion
    {
        bool ok = false;
        std::string reason;                 // why not, or what was done
        std::vector<uint8_t> bytes;         // the save in the target's form
        std::string name;                   // the name it loads under there ("Human.001")
        std::vector<std::string> cautions;  // as the check's
        // (round 493, the owner: "the original game export should always notify users if it will make automatic changes
        // to their files on export") what the conversion changed by itself, a short line each; empty when nothing
        std::vector<std::string> changes;
    };
    // slot: the original's slot to name it for (1-5); 0 keeps a slot it already has, else 1
    // (round 386) an object with more battle units than `most` (the original made at most 5) is split into several
    // objects of at most `most` each, so the original gets the same forces in groups it knows; 0 leaves them
    Conversion ConvertForOriginal(const std::string& fileName, std::span<const uint8_t> bytes, int slot = 0, int most = 5);
    // the split itself, on a save: the objects split (each new one with ids of its own); a unit's objects only
    int SplitLargeGroups(wow::SaveFile& save, int most);

    // ---- Padding maps ("padmap 1") ----
    struct PadRange { size_t offset = 0, length = 0; std::string kind; uint8_t value = 0; };   // kind: fill, namepad
    struct PadMap
    {
        std::string file;
        size_t size = 0;
        uint64_t hash = 0;          // FNV-1a 64 of the whole file
        std::vector<PadRange> ranges;   // in order, not overlapping; every byte of each equals its value
        std::string Text() const;
        static std::optional<PadMap> Parse(const std::string& text);
        size_t Padding() const;     // bytes in all the ranges
    };
    // A save's: the two unset values after each battle object's SELO id, where both are still the debug heap's fill
    PadMap MapSave(const std::string& name, std::span<const uint8_t> bytes);
    // A KAT! archive's: each table entry's name tail and the 20 bytes after it where they're 0xCD, and the '*' padding
    // of the 32-byte name before each entry's data
    PadMap MapKat(const std::string& name, std::span<const uint8_t> bytes);
    // The file without its padding, and back (Expand(Trim(f, m), m) == f, checked by its hash)
    std::vector<uint8_t> Trim(std::span<const uint8_t> bytes, const PadMap& map);
    std::optional<std::vector<uint8_t>> Expand(std::span<const uint8_t> content, const PadMap& map);
    uint64_t HashOf(std::span<const uint8_t> bytes);
}
