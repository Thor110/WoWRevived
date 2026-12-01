// (round 365, the owner: "a dump for reskin option which dumps all the game's content in the form it needs to be
// overridden") The game's content written out as the engine reads it back in place of the game's: the archives'
// files as the loose files that replace them, the battle map's model textures as a texture pack, the sounds as the
// loose sounds. Used by the Colours menu's dump (frontend/ReskinDump.cpp) and wowdump.
#pragma once
#include <cstdint>
#include <filesystem>
#include <functional>
#include <string>

namespace wow
{
    class GameFiles;

    namespace exporter
    {
        // every entry of an archive, decompressed, into the folder under its own name; the number written
        int ExtractArchive(const std::filesystem::path& archive, const std::filesystem::path& out);
        // every unit's, building's and scenery's model texture (WOF, IOB) in the texture pack's layout
        // (human/units, human/buildings, martian/..., scenery), each the model's own colour indices with its slot's
        // midday table at `level` as the palette (the indices kept, so an unchanged picture is the game's); png:
        // paletted PNGs (the pack reads them as they are), else 8-bit BMPs (wowdump's own). An IOB's patches' places
        // beside it as <name>.patches.txt. `log` is told of each. The number written.
        int ExportTextures(const std::filesystem::path& game, const std::filesystem::path& out, int level, bool png,
                           const std::function<void(const std::string&)>& log = {});
        // every sample the sound table names, both sides', as the WAV the engine reads in its place (SFX\<name>.wav,
        // VOX\HUMAN\<name>.wav, VOX\MARTIAN\<name>.wav) at the sample's own rate; the number written
        int ExportSounds(const GameFiles& files, const std::filesystem::path& out);
    }
}
