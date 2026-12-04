#pragma once
// (round 517, V034-PLAN.md 2.16; SAVES.md "Each block's own width, scaled by version") Each block of a save with a
// version of its own: how wide its counts need to be. The owner: "unit groups can only be 256 large, or if larger it
// uses v2 and 2 bytes etc ... each and every state or section or format of the save or block of the saves data such
// as war map sectors, resources, units and just everything follow that byte to version scaling rule".
//
// A block's version is the bytes its largest count needs: v1 up to 256 (a byte, the count stored less one as the
// original's files do), v2 up to 65,536, v3 up to 2^24, v4 past that. The original's own layout keeps every count in
// a u32, so a block of any version is still read by WoW Engine as it is; the version is what the block's shape says
// about it, worked out from the save itself, never a second copy that could disagree. Beside it each block says
// whether WoW.exe plays it (core/OriginalLimits.h): a group of 6 is v1 but past the original's 5.
#include <cstdint>
#include <string>
#include <vector>

namespace wow
{
    struct SaveFile;

    struct SaveBlock
    {
        std::string name;           // "a group's battle units"
        uint64_t most = 0;          // the largest count of this kind in the save
        int originalMost = -1;      // the most WoW.exe plays (-1: no limit of its own but memory)
        int Version() const;        // 1-4, as above
        bool Original() const { return originalMost < 0 || most <= uint64_t(originalMost); }
    };

    // the bytes a count needs, v1 up to 256
    int BlockVersion(uint64_t count);

    // every kind of block in the save, with its largest count: the sectors, a sector's lists, a group's battle units,
    // the messages, the routes, a route's units, the pods
    std::vector<SaveBlock> SaveBlocks(const SaveFile& save);

    // a line for --check-save: "sectors 30 (v1), a group's battle units 12 (v1, past the original's 5), ..."
    std::string SaveBlocksLine(const std::vector<SaveBlock>& blocks);
}
