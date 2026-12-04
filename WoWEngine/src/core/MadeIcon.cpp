#include "core/MadeIcon.h"

#include <algorithm>
#include <cmath>
#include <cctype>
#include <cstdio>

namespace wow::icons
{
    bool Bounds(const std::vector<uint32_t>& px, int w, int h, int& x0, int& y0, int& x1, int& y1)
    {
        x0 = w; y0 = h; x1 = -1; y1 = -1;
        for (int y = 0; y < h; y++)
            for (int x = 0; x < w; x++)
                if (px[size_t(y) * size_t(w) + size_t(x)] >> 24)
                {
                    x0 = std::min(x0, x); x1 = std::max(x1, x);
                    y0 = std::min(y0, y); y1 = std::max(y1, y);
                }
        return x1 >= 0;
    }

    std::vector<uint32_t> Compose(const std::vector<uint32_t>& cut, int w, int h, const std::vector<uint32_t>& backing)
    {
        std::vector<uint32_t> out = backing;
        out.resize(size_t(Size) * Size, 0xFF000000u);
        int x0, y0, x1, y1;
        if (int(cut.size()) < w * h || !Bounds(cut, w, h, x0, y0, x1, y1)) return out;
        const int bw = x1 - x0 + 1, bh = y1 - y0 + 1;
        const double scale = std::min(1.0, double(Inner) / double(std::max(bw, bh)));
        const int ow = std::max(1, int(std::lround(bw * scale))), oh = std::max(1, int(std::lround(bh * scale)));
        const int left = (Size - ow) / 2, top = (Size - oh) / 2;
        // each made pixel the average of the source pixels it covers (the drawn ones' colour, its cover their share)
        for (int y = 0; y < oh; y++)
            for (int x = 0; x < ow; x++)
            {
                const int sx0 = x0 + int(x / scale), sx1 = std::max(sx0 + 1, x0 + int((x + 1) / scale));
                const int sy0 = y0 + int(y / scale), sy1 = std::max(sy0 + 1, y0 + int((y + 1) / scale));
                double r = 0, g = 0, b = 0;
                int drawn = 0, all = 0;
                for (int sy = sy0; sy < std::min(sy1, y1 + 1); sy++)
                    for (int sx = sx0; sx < std::min(sx1, x1 + 1); sx++)
                    {
                        all++;
                        const uint32_t p = cut[size_t(sy) * size_t(w) + size_t(sx)];
                        if (!(p >> 24)) continue;
                        r += (p >> 16) & 0xFF; g += (p >> 8) & 0xFF; b += p & 0xFF;
                        drawn++;
                    }
                if (!drawn || drawn * 2 < all) continue;        // (mostly empty: the backing shows)
                const uint32_t c = 0xFF000000u | (uint32_t(r / drawn) << 16) | (uint32_t(g / drawn) << 8) | uint32_t(b / drawn);
                out[size_t(top + y) * Size + size_t(left + x)] = c;
            }
        return out;
    }

    std::vector<FrameUse> FrameUses(const std::vector<TypeFrame>& types, int side)
    {
        std::vector<FrameUse> use(Frames, FrameUse::Unused);
        for (int f = EmptyFrame; f < GreyOffset; f++) use[size_t(f)] = f == EmptyFrame ? FrameUse::Backing : FrameUse::Empty;
        for (int f = EmptyFrame + GreyOffset; f < Frames; f++) use[size_t(f)] = FrameUse::Empty;
        for (const TypeFrame& t : types)
        {
            if (t.faction > 1 || t.frame < 0 || t.frame >= GreyOffset || (t.frame == 0 && t.type != 1)) continue;
            const bool own = t.faction == side;
            FrameUse& picture = use[size_t(t.frame)];
            FrameUse& grey = use[size_t(t.frame + GreyOffset)];
            if (own) { picture = FrameUse::Picture; grey = FrameUse::Grey; continue; }
            if (picture != FrameUse::Picture) picture = side == 1 ? FrameUse::Leftover : FrameUse::OtherRender;
            if (grey != FrameUse::Grey) grey = FrameUse::OtherGrey;
        }
        return use;
    }

    const char* FrameUseName(FrameUse u)
    {
        switch (u)
        {
        case FrameUse::Picture: return "picture";
        case FrameUse::Grey: return "grey";
        case FrameUse::OtherRender: return "other side's render";
        case FrameUse::Leftover: return "leftover";
        case FrameUse::OtherGrey: return "other side's grey";
        case FrameUse::Backing: return "backing";
        case FrameUse::Empty: return "empty";
        default: return "unused";
        }
    }

    std::string FileName(const std::string& spriteStem, int type)
    {
        std::string stem = spriteStem;
        for (char& c : stem) c = char(std::tolower(static_cast<unsigned char>(c)));
        char tail[32];
        std::snprintf(tail, sizeof tail, "_type_%04d.png", type);
        return stem + tail;
    }
}
