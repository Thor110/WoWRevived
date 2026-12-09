// MODERN (round 606, docs/MODELS.md "The railway station"): the Railway Platform (type 59), which the game lists but
// never drew (it has no model and the original crashes on it), made as a small country station of about 1900, in
// the style of the game's own buildings: a brick booking office with a slate roof and a chimney, a raised platform
// along the line with a white stone edge, a canopy on iron posts with a fretted valance, a paling fence, two lamps
// and a name board. The owner: "as it is the 1900s I would expect a fairly small rail platform with a roof, platform
// and building. try to match the original style as best as possible."
//
// It's made by core/IobMaker for any heading. The line runs along the heading (degrees, 0 east, 90 south as the
// map's y runs), the platform's edge beside it and the office behind, on the side 90 degrees on from the heading
// (south of a line heading east). Its point is the office's middle.
#pragma once
#include "core/IobMaker.h"
#include "core/ObjOjd.h"
#include "core/Scenery.h"

#include <map>
#include <string>
#include <vector>

namespace wow::station
{
    constexpr int Type = 59;                // the Railway Platform
    constexpr int HeadingStep = 5;          // made headings, degrees: 72 of them
    constexpr int Headings = 360 / HeadingStep;
    // the graphics entries the engine adds for it (frontend Resources), one a heading, and their files
    constexpr int GTypeBase = 0x7E00;
    int GTypeFor(int heading);              // the nearest made heading's
    int HeadingOf(int gtype);               // -1 if it isn't one
    std::string FileFor(int heading);       // "dat\\station_105.iob"

    // how far the line's middle (the nearer track's) is from the station's point, world units
    constexpr double LineOffset = 69;
    // the radius it keeps other things from (the office's, not the whole platform's: the line beside it stays open)
    constexpr int Radius = 48;

    // the model's faces at a heading (degrees)
    std::vector<MadeFace> Faces(double heading);
    MadeIob Make(double heading);

    // the type's entry made a scenery building like the houses (category 0, the cottage's armour and shadow part) with
    // the first made heading as its graphic; nothing if there's no type 59
    void ApplyType(std::map<int, ObjOjd::UnitData>& units);

    // where a station stands beside the line from (x0, y0) to (x1, y1) (world units) nearest (x, y), on its side: its
    // point and heading
    struct Spot { int x = 0, y = 0, heading = 0; };
    Spot Beside(double x0, double y0, double x1, double y1, double x, double y);

    // (the setting [Modern] "Railway stations") the stations the game's own sectors get beside their railways, as
    // scenery objects (type 59, extra[0] the heading)
    std::vector<SceneryObject> SectorStations(int sector);
}
