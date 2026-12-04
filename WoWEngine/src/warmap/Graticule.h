#pragma once
// (round 529, V034-PLAN.md 3.2b) The Human war map's grid of latitude and longitude, measured from HWM (the 1498 x 2544
// picture the game shows): its faint lines over the sea are the meridians and parallels a degree apart, and fitting
// them (a least-squares fit over 600 points of the lines, 3.8 pixels root mean square) gives the original's projection:
//
//   x = cx + X cos(turn) - Y sin(turn),  y = cy + X sin(turn) + Y cos(turn) + shear (x - cx)
//   where X = ppd (lon - lon0) cos(lat),  Y = ppd (lat0 - lat)
//
// that is, a degree of latitude 274 pixels everywhere, a degree of longitude 274 cos(latitude) (so the meridians spread
// apart going south, as they do between 59 and 50 degrees north), the meridian of 1 degree west upright, 50 degrees
// north at y 2457, and the parallels sheared down to the east by 1 in 38 (the map's slight angle). Land's End,
// Lowestoft, Dover, Flamborough Head, St David's Head, the Mull of Galloway and the Forth all land on the picture's
// own coasts; only the far north is drawn a little short (Dunnet Head 50 pixels north of the drawn coast).
//
// The "folds" (TASKLIST O3, "a free, semi-random fold"): no crease was found; each parallel is straight but has a
// tilt and shift of its own about the fit (up to 20 pixels across the map, the southern ones tilted more), as a map
// drawn by hand. A made earth's grid gives each line such a tilt and shift from a hash, as large as the original's.
//
// This is also the scale for a real earth at the original's size (3.5): 274 pixels a degree of latitude, about 2.5
// pixels a kilometre. No SDL; the painter and wowdump use it.
#include <cstdint>

namespace wow::warmap
{
    struct Projection
    {
        double cx = 924.31, cy = 2457.18;   // where lon0, lat0 fall on the picture
        double ppd = 274.02;                // pixels a degree of latitude
        double lon0 = -1.0238;              // the upright meridian (degrees east)
        double lat0 = 50.0;
        double shear = 0.0265;              // the parallels' fall to the east, pixels a pixel
        double turn = 0.0039;               // a small turn of the whole, radians
    };
    // the original's, as measured from HWM (1498 x 2544)
    inline constexpr int OriginalWidth = 1498, OriginalHeight = 2544;
    Projection OriginalProjection();
    // the original's scale on a canvas of w x h: its upright meridian as far across, 50 north as far from the bottom
    // (the original's own when the size is the original's)
    Projection ProjectionFor(int w, int h);
    // (round 532, 3.5) a region anywhere: (lon, lat) at the canvas's middle, the original's scale times `scale`
    // (1 as the original's: 274 pixels a degree of latitude), upright, without the British map's shear and turn
    Projection ProjectionAt(int w, int h, double lon, double lat, double scale);
    void ToMap(const Projection& p, double lon, double lat, double& x, double& y);
    // the inverse (exact)
    void ToEarth(const Projection& p, double x, double y, double& lon, double& lat);

    // how a grid is drawn: a line every `step` degrees, each line tilted and shifted by its own amount from `seed`
    // (`folds` 1 as large as the original's, 0 straight)
    struct GridLook
    {
        double step = 1.0;
        double folds = 1.0;
        uint32_t seed = 0;
    };
    // how much of a grid line covers the pixel at (x, y): 0 none, 1 the line's middle; parallels a pixel wide and
    // meridians two soft pixels, as the original's
    double GridWeight(const Projection& p, const GridLook& look, double x, double y);
}
