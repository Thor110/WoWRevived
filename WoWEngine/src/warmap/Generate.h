// (round 369, the owner: "procedurally generating different earths from the multiverse in essence"; docs/MULTIVERSE.md)
// A Multiverse earth made from a seed: a land mass on the war map's own canvas (MapWidth x MapHeight), cut into
// `sectors` sectors, with everything the war map reads from the exe's tables made as the game's are: each sector's
// bounds, route waypoint and sea waypoint, its borders and coastline, the links a route crosses (land and sea), the
// route finder's graph, which sectors are landlocked, the two homes, names, and for each the original sector whose
// battle map, site plan and entry points it borrows. The sector map (HWMHI.SPR's values: the sector, 32 on a border,
// 0 the sea) and the land's relief are kept for the pictures (warmap/Paint.cpp paints them with the game's colours).
//
// The same seed and count make the same earth on any machine: integer hashing, and only + - * / and sqrt on doubles.
#pragma once
#include <cstdint>
#include <memory>

#include "warmap/WarMapData.h"

namespace wow::warmap
{
    std::shared_ptr<Geography> GenerateEarth(uint64_t seed, int sectors);
    // A Multiverse battle in `sector`, with units come from `previous`: the original sector next to the one whose land
    // it's fought on (LandOf) that lies the same way, so they come in at that side of the map (deploy::EntryPoint
    // has the original's pairs); `previous` itself on the original's earth
    int EntrySector(int sector, int previous);
}
