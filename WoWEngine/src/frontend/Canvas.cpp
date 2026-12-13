#include "frontend/Canvas.h"

#include <SDL3/SDL_log.h>
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <set>
#include <string>
#include <vector>

namespace wow
{
    void Canvas::Clear(uint32_t colour) { std::fill(pixels, pixels + size_t(width) * height, colour); }

    void Canvas::DrawTexturedTriangle(const uint8_t* texture, int texW, int texH, const uint32_t* colours,
                                      const TexVertex& a, const TexVertex& b, const TexVertex& c, Blend blend)
    {
        float area = (b.x - a.x) * (c.y - a.y) - (c.x - a.x) * (b.y - a.y);
        if (std::abs(area) < 0.5f) return;
        int minX = std::max(0, int(std::floor(std::min({ a.x, b.x, c.x }))));
        int maxX = std::min(width - 1, int(std::ceil(std::max({ a.x, b.x, c.x }))));
        int minY = std::max(0, int(std::floor(std::min({ a.y, b.y, c.y }))));
        int maxY = std::min(height - 1, int(std::ceil(std::max({ a.y, b.y, c.y }))));
        for (int y = minY; y <= maxY; y++)
            for (int x = minX; x <= maxX; x++)
            {
                float px = float(x) + 0.5f, py = float(y) + 0.5f;
                float w0 = ((b.x - px) * (c.y - py) - (c.x - px) * (b.y - py)) / area;
                float w1 = ((c.x - px) * (a.y - py) - (a.x - px) * (c.y - py)) / area;
                float w2 = 1.0f - w0 - w1;
                if (w0 < 0 || w1 < 0 || w2 < 0) continue;
                int u = int(w0 * a.u + w1 * b.u + w2 * c.u), v = int(w0 * a.v + w1 * b.v + w2 * c.v);
                u = ((u % texW) + texW) % texW;
                v = ((v % texH) + texH) % texH;
                uint8_t index = texture[size_t(v) * size_t(texW) + size_t(u)];
                if (!index) continue;
                uint32_t& p = pixels[size_t(y) * size_t(width) + size_t(x)];
                p = blend == Blend::Opaque ? colours[index] : ((colours[index] >> 1) & 0x7F7F7F) + ((p >> 1) & 0x7F7F7F);
            }
    }

    void Canvas::DrawImage(const IndexedImage& image, const uint32_t* colours, int x, int y, Blend blend)
    {
        x += originX;
        y += originY;
        int x0 = std::max(0, -x), y0 = std::max(0, -y);
        int x1 = std::min(image.width, width - x), y1 = std::min(image.height, height - y);
        for (int iy = y0; iy < y1; iy++)
        {
            const uint8_t* src = image.pixels.data() + size_t(iy) * image.width;
            uint32_t* dst = pixels + size_t(y + iy) * width + x;
            if (blend == Blend::Opaque)
            {
                for (int ix = x0; ix < x1; ix++)
                    if (src[ix]) dst[ix] = colours[src[ix]];
            }
            else
            {
                for (int ix = x0; ix < x1; ix++)
                    if (src[ix]) dst[ix] = ((colours[src[ix]] >> 1) & 0x7F7F7F) + ((dst[ix] >> 1) & 0x7F7F7F);
            }
        }
    }

    void Canvas::DrawSprite(int gtype, int frame, int x, int y, int level, Blend blend)
    {
        const IndexedImage* image = res.GetFrame(gtype, frame);
        const ShadeTable* shade = res.ShadeFor(gtype);
        const GType* g = res.FindGType(gtype);
        if (!image || !shade || !g) return;
        // MODERN (docs/OVERRIDE.md): a PNG override at the table's plain level drawn in its own colours
        if (level == 0)
            if (const Resources::ColourImage* c = res.GetColourFrame(gtype, frame)) { DrawColour(*c, x - g->hotX, y - g->hotY, 0, c->height, blend); return; }
        DrawImage(*image, shade->Level(level), x - g->hotX, y - g->hotY, blend);
    }

