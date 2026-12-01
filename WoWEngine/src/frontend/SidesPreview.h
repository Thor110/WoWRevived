// (round 361) The war map and mini-map with more than two sides, each sector in its side's colour: a preview of
// the many sides to come (PLAN I36, I42), written as pictures (frontend/SidesPreview.cpp).
#pragma once
#include <filesystem>

namespace wow
{
    class Resources;
    // the pictures written to the folder (made if need be); the number written
    int WriteSidesPreview(Resources& res, const std::filesystem::path& folder);
}
