// The battle map's deployment (0x421FE0 / 0x4222C0, called by EnterBattleMap 0x439770 for each of the sector's six
// lists): where each war map object's battle units start. See docs/BATTLEMAP.md.
#pragma once
#include "core/Landscape.h"
#include <functional>
#include <utility>
#include <vector>

namespace wow
{
    // A war map object in the sector, as the battle map takes it: its type, which of the sector's lists it's in (0
    // HUNI, 1 AUNI, 2 HCON, 3 ACON, 4 HRES, 5 ARES: the H lists the side being played), the sector it came from
    // (+0x58, 0 for none) and its battle units' saved places (+0x78 / +0x7C, each BAMO's second and third floats)
    struct BattleGroup
    {
        int type = 0;
        int list = 0;
        int previous = 0;
        int ref = -1;           // the war map object (its index in the war map's table) the group stands for
        int aiWeight = 0;       // AI.ojd's weight of its type (word_518B10)
        int aiClass = 0;        // AI.ojd's class of its type (0x518B14 via 0x441EB0)
        std::vector<std::pair<float, float>> places;
        std::vector<int> healths;   // each battle unit's saved health (+0xC4, BAMO's last value); empty: none known
        // (round 628) beside places: a vehicle still going as the battle map was left, its route's last node in world
        // units (0x490F10 sets +0xF4 / +0xF8 to it; +0x188 bit 13 still set); (0, 0) none. Kept by the war map for
        // the session only, as the game's are (VEHI writes neither).
        std::vector<std::pair<float, float>> goals;
        // a construction's or resource's state, the war map object's +0x7C / +0x78 (0x48E9D0 and 0x48F7C0 read it
        // through the battle object's +0x48): under 1 while it's being built
        float progress = 1.0f;
        // a fence's two ends (types 451-456: x0 y0 x1 y1, its war map object's four values after BATP)
        bool hasLine = false;
        int line[4] = { 0, 0, 0, 0 };
        bool Players() const { return (list & 1) == 0; }
        // (round 552, V034-PLAN.md 5.1) its side on the battle map, 0-3: -1 the list's (0 the player's, 1 the other)
        int side = -1;
        int Side() const { return side >= 0 ? side : Players() ? 0 : 1; }
        // (round 552) the original's sector whose entry point it comes in by on the battle map, 0 its previous's
        // (an added side's own way in; the war map's previous kept for its retreat)
        int enterFrom = 0;
        // (round 554, V034-PLAN.md 5.2) where it's deployed round, its own base's place (bases=); 0, 0 the list's way
        int startX = 0, startY = 0;
        // (round 573, V034-PLAN.md 5.10) carrying on the battle map: the war map route it came in on with carriers
        // (0 none: it wasn't part of a carried group's arrival), and whether it rode one (a land unit) there
        int carryRoute = 0;
        bool carried = false;
    };

    namespace deploy
    {
        // The command buildings (0x421FE0, 0x439B7E): the Martian one is 830 in sector 3 and 120 elsewhere, the Human
        // 278 (Parliament) in sector 30 and 58 (the Command Post) elsewhere. The game's `sub eax,1Eh; neg; sbb eax,eax;
        // and al,24h; add eax,116h` masks only the low byte, so the "else" case is 0xFFFFFF24 + 0x116, which wraps to
        // 0x3A, not 0x13A (0x422089, 0x439B94, 0x48ACA0, 0x495E0D and the rest).
        inline int MartianHq(int sector) { return sector == 3 ? 830 : 120; }
        inline int HumanHq(int sector) { return sector == 30 ? 278 : 58; }
        // (round 625) a battle's key building by the earth's homes: warmap::IsCommandBuilding (warmap/WarMapData.h)

        // 0x436050: where units coming from sector previous into sector enter its map, by the pair (a switch on
        // previous x 100 + sector): boats (move class 5 or 6) at its second point, the rest at its first. (0, 0) when
        // previous isn't one of the sector's neighbours (0x4BD260) or the pair has no point for them.
        void EntryPoint(int previous, int sector, int moveClass, int& x, int& y);
        // (round 552) the sectors with an entry point into this one, in the table's order
        std::vector<int> EntriesInto(int sector);
    }
}
