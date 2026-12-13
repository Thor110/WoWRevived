// Drawing into the frame buffer: sprites and text through their shade tables, at a brightness level.
#pragma once
#include "frontend/Resources.h"

#include <cstdint>
#include <string>
#include <string_view>

namespace wow
{
    struct Rect
    {
        int x = 0, y = 0, w = 0, h = 0;
        bool Contains(int px, int py) const { return px >= x && py >= y && px < x + w && py < y + h; }
    };

    // Text alignment flags, as in the game's text objects (0x40FBF0)
    enum TextFlags : int
    {
        TextCentreX = 2,
        TextCentreY = 4,
        TextRight = 8,
    };

    // The game's word wrap (0x4161E0): text broken into lines no wider than width at spaces, keeping its own breaks
    std::string WrapText(const Font& font, std::string_view text, int width);
    // (round 592) a line cut to the width with "..." at its end (as it was if it fits)
    std::string FitLine(const Font& font, std::string text, int width);

    class Canvas
    {
    public:
        Canvas(uint32_t* pixels, int width, int height, Resources& resources)
            : pixels(pixels), width(width), height(height), res(resources) {}

        // The frame buffer changed (a new view size)
        void Rebind(uint32_t* p, int w, int h) { pixels = p; width = w; height = h; }
        // Where 0, 0 is drawn: the 640 x 480 screens are centred in a larger view, their backgrounds are not
        void SetOrigin(int x, int y) { originX = x; originY = y; }
        int OriginX() const { return originX; }
        int OriginY() const { return originY; }
        int Width() const { return width; }
        // The frame buffer, for screens that draw their own way (the war map's per-pixel shade levels).
        uint32_t* Pixels() const { return pixels; }
        int Height() const { return height; }

        void Clear(uint32_t colour);
        // How a sprite is combined with what's already on screen. The game's blitter (0x451235) has these two for
        // sprites: Translucent is its mode 3 in 16-bit (each channel halved and added, a 50% blend); in 8-bit it
        // used a blend table instead, which is the checkered look of the menu panels.
        enum class Blend { Opaque, Translucent };

        // Draws a frame of a graphics entry with its top-left corner at x, y (less the entry's hotspot).
        void DrawSprite(int gtype, int frame, int x, int y, int level = 0, Blend blend = Blend::Opaque);
        void DrawImage(const IndexedImage& image, const uint32_t* colours, int x, int y, Blend blend = Blend::Opaque);
        // Draws only rows [firstRow, firstRow + rows) of a frame, its first row drawn at y (a sprite whose source
        // rect was cropped, 0x40EDF0: the war map's resource bars)
        void DrawSpriteRows(int gtype, int frame, int x, int y, int firstRow, int rows, int level = 0, Blend blend = Blend::Opaque);
        void DrawColour(const Resources::ColourImage& c, int x, int y, int firstRow, int rows, Blend blend);
        // MODERN: a sprite made wider: its left and right halves at the ends, the columns about its middle repeated
        // between them (a row's see-through backing stretched to a wider row, its ends and seams kept)
        void DrawSpriteWidened(int gtype, int frame, int x, int y, int toWidth, Blend blend = Blend::Opaque);
        // MODERN (update 273): the same up and down: its top and bottom halves at the ends, its middle row repeated
        // between them (a row's backing made the height of a block of text)
        void DrawSpriteTaller(int gtype, int frame, int x, int y, int toHeight, Blend blend = Blend::Opaque);
        // (round 573) the sprite's middle section only (its rows between a quarter and three quarters down) repeated
        // to the height: a regular back with no top or bottom edge, so it joins the rows above and below it
        void DrawSpriteMiddle(int gtype, int frame, int x, int y, int toHeight, Blend blend = Blend::Opaque);
        // A triangle filled from an 8-bit texture (texW x texH, index 0 left clear), its corners at x/y on screen
        // and u/v in the texture, mapped straight across (affine), as the arrows' textured polygons
        // (0x410090 quads, 0x410190 triangles)
        struct TexVertex { float x, y, u, v; };
        void DrawTexturedTriangle(const uint8_t* texture, int texW, int texH, const uint32_t* colours,
                                  const TexVertex& a, const TexVertex& b, const TexVertex& c, Blend blend = Blend::Opaque);
        // Draws Latin-1 text in a font from the graphics table, one line per '\n', aligned inside box. Lines are
        // the font's height plus lineSpacing apart: 2 for menu text objects (0x40F6D0), the [Tweak] setting
        // "Text Line Spacing" (default 4) for free-standing ones (0x40F620).
        void DrawString(int fontGType, std::string_view text, const Rect& box, int flags, int level = 0, int lineSpacing = 2);
        // Breaks text into lines no wider than width at spaces, keeping the line breaks it already has
        // (the game's word wrap, 0x4161E0).
        std::string Wrap(int fontGType, std::string_view text, int width) const;

    private:
        uint32_t* pixels;
        int width, height;
        int originX = 0, originY = 0;
        Resources& res;
    };
}
