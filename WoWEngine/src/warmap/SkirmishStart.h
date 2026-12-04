// (round 510, V034-PLAN.md 2.12) a random campaign's start worked out from its earth alone (see SkirmishOwners)
#pragma once

#include <array>
#include <cstdint>

#include "core/Skirmish.h"
#include "warmap/WarMapData.h"

namespace wow
{
    namespace warmap
    {
        // (round 510, V034-PLAN.md 2.12) a random campaign's start, worked out from the earth alone: each sector's lean
        // (-1 the other side's firmly, 1 the player's) and who holds it (0 the player, 1 the other side, 2 no one).
        // WarMap::MakeSkirmishCampaign makes its war map from this, and the menus' previews show it, so the preview is
        // the start the game makes. home and away: the player's home sector and the other side's
        struct SkirmishStart
        {
            std::array<double, SectorCapacity + 1> lean{};
            std::array<int8_t, SectorCapacity + 1> owner{};
            int held[3] = { 0, 0, 0 };
            int apart = 0;          // the homes' distance in steps
        };
        SkirmishStart SkirmishOwners(const Geography& g, const skirmish::Settings& s, int home, int away);
    }
}
