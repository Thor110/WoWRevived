// (round 510, V034-PLAN.md 2.12) a random campaign's start worked out from its earth alone (see SkirmishOwners)
#pragma once

#include <array>
#include <cstdint>
#include <memory>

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

        // (round 511, V034-PLAN.md 2.17, the owner: "generate the original maps in different ways such as the human
        // main base being the grampian mountains, but not altering the general topology or artwork") the original's
        // earth as it is, its homes moved (the Humans' to human, the Martians' to martian, 1-30): its map, borders and
        // pictures untouched; the pods land on the 8 sectors nearest the Martians' home, as round 437's made earths'.
        // Nothing (nullptr) for homes out of range, the same sector twice, or the original's own 30 and 3
        std::shared_ptr<Geography> OriginalWithHomes(int human, int martian);
    }
}
