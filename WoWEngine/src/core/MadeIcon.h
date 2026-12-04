// (round 512, V034-PLAN.md 2.20) Icons made where the game's files have none. The owner (round 462): "there are luckily
// some empty icons throughout the games files that have no unit or building on them, so we could render or construct
// any of them possible through an automated layer or system"; "for units that dont exist or have a proper icon ...
// say for example a street lamp, could just render as icon + the street lamp". A type's model, cut out of a battle
// (BattleMap::CutOutScenery), laid over one of the Build List sprite's empty frames (its side's backing alone): the
// picture cropped to what stands, made smaller to fit the backing's middle (never larger), centred, kept in full colour.
#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace wow::icons
{
    // the Build List sprite's (GType 0x78, HU-CNT48 / MA-CNT48) first empty frame in each side's file: 0-133 hold the
    // coloured set's pictures (the last, 131-133, the Human mines), 134-149 the backing alone (ARTWORK.md)
    constexpr int EmptyFrame = 134;
    constexpr int Size = 48;            // the frame's width and height
    constexpr int Inner = 40;           // the picture's largest side within it

    // the box round what's drawn (alpha not 0) in a w x h picture; false when nothing is
    bool Bounds(const std::vector<uint32_t>& px, int w, int h, int& x0, int& y0, int& x1, int& y1);

    // the cut-out (w x h, 0 where nothing stands) over the backing (Size x Size, ARGB): out is the made icon
    std::vector<uint32_t> Compose(const std::vector<uint32_t>& cut, int w, int h, const std::vector<uint32_t>& backing);

    // a made icon's file name, beside the others in the Icons/Made folder: "hu-cnt48_type_0457.png"
    std::string FileName(const std::string& spriteStem, int type);

    // (round 515, V034-PLAN.md 2.18) what each of a Build List sprite's 300 frames is for, so a pack can see what the
    // game draws and leave out what it never does (the original's files left as they are)
    constexpr int Frames = 300, GreyOffset = 0x96;
    enum class FrameUse
    {
        Unused,         // no type points at it
        Picture,        // a type of the file's own side: its Build List picture
        Grey,           // the same, greyed: drawn for an item that can't be ordered
        OtherRender,    // the Human file's Martian types: proper renders, drawn by the editor's and both sides' lists
        Leftover,       // the Martian file's Human types: other colour renders from the game's making, never drawn
                        // (round 472's filter draws their grey frames instead)
        OtherGrey,      // the other side's types greyed: the editor's and both sides' lists draw them
        Backing,        // the first empty frame (134): the made icons' backing (round 512)
        Empty,          // the other empty frames, the backing alone
    };
    struct TypeFrame { int type = 0, faction = 2, frame = 0; };
    // side: the file's, 0 the Humans' (HU-CNT48), 1 the Martians' (MA-CNT48); types with frame 0 (but the first,
    // the rifleman, whose picture it is) have none
    std::vector<FrameUse> FrameUses(const std::vector<TypeFrame>& types, int side);
    const char* FrameUseName(FrameUse u);
}