    // a full-colour picture (rows firstRow on, rows of them): alpha 0 left out, 255 put down, between mixed;
    // Translucent half and half, as the indexed drawing's
    void Canvas::DrawColour(const Resources::ColourImage& c, int x, int y, int firstRow, int rows, Blend blend)
    {
        x += originX;
        y += originY;
        for (int r = 0; r < rows; r++)
        {
            const int sy = y + r, row = firstRow + r;
            if (sy < 0 || sy >= height || row < 0 || row >= c.height) continue;
            const uint32_t* src = c.rgba.data() + size_t(row) * size_t(c.width);
            uint32_t* dst = pixels + size_t(sy) * size_t(width);
            for (int ix = std::max(0, -x); ix < c.width && x + ix < width; ix++)
            {
                const uint32_t s = src[ix], a = s >> 24;
                if (a == 0) continue;
                uint32_t& d = dst[x + ix];
                uint32_t out = s & 0xFFFFFFu;
                if (a < 255)
                {
                    auto mix = [&](int sh) { return (((s >> sh) & 0xFF) * a + ((d >> sh) & 0xFF) * (255 - a)) / 255 << sh; };
                    out = mix(16) | mix(8) | mix(0);
                }
                d = blend == Blend::Opaque ? out : ((out >> 1) & 0x7F7F7F) + ((d >> 1) & 0x7F7F7F);
            }
        }
    }

    // The sprite as it is but wider: a run of its columns is put in twice, and the run is one where that leaves no
    // seam (the columns after it are the same as the run's own, so the picture carries on as if it had always
    // been that wide). The nearest such run to the middle is taken; a slider's knob, a button's ends and any
    // dithering are left as they are.
    void Canvas::DrawSpriteWidened(int gtype, int frame, int x, int y, int toWidth, Blend blend)
    {
        const IndexedImage* image = res.GetFrame(gtype, frame);
        const ShadeTable* shade = res.ShadeFor(gtype);
        const GType* g = res.FindGType(gtype);
        if (!image || !shade || !g || image->width < 4) return;
        if (toWidth <= image->width) { DrawImage(*image, shade->Level(0), x - g->hotX, y - g->hotY, blend); return; }
        const int w = image->width, h = image->height, extra = toWidth - w;
        // the run [at - extra, at) repeats cleanly when every column of it is the same as the one `extra` further on
        auto clean = [&](int at) {
            if (at - extra < 0 || at + extra > w) return false;
            for (int r = 0; r < h; r++)
            {
                const uint8_t* row = image->pixels.data() + size_t(r) * size_t(w);
                for (int c = at - extra; c < at; c++) if (row[c] != row[c + extra]) return false;
            }
            return true;
        };
        int at = w / 2;
        bool found = false;
        for (int d = 0; d < w && !found; d++)
        {
            if (clean(w / 2 + d)) { at = w / 2 + d; found = true; }
            else if (clean(w / 2 - d)) { at = w / 2 - d; found = true; }
        }
        at = std::clamp(at, std::min(extra, w), w);
        // (round 592) widened by more than a clean run holds (over half again its width, Menu::FitWidth): its middle
        // column drawn out across the extra, so its ends (a check box's box) stay where they are and aren't repeated
        if (!found) at = w / 2;
        IndexedImage wide;
        wide.width = toWidth;
        wide.height = h;
        wide.pixels.resize(size_t(toWidth) * size_t(h));
        for (int r = 0; r < h; r++)
        {
            const uint8_t* src = image->pixels.data() + size_t(r) * size_t(w);
            uint8_t* dst = wide.pixels.data() + size_t(r) * size_t(toWidth);
            for (int c = 0; c < at; c++) dst[c] = src[c];
            for (int c = 0; c < extra; c++) dst[at + c] = found ? src[std::max(0, at - extra) + c % std::max(1, std::min(extra, at))] : src[at];
            for (int c = at; c < w; c++) dst[extra + c] = src[c];
        }
        DrawImage(wide, shade->Level(0), x - g->hotX, y - g->hotY, blend);
    }

