#include "core/Ico.h"
#include "core/Bytes.h"
#include "core/Png.h"

#include <cstring>

namespace wow
{
    namespace
    {
        uint32_t U32(std::span<const uint8_t> d, size_t at) { return uint32_t(d[at]) | uint32_t(d[at + 1]) << 8 | uint32_t(d[at + 2]) << 16 | uint32_t(d[at + 3]) << 24; }
        uint16_t U16(std::span<const uint8_t> d, size_t at) { return uint16_t(d[at] | d[at + 1] << 8); }
        void Put32(std::vector<uint8_t>& o, uint32_t v) { for (int b = 0; b < 4; b++) o.push_back(uint8_t(v >> (8 * b))); }
        void Put16(std::vector<uint8_t>& o, uint16_t v) { o.push_back(uint8_t(v)); o.push_back(uint8_t(v >> 8)); }

        IconImage DecodeBmp(std::span<const uint8_t> d)
        {
            if (d.size() < 40) throw FormatError("icon: a bitmap shorter than its header");
            const uint32_t header = U32(d, 0);
            const int w = int(int32_t(U32(d, 4))), hh = int(int32_t(U32(d, 8)));
            const int bpp = U16(d, 14);
            const uint32_t used = U32(d, 32);
            if (w <= 0 || w > 1024 || hh <= 0 || hh > 2048 || header < 40 || header > d.size())
                throw FormatError("icon: a bitmap of an unreadable size");
            const int h = hh / 2;      // the XOR picture and the AND mask, one above the other
            const int colours = bpp <= 8 ? (used ? int(used) : 1 << bpp) : 0;
            const size_t palette = header, pixels = palette + size_t(colours) * 4;
            const size_t stride = ((size_t(w) * size_t(bpp) + 31) / 32) * 4, maskStride = ((size_t(w) + 31) / 32) * 4;
            if (bpp != 1 && bpp != 4 && bpp != 8 && bpp != 24 && bpp != 32) throw FormatError("icon: an unreadable colour depth");
            if (pixels + stride * size_t(h) > d.size()) throw FormatError("icon: a bitmap shorter than its pixels");
            const size_t mask = pixels + stride * size_t(h);
            const bool haveMask = mask + maskStride * size_t(h) <= d.size();
            IconImage img{ w, h, std::vector<uint32_t>(size_t(w) * size_t(h), 0) };
            bool anyAlpha = false;
            for (int y = 0; y < h; y++)
            {
                const size_t row = pixels + stride * size_t(h - 1 - y);    // bottom row first
                for (int x = 0; x < w; x++)
                {
                    uint32_t c = 0;
                    if (bpp == 32) { c = U32(d, row + size_t(x) * 4); if (c >> 24) anyAlpha = true; }
                    else if (bpp == 24) c = 0xFF000000u | uint32_t(d[row + size_t(x) * 3 + 2]) << 16 | uint32_t(d[row + size_t(x) * 3 + 1]) << 8 | d[row + size_t(x) * 3];
                    else
                    {
                        const size_t bit = size_t(x) * size_t(bpp);
                        const int index = (d[row + bit / 8] >> (8 - bpp - int(bit % 8))) & ((1 << bpp) - 1);
                        const size_t p = palette + size_t(index) * 4;
                        if (index < colours && p + 3 < d.size()) c = 0xFF000000u | uint32_t(d[p + 2]) << 16 | uint32_t(d[p + 1]) << 8 | d[p];
                    }
                    img.rgba[size_t(y) * size_t(w) + size_t(x)] = c;
                }
            }
            // the AND mask's set bits are see-through (for a 32-bit one with alpha, the alpha says it already)
            for (int y = 0; y < h; y++)
                for (int x = 0; x < w; x++)
                {
                    uint32_t& c = img.rgba[size_t(y) * size_t(w) + size_t(x)];
                    if (bpp == 32 && anyAlpha) continue;
                    if (bpp == 32) c |= 0xFF000000u;
                    if (haveMask && (d[mask + maskStride * size_t(h - 1 - y) + size_t(x) / 8] >> (7 - x % 8) & 1)) c = 0;
                }
            return img;
        }
    }

    IconImage DecodeIco(std::span<const uint8_t> d)
    {
        if (d.size() < 6 || U16(d, 0) != 0 || U16(d, 2) != 1) throw FormatError("icon: not an .ico");
        const int count = U16(d, 4);
        int best = -1, bestW = -1, bestBpp = -1;
        for (int i = 0; i < count; i++)
        {
            const size_t e = 6 + size_t(i) * 16;
            if (e + 16 > d.size()) break;
            const int w = d[e] ? d[e] : 256, bpp = U16(d, e + 6);
            if (w > bestW || (w == bestW && bpp > bestBpp)) { best = i; bestW = w; bestBpp = bpp; }
        }
        if (best < 0) throw FormatError("icon: no images");
        const size_t e = 6 + size_t(best) * 16;
        const uint32_t size = U32(d, e + 8), offset = U32(d, e + 12);
        if (size_t(offset) + size > d.size() || size < 8) throw FormatError("icon: an image past the file's end");
        const std::span<const uint8_t> image = d.subspan(offset, size);
        if (image[0] == 0x89 && image[1] == 'P' && image[2] == 'N' && image[3] == 'G')
        {
            PngImage p = DecodePng(image);
            return { p.width, p.height, std::move(p.rgba) };
        }
        return DecodeBmp(image);
    }

    std::vector<uint8_t> EncodeIco(const IconImage& img)
    {
        const int w = img.width, h = img.height;
        const size_t maskStride = ((size_t(w) + 31) / 32) * 4;
        std::vector<uint8_t> bmp;
        Put32(bmp, 40); Put32(bmp, uint32_t(w)); Put32(bmp, uint32_t(h * 2)); Put16(bmp, 1); Put16(bmp, 32);
        for (int i = 0; i < 6; i++) Put32(bmp, 0);
        for (int y = h - 1; y >= 0; y--)
            for (int x = 0; x < w; x++) Put32(bmp, img.rgba[size_t(y) * size_t(w) + size_t(x)]);
        for (int y = h - 1; y >= 0; y--)
        {
            std::vector<uint8_t> row(maskStride, 0);
            for (int x = 0; x < w; x++)
                if ((img.rgba[size_t(y) * size_t(w) + size_t(x)] >> 24) == 0) row[size_t(x) / 8] |= uint8_t(0x80 >> (x % 8));
            bmp.insert(bmp.end(), row.begin(), row.end());
        }
        std::vector<uint8_t> out;
        Put16(out, 0); Put16(out, 1); Put16(out, 1);
        out.push_back(uint8_t(w >= 256 ? 0 : w)); out.push_back(uint8_t(h >= 256 ? 0 : h)); out.push_back(0); out.push_back(0);
        Put16(out, 1); Put16(out, 32); Put32(out, uint32_t(bmp.size())); Put32(out, 22);
        out.insert(out.end(), bmp.begin(), bmp.end());
        return out;
    }
}
