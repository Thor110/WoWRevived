// MODERN (round 597, V034-PLAN 7.9, the owner: "automate the process during installtion to extract and re-encode
// everything with better RLE plus huffman encoding to ensure that the filesize of the overall installation is
// smaller than the original files"; "repacking after re encoding might be the best choice there") The game's KAT!
// archives (DAT\Dat.wow, MAPS\MAPS.WoW) written again smaller, still read by the original WoW.exe as they are:
//   - each sprite's runs written again (a run as long as it can be) and a row that's the same as one before it in its
//     frame, or in a frame before it, pointing at that one's runs (the game follows each row's offset, 0x451235),
//     then FFUH packed as it was; kept only where it comes out smaller and decodes to the same pixels, every frame
//   - every other entry as it is (the game's own Huffman already packs them as tight as Huffman can: measured)
//   - entries with the same bytes stored once, each pointing at them (FILE_Load 0x415200 seeks to an entry's offset
//     and reads its length; nothing in 0x414DE0 or 0x415030 looks at where an entry's bytes are)
// Kat() writes the new archive beside the old and checks every entry of it against the old (the same bytes once
// unpacked, or for a re-encoded sprite the same pixels in every frame) before saying it's good; the caller replaces
// the old only then. The names, their order and each entry's first word are kept.
#pragma once
#include <cstdint>
#include <filesystem>
#include <functional>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace wow::repack
{
    // a sprite's (unpacked) bytes written again; nothing when it isn't a sprite this reads or doesn't decode the same
    std::optional<std::vector<uint8_t>> Sprite(std::span<const uint8_t> raw);

    struct Result
    {
        bool ok = false;
        std::string error;              // why not, when !ok
        size_t entries = 0, sprites = 0, shared = 0;
        uint64_t before = 0, after = 0; // the archives' sizes
    };

    // `from` written smaller to `to`, checked; progress gets the share done (0-1). Nothing is written to `to` when
    // it wouldn't be smaller.
    Result Kat(const std::filesystem::path& from, const std::filesystem::path& to, const std::function<void(double)>& progress = {});
}
