#pragma once
// (round 622, the owner: "the larger ones shouldn't override the original for the new engine so they can sit in an
// extra folder", made "from the regular ones at twice the size") the original game's Larger Minimaps, as
// WoWRevived's old launcher offered it: the battle map's mini-map (HMINnn.SPR / MMINnn.SPR) at twice its size.
//
// The regular mini-maps are loose in MAPS (the disc's own, byte for byte), which WoW Engine reads before the
// archive; the larger ones sit in MAPS\extra\larger, which nothing reads but WoWLauncher. When the original game
// starts with Larger Minimaps on, the archive's regular entries are swapped for the larger ones (SwapArchive);
// with it off, back again. WoW Engine is never affected: its loose regular copies come before the archive.
// An entry that is neither the regular nor the larger copy (a mod's own map, from a package) is left alone.
// (Round 623: the release no longer carries the loose regular ones, the owner having taken WoWEngine/maps away; the
// archive's own are kept loose in MAPS as the larger go in, and a larger one with no regular copy left is halved.)

#include <cstdint>
#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

namespace wow::minimaps
{
    // "HMIN01.SPR", "mmin30.spr" (any case, a path before it allowed)
    bool IsMinimap(std::string_view name);
    // the sprite at twice its width and height, each pixel made four; packed (FFUH) as the input was
    std::vector<uint8_t> Doubled(const std::vector<uint8_t>& spr);
    // (round 623) the other way: every other pixel, the regular picture again from a larger one
    std::vector<uint8_t> Halved(const std::vector<uint8_t>& spr);
    // every mini-map in `regular` doubled into `larger`, unless there already; how many were made
    int MakeLarger(const std::filesystem::path& regular, const std::filesystem::path& larger);

    struct Swap
    {
        int swapped = 0;        // entries changed
        int left = 0;           // entries that were neither copy (left as they were)
        int kept = 0;           // regular copies written loose into `regular` first (they were missing)
    };
    // MAPS.WoW's mini-maps made the larger ones (`larger` true) or the regular ones; the archive written again only
    // when an entry changed (through a temporary file). Larger copies missing from `largerDir` are made from the
    // regular ones. Throws std::runtime_error when the archive can't be written.
    Swap SwapArchive(const std::filesystem::path& mapsWow, bool larger, const std::filesystem::path& regularDir,
                     const std::filesystem::path& largerDir);
}
