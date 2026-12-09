#pragma once
// (round 619, docs/BATTLEMAP.md "Sector 8's railway fork") mistakes in the original's own battle maps put right in
// their files, so the original game shows them right too: the installer repairs the install's MAPS\MAPS.WoW
// (RepairArchive) and the battle map repairs a map as it reads one (Repair), for a game folder installed before.
// Each repair knows its map by its size and the mistake itself, and does nothing to a map already right (or any
// other: a mod's, a made one).
//
// land08 (sector 8's battle map): where its railway forks, the original's ground is a block the junction's
// rails and sleepers were drawn on with nothing between them (texel 96 where the rest of the line has its gravel,
// edged in dark, 7), so it shows as a flat, faded patch across the track. Those texels take the gravel of the same
// line 300 pixels further down it (the line's own way), the rails and sleepers left as the original drew them.
// (round 620) WoWLauncher runs RepairArchive too, through Installer::RepairMaps, each time it starts after an update,
// so a release dropped over an older install repairs the original game's maps as well.
//
// (round 621) land22 (sector 22, South Wales): a hole in its ground, nine vertices of a ridge at the sea's height;
// raised to the ridge's, as WoWRevived's LAND22.CLS has them (until now a loose file in MAPS, which the original
// executable never reads, so only WoW Engine had the fix).

#include <cstdint>
#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

namespace wow::maprepairs
{
    // `name` the map's file name ("LAND08.CLS", any case, a path before it allowed); a note of what was done, or
    // empty when nothing was
    std::string Repair(std::string_view name, std::vector<uint8_t>& cls, const std::vector<uint8_t>& atm);
    // every map in a KAT! archive (MAPS.WoW) repaired, the archive written again (as WriteKat lays it out) only when
    // one was; the notes. Throws std::runtime_error when it can't be written.
    std::vector<std::string> RepairArchive(const std::filesystem::path& mapsWow);
}
