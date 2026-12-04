// (round 529, V034-PLAN.md 3.2b) the Human war map's grid, measured from HWM: see Graticule.h
#include "warmap/Graticule.h"

#include <algorithm>
#include <cmath>

namespace wow::warmap
{
    namespace
    {
        constexpr double Radian = 3.14159265358979323846 / 180.0;

        // a number in [-1, 1) from a line's index and the seed
        double Hash(uint32_t seed, int line, uint32_t salt)
        {
            uint32_t h = seed * 0x9E3779B1u ^ uint32_t(line) * 0x85EBCA77u ^ salt * 0xC2B2AE3Du;
            h ^= h >> 15; h *= 0x2C1B3C6Du; h ^= h >> 12; h *= 0x297A2D39u; h ^= h >> 15;
            return double(h) / 2147483648.0 - 1.0;
        }
    }

    Projection OriginalProjection() { return Projection{}; }

    Projection ProjectionFor(int w, int h)
    {
        Projection p;
        p.cx = p.cx * double(w) / double(OriginalWidth);
        p.cy = double(h) - (double(OriginalHeight) - p.cy);
        return p;
    }

    Projection ProjectionAt(int w, int h, double lon, double lat, double scale)
    {
        Projection p;
        p.ppd *= scale;
        p.cx = w / 2.0;
        p.cy = h / 2.0;
        p.lon0 = lon;
        p.lat0 = lat;
        p.shear = 0;
        p.turn = 0;
        return p;
    }

    void ToMap(const Projection& p, double lon, double lat, double& x, double& y)
    {
        const double X = p.ppd * (lon - p.lon0) * std::cos(lat * Radian), Y = p.ppd * (p.lat0 - lat);
        const double c = std::cos(p.turn), s = std::sin(p.turn);
        const double xr = X * c - Y * s, yr = X * s + Y * c;
        x = p.cx + xr;
        y = p.cy + yr + p.shear * xr;
    }

    void ToEarth(const Projection& p, double x, double y, double& lon, double& lat)
    {
        // exact: the shear undone (it goes by the turned x, which is x - cx), then the turn
        const double xr = x - p.cx, yr = y - p.cy - p.shear * xr;
        const double c = std::cos(p.turn), s = std::sin(p.turn);
        const double X = xr * c + yr * s, Y = -xr * s + yr * c;
        lat = p.lat0 - Y / p.ppd;
        lon = p.lon0 + X / (p.ppd * std::max(0.01, std::cos(lat * Radian)));
    }

    double GridWeight(const Projection& p, const GridLook& look, double x, double y)
    {
        if (look.step <= 0) return 0;
        double lon, lat;
        ToEarth(p, x, y, lon, lat);
        const double coslat = std::max(0.01, std::cos(lat * Radian));
        double best = 0;
        // the parallels: each one shifted (up to 12 pixels) and tilted (up to 1 in 80) by its own amount, as measured
        const int j0 = int(std::floor(lat / look.step));
        for (int j = j0 - 1; j <= j0 + 2; j++)
        {
            const double fold = look.folds * (12.0 * Hash(look.seed, j, 1) + 0.0125 * Hash(look.seed, j, 2) * (x - p.cx));
            const double d = std::abs((lat - j * look.step) * p.ppd - fold);
            best = std::max(best, std::clamp(1.0 - d / 0.9, 0.0, 1.0));
        }
        // the meridians: two soft pixels, shifted and leaning much less (the original's are all but true)
        const int k0 = int(std::floor(lon / look.step));
        for (int k = k0 - 1; k <= k0 + 2; k++)
        {
            const double fold = look.folds * (3.0 * Hash(look.seed, k, 3) + 0.0012 * Hash(look.seed, k, 4) * (y - p.cy));
            const double d = std::abs((k * look.step - lon) * p.ppd * coslat + fold);
            best = std::max(best, std::clamp(1.0 - d / 1.4, 0.0, 1.0));
        }
        return best;
    }
}
