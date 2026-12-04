#pragma once
// (round 530, V034-PLAN.md 3.5, TASKLIST O6) The real world as an earth, at the original war map's scale. A file of
// real heights and depths, the player's or a mod's (nothing fetched: Multiverse\Real\<name>.asc), is read and laid
// through the original Human map's own projection (warmap/Graticule, measured from HWM in round 529) onto the earth's
// canvas: a degree of latitude 274 pixels, so the British Isles come out as large, and where, as on the original's
// picture. Its land (above 0 metres) and its relief (the heights) are the earth's; the sea's depth its shallows and
// deeps; the generator lays its sectors over it from the seed as on any made earth (real=<name> in the seed line).
//
// The file is an ESRI ASCII grid (.asc, the plain text grid GDAL, QGIS and the public elevation sets' own sites
// export): a header (ncols, nrows, xllcorner or xllcenter, yllcorner or yllcenter, cellsize, NODATA_value) and then
// the rows of heights in metres from the north down, longitudes and latitudes in degrees. No SDL.
#include <functional>
#include <optional>
#include <string>
#include <vector>

#include "warmap/Graticule.h"

namespace wow::warmap
{
    struct RealGrid
    {
        int cols = 0, rows = 0;
        double west = 0, south = 0, cell = 0;      // the grid's south-west corner (of its corner cell) and cell size, degrees
        double nodata = -9999;
        std::vector<float> z;                       // rows * cols metres, row 0 the northernmost
        // the height at a longitude and latitude, bilinear between the cells' middles; false outside or on no data
        bool Sample(double lon, double lat, float& metres) const;
        // (round 542) the value of the cell it falls in (for the layers of whole numbers: water, regions)
        bool Nearest(double lon, double lat, float& value) const;
    };
    // the grid from an .asc file's text; nothing (and why) if it can't be read
    std::optional<RealGrid> ParseAsciiGrid(const std::string& text, std::string* why = nullptr);

    // a canvas's heights in metres (land above 0), each pixel the grid's at its longitude and latitude through the
    // projection; outside the grid its edge's depth carried on (round 532: no seam where the file ends; land at the
    // edge as shallow sea), on no data the sea 100 metres down
    struct RealHeights
    {
        int width = 0, height = 0;
        std::vector<float> metres;
        // (round 542, 3.5) beside it, if the files are there: <name>.water.asc, 1 where the land is a lake or a river (its
        // water kept, not filled as a made earth's lakes are); <name>.regions.asc, each cell's region (a county, a
        // country; 0 none), the sectors following them. Each empty when there's no such file.
        std::vector<uint8_t> water;
        std::vector<int32_t> regions;
    };
    RealHeights ProjectGrid(const RealGrid& grid, const Projection& p, int width, int height);
    // (round 542) the water and regions layers laid on the same canvas (each pixel its cell's value, nearest)
    void ProjectLayers(RealHeights& out, const Projection& p, const RealGrid* water, const RealGrid* regions);
    // (round 542) a real earth from its files, read through `read` (a file's name, <name>.asc and the rest, to its text;
    // nothing when it isn't there): the heights, and the water and regions if their files are there; `why` says what
    // couldn't be read
    std::optional<RealHeights> LoadRealFiles(const std::function<std::optional<std::string>(const std::string& file)>& read,
                                             const std::string& name, const Projection& p, int w, int h, std::string* why = nullptr);

    // the front end says how a real earth's file is found and laid on a canvas of w x h (by its name; nothing if
    // there's none), as for drawn earths; without one, a real earth is made as any other
    // (round 532: laid through the projection given, a region's own)
    void SetRealLoader(std::function<std::optional<RealHeights>(const std::string& name, const Projection& p, int w, int h)> loader);
    std::optional<RealHeights> LoadReal(const std::string& name, const Projection& p, int w, int h);
}
