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
#include "core/Landscape.h"
#include "core/ObjOjd.h"
#include "core/Railways.h"
#include "core/Scenery.h"

#include <map>
#include <string>
#include <vector>

namespace wow::station
{
    constexpr int Type = 59;                // the Railway Platform
    constexpr int HeadingStep = 1;          // made headings, degrees: 360 of them, each made when it's first shown (round 607)
    constexpr int Headings = 360 / HeadingStep;
    // the graphics entries the engine adds for it (frontend Resources), one a heading, and their files
    constexpr int GTypeBase = 0x7E00;
    int GTypeFor(int heading);              // the nearest made heading's
    int HeadingOf(int gtype);               // -1 if it isn't one
    std::string FileFor(int heading);       // "dat\\station_105.iob"

    // (round 607) how far the station's point is from the double track's middle, world units: the platform's edge
    // then stands about 43 from it, beside the nearer track's outer rail (about 34)
    constexpr double CentreOffset = 100;
    // how near the track's middle the mouse must be for the station to go to it
    constexpr double SnapReach = 260;
    // the radius it keeps other things from (the office's, not the whole platform's: the line beside it stays open)
    constexpr int Radius = 48;

    // the model's faces at a heading (degrees)
    std::vector<MadeFace> Faces(double heading);
    MadeIob Make(double heading);

    // the type's entry made a scenery building like the houses (category 0, the cottage's armour and shadow part) with
    // the first made heading as its graphic; nothing if there's no type 59
    void ApplyType(std::map<int, ObjOjd::UnitData>& units);

    // (round 607, the owner: "it should show red everywhere except a point it can snap to ... users should also be
    // able to rotate it to place it on either side of the tracks") where a station goes for a point near a railway:
    // the nearest point of the lines, the station on the point's side (the other with `flip`), turned along the
    // track. `ok` only where the track runs straight for the platform's length (half 130 either way, within 10) and
    // the station's ground is clear: on the map, no water, shore, road or impassable ground, and no other railway
    // nearer than this one.
    struct Spot { bool ok = false; int x = 0, y = 0, heading = 0; };
    Spot Snap(const std::vector<railways::Line>& lines, const Landscape& land, double x, double y, bool flip = false);
    // (the setting [Modern] "Railway stations") the stations the game's own sectors get beside their railways, as
    // scenery objects (type 59, extra[0] the heading): a point near each, snapped to the map's lines
    std::vector<SceneryObject> SectorStations(int sector, const std::vector<railways::Line>& lines, const Landscape& land);
    // How many stations SectorStations gives a battle map of the game's own (its land's number), before snapping
    int SectorStationCount(int landSector);
    // (round 611, TASKLIST A6f step 5, [Modern] "Stations on every railway") stations by rule, on any map: one on each
    // railway line at least RuleLength long, at the place nearest its middle where Snap finds it a straight stretch
    // and room (either side), within the map by `inside` (w x h world units), none within RuleApart of another
    constexpr double RuleLength = 1500, RuleApart = 900;
    std::vector<SceneryObject> RuleStations(const std::vector<railways::Line>& lines, const Landscape& land, int w, int h, int inside = 200);

    // (round 608, the owner: "both bonuses as options") a sector's stations as the war map counts them: those
    // standing, and of them the pairs, two facing each other across one pair of tracks
    struct Tally { int stations = 0, pairs = 0; };
    struct Standing { int x = 0, y = 0, heading = 0; };
    Tally Count(const std::vector<Standing>& standing);
    // [Modern] "Station production": a held sector's production goes this much faster for each station, and as
    // much again for each pair
    constexpr double ProductionPerStation = 0.10, ProductionPerPair = 0.10;
    double ProductionFactor(const Tally& t);
    // [Modern] "Reinforcements by rail": a land unit's way from or to a sector its side holds with a station goes
    // this much faster for each end so served (both ends: twice as fast)
    constexpr double RailPerEnd = 0.5;
    double RailFactor(bool fromServed, bool toServed);
}
