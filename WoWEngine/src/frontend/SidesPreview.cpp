// (round 361, the owner: "the minimap could be shown with the 30 army colours ... I don't know how it would look
// yet"; PLAN I36, I42, I45, I47) A preview of the war map with more than two sides: every sector shaded in its own
// side's colour, drawn from the game's own war map and mini-map through their sector maps (0x7E, 0x82: each pixel
// its sector, 1-30, 0 the borders and the sea), the way the war map shades its sectors. Nothing in the game reads
// it: `WoWEngine <game folder> --sides-preview <folder>` writes the pictures and stops.
//
// The looks, each a war map (half size) and a mini-map (three times its size):
//   30-sides       thirty colours, spread round the wheel by the golden angle so neighbours differ
//   2-players-28   two players (the Grampians and London, the homes) in full colour, 28 bots in softer ones
//   original       the two sides as now: the north the Martians' red, the south the Humans' green
//   alike          every side one colour (the owner's "all 30 alike"), the borders telling them apart
//   dark           a grey look: each side a step of grey
#include "frontend/SidesPreview.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <string>
#include <vector>

#include <SDL3/SDL_log.h>

#include "core/Bmp.h"
#include "frontend/Resources.h"
#include "warmap/WarMapData.h"

namespace wow
{
    namespace
    {
        uint32_t Hsv(double h, double s, double v)
        {
            h = std::fmod(h, 360.0) / 60.0;
            const int i = int(h);
            const double f = h - i, p = v * (1 - s), q = v * (1 - s * f), t = v * (1 - s * (1 - f));
            double r = v, g = t, b = p;
            switch (i)
            {
            case 1: r = q; g = v; b = p; break;
            case 2: r = p; g = v; b = t; break;
            case 3: r = p; g = q; b = v; break;
            case 4: r = t; g = p; b = v; break;
            case 5: r = v; g = p; b = q; break;
            default: break;
            }
            auto c = [](double x) { return uint32_t(std::clamp(x, 0.0, 1.0) * 255.0 + 0.5); };
            return (c(r) << 16) | (c(g) << 8) | c(b);
        }

        // the picture's own colour, tinted toward the side's: its brightness kept, its hue the side's
        uint32_t Tint(uint32_t base, uint32_t side, double strength)
        {
            const double r = (base >> 16) & 255, g = (base >> 8) & 255, b = base & 255;
            const double lum = (0.299 * r + 0.587 * g + 0.114 * b) / 255.0;
            const double sr = (side >> 16) & 255, sg = (side >> 8) & 255, sb = side & 255;
            const double k = 0.45 + 0.9 * lum;      // (the land's light and shade kept under the colour)
            auto mix = [&](double a, double s) { return std::clamp(a * (1 - strength) + s * k * strength, 0.0, 255.0); };
            return (uint32_t(mix(r, sr)) << 16) | (uint32_t(mix(g, sg)) << 8) | uint32_t(mix(b, sb));
        }

        struct Look { const char* name; std::array<uint32_t, warmap::SectorCount + 1> colour; double strength; };

        std::vector<Look> Looks()
        {
            std::vector<Look> looks;
            Look thirty{ "30-sides", {}, 0.62 };
            for (int s = 1; s <= warmap::SectorCount; s++)
                thirty.colour[size_t(s)] = Hsv(double(s - 1) * 137.508, s % 2 ? 0.85 : 0.6, s % 3 == 0 ? 0.75 : 0.95);
            looks.push_back(thirty);
            Look bots{ "2-players-28-bots", {}, 0.62 };
            for (int s = 1; s <= warmap::SectorCount; s++)
                bots.colour[size_t(s)] = Hsv(double(s - 1) * 137.508, 0.35, 0.8);
            bots.colour[3] = 0xD01818;      // the Grampians: a player, the Martians' red
            bots.colour[30] = 0x18B018;     // London: a player, the Humans' green
            looks.push_back(bots);
            Look original{ "original", {}, 0.5 };
            for (int s = 1; s <= warmap::SectorCount; s++) original.colour[size_t(s)] = s <= 14 ? 0xC01818 : 0x18A018;
            looks.push_back(original);
            Look alike{ "alike", {}, 0.5 };
            for (int s = 1; s <= warmap::SectorCount; s++) alike.colour[size_t(s)] = 0x3060C0;
            looks.push_back(alike);
            Look dark{ "dark", {}, 0.75 };
            for (int s = 1; s <= warmap::SectorCount; s++)
            {
                const uint32_t v = uint32_t(60 + (s * 47) % 120);
                dark.colour[size_t(s)] = (v << 16) | (v << 8) | v;
            }
            looks.push_back(dark);
            return looks;
        }

        // the picture through its sector map, each sector tinted; scaled by `num` / `den` (nearest)
        bool Render(Resources& res, int pictureGType, int sectorGType, const Look& look, int num, int den, std::vector<uint32_t>& out, int& w, int& h)
        {
            const IndexedImage* pic = res.GetFrame(pictureGType);
            const IndexedImage* sec = res.GetFrame(sectorGType);
            const ShadeTable* shade = res.ShadeFor(pictureGType);
            if (!shade) shade = res.ShadeFor(warmap::MapGType);
            if (!pic || !sec || !shade || sec->width != pic->width || sec->height != pic->height) return false;
            const uint32_t* level = shade->Level(warmap::NormalLevel);
            w = pic->width * num / den;
            h = pic->height * num / den;
            out.assign(size_t(w) * size_t(h), 0);
            for (int y = 0; y < h; y++)
                for (int x = 0; x < w; x++)
                {
                    const size_t i = size_t(y * den / num) * size_t(pic->width) + size_t(x * den / num);
                    const uint32_t base = level[pic->pixels[i]] & 0xFFFFFF;
                    const int s = sec->pixels[i];
                    out[size_t(y) * size_t(w) + size_t(x)] = s >= 1 && s <= warmap::SectorCount ? Tint(base, look.colour[size_t(s)], look.strength) : base;
                }
            return true;
        }
    }

    int WriteSidesPreview(Resources& res, const std::filesystem::path& folder)
    {
        std::error_code ec;
        std::filesystem::create_directories(folder, ec);
        res.LoadShadeGroup(warmap::PaletteGroup);
        int written = 0;
        for (const Look& look : Looks())
        {
            std::vector<uint32_t> px;
            int w = 0, h = 0;
            if (Render(res, warmap::MapGType, warmap::SectorMapGType, look, 1, 2, px, w, h))
            {
                WritePng(folder / (std::string("warmap-") + look.name + ".png"), px.data(), w, h);
                written++;
            }
            if (Render(res, warmap::MiniMapGType, warmap::MiniMapHighlightGType, look, 3, 1, px, w, h))
            {
                WritePng(folder / (std::string("minimap-") + look.name + ".png"), px.data(), w, h);
                written++;
            }
        }
        SDL_Log("Sides preview: %d pictures in %s", written, folder.string().c_str());
        return written;
    }
}
