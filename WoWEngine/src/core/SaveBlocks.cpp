#include "core/SaveBlocks.h"
#include "core/OriginalLimits.h"
#include "core/SaveFile.h"
#include <algorithm>

namespace wow
{
    int BlockVersion(uint64_t count)
    {
        if (count <= 0x100) return 1;
        if (count <= 0x10000) return 2;
        if (count <= 0x1000000) return 3;
        return 4;
    }

    int SaveBlock::Version() const { return BlockVersion(most); }

    std::vector<SaveBlock> SaveBlocks(const SaveFile& save)
    {
        uint64_t list = 0, group = 0, routeUnits = 0;
        auto groupOf = [&](const SaveObject& o) { group = std::max<uint64_t>(group, o.BattleUnitCount()); };
        for (int s = 0; s <= save.SectorCount(); s++)
            for (const auto& l : save.Sector(s).lists)
            {
                list = std::max<uint64_t>(list, l.size());
                for (const SaveObject& o : l) groupOf(o);
            }
        for (const SaveRoute& r : save.routes)
        {
            routeUnits = std::max<uint64_t>(routeUnits, r.objects.size());
            for (const SaveObject& o : r.objects) groupOf(o);
        }
        return {
            { "sectors", uint64_t(save.SectorCount()), original::MaxSector },
            { "a sector's list", list, -1 },
            { "a group's battle units", group, original::BattleUnitsPerCounter },
            { "messages", save.messages.size(), -1 },
            { "routes", save.routes.size(), -1 },
            { "a route's units", routeUnits, -1 },
            { "pods", save.pods, original::Pods },
        };
    }

    std::string SaveBlocksLine(const std::vector<SaveBlock>& blocks)
    {
        std::string out;
        for (const SaveBlock& b : blocks)
        {
            if (!out.empty()) out += ", ";
            out += b.name + " " + std::to_string(b.most) + " (v" + std::to_string(b.Version());
            if (!b.Original()) out += ", past the original's " + std::to_string(b.originalMost);
            out += ")";
        }
        return out;
    }
}
