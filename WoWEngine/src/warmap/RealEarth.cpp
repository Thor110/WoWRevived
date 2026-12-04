// (round 530, V034-PLAN.md 3.5) the real world as an earth: see RealEarth.h
#include "warmap/RealEarth.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <sstream>

namespace wow::warmap
{
    bool RealGrid::Sample(double lon, double lat, float& metres) const
    {
        if (cols < 2 || rows < 2 || cell <= 0) return false;
        // the cells' middles: column c at west + (c + 0.5) cell, row r at south + (rows - r - 0.5) cell
        const double fx = (lon - west) / cell - 0.5, fy = (south + rows * cell - lat) / cell - 0.5;
        if (fx < 0 || fy < 0 || fx > cols - 1 || fy > rows - 1) return false;
        const int x0 = std::min(int(fx), cols - 2), y0 = std::min(int(fy), rows - 2);
        const double ax = fx - x0, ay = fy - y0;
        const float a = z[size_t(y0) * size_t(cols) + size_t(x0)], b = z[size_t(y0) * size_t(cols) + size_t(x0 + 1)];
        const float c = z[size_t(y0 + 1) * size_t(cols) + size_t(x0)], d = z[size_t(y0 + 1) * size_t(cols) + size_t(x0 + 1)];
        for (float v : { a, b, c, d })
            if (std::abs(double(v) - nodata) < 0.5) return false;
        metres = float((a * (1 - ax) + b * ax) * (1 - ay) + (c * (1 - ax) + d * ax) * ay);
        return true;
    }

    bool RealGrid::Nearest(double lon, double lat, float& value) const
    {
        if (cols < 1 || rows < 1 || cell <= 0) return false;
        const int c = int(std::floor((lon - west) / cell)), r = int(std::floor((south + rows * cell - lat) / cell));
        if (c < 0 || r < 0 || c >= cols || r >= rows) return false;
        const float v = z[size_t(r) * size_t(cols) + size_t(c)];
        if (std::abs(double(v) - nodata) < 0.5) return false;
        value = v;
        return true;
    }

    std::optional<RealGrid> ParseAsciiGrid(const std::string& text, std::string* why)
    {
        auto fail = [&](const std::string& w) -> std::optional<RealGrid> { if (why) *why = w; return std::nullopt; };
        std::istringstream in(text);
        RealGrid g;
        bool centre = false, haveX = false, haveY = false;
        // the header: key value pairs, until the first line that starts with a number
        std::string key;
        std::streampos dataAt = 0;
        while (true)
        {
            dataAt = in.tellg();
            if (!(in >> key)) return fail("no data");
            if (!key.empty() && (std::isdigit(static_cast<unsigned char>(key[0])) || key[0] == '-' || key[0] == '+' || key[0] == '.'))
                break;
            std::string lower;
            for (char ch : key) lower += char(std::tolower(static_cast<unsigned char>(ch)));
            double v = 0;
            if (!(in >> v)) return fail("no value for " + key);
            if (lower == "ncols") g.cols = int(v);
            else if (lower == "nrows") g.rows = int(v);
            else if (lower == "xllcorner") { g.west = v; haveX = true; }
            else if (lower == "yllcorner") { g.south = v; haveY = true; }
            else if (lower == "xllcenter") { g.west = v; haveX = true; centre = true; }
            else if (lower == "yllcenter") { g.south = v; haveY = true; centre = true; }
            else if (lower == "cellsize") g.cell = v;
            else if (lower == "nodata_value") g.nodata = v;
            else return fail("unknown header " + key);
        }
        if (g.cols < 2 || g.rows < 2 || g.cell <= 0 || !haveX || !haveY) return fail("the header lacks ncols, nrows, cellsize or the corner");
        if (size_t(g.cols) * size_t(g.rows) > 64u * 1024u * 1024u) return fail("too large");
        if (centre) { g.west -= g.cell / 2; g.south -= g.cell / 2; }
        in.clear();
        in.seekg(dataAt);
        g.z.resize(size_t(g.cols) * size_t(g.rows));
        for (size_t i = 0; i < g.z.size(); i++)
        {
            double v;
            if (!(in >> v)) return fail("the data ends after " + std::to_string(i) + " of " + std::to_string(g.z.size()) + " values");
            g.z[i] = float(v);
        }
        return g;
    }

