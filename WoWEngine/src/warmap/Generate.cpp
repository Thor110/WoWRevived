// (round 369) A Multiverse earth from a seed: warmap/Generate.h, docs/MULTIVERSE.md "What the generator makes".
#include "warmap/Generate.h"
#include "warmap/RealEarth.h"
#include "warmap/Drawing.h"

#include "core/Deployment.h"
#include "core/Fractal.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <array>
#include <cmath>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace wow::warmap
{
    namespace
    {
        thread_local int W = MapWidth, H = MapHeight;     // (the canvas of the earth being made: GenerateEarth sets them; one a thread, as the editor makes its previews on its own)

        uint64_t Mix(uint64_t z)
        {
            z += 0x9E3779B97F4A7C15ull;
            z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
            z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
            return z ^ (z >> 31);
        }

        // the earth's own draws, one stream a purpose (as the skirmish's settings are drawn)
        struct Rng
        {
            uint64_t state;
            Rng(uint64_t seed, uint64_t purpose) : state(Mix(seed ^ Mix(purpose))) {}
            uint64_t Next() { state += 0x9E3779B97F4A7C15ull; return Mix(state); }
            int Below(int n) { return n <= 0 ? 0 : int(Next() % uint64_t(n)); }
        };

        double Lattice(uint64_t seed, int x, int y)
        {
            const uint64_t h = Mix(seed ^ Mix((uint64_t(uint32_t(x)) << 32) | uint64_t(uint32_t(y))));
            return double(h >> 11) * (1.0 / 9007199254740992.0);
        }

        // value noise, smoothed between the lattice's points; 0 to 1
        double Noise(uint64_t seed, double x, double y)
        {
            const double fx0 = std::floor(x), fy0 = std::floor(y);
            const int ix = int(fx0), iy = int(fy0);
            const double fx = x - fx0, fy = y - fy0;
            const double sx = fx * fx * (3.0 - 2.0 * fx), sy = fy * fy * (3.0 - 2.0 * fy);
            const double a = Lattice(seed, ix, iy), b = Lattice(seed, ix + 1, iy);
            const double c = Lattice(seed, ix, iy + 1), d = Lattice(seed, ix + 1, iy + 1);
            const double top = a + (b - a) * sx, bottom = c + (d - c) * sx;
            return top + (bottom - top) * sy;
        }

        double Fbm(uint64_t seed, double x, double y, int octaves)
        {
            double sum = 0, amp = 1, total = 0, f = 1;
            for (int o = 0; o < octaves; o++)
            {
                sum += amp * Noise(seed + uint64_t(o) * 0x51ED27ull, x * f, y * f);
                total += amp;
                amp *= 0.5;
                f *= 2.0;
            }
            return sum / total;
        }

        // a distance transform (chamfer 3-4, so a step across is 3): every pixel's distance to the nearest
        // `feature` pixel
        std::vector<uint16_t> Distance(const std::vector<uint8_t>& feature)
        {
            constexpr uint16_t Far = 60000;
            std::vector<uint16_t> d(size_t(W) * H);
            for (size_t i = 0; i < d.size(); i++) d[i] = feature[i] ? 0 : Far;
            auto at = [&](int x, int y) -> uint16_t& { return d[size_t(y) * W + size_t(x)]; };
            for (int y = 0; y < H; y++)
                for (int x = 0; x < W; x++)
                {
                    uint16_t v = at(x, y);
                    if (!v) continue;
                    if (x > 0) v = std::min<uint16_t>(v, uint16_t(at(x - 1, y) + 3));
                    if (y > 0)
                    {
                        v = std::min<uint16_t>(v, uint16_t(at(x, y - 1) + 3));
                        if (x > 0) v = std::min<uint16_t>(v, uint16_t(at(x - 1, y - 1) + 4));
                        if (x + 1 < W) v = std::min<uint16_t>(v, uint16_t(at(x + 1, y - 1) + 4));
                    }
                    at(x, y) = v;
                }
            for (int y = H - 1; y >= 0; y--)
                for (int x = W - 1; x >= 0; x--)
                {
                    uint16_t v = at(x, y);
                    if (!v) continue;
                    if (x + 1 < W) v = std::min<uint16_t>(v, uint16_t(at(x + 1, y) + 3));
                    if (y + 1 < H)
                    {
                        v = std::min<uint16_t>(v, uint16_t(at(x, y + 1) + 3));
                        if (x + 1 < W) v = std::min<uint16_t>(v, uint16_t(at(x + 1, y + 1) + 4));
                        if (x > 0) v = std::min<uint16_t>(v, uint16_t(at(x - 1, y + 1) + 4));
                    }
                    at(x, y) = v;
                }
            return d;
        }

        // the pseudo-angle of a direction, 0 to 4 round from east (only + - /, so the order is the same everywhere)
        double PseudoAngle(double dx, double dy)
        {
            const double p = dx / (std::fabs(dx) + std::fabs(dy) + 1e-9);
            return dy < 0 ? 3.0 + p : 1.0 - p;
        }

        std::string MakeName(Rng& r, bool coastal)
        {
            static constexpr const char* First[] = { "Ash", "Bram", "Cal", "Dun", "Eld", "Fen", "Gar", "Hal", "Ith", "Kel",
                                                     "Lor", "Mar", "Nor", "Orm", "Pen", "Quen", "Ros", "Sel", "Tor", "Ul",
                                                     "Ven", "Wyn", "Yar", "Zel", "Brin", "Corr", "Dray", "Frost", "Gil", "Thorn" };
            static constexpr const char* Second[] = { "ford", "wick", "mere", "dale", "holm", "stead", "by", "ton", "more",
                                                      "wood", "ley", "haven", "garth", "march", "fell", "brook" };
            static constexpr const char* Land[] = { "", "", " Vale", " Heath", " Downs", " Fells", " Moors", " Weald", " Marches", " Uplands" };
            static constexpr const char* Coast[] = { "", "", " Bay", " Coast", " Firth", " Strand", " Sound", " Head" };
            std::string n = std::string(First[r.Below(int(std::size(First)))]) + Second[r.Below(int(std::size(Second)))];
            n += coastal ? Coast[r.Below(int(std::size(Coast)))] : Land[r.Below(int(std::size(Land)))];
            return n;
        }
    }

    std::vector<EarthSettings::Move> ParseMoves(const std::string& text)
    {
        std::vector<EarthSettings::Move> out;
        size_t at = 0;
        while (at < text.size())
        {
            size_t end = text.find(',', at);
            if (end == std::string::npos) end = text.size();
            const std::string part = text.substr(at, end - at);
            int k = -1, x = 0, y = 0;
            if (std::sscanf(part.c_str(), "%d:%d:%d", &k, &x, &y) == 3 && k >= 0 && k < SectorCapacity)
            {
                std::erase_if(out, [&](const EarthSettings::Move& m) { return m.point == k; });
                out.push_back({ k, x, y });
            }
            at = end + 1;
        }
        return out;
    }

    std::string MovesText(const std::vector<EarthSettings::Move>& moves)
    {
        std::string out;
        for (const auto& m : moves) out += (out.empty() ? "" : ",") + std::to_string(m.point) + ":" + std::to_string(m.x) + ":" + std::to_string(m.y);
        return out;
    }

    int EntrySector(int sector, int previous)
    {
        const Geography& g = Geo();
        if (!g.generated || previous < 1 || previous > g.count || sector < 1 || sector > g.count) return previous;
        const int home = g.land[size_t(sector)];
        const Point a = Waypoint(sector), b = Waypoint(previous);
        const double dx = b.x - a.x, dy = b.y - a.y, dl = std::sqrt(dx * dx + dy * dy) + 1e-9;
        const Geography& o = OriginalGeography();
        const SectorInfo& h = o.info[size_t(home - 1)];
        int choice = 0;
        double best = -2;
        for (int n = 1; n <= SectorCount; n++)
        {
            if (n == home) continue;
            int x, y, bx, by;
            deploy::EntryPoint(n, home, 0, x, y);
            deploy::EntryPoint(n, home, 5, bx, by);
            if (!(x || y || bx || by)) continue;
            const SectorInfo& e = o.info[size_t(n - 1)];
            const double ox = e.ax - h.ax, oy = e.ay - h.ay, ol = std::sqrt(ox * ox + oy * oy) + 1e-9;
            const double c = (dx * ox + dy * oy) / (dl * ol);
            if (c > best) { best = c; choice = n; }
        }
        return choice;
    }

    std::vector<EarthSettings::Edge> ParseEdges(const std::string& text)
    {
        std::vector<EarthSettings::Edge> out;
        size_t at = 0;
        while (at < text.size())
        {
            const size_t end = std::min(text.find(',', at), text.size());
            int a = -1, b = -1, r = -1;
            int f = 0;
            const int got = std::sscanf(text.substr(at, end - at).c_str(), "%d:%d:%d:%d", &a, &b, &r, &f);
            if (got >= 3 && a >= 0 && b >= 0 && a != b && r >= 0)
                out.push_back({ a, b, std::clamp(r, 0, 100), got == 4 ? std::clamp(f, 0, 100) : 0 });
            at = end + 1;
        }
        return out;
    }

    std::string EdgesText(const std::vector<EarthSettings::Edge>& edges)
    {
        std::string out;
        for (const auto& e : edges)
        {
            if (!out.empty()) out += ',';
            out += std::to_string(e.a) + ":" + std::to_string(e.b) + ":" + std::to_string(e.rough);
            if (e.fractal > 0) out += ":" + std::to_string(e.fractal);
        }
        return out;
    }

    std::vector<EarthSettings::Paint> ParsePaints(const std::string& text)
    {
        std::vector<EarthSettings::Paint> out;
        size_t at = 0;
        while (at < text.size())
        {
            const size_t end = std::min(text.find(',', at), text.size());
            int x = -1, y = -1, r = 0, v = 0;
            if (std::sscanf(text.substr(at, end - at).c_str(), "%d:%d:%d:%d", &x, &y, &r, &v) == 4 && x >= 0 && y >= 0 && r > 0)
                out.push_back({ std::min(x, 4095), std::min(y, 4095), std::clamp(r, 1, 400), v ? 1 : 0 });
            at = end + 1;
        }
        return out;
    }

    std::string PaintsText(const std::vector<EarthSettings::Paint>& paints)
    {
        std::string out;
        for (const auto& p : paints)
        {
            if (!out.empty()) out += ',';
            out += std::to_string(p.x) + ":" + std::to_string(p.y) + ":" + std::to_string(p.r) + ":" + std::to_string(p.land);
        }
        return out;
    }

    std::vector<EarthSettings::Grow> ParseGrow(const std::string& text)
    {
        std::vector<EarthSettings::Grow> out;
        size_t at = 0;
        while (at < text.size())
        {
            const size_t end = std::min(text.find(',', at), text.size());
            const std::string part = text.substr(at, end - at);
            const size_t colon = part.find(':');
            if (colon != std::string::npos)
            {
                const int point = std::atoi(part.c_str()), percent = std::atoi(part.c_str() + colon + 1);
                if (point >= 0 && point < 1000 && percent > 0) out.push_back({ point, std::clamp(percent, 25, 400) });
            }
            at = end + 1;
        }
        return out;
    }

    std::string GrowText(const std::vector<EarthSettings::Grow>& grow)
    {
        std::string out;
        for (const auto& g : grow)
        {
            if (g.percent == 100) continue;
            if (!out.empty()) out += ',';
            out += std::to_string(g.point) + ":" + std::to_string(g.percent);
        }
        return out;
    }

    namespace
    {
        struct OriginalShape { int width = 0, height = 0; std::vector<uint8_t> labels; };
        OriginalShape& Shape() { static OriginalShape s; return s; }
    }

    void SetOriginalShape(int width, int height, std::vector<uint8_t> labels)
    {
        if (width <= 0 || height <= 0 || labels.size() != size_t(width) * size_t(height)) return;
        Shape() = { width, height, std::move(labels) };
    }

    bool HasOriginalShape() { return !Shape().labels.empty(); }

    namespace
    {
        std::function<std::optional<DrawnShape>(const std::string&)>& DrawnLoader() { static std::function<std::optional<DrawnShape>(const std::string&)> f; return f; }
    }

    void SetDrawnLoader(std::function<std::optional<DrawnShape>(const std::string&)> loader) { DrawnLoader() = std::move(loader); }

    std::optional<DrawnShape> LoadDrawn(const std::string& name)
    {
        if (name.empty() || !DrawnLoader()) return std::nullopt;
        auto shape = DrawnLoader()(name);
        if (!shape || shape->width < 600 || shape->height < 600 || shape->width > 4096 || shape->height > 4096 ||
            shape->labels.size() != size_t(shape->width) * size_t(shape->height)) return std::nullopt;
        return shape;
    }

    uint32_t DrawnColour(int sector)
    {
        if (sector <= 0) return 0xFF27467Eu;   // the sea, a plain deep blue
        // the hues a golden angle apart, two strengths and lightnesses in turn, so neighbouring numbers differ
        const int s = std::clamp(sector, 1, SectorCapacity) - 1;     // (round 492: 31-50 their own hues too)
        const double hue = std::fmod(s * 137.508 + 20.0, 360.0) / 60.0;
        const double sat = s % 3 == 0 ? 0.55 : s % 3 == 1 ? 0.75 : 0.40, val = s % 2 == 0 ? 0.92 : 0.72;
        const double c = val * sat, x = c * (1 - std::fabs(std::fmod(hue, 2.0) - 1)), m = val - c;
        double r = 0, g = 0, b = 0;
        switch (int(hue) % 6)
        {
        case 0: r = c; g = x; break;
        case 1: r = x; g = c; break;
        case 2: g = c; b = x; break;
        case 3: g = x; b = c; break;
        case 4: r = x; b = c; break;
        default: r = c; b = x; break;
        }
        auto byte = [](double v) { return uint32_t(std::clamp(int(v * 255 + 0.5), 0, 255)); };
        return 0xFF000000u | byte(r + m) << 16 | byte(g + m) << 8 | byte(b + m);
    }

    DrawnShape DrawnFromPicture(const uint32_t* pixels, int width, int height)
    {
        DrawnShape d;
        d.width = width;
        d.height = height;
        d.labels.assign(size_t(width) * size_t(height), 0);
        std::array<uint32_t, SectorCapacity + 1> colours{};
        for (int s = 0; s <= SectorCapacity; s++) colours[size_t(s)] = DrawnColour(s) & 0xFFFFFFu;
        std::map<uint32_t, uint8_t> seen;
        for (size_t i = 0; i < d.labels.size(); i++)
        {
            const uint32_t p = pixels[i] & 0xFFFFFFu;
            auto it = seen.find(p);
            if (it == seen.end())
            {
                int best = 0;
                long bestD = -1;
                for (int s = 0; s <= SectorCapacity; s++)
                {
                    const long dr = long(p >> 16 & 0xFF) - long(colours[size_t(s)] >> 16 & 0xFF);
                    const long dg = long(p >> 8 & 0xFF) - long(colours[size_t(s)] >> 8 & 0xFF);
                    const long db = long(p & 0xFF) - long(colours[size_t(s)] & 0xFF);
                    const long dd = dr * dr + dg * dg + db * db;
                    if (bestD < 0 || dd < bestD) { bestD = dd; best = s; }
                }
                it = seen.emplace(p, uint8_t(best)).first;
            }
            d.labels[i] = it->second;
        }
        return d;
    }

    std::string DrawnName(const std::string& code, const std::vector<uint8_t>& labels)
    {
        uint64_t h = 0xCBF29CE484222325ull;
        for (uint8_t v : labels) { h ^= v; h *= 0x100000001B3ull; }
        char buf[16];
        std::snprintf(buf, sizeof buf, "%08llx", static_cast<unsigned long long>(h & 0xFFFFFFFFull));
        std::string name;
        for (char ch : code) if (ch != '-') name += ch;
        return name + "-" + buf;
    }

    Projection EarthProjection(const EarthSettings& settings, int w, int h)
    {
        const double scale = std::clamp(settings.realScale, 5, 400) / 100.0;
        if (settings.realAt) return ProjectionAt(w, h, std::clamp(settings.realLon, -180.0, 180.0), std::clamp(settings.realLat, -85.0, 85.0), scale);
        Projection p = ProjectionFor(w, h);
        if (scale != 1.0)
        {
            // (the scale about the canvas's middle, the British map's angle kept)
            double lon, lat;
            ToEarth(p, w / 2.0, h / 2.0, lon, lat);
            p.ppd *= scale;
            double x, y;
            ToMap(p, lon, lat, x, y);
            p.cx += w / 2.0 - x;
            p.cy += h / 2.0 - y;
        }
        return p;
    }

    std::shared_ptr<Geography> GenerateEarth(const EarthSettings& asked)
    {
        // (round 451) a drawn earth: its picture read; the made earths' hand edits left out of it
        const std::optional<DrawnShape> drawnShape = LoadDrawn(asked.drawn);
        OriginalShape drawnAsShape;
        EarthSettings plain;
        if (drawnShape)
        {
            plain = asked;
            plain.moves.clear(); plain.cut.clear(); plain.grow.clear(); plain.edges.clear(); plain.paints.clear();
            plain.originalShape = false;
            drawnAsShape = { drawnShape->width, drawnShape->height, drawnShape->labels };
        }
        const EarthSettings& settings = drawnShape ? plain : asked;
        const bool drawn = drawnShape.has_value();
        const uint64_t seed = settings.seed;
        int sectors = std::clamp(settings.sectors, 2, SectorCapacity);     // (round 492: past the original's 30, V034-PLAN.md 1.10)
        W = std::clamp(settings.width, 600, 4096);
        H = std::clamp(settings.height, 600, 4096);
        // (round 393) the original's shape: its size, its land, its 30 sectors (round 451: or a drawn earth's)
        const OriginalShape* shape = drawn ? &drawnAsShape : settings.originalShape && HasOriginalShape() ? &Shape() : nullptr;
        // (round 566, V034-PLAN.md 5.8, the owner: "if you choose the original british isles map and try to pump it up
        // with more sectors it tries to subdivide the original sectors accordingly to sub sectors, retaining the overall
        // original shape") past 30: the original's sectors broken into parts, the largest cut first (the drawing's
        // Split), each part inside its sector so the original's borders all stay; the parts numbered past 30, each
        // borrowing its sector's battle map (splitFrom)
        OriginalShape splitShape;
        std::vector<int> splitFrom;
        const bool split = shape && !drawn && settings.cut.empty() && settings.sectors > SectorCount;
        if (split)
        {
            draw::Picture pic;
            pic.w = shape->width; pic.h = shape->height; pic.labels = shape->labels; pic.most = draw::MostSectors;
            const int want = std::min(settings.sectors, SectorCapacity);
            splitFrom.assign(size_t(SectorCapacity) + 1, 0);
            for (int k = 1; k <= SectorCount; k++) splitFrom[size_t(k)] = k;
            draw::Stroke unused;
            for (int have = SectorCount; have < want; have++)
            {
                std::array<size_t, 256> area{};
                for (uint8_t l : pic.labels) area[l]++;
                int biggest = 1;
                for (int k = 2; k <= have; k++) if (area[size_t(k)] > area[size_t(biggest)]) biggest = k;
                const int n = draw::Split(pic, unused, biggest);
                if (n < 1 || n > SectorCapacity) break;
                splitFrom[size_t(n)] = splitFrom[size_t(biggest)];
                unused.clear();
            }
            splitShape = { pic.w, pic.h, std::move(pic.labels) };
            shape = &splitShape;
        }
        if (shape) { W = std::clamp(shape->width, 600, 4096); H = std::clamp(shape->height, 600, 4096); sectors = SectorCount; }
        if (split)
        {
            int most = 0;
            for (uint8_t v : shape->labels) if (v <= SectorCapacity) most = std::max(most, int(v));
            sectors = most;
        }
        if (drawn)
        {
            // as many sectors as the highest number drawn (those not drawn get no land, and are numbered past)
            int most = 0;
            for (uint8_t v : shape->labels) if (v <= SectorCapacity) most = std::max(most, int(v));
            sectors = std::max(2, most);
        }
        // (round 530, 3.5) a real earth's heights, laid on this canvas through the original's projection
        const Projection projection = EarthProjection(settings, W, H);
        const std::optional<RealHeights> real = shape ? std::nullopt : LoadReal(settings.real, projection, W, H);
        auto shapeAt = [&](int x, int y) -> int {
            if (!shape) return 0;
            const int sx = x * shape->width / W, sy = y * shape->height / H;
            return shape->labels[size_t(sy) * size_t(shape->width) + size_t(sx)];
        };
        const double landShare = std::clamp(settings.land, 10, 80) / 100.0;
        const double islands = std::clamp(settings.islands, 0, 100) / 100.0;
        const double rough = std::clamp(settings.rough, 0, 100) / 50.0;
        auto g = std::make_shared<Geography>();
        const size_t N = size_t(W) * H;
        auto idx = [](int x, int y) { return size_t(y) * W + size_t(x); };

        // (round 378, docs/FRACTALS.md) a fractal template laid over the whole canvas (its shape kept, centred),
        // softened into ridges, 0-1: raising the land, cutting the sea or bending the borders
        std::vector<float> overlay;
        const double fpower = std::clamp(settings.fractalPower, 1, 100) / 100.0;
        if (!settings.fractal.empty())
        {
            const fractal::Template* t = fractal::Find(settings.fractal);
            auto rs = t ? fractal::Parse(t->text) : std::nullopt;
            if (rs)
            {
                const int fw = 384, fh = std::max(32, int(384.0 * H / W));
                const fractal::Field f = fractal::Soften(fractal::Draw(*rs, fw, fh), settings.fractalUse == 2 ? 3 : 2, 2);
                overlay.assign(N, 0.0f);
                for (int y = 0; y < H; y++)
                    for (int x = 0; x < W; x++)
                    {
                        const double fx = (x + 0.5) * fw / W - 0.5, fy = (y + 0.5) * fh / H - 0.5;
                        const int x0 = int(std::floor(fx)), y0 = int(std::floor(fy));
                        const double ax = fx - x0, ay = fy - y0;
                        const double v = (f.At(x0, y0) * (1 - ax) + f.At(x0 + 1, y0) * ax) * (1 - ay) + (f.At(x0, y0 + 1) * (1 - ax) + f.At(x0 + 1, y0 + 1) * ax) * ay;
                        overlay[idx(x, y)] = float(v / 255.0);
                    }
            }
        }

        // ---- 1. the land: noise in an oval, the sea round it, cut where about 42% of the canvas is land ----
        std::vector<float> elevation(N);
        {
            const uint64_t es = Mix(seed ^ 0xE1E7ull);
            // (islands: the oval weaker and the noise finer, so the land breaks up)
            const double scale = 1.0 / (430.0 * (1.0 - 0.55 * islands)), oval = 0.62 * (1.0 - 0.85 * islands);
            for (int y = 0; y < H; y++)
                for (int x = 0; x < W; x++)
                {
                    const double nx = (x - W * 0.5) / (W * 0.5), ny = (y - H * 0.5) / (H * 0.5);
                    // (round 378) a fractal raising the land takes over from the oval as its power grows
                    const double take = !overlay.empty() && settings.fractalUse == 0 ? fpower : 0.0;
                    double e = Fbm(es, x * scale, y * scale, 5) * (1 - 0.5 * take) - oval * (1 - 0.8 * take) * (nx * nx + ny * ny);
                    // (round 369) a rough coast: fine noise, its own, over the land's shape
                    e += (Fbm(es ^ 0xC0A57ull, x / 11.0, y / 11.0, 3) - 0.5) * 0.05 * rough;
                    if (!overlay.empty() && settings.fractalUse != 2)
                        e += (settings.fractalUse == 1 ? -0.9 : 1.6) * fpower * overlay[idx(x, y)];
                    const int edge = std::min(std::min(x, W - 1 - x), std::min(y, H - 1 - y));
                    if (edge < 90) e -= (90 - edge) * 0.01;
                    elevation[idx(x, y)] = float(e);
                }
        }
        // (round 530) a real earth: the land its heights (a square root, so the lowlands keep some relief beside the
        // mountains), the sea its depths; the sea's level 0
        if (real)
            for (size_t i = 0; i < N; i++)
            {
                const double m = real->metres[i];
                elevation[i] = m > 0 ? float(0.02 + std::sqrt(m) / 40.0) : float(std::max(-1.0, m / 1000.0));
            }
        float threshold;
        {
            std::vector<float> sample;
            for (size_t i = 0; i < N; i += 7) sample.push_back(elevation[i]);
            const size_t k = size_t(double(sample.size()) * (1.0 - landShare));
            std::nth_element(sample.begin(), sample.begin() + std::ptrdiff_t(k), sample.end());
            threshold = sample[k];
        }
        if (real) threshold = 0.0f;
        // (round 383, the owner: "drag one off so that it is an island on its own") a sector's point moved out to sea
        // raises an island under it, about a sector's size
        std::vector<size_t> keepPieces;
        {
            const double R = std::sqrt(double(W) * H * landShare / std::max(2, sectors)) * 0.42;
            for (const EarthSettings::Move& m : settings.moves)
            {
                const int mx = std::clamp(m.x, 0, W - 1), my = std::clamp(m.y, 0, H - 1);
                keepPieces.push_back(idx(mx, my));
                if (elevation[idx(mx, my)] > threshold) continue;
                const int r = int(R);
                for (int y = std::max(0, my - r); y <= std::min(H - 1, my + r); y++)
                    for (int x = std::max(0, mx - r); x <= std::min(W - 1, mx + r); x++)
                    {
                        const double d2 = (double(x - mx) * (x - mx) + double(y - my) * (y - my)) / (R * R);
                        if (d2 >= 1) continue;
                        // a dome above the sea's level, its coast roughened by a noise of its own
                        float& e = elevation[idx(x, y)];
                        const double n = Fbm(Mix(seed ^ 0x15A1Dull), x / 45.0, y / 45.0, 3) - 0.5;
                        e = std::max(e, float(threshold + 0.1 * (1 - d2) - 0.04 + n * 0.09));
                    }
            }
        }
        // (round 393) the original's land, its heights kept above the sea's level where it's land and below where not
        if (shape)
            for (int y = 0; y < H; y++)
                for (int x = 0; x < W; x++)
                {
                    float& e = elevation[idx(x, y)];
                    const bool isLand = shapeAt(x, y) > 0;
                    if (isLand && e <= threshold) e = threshold + 0.01f;
                    if (!isLand && e > threshold) e = threshold - 0.01f;
                }
        // (round 404, TASKLIST A6) the brush's circles, in order: sea under the threshold, land a little over it (a
        // painted piece of land kept whatever its size, as a moved point's is)
        for (const EarthSettings::Paint& p : settings.paints)
        {
            const int px0 = std::clamp(p.x, 0, W - 1), py0 = std::clamp(p.y, 0, H - 1);
            for (int y = std::max(0, py0 - p.r); y <= std::min(H - 1, py0 + p.r); y++)
                for (int x = std::max(0, px0 - p.r); x <= std::min(W - 1, px0 + p.r); x++)
                {
                    if ((x - px0) * (x - px0) + (y - py0) * (y - py0) > p.r * p.r) continue;
                    float& e = elevation[idx(x, y)];
                    if (p.land) e = std::max(e, threshold + 0.02f);
                    else e = std::min(e, threshold - 0.02f);
                }
            if (p.land) keepPieces.push_back(idx(px0, py0));
        }
        std::vector<uint8_t> land(N);
        for (size_t i = 0; i < N; i++) land[i] = elevation[i] > threshold ? 1 : 0;
        // (round 542, 3.5) a real earth's lakes and rivers (its water file) are water, whatever their height
        const bool realWater = real && real->water.size() == N;
        if (realWater)
            for (size_t i = 0; i < N; i++) if (real->water[i]) land[i] = 0;
        // one land mass (the largest piece), and its lakes filled
        auto components = [&](uint8_t want, std::vector<int>& comp) {
            comp.assign(N, -1);
            std::vector<int> sizes;
            std::vector<size_t> queue;
            for (size_t start = 0; start < N; start++)
            {
                if (land[start] != want || comp[start] >= 0) continue;
                const int id = int(sizes.size());
                sizes.push_back(0);
                queue.clear();
                queue.push_back(start);
                comp[start] = id;
                for (size_t q = 0; q < queue.size(); q++)
                {
                    const size_t p = queue[q];
                    sizes.back()++;
                    const int x = int(p % W), y = int(p / W);
                    const int nx[4] = { x - 1, x + 1, x, x }, ny[4] = { y, y, y - 1, y + 1 };
                    for (int k = 0; k < 4; k++)
                    {
                        if (nx[k] < 0 || ny[k] < 0 || nx[k] >= W || ny[k] >= H) continue;
                        const size_t n = idx(nx[k], ny[k]);
                        if (land[n] == want && comp[n] < 0) { comp[n] = id; queue.push_back(n); }
                    }
                }
            }
            return sizes;
        };
        {
            std::vector<int> comp;
            auto sizes = components(1, comp);
            // one land mass, or with islands every piece of any size (a fiftieth of a sector's share and more)
            const int biggest = int(std::max_element(sizes.begin(), sizes.end()) - sizes.begin());
            int total = 0;
            for (int n : sizes) total += n;
            // (round 530: a real earth keeps every island of 300 pixels and more, its specks of rock dropped)
            const int least = real ? 300 : islands > 0 ? std::max(400, total / (sectors * 50)) : 1 << 30;
            // (round 383) and the pieces a moved point stands on, kept whatever their size
            std::vector<bool> kept(sizes.size(), false);
            for (size_t k : keepPieces) if (land[k] && comp[k] >= 0) kept[size_t(comp[k])] = true;
            // (round 393: the original's shape keeps every island it has, the Isle of Man among them)
            if (!shape)
                for (size_t i = 0; i < N; i++) if (land[i] && comp[i] != biggest && !kept[size_t(comp[i])] && sizes[size_t(comp[i])] < least) land[i] = 0;
            sizes = components(0, comp);
            const int ocean = comp[0];      // (the corner is always sea)
            // (round 404) a lake the brush painted stays a lake: the water it's in isn't filled
            std::vector<bool> painted(sizes.size(), false);
            for (const EarthSettings::Paint& p : settings.paints)
                if (!p.land)
                {
                    const size_t at = idx(std::clamp(p.x, 0, W - 1), std::clamp(p.y, 0, H - 1));
                    if (!land[at] && comp[at] >= 0) painted[size_t(comp[at])] = true;
                }
            // (round 542) a real lake (its water file's, 20 pixels and more) stays a lake, as a painted one does
            if (realWater)
            {
                std::vector<int> wet(sizes.size(), 0);
                for (size_t i = 0; i < N; i++) if (!land[i] && comp[i] >= 0 && real->water[i]) wet[size_t(comp[i])]++;
                for (size_t c = 0; c < sizes.size(); c++) if (wet[c] >= 20) painted[c] = true;
            }
            // (round 451: a drawn earth's lakes are its own: the sea where it's drawn)
            if (!drawn)
                for (size_t i = 0; i < N; i++) if (!land[i] && comp[i] != ocean && !painted[size_t(comp[i])]) land[i] = 1;
        }
        std::vector<int> landPixels;
        for (size_t i = 0; i < N; i++) if (land[i]) landPixels.push_back(int(i));
        const double spacing = std::sqrt(double(landPixels.size()) / sectors);

        // ---- 2. the sectors: points spread over the land (the best of 24 candidates each), the land shared out to
        // the nearest through a warped view, so the borders wander ----
        std::vector<std::pair<int, int>> points;
        {
            Rng r(seed, 0x5EED5);
            for (int s = 0; s < sectors; s++)
            {
                std::pair<int, int> best{ 0, 0 };
                double bestD = -1;
                for (int c = 0; c < 24; c++)
                {
                    const int p = landPixels[size_t(r.Below(int(landPixels.size())))];
                    const int x = p % W, y = p / W;
                    double d = 1e18;
                    for (auto [px, py] : points) d = std::min(d, double(px - x) * (px - x) + double(py - y) * (py - y));
                    if (points.empty()) d = 0;
                    if (d > bestD) { bestD = d; best = { x, y }; }
                }
                points.push_back(best);
            }
            // (round 393) the original's: each sector's point its middle (the land pixel of it nearest its centroid)
            if (shape)
            {
                std::vector<double> sx(size_t(SectorCapacity) + 1, 0), sy(size_t(SectorCapacity) + 1, 0), sn(size_t(SectorCapacity) + 1, 0);
                for (int p : landPixels)
                {
                    const int l = shapeAt(p % W, p / W);
                    if (l < 1 || l > SectorCapacity) continue;
                    sx[size_t(l)] += p % W; sy[size_t(l)] += p / W; sn[size_t(l)]++;
                }
                std::vector<double> bestD(size_t(SectorCapacity) + 1, 1e18);
                for (int p : landPixels)
                {
                    const int l = shapeAt(p % W, p / W);
                    if (l < 1 || l > SectorCapacity || l > int(points.size()) || !sn[size_t(l)]) continue;
                    const double cx = sx[size_t(l)] / sn[size_t(l)], cy = sy[size_t(l)] / sn[size_t(l)];
                    const double d = (p % W - cx) * (p % W - cx) + (p / W - cy) * (p / W - cy);
                    if (d < bestD[size_t(l)]) { bestD[size_t(l)] = d; points[size_t(l - 1)] = { p % W, p / W }; }
                }
            }
            // (round 374) the points the earth editor moved
            for (const EarthSettings::Move& m : settings.moves)
                if (m.point >= 0 && size_t(m.point) < points.size()) points[size_t(m.point)] = { std::clamp(m.x, 0, W - 1), std::clamp(m.y, 0, H - 1) };
        }
        // (round 379, the war map editor) the points cut, the rest kept in their order (at least two); each kept
        // point's number as drawn, for the moves and pointOf
        std::vector<int> origin(points.size());
        for (size_t i = 0; i < origin.size(); i++) origin[i] = int(i);
        if (!settings.cut.empty())
        {
            std::vector<std::pair<int, int>> kept;
            std::vector<int> keptOrigin;
            for (size_t i = 0; i < points.size(); i++)
                if (std::find(settings.cut.begin(), settings.cut.end(), int(i)) == settings.cut.end()) { kept.push_back(points[i]); keptOrigin.push_back(int(i)); }
            if (kept.size() >= 2) { points = std::move(kept); origin = std::move(keptOrigin); sectors = int(points.size()); }
        }
        // (round 382, the owner: sectors that grow and shrink) each kept point's pull, 1 its plain share: a pixel goes
        // to the point whose distance over its pull is least, so a stronger sector reaches further
        std::vector<double> pull(points.size(), 1.0);
        // (round 383) the pull from the land: a sector on high ground reaches further, one on the low coast less
        if (settings.landPull > 0)
        {
            float top = threshold;
            for (float e : elevation) top = std::max(top, e);
            const double k = settings.landPull / 100.0;
            for (size_t i = 0; i < points.size(); i++)
            {
                const double h = std::clamp(double(elevation[idx(points[i].first, points[i].second)] - threshold) / std::max(1e-6, double(top - threshold)), 0.0, 1.0);
                pull[i] *= std::clamp(1.0 + (h - 0.35) * 1.6 * k, 0.4, 2.5);
            }
        }
        for (const EarthSettings::Grow& gr : settings.grow)
            for (size_t i = 0; i < origin.size(); i++)
                if (origin[i] == gr.point) pull[i] = std::clamp(gr.percent, 25, 400) / 100.0;
        std::vector<uint8_t> label(N, 0);
        {
            // (round 369, the owner: "more jagged at the edges ... firm up the edge with less polygons, then throw in
            // noise") the borders are the points' straight lines, bent a little over their length, then roughened
            // close up: a gentle warp at the sectors' own scale and a sharp one of a few pixels
            const uint64_t wx = Mix(seed ^ 0xA1ull), wy = Mix(seed ^ 0xB2ull), jx = Mix(seed ^ 0xC3ull), jy = Mix(seed ^ 0xD4ull);
            const double f = 1.0 / (spacing * 0.7), amp = spacing * 0.12;
            const double fj = 1.0 / 7.0, ampJ = 7.0 * rough;
            // (round 390) a border's own roughness (the line's edges=): for each pixel, the two sectors it lies between
            // (the nearest two, as their pulls weigh them) say which border it's on, and that border's jitter is used
            // (round 392) and its own fractal: the border bent along the earth's fractal (fractal=), with this power
            std::map<std::pair<int, int>, std::pair<double, double>> edgeRough;
            for (const EarthSettings::Edge& ed : settings.edges)
                edgeRough[{ std::min(ed.a, ed.b), std::max(ed.a, ed.b) }] = { std::clamp(ed.rough, 0, 100) / 50.0, std::clamp(ed.fractal, 0, 100) / 100.0 };
            for (int p : landPixels)
            {
                const int x = p % W, y = p / W;
                double jitter = ampJ, bend = 0.0;
                if (!edgeRough.empty())
                {
                    int first = -1, second = -1;
                    double d1 = 1e18, d2 = 1e18;
                    for (size_t s = 0; s < points.size(); s++)
                    {
                        const double dx = x - points[s].first, dy = y - points[s].second, d = (dx * dx + dy * dy) / (pull[s] * pull[s]);
                        if (d < d1) { d2 = d1; second = first; d1 = d; first = int(s); }
                        else if (d < d2) { d2 = d; second = int(s); }
                    }
                    if (first >= 0 && second >= 0)
                    {
                        const int a = origin[size_t(first)], b = origin[size_t(second)];
                        if (auto it = edgeRough.find({ std::min(a, b), std::max(a, b) }); it != edgeRough.end())
                        {
                            jitter = 7.0 * it->second.first;
                            bend = it->second.second;
                        }
                    }
                }
                double ux = x + amp * (Fbm(wx, x * f, y * f, 2) - 0.5) * 2.0 + jitter * (Fbm(jx, x * fj, y * fj, 2) - 0.5) * 2.0;
                double uy = y + amp * (Fbm(wy, x * f, y * f, 2) - 0.5) * 2.0 + jitter * (Fbm(jy, x * fj, y * fj, 2) - 0.5) * 2.0;
                if (!overlay.empty() && settings.fractalUse == 2 && x > 0 && y > 0 && x < W - 1 && y < H - 1)
                {
                    // (round 378) the borders bent along the fractal: each pixel looked at from further down its slope
                    const double gx = overlay[idx(x + 1, y)] - overlay[idx(x - 1, y)], gy = overlay[idx(x, y + 1)] - overlay[idx(x, y - 1)];
                    ux += gx * spacing * 4.0 * fpower;
                    uy += gy * spacing * 4.0 * fpower;
                }
                if (!overlay.empty() && bend > 0 && x > 0 && y > 0 && x < W - 1 && y < H - 1)
                {
                    // (round 392) this border alone bent along the fractal, as the borders' use bends all of them
                    const double gx = overlay[idx(x + 1, y)] - overlay[idx(x - 1, y)], gy = overlay[idx(x, y + 1)] - overlay[idx(x, y - 1)];
                    ux += gx * spacing * 4.0 * bend;
                    uy += gy * spacing * 4.0 * bend;
                }
                int best = 0;
                double bestD = 1e18;
                for (size_t s = 0; s < points.size(); s++)
                {
                    const double dx = ux - points[s].first, dy = uy - points[s].second, d = (dx * dx + dy * dy) / (pull[s] * pull[s]);
                    if (d < bestD) { bestD = d; best = int(s) + 1; }
                }
                label[size_t(p)] = uint8_t(best);
            }
        }
        // (round 451) a drawn earth's sectors as drawn, pixel for pixel (round 566: and the original's broken up)
        if (drawn || split)
            for (int p : landPixels)
            {
                const int l = shapeAt(p % W, p / W);
                if (l >= 1 && l <= sectors) label[size_t(p)] = uint8_t(l);
            }
        // (round 542, 3.5) a real earth's regions (its regions file: counties, countries) as its sectors: each land
        // pixel its region's (one with none takes the nearest region's across the land; land no region reaches keeps
        // its own sector as made), the smallest merged into the neighbour it shares the most border with until there
        // are no more than the sectors asked for; each sector's point its land nearest its middle
        if (real && real->regions.size() == N && !drawn)
        {
            std::vector<int32_t> reg(N, 0);
            std::vector<size_t> queue;
            for (int p : landPixels) if (real->regions[size_t(p)] > 0) { reg[size_t(p)] = real->regions[size_t(p)]; queue.push_back(size_t(p)); }
            for (size_t q = 0; q < queue.size(); q++)
            {
                const size_t p = queue[q];
                const int x = int(p % W), y = int(p / W);
                const int nx[4] = { x - 1, x + 1, x, x }, ny[4] = { y, y, y - 1, y + 1 };
                for (int k = 0; k < 4; k++)
                {
                    if (nx[k] < 0 || ny[k] < 0 || nx[k] >= W || ny[k] >= H) continue;
                    const size_t n = idx(nx[k], ny[k]);
                    if (land[n] && reg[n] == 0) { reg[n] = reg[p]; queue.push_back(n); }
                }
            }
            if (!queue.empty())
            {
                // the groups: each region, and the made sectors' land no region reached (as -label)
                std::map<int64_t, int> groupOf;
                std::vector<int> group(N, -1);
                for (int p : landPixels)
                {
                    const int64_t key = reg[size_t(p)] > 0 ? int64_t(reg[size_t(p)]) : -int64_t(label[size_t(p)]) - 1;
                    auto [it, fresh] = groupOf.try_emplace(key, int(groupOf.size()));
                    group[size_t(p)] = it->second;
                }
                const int groups = int(groupOf.size());
                std::vector<int> groupRoot(static_cast<size_t>(groups)), gsize(static_cast<size_t>(groups), 0);
                for (int i = 0; i < groups; i++) groupRoot[size_t(i)] = i;
                auto find = [&](int i) { while (groupRoot[size_t(i)] != i) i = groupRoot[size_t(i)] = groupRoot[size_t(groupRoot[size_t(i)])]; return i; };
                std::vector<double> cx(size_t(groups), 0), cy(size_t(groups), 0);
                std::map<std::pair<int, int>, int> border;
                for (int p : landPixels)
                {
                    const int gp = group[size_t(p)];
                    gsize[size_t(gp)]++;
                    cx[size_t(gp)] += p % W; cy[size_t(gp)] += p / W;
                    const int x = p % W, y = p / W;
                    if (x + 1 < W && land[size_t(p + 1)] && group[size_t(p + 1)] != gp) border[{ std::min(gp, group[size_t(p + 1)]), std::max(gp, group[size_t(p + 1)]) }]++;
                    if (y + 1 < H && land[size_t(p + W)] && group[size_t(p + W)] != gp) border[{ std::min(gp, group[size_t(p + W)]), std::max(gp, group[size_t(p + W)]) }]++;
                }
                int count = groups;
                while (count > sectors)
                {
                    int small = -1;
                    for (int i = 0; i < groups; i++) if (find(i) == i && (small < 0 || gsize[size_t(i)] < gsize[size_t(small)])) small = i;
                    // the neighbour it shares the most border with; an island none, so the nearest by its middle
                    int into = -1, most = 0;
                    for (const auto& [ab, n] : border)
                    {
                        const int a = find(ab.first), b = find(ab.second);
                        if (a == b || (a != small && b != small)) continue;
                        const int other = a == small ? b : a;
                        if (n > most) { most = n; into = other; }
                    }
                    if (into < 0)
                    {
                        double best = 1e300;
                        const double sx0 = cx[size_t(small)] / std::max(1, gsize[size_t(small)]), sy0 = cy[size_t(small)] / std::max(1, gsize[size_t(small)]);
                        for (int i = 0; i < groups; i++)
                        {
                            if (find(i) != i || i == small) continue;
                            const double dx = cx[size_t(i)] / std::max(1, gsize[size_t(i)]) - sx0, dy = cy[size_t(i)] / std::max(1, gsize[size_t(i)]) - sy0;
                            if (dx * dx + dy * dy < best) { best = dx * dx + dy * dy; into = i; }
                        }
                    }
                    if (into < 0) break;
                    groupRoot[size_t(small)] = into;
                    gsize[size_t(into)] += gsize[size_t(small)];
                    cx[size_t(into)] += cx[size_t(small)]; cy[size_t(into)] += cy[size_t(small)];
                    // its borders folded into the group it joined
                    std::map<std::pair<int, int>, int> folded;
                    for (const auto& [ab, n] : border)
                    {
                        const int a = find(ab.first), b = find(ab.second);
                        if (a != b) folded[{ std::min(a, b), std::max(a, b) }] += n;
                    }
                    border = std::move(folded);
                    count--;
                }
                // the sectors numbered in the order their land first comes (from the top), each its point
                std::vector<int> number(size_t(groups), 0);
                int next = 0;
                for (int p : landPixels)
                {
                    const int r = find(group[size_t(p)]);
                    if (!number[size_t(r)]) number[size_t(r)] = ++next;
                    label[size_t(p)] = uint8_t(number[size_t(r)]);
                }
                std::vector<double> mx(size_t(next) + 1, 0), my(size_t(next) + 1, 0), mn(size_t(next) + 1, 0), bestD(size_t(next) + 1, 1e300);
                for (int p : landPixels) { const int l = label[size_t(p)]; mx[size_t(l)] += p % W; my[size_t(l)] += p / W; mn[size_t(l)]++; }
                if (points.size() < size_t(next)) points.resize(size_t(next), { 0, 0 });
                for (int p : landPixels)
                {
                    const int l = label[size_t(p)];
                    const double dx = p % W - mx[size_t(l)] / mn[size_t(l)], dy = p / W - my[size_t(l)] / mn[size_t(l)];
                    if (dx * dx + dy * dy < bestD[size_t(l)]) { bestD[size_t(l)] = dx * dx + dy * dy; points[size_t(l - 1)] = { p % W, p / W }; }
                }
            }
        }
        // (round 383) an island a moved point stands on, apart from the main land, is wholly that point's sector
        {
            std::vector<int> comp;
            auto sizes = components(1, comp);
            const int mainPiece = sizes.empty() ? -1 : int(std::max_element(sizes.begin(), sizes.end()) - sizes.begin());
            for (const EarthSettings::Move& m : settings.moves)
            {
                const size_t at = idx(std::clamp(m.x, 0, W - 1), std::clamp(m.y, 0, H - 1));
                if (!land[at] || comp[at] < 0 || comp[at] == mainPiece) continue;
                int mine = 0;
                for (size_t i = 0; i < origin.size(); i++) if (origin[i] == m.point) mine = int(i) + 1;
                if (!mine) continue;
                for (int p : landPixels) if (comp[size_t(p)] == comp[at]) label[size_t(p)] = uint8_t(mine);
            }
        }
        // each sector in one piece: a piece apart from its sector's largest goes to the sector it borders most
        for (int round = 0; round < 8; round++)
        {
            std::vector<int> comp(N, -1);
            std::vector<int> compLabel, compSize;
            std::vector<size_t> queue;
            for (int start : landPixels)
            {
                if (comp[size_t(start)] >= 0) continue;
                const int id = int(compLabel.size());
                compLabel.push_back(label[size_t(start)]);
                compSize.push_back(0);
                queue.clear();
                queue.push_back(size_t(start));
                comp[size_t(start)] = id;
                for (size_t q = 0; q < queue.size(); q++)
                {
                    const size_t p = queue[q];
                    compSize.back()++;
                    const int x = int(p % W), y = int(p / W);
                    const int nx[4] = { x - 1, x + 1, x, x }, ny[4] = { y, y, y - 1, y + 1 };
                    for (int k = 0; k < 4; k++)
                    {
                        if (nx[k] < 0 || ny[k] < 0 || nx[k] >= W || ny[k] >= H) continue;
                        const size_t n = idx(nx[k], ny[k]);
                        if (land[n] && comp[n] < 0 && label[n] == label[p]) { comp[n] = id; queue.push_back(n); }
                    }
                }
            }
            std::vector<int> mainPiece(size_t(sectors) + 1, -1);
            for (size_t c = 0; c < compLabel.size(); c++)
            {
                int& m = mainPiece[size_t(compLabel[c])];
                if (m < 0 || compSize[c] > compSize[size_t(m)]) m = int(c);
            }
            std::vector<std::map<int, int>> touches(compLabel.size());
            bool any = false;
            for (int p : landPixels)
            {
                const int c = comp[size_t(p)];
                if (c == mainPiece[size_t(compLabel[size_t(c)])]) continue;
                any = true;
                const int x = p % W, y = p / W;
                const int nx[4] = { x - 1, x + 1, x, x }, ny[4] = { y, y, y - 1, y + 1 };
                for (int k = 0; k < 4; k++)
                {
                    if (nx[k] < 0 || ny[k] < 0 || nx[k] >= W || ny[k] >= H) continue;
                    const size_t n = idx(nx[k], ny[k]);
                    if (land[n] && label[n] != label[size_t(p)]) touches[size_t(c)][label[n]]++;
                }
            }
            if (!any) break;
            std::vector<int> to(compLabel.size(), 0);
            for (size_t c = 0; c < compLabel.size(); c++)
            {
                int best = 0, most = -1;
                for (auto [l, n] : touches[c]) if (n > most) { most = n; best = l; }
                to[c] = best;
            }
            for (int p : landPixels)
            {
                const int c = comp[size_t(p)];
                if (c != mainPiece[size_t(compLabel[size_t(c)])] && to[size_t(c)]) label[size_t(p)] = uint8_t(to[size_t(c)]);
            }
        }
        // numbered from the north, as the game's are (1 the far north, London 30 in the south)
        {
            std::vector<double> sy(size_t(sectors) + 1, 0), sx(size_t(sectors) + 1, 0), count(size_t(sectors) + 1, 0);
            for (int p : landPixels) { const int l = label[size_t(p)]; sx[size_t(l)] += p % W; sy[size_t(l)] += p / W; count[size_t(l)]++; }
            std::vector<int> order;
            for (int l = 1; l <= sectors; l++) if (count[size_t(l)] > 0) order.push_back(l);
            // (round 441: the British Isles made again, its 30 sectors all there, keep the original's own numbers, its
            // points made in that order; numbered from the north they had been the original's in another order, so
            // London's sector 30 was Cornwall)
            // (round 451: a drawn earth keeps the numbers it was drawn with, closed up where one isn't drawn)
            const bool keepNumbers = shape && settings.cut.empty() && (drawn || split || int(order.size()) == SectorCount);
            if (!keepNumbers)
                std::sort(order.begin(), order.end(), [&](int a, int b) {
                    const double ya = sy[size_t(a)] / count[size_t(a)], yb = sy[size_t(b)] / count[size_t(b)];
                    if (ya != yb) return ya < yb;
                    return sx[size_t(a)] / count[size_t(a)] < sx[size_t(b)] / count[size_t(b)];
                });
            std::vector<uint8_t> renumber(size_t(sectors) + 1, 0);
            for (size_t i = 0; i < order.size(); i++) { renumber[size_t(order[i])] = uint8_t(i + 1); g->pointOf[i + 1] = origin[size_t(order[i] - 1)]; }
            for (int p : landPixels) label[size_t(p)] = renumber[label[size_t(p)]];
            sectors = int(order.size());
        }
        g->count = sectors;
        // (round 383) each drawn point's place, by its number (-1 where cut), for the editors' jelly drag
        g->points.assign(size_t(settings.sectors > 0 ? std::max(settings.sectors, int(origin.empty() ? 0 : origin.back() + 1)) : 0), { -1, -1 });
        for (size_t i = 0; i < points.size(); i++)
        {
            if (size_t(origin[i]) >= g->points.size()) g->points.resize(size_t(origin[i]) + 1, { -1, -1 });
            g->points[size_t(origin[i])] = points[i];
        }

        // ---- 3. the sector map: borders where two sectors meet, coastlines where one meets the sea ----
        std::map<std::pair<int, int>, int> pairPixels;
        std::vector<int> coastPixels(size_t(sectors) + 1, 0);
        std::vector<int16_t> pairOf(N, -1);     // a border pixel's: the land pair's index, or 1000 + its coast's sector
        std::vector<std::pair<int, int>> pairList;
        std::map<std::pair<int, int>, int> pairIndex;
        for (int p : landPixels)
        {
            const int a = label[size_t(p)], x = p % W, y = p / W;
            int other = 0;
            bool sea = false;
            for (int dy = -1; dy <= 1; dy++)
                for (int dx = -1; dx <= 1; dx++)
                {
                    const int qx = x + dx, qy = y + dy;
                    if (qx < 0 || qy < 0 || qx >= W || qy >= H) { sea = true; continue; }
                    const int b = label[idx(qx, qy)];
                    if (b == 0) sea = true;
                    else if (b != a && (!other || b < other)) other = b;
                }
            if (other)
            {
                const std::pair<int, int> key{ std::min(a, other), std::max(a, other) };
                auto it = pairIndex.find(key);
                if (it == pairIndex.end()) { it = pairIndex.emplace(key, int(pairList.size())).first; pairList.push_back(key); }
                pairOf[size_t(p)] = int16_t(it->second);
                pairPixels[key]++;
            }
            else if (sea) { pairOf[size_t(p)] = int16_t(1000 + a); coastPixels[size_t(a)]++; }
        }
        // border numbers: the land borders first (sorted by their two sectors), then the coastlines by sector
        std::vector<int> pairBorder(pairList.size(), 0);
        {
            std::vector<int> sorted(pairList.size());
            for (size_t i = 0; i < sorted.size(); i++) sorted[i] = int(i);
            std::sort(sorted.begin(), sorted.end(), [&](int a, int b) { return pairList[size_t(a)] < pairList[size_t(b)]; });
            int next = 1;
            for (int i : sorted) pairBorder[size_t(i)] = next++;
            std::vector<int> coastBorder(size_t(sectors) + 1, 0);
            for (int s = 1; s <= sectors; s++) if (coastPixels[size_t(s)]) coastBorder[size_t(s)] = next++;
            g->sectorMap.assign(N, 0);
            // (round 492) an earth of 30 or fewer keeps HWMHI's values (borders from 32); one of more numbers its
            // borders straight after its sectors, so 50 sectors and their borders fit a byte
            g->borderBase = sectors > SectorCount ? sectors : 31;
            if (next - 1 + g->borderBase > 255)
                std::fprintf(stderr, "earth: %d borders past the sector map's byte; the last share its top value\n", next - 1 + g->borderBase - 255);
            for (int p : landPixels)
            {
                const int k = pairOf[size_t(p)];
                int value = label[size_t(p)];
                if (k >= 1000) value = coastBorder[size_t(k - 1000)] + g->borderBase;
                else if (k >= 0) value = pairBorder[size_t(k)] + g->borderBase;
                g->sectorMap[size_t(p)] = uint8_t(std::min(value, 255));
            }
            for (int s = 0; s <= SectorCapacity; s++) { g->borders[size_t(s)].fill(0); g->neighbours[size_t(s)].fill(-1); }
            std::vector<int> used(size_t(sectors) + 1, 0);
            auto addBorder = [&](int s, int b) { if (used[size_t(s)] < 15) g->borders[size_t(s)][size_t(used[size_t(s)]++)] = b; };
            for (int i : sorted) { addBorder(pairList[size_t(i)].first, pairBorder[size_t(i)]); addBorder(pairList[size_t(i)].second, pairBorder[size_t(i)]); }
            for (int s = 1; s <= sectors; s++) if (coastBorder[size_t(s)]) addBorder(s, coastBorder[size_t(s)]);
        }
        for (const auto& [key, n] : pairPixels)
            if (n >= 8) g->adjacent[size_t(key.first)][size_t(key.second)] = g->adjacent[size_t(key.second)][size_t(key.first)] = true;

        // ---- 4. each sector's bounds, its waypoint (the point farthest inside it), and the coast's ----
        std::vector<uint8_t> feature(N);
        for (size_t i = 0; i < N; i++) feature[i] = g->sectorMap[i] == 0 || g->sectorMap[i] > g->borderBase ? 1 : 0;
        const std::vector<uint16_t> inside = Distance(feature);
        for (size_t i = 0; i < N; i++) feature[i] = land[i];
        const std::vector<uint16_t> offshore = Distance(feature);
        std::vector<std::array<int, 4>> bounds(size_t(sectors) + 1, { W, H, -1, -1 });
        std::vector<std::pair<int, int>> way(size_t(sectors) + 1, { 0, 0 });
        std::vector<int> deepest(size_t(sectors) + 1, -1);
        for (int p : landPixels)
        {
            const int l = label[size_t(p)], x = p % W, y = p / W;
            auto& b = bounds[size_t(l)];
            b[0] = std::min(b[0], x); b[1] = std::min(b[1], y); b[2] = std::max(b[2], x); b[3] = std::max(b[3], y);
            if (g->sectorMap[size_t(p)] == l && inside[size_t(p)] > deepest[size_t(l)]) { deepest[size_t(l)] = inside[size_t(p)]; way[size_t(l)] = { x, y }; }
        }

        // ---- 5. the battle maps each borrows: the homes London's (30) and the Martians' landing (3), landlocked
        // sectors the game's landlocked ones first, the coast's its coastal ones ----
        std::vector<bool> coastal(size_t(sectors) + 1, false);
        for (int s = 1; s <= sectors; s++) coastal[size_t(s)] = coastPixels[size_t(s)] >= 30;
        // the route graph by land, for the homes: the two farthest apart, the southern the Humans'
        auto hops = [&](int from) {
            std::vector<int> d(size_t(sectors) + 1, 999);
            std::vector<int> q{ from };
            d[size_t(from)] = 0;
            for (size_t i = 0; i < q.size(); i++)
                for (int b = 1; b <= sectors; b++)
                    if (g->adjacent[size_t(q[i])][size_t(b)] && d[size_t(b)] > d[size_t(q[i])] + 1) { d[size_t(b)] = d[size_t(q[i])] + 1; q.push_back(b); }
            return d;
        };
        // (a sector no land border reaches: given the land borders of any length, so the land is one graph)
        {
            const auto d = hops(1);
            if (std::any_of(d.begin() + 1, d.end(), [](int v) { return v >= 999; }))
                for (const auto& [key, n] : pairPixels)
                    g->adjacent[size_t(key.first)][size_t(key.second)] = g->adjacent[size_t(key.second)][size_t(key.first)] = true;
        }
        int homeA = 1, homeB = sectors;
        {
            // (round 563) both homes on the mainland, the largest land: never a lone island neither side could build
            // up from (another island had counted as farthest of all)
            const std::vector<bool> mainland = warmap::Mainland(*g);
            int bestHops = -1;
            double bestDist = -1;
            for (int a = 1; a <= sectors; a++)
            {
                if (!mainland[size_t(a)]) continue;
                const auto d = hops(a);
                for (int b = a + 1; b <= sectors; b++)
                {
                    if (!mainland[size_t(b)]) continue;
                    const double dx = way[size_t(a)].first - way[size_t(b)].first, dy = way[size_t(a)].second - way[size_t(b)].second;
                    const double e = dx * dx + dy * dy;
                    const int h = d[size_t(b)] >= 999 ? 50 : d[size_t(b)];     // (another island: as far as any)
                    if (h > bestHops || (h == bestHops && e > bestDist)) { bestHops = h; bestDist = e; homeA = a; homeB = b; }
                }
            }
        }
        g->humanHome = way[size_t(homeA)].second >= way[size_t(homeB)].second ? homeA : homeB;
        g->martianHome = g->humanHome == homeA ? homeB : homeA;
        // (round 441, the owner: "our engines version procedurally generated of the british isles ... the same size and
        // map sort of but generated") the original's shape with its 30 sectors as they are (none cut): numbered as the
        // original's, so the original's homes (London 30, the Grampian Mountains 3), each sector its own battle map and
        // the original's pod sectors
        const bool asOriginal = shape && !drawn && sectors == SectorCount && settings.cut.empty();
        if (asOriginal || split) { g->humanHome = 30; g->martianHome = 3; }     // (round 566: a part keeping the number)
        // (round 453) the homes put by hand: a side's own where it names a sector of this earth; where only one is
        // named and it is the other side's choice, the other side takes the one left
        {
            const int autoH = g->humanHome, autoM = g->martianHome;
            const bool hSet = settings.humanHome >= 1 && settings.humanHome <= sectors;
            const bool mSet = settings.martianHome >= 1 && settings.martianHome <= sectors && settings.martianHome != settings.humanHome;
            int h = hSet ? settings.humanHome : autoH, m = mSet ? settings.martianHome : autoM;
            if (h == m) { if (hSet) m = h == autoM ? autoH : autoM; else h = m == autoH ? autoM : autoH; }
            if (h != m) { g->humanHome = h; g->martianHome = m; }
        }
        {
            // (round 437) the pods' landing sectors as the original's lie round its Martian home: the sectors fewest
            // borders from it (then by number), neither home, as many times round as fills 8 (no rand() drawn)
            const auto d = hops(g->martianHome);
            std::vector<int> closest;
            for (int s = 1; s <= sectors; s++)
                if (s != g->humanHome && s != g->martianHome) closest.push_back(s);
            std::stable_sort(closest.begin(), closest.end(), [&](int a, int b) { return d[size_t(a)] < d[size_t(b)]; });
            if (closest.empty()) closest.push_back(g->martianHome);
            for (size_t i = 0; i < 8; i++) g->podSectors[i] = closest[i % std::min<size_t>(closest.size(), 8)];
            if (asOriginal || split) g->podSectors = OriginalGeography().podSectors;
        }
        {
            const std::set<int> originalLandlocked{ 3, 7, 10, 13, 16, 19, 20, 24 };
            std::vector<int> inland, coast;
            for (int s = 1; s <= SectorCount; s++)
                if (s != 3 && s != 30) (originalLandlocked.count(s) ? inland : coast).push_back(s);
            Rng r(seed, 0x1A4D);
            auto shuffle = [&](std::vector<int>& v) { for (size_t i = v.size(); i > 1; i--) std::swap(v[i - 1], v[size_t(r.Below(int(i)))]); };
            shuffle(inland);
            shuffle(coast);
            g->land.fill(0);
            g->land[size_t(g->humanHome)] = 30;
            g->land[size_t(g->martianHome)] = 3;
            if (asOriginal) for (int s = 1; s <= sectors; s++) g->land[size_t(s)] = s;
            // (round 566) the original broken up: each part its sector's own battle map
            if (split) for (int s = 1; s <= sectors; s++) g->land[size_t(s)] = splitFrom[size_t(s)] ? splitFrom[size_t(s)] : s <= SectorCount ? s : 0;
            // (round 567, V034-PLAN.md 5.9, mapscale=1) dealt by size: the largest sectors first, each the map whose
            // share of the maps' area is nearest its share of the land (the same draws as before otherwise)
            std::vector<int> dealOrder;
            for (int s = 1; s <= sectors; s++) dealOrder.push_back(s);
            std::vector<double> sectorArea(size_t(sectors) + 1, 0);
            double meanSector = 0, meanMap = 0;
            if (settings.mapScale)
            {
                for (int p : landPixels) { const int l = label[size_t(p)]; if (l >= 1 && l <= sectors) sectorArea[size_t(l)] += 1; }
                for (int s = 1; s <= sectors; s++) meanSector += sectorArea[size_t(s)] / sectors;
                for (int o = 1; o <= SectorCount; o++) meanMap += OriginalMapArea(o) / SectorCount;
                std::stable_sort(dealOrder.begin(), dealOrder.end(), [&](int a, int b) { return sectorArea[size_t(a)] > sectorArea[size_t(b)]; });
            }
            for (int s : dealOrder)
            {
                if (g->land[size_t(s)]) continue;
                std::vector<int>& first = coastal[size_t(s)] ? coast : inland;
                std::vector<int>& second = coastal[size_t(s)] ? inland : coast;
                // (round 492) past 30 sectors every original battle map is taken: they're dealt out again
                if (first.empty() && second.empty())
                {
                    for (int o = 1; o <= SectorCount; o++)
                        if (o != 3 && o != 30) (originalLandlocked.count(o) ? inland : coast).push_back(o);
                    shuffle(inland);
                    shuffle(coast);
                }
                std::vector<int>& from = first.empty() ? second : first;
                if (settings.mapScale && meanSector > 0 && meanMap > 0 && sectorArea[size_t(s)] > 0)
                {
                    const double want = std::log(sectorArea[size_t(s)] / meanSector);
                    size_t best = from.size() - 1;
                    double bestOff = 1e18;
                    for (size_t k = from.size(); k-- > 0;)
                    {
                        const double off = std::abs(std::log(OriginalMapArea(from[k]) / meanMap) - want);
                        if (off < bestOff) { bestOff = off; best = k; }
                    }
                    g->land[size_t(s)] = from[best];
                    from.erase(from.begin() + std::ptrdiff_t(best));
                }
                else
                {
                    g->land[size_t(s)] = from.back();
                    from.pop_back();
                }
            }
            // a sector whose borrowed battle map has no sea is landlocked, whatever its coast: boats can't fight there
            for (int s = 1; s <= sectors; s++) g->landlocked[size_t(s)] = !coastal[size_t(s)] || originalLandlocked.count(g->land[size_t(s)]) > 0;
        }

        // the sea waypoints: off the coast nearest the sector's waypoint, at least 15 pixels out
        std::vector<std::pair<int, int>> seaWay(size_t(sectors) + 1, { 0, 0 }), seaWayAny(size_t(sectors) + 1, { 0, 0 });
        {
            std::vector<std::pair<int, int>> nearestCoast(size_t(sectors) + 1, { -1, -1 });
            std::vector<double> nearestD(size_t(sectors) + 1, 1e18);
            for (int p : landPixels)
            {
                const int k = pairOf[size_t(p)];
                if (k < 1000) continue;
                const int s = k - 1000, x = p % W, y = p / W;
                const double dx = x - way[size_t(s)].first, dy = y - way[size_t(s)].second, d = dx * dx + dy * dy;
                if (d < nearestD[size_t(s)]) { nearestD[size_t(s)] = d; nearestCoast[size_t(s)] = { x, y }; }
            }
            for (int s = 1; s <= sectors; s++)
            {
                if (nearestCoast[size_t(s)].first < 0) continue;
                const auto [cx, cy] = nearestCoast[size_t(s)];
                double best = 1e18;
                for (int y = std::max(0, cy - 90); y <= std::min(H - 1, cy + 90); y += 2)
                    for (int x = std::max(0, cx - 90); x <= std::min(W - 1, cx + 90); x += 2)
                    {
                        const size_t i = idx(x, y);
                        if (land[i] || offshore[i] < 45) continue;
                        const double d = double(x - cx) * (x - cx) + double(y - cy) * (y - cy);
                        if (d < best) { best = d; seaWayAny[size_t(s)] = { x, y }; }
                    }
                if (best >= 1e18) g->landlocked[size_t(s)] = true;
                if (!g->landlocked[size_t(s)]) seaWay[size_t(s)] = seaWayAny[size_t(s)];
            }
        }

        for (int s = 0; s <= SectorCapacity; s++) g->info[size_t(s)] = {};
        for (int s = 1; s <= sectors; s++)
        {
            const auto& b = bounds[size_t(s)];
            g->info[size_t(s)].left = b[0]; g->info[size_t(s)].top = b[1]; g->info[size_t(s)].right = b[2]; g->info[size_t(s)].bottom = b[3];
            // (the exe's quirk, kept: a sector's waypoints are in the entry before its own)
            g->info[size_t(s - 1)].ax = way[size_t(s)].first; g->info[size_t(s - 1)].ay = way[size_t(s)].second;
            g->info[size_t(s - 1)].bx = seaWay[size_t(s)].first; g->info[size_t(s - 1)].by = seaWay[size_t(s)].second;
        }

        // ---- 6. the links: over land where two sectors meet, by sea between coasts within reach ----
        auto mostlySea = [&](std::pair<int, int> a, std::pair<int, int> b) {
            const double dx = b.first - a.first, dy = b.second - a.second, len = std::sqrt(dx * dx + dy * dy);
            const int steps = std::max(1, int(len / 4));
            int sea = 0;
            for (int i = 0; i <= steps; i++)
            {
                const int x = a.first + int(dx * i / steps), y = a.second + int(dy * i / steps);
                if (x >= 0 && y >= 0 && x < W && y < H && !land[idx(x, y)]) sea++;
            }
            return double(sea) / (steps + 1);
        };
        std::vector<std::vector<bool>> seaLinked(size_t(sectors) + 1, std::vector<bool>(size_t(sectors) + 1, false));
        for (int a = 1; a <= sectors; a++)
            for (int b = a + 1; b <= sectors; b++)
            {
                if (g->landlocked[size_t(a)] || g->landlocked[size_t(b)]) continue;
                const auto pa = seaWay[size_t(a)], pb = seaWay[size_t(b)];
                const double dx = pa.first - pb.first, dy = pa.second - pb.second;
                if (dx * dx + dy * dy > spacing * spacing * 6.25) continue;
                if (mostlySea(pa, pb) >= (g->adjacent[size_t(a)][size_t(b)] ? 0.6 : 0.85)) seaLinked[size_t(a)][size_t(b)] = seaLinked[size_t(b)][size_t(a)] = true;
            }
        // (round 371, islands) every sector reached: pieces of land that no border or sea route joins are joined by
        // sea, at the nearest pair of coasts; a sector so joined takes the sea even if its borrowed map is inland
        for (int round = 0; round < sectors; round++)
        {
            std::vector<bool> reached(size_t(sectors) + 1, false);
            std::vector<int> q{ 1 };
            reached[1] = true;
            for (size_t i = 0; i < q.size(); i++)
                for (int b = 1; b <= sectors; b++)
                    if (!reached[size_t(b)] && (g->adjacent[size_t(q[i])][size_t(b)] || seaLinked[size_t(q[i])][size_t(b)])) { reached[size_t(b)] = true; q.push_back(b); }
            if (int(q.size()) == sectors) break;
            int bestA = 0, bestB = 0;
            double best = 1e18;
            for (int a = 1; a <= sectors; a++)
                for (int b = 1; b <= sectors; b++)
                {
                    if (!reached[size_t(a)] || reached[size_t(b)] || !seaWayAny[size_t(a)].first || !seaWayAny[size_t(b)].first) continue;
                    const double dx = seaWayAny[size_t(a)].first - seaWayAny[size_t(b)].first, dy = seaWayAny[size_t(a)].second - seaWayAny[size_t(b)].second;
                    if (dx * dx + dy * dy < best) { best = dx * dx + dy * dy; bestA = a; bestB = b; }
                }
            if (!bestA) break;
            for (int s : { bestA, bestB })
                if (g->landlocked[size_t(s)])
                {
                    g->landlocked[size_t(s)] = false;
                    seaWay[size_t(s)] = seaWayAny[size_t(s)];
                    g->info[size_t(s - 1)].bx = seaWay[size_t(s)].first;
                    g->info[size_t(s - 1)].by = seaWay[size_t(s)].second;
                }
            seaLinked[size_t(bestA)][size_t(bestB)] = seaLinked[size_t(bestB)][size_t(bestA)] = true;
        }

        // where a land border crosses: from its middle, a step into each sector
        std::map<std::pair<int, int>, std::pair<int, int>> middle;
        {
            std::map<std::pair<int, int>, std::array<double, 3>> sum;
            for (int p : landPixels)
            {
                const int k = pairOf[size_t(p)];
                if (k < 0 || k >= 1000) continue;
                auto& s = sum[pairList[size_t(k)]];
                s[0] += p % W; s[1] += p / W; s[2] += 1;
            }
            std::map<std::pair<int, int>, double> best;
            for (int p : landPixels)
            {
                const int k = pairOf[size_t(p)];
                if (k < 0 || k >= 1000) continue;
                const auto& key = pairList[size_t(k)];
                const auto& s = sum[key];
                const double dx = p % W - s[0] / s[2], dy = p / W - s[1] / s[2], d = dx * dx + dy * dy;
                auto it = best.find(key);
                if (it == best.end() || d < it->second) { best[key] = d; middle[key] = { p % W, p / W }; }
            }
        }
        auto stepInto = [&](std::pair<int, int> from, int s) {
            const auto w = way[size_t(s)];
            const double dx = w.first - from.first, dy = w.second - from.second, len = std::sqrt(dx * dx + dy * dy);
            for (double t = 20; t < len; t += 4)
            {
                const int x = from.first + int(dx * t / len), y = from.second + int(dy * t / len);
                if (g->sectorMap[idx(x, y)] == s) return std::pair<int, int>{ x, y };
            }
            return w;
        };
        for (int a = 1; a <= sectors; a++)
        {
            std::vector<int> byLandTo, bySeaTo;
            for (int b = 1; b <= sectors; b++)
            {
                if (a == b) continue;
                const bool byLand = g->adjacent[size_t(a)][size_t(b)], bySea = seaLinked[size_t(a)][size_t(b)];
                if (!byLand && !bySea) continue;
                SectorLink l{ a, b, { 0, 0, 0, 0 }, { 0, 0, 0, 0 } };
                if (byLand)
                {
                    auto m = middle.find({ std::min(a, b), std::max(a, b) });
                    const auto mid = m != middle.end() ? m->second : way[size_t(a)];
                    const auto leave = stepInto(mid, a), arrive = stepInto(mid, b);
                    l.land[0] = leave.first; l.land[1] = leave.second; l.land[2] = arrive.first; l.land[3] = arrive.second;
                    byLandTo.push_back(b);
                }
                if (bySea)
                {
                    l.sea[0] = seaWay[size_t(a)].first; l.sea[1] = seaWay[size_t(a)].second;
                    l.sea[2] = seaWay[size_t(b)].first; l.sea[3] = seaWay[size_t(b)].second;
                    if (!byLand) bySeaTo.push_back(b);
                }
                g->links.push_back(l);
                if (a < b) g->routeLinks.push_back({ a, b, (byLand ? 0x0F : 0) | (bySea ? 0x10 : 0) });
            }
            // the route finder's order: round the sector from the east, then the ways only by sea
            auto round = [&](std::vector<int>& v) {
                std::sort(v.begin(), v.end(), [&](int p, int q) {
                    const double ap = PseudoAngle(way[size_t(p)].first - way[size_t(a)].first, way[size_t(p)].second - way[size_t(a)].second);
                    const double aq = PseudoAngle(way[size_t(q)].first - way[size_t(a)].first, way[size_t(q)].second - way[size_t(a)].second);
                    return ap != aq ? ap < aq : p < q;
                });
            };
            round(byLandTo);
            round(bySeaTo);
            size_t n = 0;
            for (int b : byLandTo) if (n < 15) g->neighbours[size_t(a)][n++] = b;
            for (int b : bySeaTo) if (n < 15) g->neighbours[size_t(a)][n++] = b;
        }

        if (std::getenv("WOWENGINE_DEBUG_EARTH"))
        {
            for (int a = 1; a <= sectors; a++)
            {
                int n = 0, adj = 0, pix = 0;
                for (int k = 0; k < 16 && g->neighbours[size_t(a)][size_t(k)] >= 0; k++) n++;
                for (int b = 1; b <= sectors; b++) adj += g->adjacent[size_t(a)][size_t(b)];
                for (int p : landPixels) pix += label[size_t(p)] == a;
                std::fprintf(stderr, "earth debug: sector %d neighbours %d adjacent %d pixels %d way %d,%d\n", a, n, adj, pix, way[size_t(a)].first, way[size_t(a)].second);
            }
        }
        // ---- 7. names, and what the pictures need ----
        {
            Rng r(seed, 0x4A3E);
            std::set<std::string> taken;
            for (int s = 1; s <= sectors; s++)
            {
                std::string n;
                for (int tries = 0; tries < 50 && (n.empty() || taken.count(n)); tries++) n = MakeName(r, !g->landlocked[size_t(s)]);
                taken.insert(n);
                g->names[size_t(s)] = n;
            }
        }
        // (round 441) the British Isles made again keep the original's names (an empty name is the game's, TEXT.ojd)
        if (asOriginal) for (int s = 1; s <= sectors; s++) g->names[size_t(s)].clear();
        // (round 566) broken up: the original's 30 keep their names, the parts past them their made ones
        if (split) for (int s = 1; s <= std::min(sectors, SectorCount); s++) g->names[size_t(s)].clear();
        g->labels = std::move(label);
        g->relief.assign(N, 0);
        float top = threshold;
        for (int p : landPixels) top = std::max(top, elevation[size_t(p)]);
        for (size_t i = 0; i < N; i++)
            g->relief[i] = land[i] ? uint8_t(std::clamp((elevation[i] - threshold) / std::max(1e-6f, top - threshold) * 255.0f, 0.0f, 255.0f))
                                   : real ? uint8_t(std::clamp(-real->metres[i] / 2.0f, 0.0f, 255.0f))     // (round 530: its depth)
                                   : uint8_t(std::min<int>(offshore[i] / 3, 255));
        g->width = W;
        g->height = H;
        g->projection = projection;
        // the mini-map's 100 x 170: the whole earth in it, its shape kept, in the middle
        g->miniScale = std::max(W / 100.0, H / 170.0);
        g->miniX = int((100 - W / g->miniScale) / 2);
        g->miniY = int((170 - H / g->miniScale) / 2);
        g->generated = true;
        return g;
    }
}
