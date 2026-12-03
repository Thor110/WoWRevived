// Writes 24-bit BMP files (screenshots, wowdump sprite output).
#pragma once
#include <cstdint>
#include <filesystem>

namespace wow
{
    // pixels are XRGB8888, top row first. Throws std::runtime_error if the file can't be written.
    void WriteBmp(const std::filesystem::path& path, const uint32_t* pixels, int width, int height);
    // (update 298) the same as an RGB PNG, its data stored uncompressed (for tools that don't read BMPs)
    void WritePng(const std::filesystem::path& path, const uint32_t* pixels, int width, int height);
    // (round 365) an 8-bit paletted PNG: the indices kept, the 256 colours (0xRRGGBB) its palette; zeroClear: index 0
    // magenta and see-through, as the game's sprites and textures have it
    void WriteIndexedPng(const std::filesystem::path& path, const uint8_t* indices, int width, int height, const uint32_t* colours,
                         bool zeroClear = true, bool compressed = false);    // (round 451) compressed: runs deflated
}