    RealHeights ProjectGrid(const RealGrid& grid, const Projection& p, int width, int height)
    {
        RealHeights out;
        out.width = width;
        out.height = height;
        out.metres.assign(size_t(width) * size_t(height), -100.0f);
        for (int y = 0; y < height; y++)
            for (int x = 0; x < width; x++)
            {
                double lon, lat;
                ToEarth(p, x + 0.5, y + 0.5, lon, lat);
                float m;
                if (grid.Sample(lon, lat, m)) { out.metres[size_t(y) * size_t(width) + size_t(x)] = m; continue; }
                // (round 532) past the grid's edge its edge carried on, the sea only (so no seam where the file ends)
                const double e = grid.cell * 0.5001;
                const double clon = std::clamp(lon, grid.west + e, grid.west + grid.cols * grid.cell - e);
                const double clat = std::clamp(lat, grid.south + e, grid.south + grid.rows * grid.cell - e);
                if (grid.Sample(clon, clat, m)) out.metres[size_t(y) * size_t(width) + size_t(x)] = std::min(m, -1.0f);
            }
        return out;
    }

    void ProjectLayers(RealHeights& out, const Projection& p, const RealGrid* water, const RealGrid* regions)
    {
        const size_t n = size_t(out.width) * size_t(out.height);
        if (water) out.water.assign(n, 0);
        if (regions) out.regions.assign(n, 0);
        if (!water && !regions) return;
        for (int y = 0; y < out.height; y++)
            for (int x = 0; x < out.width; x++)
            {
                double lon, lat;
                ToEarth(p, x + 0.5, y + 0.5, lon, lat);
                const size_t i = size_t(y) * size_t(out.width) + size_t(x);
                float v;
                if (water && water->Nearest(lon, lat, v) && v > 0.5f) out.water[i] = 1;
                if (regions && regions->Nearest(lon, lat, v) && v >= 1.0f) out.regions[i] = int32_t(std::lround(v));
            }
    }

    std::optional<RealHeights> LoadRealFiles(const std::function<std::optional<std::string>(const std::string& file)>& read,
                                             const std::string& name, const Projection& p, int w, int h, std::string* why)
    {
        const auto text = read(name + ".asc");
        if (!text) { if (why) *why = name + ".asc not found"; return std::nullopt; }
        auto grid = ParseAsciiGrid(*text, why);
        if (!grid) return std::nullopt;
        RealHeights out = ProjectGrid(*grid, p, w, h);
        std::optional<RealGrid> water, regions;
        if (const auto t = read(name + ".water.asc")) water = ParseAsciiGrid(*t);
        if (const auto t = read(name + ".regions.asc")) regions = ParseAsciiGrid(*t);
        ProjectLayers(out, p, water ? &*water : nullptr, regions ? &*regions : nullptr);
        return out;
    }

    namespace
    {
        std::function<std::optional<RealHeights>(const std::string&, const Projection&, int, int)>& Loader()
        {
            static std::function<std::optional<RealHeights>(const std::string&, const Projection&, int, int)> f;
            return f;
        }
    }

    void SetRealLoader(std::function<std::optional<RealHeights>(const std::string& name, const Projection& p, int w, int h)> loader) { Loader() = std::move(loader); }

    std::optional<RealHeights> LoadReal(const std::string& name, const Projection& p, int w, int h)
    {
        if (name.empty() || !Loader()) return std::nullopt;
        auto r = Loader()(name, p, w, h);
        if (!r || r->width != w || r->height != h || r->metres.size() != size_t(w) * size_t(h)) return std::nullopt;
        if (!r->water.empty() && r->water.size() != r->metres.size()) r->water.clear();
        if (!r->regions.empty() && r->regions.size() != r->metres.size()) r->regions.clear();
        return r;
    }
}
