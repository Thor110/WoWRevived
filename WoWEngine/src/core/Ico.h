// (round 414, the owner: "the icons can be picked for players just like the colours ... plus the ability to pixel edit
// custom ones ... with the base icons as the preset templates") Windows .ico files read and written by the engine:
// the player icons (the Icons folder: WoW Engine's, WoWViewer's red one, the original's third when it's taken from
// the disc), each a template to pick or to edit pixel by pixel.
#pragma once
#include <cstdint>
#include <span>
#include <vector>

namespace wow
{
    struct IconImage
    {
        int width = 0, height = 0;
        std::vector<uint32_t> rgba;     // each pixel 0xAARRGGBB, top row first
    };

    // The largest image of an .ico (by width, then colour depth): a BMP of 1, 4, 8, 24 or 32 bits a pixel with its
    // AND mask (32-bit ones by their alpha), or a PNG. Throws FormatError for data that isn't an icon it can read.
    IconImage DecodeIco(std::span<const uint8_t> data);
    // An .ico holding one 32-bit image (BMP, its alpha and an AND mask from it), as a pixel-edited icon is saved
    std::vector<uint8_t> EncodeIco(const IconImage& image);
}
