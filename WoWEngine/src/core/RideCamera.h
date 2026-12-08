// (round 587, V034-PLAN.md 4.6, README section 15 "Ride cameras") RideCameras.ini: where the camera sits when a unit
// is ridden in the 3D view, a section a unit type, read again whenever the file changes (no restart, no rebuild):
//
//   [Default]                     every type's, under its own section's lines
//   Height = auto                 the eye over the ground: auto (from its model), auto+6 / auto-4, or a number
//   Forward = auto                along the way it faces (+ ahead, - behind its middle): auto, auto+N, or a number
//   Side = 0                      across it (+ to its right)
//   Pitch = 0                     degrees, + looking up, - down
//   Model = 0                     the ridden model drawn round the camera (1) or not (0)
//   Behind = 0                    third person: how far behind it (0: by its size)
//   Above = 0                     third person: how far above its eye (0: by how far behind)
//
//   [Fighting Machine 0x2D]       a type's own (the hex number is what counts, the words are for reading)
//   Height = auto+6
//
// auto is worked out from the ridden unit's model as it stands: the front of its topmost part (a tripod's head, a
// tank's turret top), the eye just in front of it. The engine writes a type's section the first time it is ridden,
// with what auto found as a comment, and the riding keys (Ctrl with the arrows, PageUp / PageDown, Home / End) write
// the numbers they set.
#pragma once
#include <map>
#include <string>
#include <string_view>
#include <vector>

namespace wow::ridecam
{
    // a value that is auto (with an amount added to what auto finds) or a number of its own
    struct Value
    {
        bool isAuto = true;
        double amount = 0;
        double Resolve(double found) const { return isAuto ? found + amount : amount; }
        std::string Text() const;
    };

    struct Seat
    {
        Value height, forward;
        double side = 0, pitch = 0, behind = 0, above = 0;
        bool model = false;
    };

    // a section's lines, each named key kept (so a type's section takes only what it names over [Default])
    struct Lines { std::map<std::string, std::string> values; };

    struct File
    {
        Lines defaults;
        std::map<int, Lines> types;
        bool Has(int type) const { return types.count(type) != 0; }
        Seat For(int type) const;
    };

    File Parse(std::string_view text);
    Value ParseValue(std::string_view text, Value fallback);

    // a model's point in the unit's own frame: along its heading, across it (+ right), above the ground under it
    struct Point { double forward = 0, side = 0, up = 0; };
    // auto: the front of the model's topmost part and the eye's height there; false with no points
    bool FromModel(const std::vector<Point>& points, double& forward, double& height);

    // a type's section, as the engine writes it ("found" the auto values, as a comment)
    std::string Section(int type, std::string_view name, const Seat& seat, double foundForward, double foundHeight, bool fromModel);
    std::string Header();
}