    void Canvas::DrawSpriteTaller(int gtype, int frame, int x, int y, int toHeight, Blend blend)
    {
        const IndexedImage* image = res.GetFrame(gtype, frame);
        const ShadeTable* shade = res.ShadeFor(gtype);
        const GType* g = res.FindGType(gtype);
        if (!image || !shade || !g || image->height < 2) return;
        if (toHeight <= image->height) { DrawImage(*image, shade->Level(0), x - g->hotX, y - g->hotY, blend); return; }
        const int w = image->width, h = image->height, middle = h / 2;
        IndexedImage tall;
        tall.width = w;
        tall.height = toHeight;
        tall.pixels.resize(size_t(w) * size_t(toHeight));
        for (int r = 0; r < toHeight; r++)
        {
            const int from = r < middle ? r : r >= toHeight - (h - middle) ? r - (toHeight - h) : middle;
            std::copy_n(image->pixels.data() + size_t(from) * size_t(w), size_t(w), tall.pixels.data() + size_t(r) * size_t(w));
        }
        DrawImage(tall, shade->Level(0), x - g->hotX, y - g->hotY, blend);
    }

    void Canvas::DrawSpriteMiddle(int gtype, int frame, int x, int y, int toHeight, Blend blend)
    {
        const IndexedImage* image = res.GetFrame(gtype, frame);
        const ShadeTable* shade = res.ShadeFor(gtype);
        const GType* g = res.FindGType(gtype);
        if (!image || !shade || !g || image->height < 4 || toHeight <= 0) return;
        const int w = image->width, first = image->height / 4, band = std::max(1, image->height / 2);
        IndexedImage tall;
        tall.width = w;
        tall.height = toHeight;
        tall.pixels.resize(size_t(w) * size_t(toHeight));
        for (int r = 0; r < toHeight; r++)
            std::copy_n(image->pixels.data() + size_t(first + r % band) * size_t(w), size_t(w), tall.pixels.data() + size_t(r) * size_t(w));
        DrawImage(tall, shade->Level(0), x - g->hotX, y - g->hotY, blend);
    }

    void Canvas::DrawSpriteRows(int gtype, int frame, int x, int y, int firstRow, int rows, int level, Blend blend)
    {
        const IndexedImage* image = res.GetFrame(gtype, frame);
        const ShadeTable* shade = res.ShadeFor(gtype);
        const GType* g = res.FindGType(gtype);
        if (!image || !shade || !g || rows <= 0) return;
        x += originX;
        y += originY;
        firstRow = std::clamp(firstRow, 0, image->height);
        rows = std::min(rows, image->height - firstRow);
        x -= g->hotX;
        if (level == 0)
            if (const Resources::ColourImage* c = res.GetColourFrame(gtype, frame))
            {
                DrawColour(*c, x - originX, y - originY, firstRow, rows, blend);
                return;
            }
        const uint32_t* colours = shade->Level(level);
        for (int r = 0; r < rows; r++)
        {
            const int sy = y + r;
            if (sy < 0 || sy >= height) continue;
            const uint8_t* src = image->pixels.data() + size_t(firstRow + r) * image->width;
            uint32_t* dst = pixels + size_t(sy) * width;
            for (int ix = std::max(0, -x); ix < image->width && x + ix < width; ix++)
                if (src[ix])
                    dst[x + ix] = blend == Blend::Opaque ? colours[src[ix]]
                                                         : ((colours[src[ix]] >> 1) & 0x7F7F7F) + ((dst[x + ix] >> 1) & 0x7F7F7F);
        }
    }

    void Canvas::DrawString(int fontGType, std::string_view text, const Rect& at, int flags, int level, int lineSpacing)
    {
        const Rect box{ at.x + originX, at.y + originY, at.w, at.h };
        const Font* font = res.GetFont(fontGType);
        const ShadeTable* shade = res.ShadeFor(fontGType);
        if (!font || !shade) return;
        const uint32_t* colours = shade->Level(level);

        std::vector<std::string_view> lines;
        size_t start = 0;
        while (lines.size() < 16) // the game's text objects hold up to 16 lines
        {
            size_t end = text.find('\n', start);
            lines.push_back(text.substr(start, end == std::string_view::npos ? std::string_view::npos : end - start));
            if (end == std::string_view::npos) break;
            start = end + 1;
        }

        int lineHeight = font->Height() + lineSpacing;
        int totalHeight = font->Height() * int(lines.size()) + lineSpacing * (int(lines.size()) - 1); // as 0x40F770
        int y = box.y;
        if (flags & TextCentreY) y += (box.h - totalHeight) / 2;

        // centred on a point (a box with no width), the text's own box is the widest line's, from -(widest / 2)
        // (0x40FBF0), and each line is centred in that (0x40F770)
        int widest = 0;
        for (std::string_view line : lines) widest = std::max(widest, font->Measure(line));
        for (std::string_view line : lines)
        {
            int lineWidth = font->Measure(line);
            int x = box.x;
            if (flags & TextRight) x = box.x + box.w - lineWidth;
            else if ((flags & TextCentreX) && box.w == 0) x += -(widest >> 1) + (widest - lineWidth) / 2;
            else if (flags & TextCentreX) x += (box.w - lineWidth) / 2;
            // (round 592, V034-PLAN.md 7.4, a developer's) WOWENGINE_MENU_CHECK set: a line drawn off the screen said in
            // the log, once each
            static const bool check = std::getenv("WOWENGINE_MENU_CHECK") != nullptr;
            if (check && !line.empty() && (x < 0 || x + lineWidth > width || y < 0 || y + font->Height() > height))
            {
                static std::set<std::string> said;
                if (said.insert(std::string(line)).second)
                    SDL_Log("Menu check: \"%.*s\" off the screen at %d,%d (%d wide, the screen %dx%d)", int(line.size()), line.data(), x, y, lineWidth, width, height);
            }

            for (char c : line)
            {
                const Font::Glyph* glyph = font->Find(uint8_t(c));
                if (!glyph) continue;
                for (int gy = 0; gy < font->Height(); gy++)
                {
                    int py = y + gy;
                    if (py < 0 || py >= height) continue;
                    for (int gx = 0; gx < glyph->width; gx++)
                    {
                        int px = x + gx, ax = glyph->atlasX + gx;
                        if (px < 0 || px >= width || ax >= font->AtlasWidth()) continue;
                        uint8_t index = font->AtlasPixel(ax, gy);
                        if (index) pixels[size_t(py) * width + px] = colours[index];
                    }
                }
                x += glyph->width + font->Spacing();
            }
            y += lineHeight;
        }
    }

    // 0x416250: each character's width (0x40FB60: its glyph's plus the spacing, 0 below 0x20) is added as it goes;
    // a word starts at a character over ' ' after one that isn't. At a character over ' ' with the sum at the width or
    // more, or after a '\n', the line ends: the text from the line's start to just before the word, less the spaces
    // (and line breaks) before it, then a '\n'; the next line starts at the word, and the sum goes back to 0 as the
    // scan goes on from there. Runs of spaces inside a line are kept.
    std::string FitLine(const Font& font, std::string text, int width)
    {
        if (font.Measure(text) <= width) return text;
        while (!text.empty() && font.Measure(text + "...") > width) text.pop_back();
        while (!text.empty() && text.back() == ' ') text.pop_back();
        return text + "...";
    }

    std::string WrapText(const Font& font, std::string_view text, int width)
    {
        auto charWidth = [&](unsigned char c) { return c <= 0x1F ? 0 : font.Measure(std::string_view(reinterpret_cast<const char*>(&c), 1)); };
        std::string out;
        size_t p = 0, lineStart = 0, wordStart = 0;
        unsigned char prev = ' ';
        int sum = 0;
        for (;;)
        {
            const unsigned char c = p < text.size() ? static_cast<unsigned char>(text[p]) : 0;
            sum += charWidth(c);
            if (c > ' ' && prev <= ' ') wordStart = p;
            p++;
            if (c == 0)
            {
                if (lineStart < text.size()) out.append(text.substr(lineStart));
                break;
            }
            // (a word as wide as the line on its own would start the line again for ever, in the game too: the engine
            // lets it run over instead)
            if (((c > ' ' && sum >= width) || prev == '\n') && wordStart > lineStart)
            {
                // back over the spaces before the word (0x4162EB-0x416301)
                size_t end = wordStart;     // one past the line's last character
                while (end > lineStart && static_cast<unsigned char>(text[end - 1]) <= ' ') end--;
                if (end > lineStart) out.append(text.substr(lineStart, end - lineStart));
                out += '\n';
                lineStart = wordStart;
                p = wordStart;
                sum = 0;
            }
            prev = c;
        }
        return out;
    }

    std::string Canvas::Wrap(int fontGType, std::string_view text, int width) const
    {
        const Font* font = res.GetFont(fontGType);
        if (!font) return std::string(text);
        return WrapText(*font, text, width);
    }
}
