// (round 640) Procedural battle maps: core/ProcMap.h.
#include "core/ProcMap.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <climits>
#include <functional>
#include <map>
#include <queue>

namespace wow::procmap
{
    namespace
    {
        uint64_t Mix(uint64_t z)
        {
            z += 0x9E3779B97F4A7C15ull;
            z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
            z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
            return z ^ (z >> 31);
        }
        double Unit(uint64_t z) { return double(z >> 11) * (1.0 / 9007199254740992.0); }
        double Lattice(uint64_t seed, int x, int y) { return Unit(Mix(seed ^ Mix((uint64_t(uint32_t(x)) << 32) | uint32_t(y)))); }
        double Smooth(uint64_t seed, double x, double y)
        {
            const double fx0 = std::floor(x), fy0 = std::floor(y);
            const int ix = int(fx0), iy = int(fy0);
            const double fx = x - fx0, fy = y - fy0, sx = fx * fx * (3 - 2 * fx), sy = fy * fy * (3 - 2 * fy);
            const double a = Lattice(seed, ix, iy), b = Lattice(seed, ix + 1, iy), c = Lattice(seed, ix, iy + 1), d = Lattice(seed, ix + 1, iy + 1);
            const double t = a + (b - a) * sx, u = c + (d - c) * sx;
            return t + (u - t) * sy;
        }

#include "core/ProcLooks.inc"
    }

    Looks MeasureLooks(const landmaker::Ground& g, int least)
    {
        std::array<std::array<uint32_t, 256>, 16> inside{}, all{};
        for (size_t i = 0; i < g.texels.size() && i < g.cls.size(); i++)
        {
            if (!g.texels[i]) continue;
            const int c = g.cls[i] & 15;
            all[size_t(c)][g.texels[i]]++;
            if (g.cls[i] & 0x80) inside[size_t(c)][g.texels[i]]++;
        }
        Looks out{};
        for (int c = 0; c < 16; c++)
        {
            uint64_t n = 0;
            for (uint32_t k : inside[size_t(c)]) n += k;
            const auto& h = n >= uint64_t(least) ? inside[size_t(c)] : all[size_t(c)];
            std::vector<std::pair<uint32_t, int>> order;
            for (int t = 1; t < 256; t++)
                if (h[size_t(t)]) order.push_back({ h[size_t(t)], t });
            if (order.empty()) continue;
            std::sort(order.begin(), order.end(), [](auto a, auto b) { return a.first != b.first ? a.first > b.first : a.second < b.second; });
            if (order.size() > 16) order.resize(16);
            uint64_t sum = 0;
            for (auto& o : order) sum += o.first;
            Look& l = out[size_t(c)];
            l.count = uint8_t(order.size());
            int given = 0;
            for (size_t k = 0; k < order.size(); k++)
            {
                l.texel[k] = uint8_t(order[k].second);
                l.share[k] = uint16_t(std::min<uint64_t>(65535, uint64_t(order[k].first) * 65536 / sum));
                given += l.share[k];
            }
            // the rounding's remainder to the commonest, so the shares make 65,536 (the last pick never falls short)
            l.share[0] = uint16_t(std::min(65535, int(l.share[0]) + (65536 - given)));
        }
        return out;
    }

    std::span<const Looks> OriginalLooks() { return { MeasuredLooks, std::size(MeasuredLooks) }; }

    std::string LooksSource(const std::vector<Looks>& maps, const std::vector<std::string>& names)
    {
        std::string s = "// (round 640, docs/PROCEDURAL-MAPS.md phase 1) written by `wowdump --mapgen-survey`: each original map's\n"
                        "// ground classes' looks (procmap::MeasureLooks), the texels their inside is painted with and each one's share\n"
                        "// in 65,536ths. Numbers only. Made again by the survey; not edited by hand.\n"
                        "static const Looks MeasuredLooks[] = {\n";
        char buf[64];
        for (size_t m = 0; m < maps.size(); m++)
        {
            s += "    {{   // " + (m < names.size() ? names[m] : std::string("?")) + "\n";
            for (int c = 0; c < 16; c++)
            {
                const Look& l = maps[m][size_t(c)];
                std::snprintf(buf, sizeof buf, "        { %d, {", int(l.count));
                s += buf;
                for (int k = 0; k < 16; k++) { std::snprintf(buf, sizeof buf, "%s%d", k ? "," : " ", int(l.texel[k])); s += buf; }
                s += " }, {";
                for (int k = 0; k < 16; k++) { std::snprintf(buf, sizeof buf, "%s%d", k ? "," : " ", int(l.share[k])); s += buf; }
                std::snprintf(buf, sizeof buf, " } },   // class %d\n", c);
                s += buf;
            }
            s += "    }},\n";
        }
        if (maps.empty()) s += "    {},\n";
        s += "};\n";
        return s;
    }

    Looks Completed(const Looks& in)
    {
        Looks l = in;
        // the classes it takes from, nearest first: water from water, the land's from its commonest grasses
        static const int Order[16][6] = {
            { 1, 2, 3, -1 }, { 2, 3, -1 }, { 1, 3, -1 }, { 2, 1, -1 },
            { 5, 15, 14, -1 }, { 4, 15, 14, -1 }, { 14, 7, 5, 4, -1 }, { 6, 13, 5, 4, -1 },
            { 9, 13, 7, 4, -1 }, { 8, 13, 7, 4, -1 }, { 11, 7, 4, -1 }, { 10, 7, 4, -1 },
            { 13, 7, 5, 4, -1 }, { 12, 7, 5, 4, -1 }, { 6, 15, 5, 4, -1 }, { 5, 4, 14, -1 } };
        for (int c = 0; c < 16; c++)
        {
            if (l[size_t(c)].count) continue;
            for (int k = 0; k < 6 && Order[c][k] >= 0; k++)
                if (in[size_t(Order[c][k])].count) { l[size_t(c)] = in[size_t(Order[c][k])]; break; }
            if (!l[size_t(c)].count) { l[size_t(c)].count = 1; l[size_t(c)].texel[0] = c >= 1 && c <= 3 ? 202 : 9; l[size_t(c)].share[0] = 65535; }
        }
        return l;
    }

    landmaker::Painter PainterFor(const landmaker::Land& land, const Looks& looksIn, uint64_t seed, std::span<const uint8_t> toneIn)
    {
        const int cw = land.width - 1, ch = land.height - 1;
        const Looks looks = Completed(looksIn);
        std::vector<uint8_t> cls(size_t(std::max(0, cw)) * size_t(std::max(0, ch)), 4);
        for (size_t i = 0; i < cls.size() && i < land.atm.size(); i++) cls[i] = land.atm[i] & 15;
        // a cell whose neighbours two cells round are all of its class: painted plainly (its patches shared)
        std::vector<uint8_t> plain(cls.size(), 0);
        for (int r = 0; r < ch; r++)
            for (int c = 0; c < cw; c++)
            {
                const uint8_t k = cls[size_t(r) * size_t(cw) + size_t(c)];
                bool same = true;
                for (int dr = -2; dr <= 2 && same; dr++)
                    for (int dc = -2; dc <= 2 && same; dc++)
                    {
                        const int rr = std::clamp(r + dr, 0, ch - 1), cc = std::clamp(c + dc, 0, cw - 1);
                        same = cls[size_t(rr) * size_t(cw) + size_t(cc)] == k;
                    }
                plain[size_t(r) * size_t(cw) + size_t(c)] = same ? 1 : 0;
            }
        auto classAt = [cls, cw, ch](int c, int r) {
            c = std::clamp(c, 0, cw - 1);
            r = std::clamp(r, 0, ch - 1);
            return cls[size_t(r) * size_t(cw) + size_t(c)];
        };
        auto pick = [looks](int k, uint64_t z) -> uint8_t {
            const Look& l = looks[size_t(k & 15)];
            uint32_t r = uint32_t(z & 0xFFFF), run = 0;
            for (int i = 0; i < l.count; i++)
            {
                run += l.share[i];
                if (r < run) return l.texel[i];
            }
            return l.texel[0];
        };
        // (round 652, mapgen=9) a field's own colour: its look's texel picked by the shares for the field's tone, three
        // pixels in four of it, the rest the mix
        std::vector<uint8_t> tone;
        if (toneIn.size() == cls.size()) tone.assign(toneIn.begin(), toneIn.end());
        auto mainOf = [pick, seed](int k, int t) -> uint8_t { return pick(k, Mix(seed ^ 0x70E6ull ^ (uint64_t(k) << 16) ^ uint64_t(t))); };
        auto toned = [pick, mainOf](int k, int t, uint64_t z) -> uint8_t {
            if (t <= 0 || (k != 6 && k != 14)) return pick(k, z);
            if (Unit(Mix(z ^ 0x70E5ull)) < 0.25) return pick(k, z);
            return mainOf(k, t);
        };
        // the classes whose edges are drawn sharp (water, rock, the impassable, roads, rails, shores): two of the
        // grasses or fields meet in a wide speckled band, the rest in a narrow one
        auto sharp = [](int k) { return (k >= 1 && k <= 3) || (k >= 8 && k <= 13); };
        return [=](double u, double v, double h) -> uint8_t {
            (void)h;
            const int c = std::clamp(int(std::floor(u)), 0, cw - 1), r = std::clamp(int(std::floor(v)), 0, ch - 1);
            const size_t ci = size_t(r) * size_t(cw) + size_t(c);
            // the pixel's place in its cell (its pattern's key), on the pixels' own grid (20 across, 14 down a cell)
            const int qu = std::clamp(int((u - c) * 20.0), 0, 19), qv = std::clamp(int((v - r) * 14.0), 0, 13);
            if (plain[ci])
            {
                const uint64_t variant = Mix(seed ^ (uint64_t(ci) * 0x51ED27ull)) & 3;
                // (a field's: its patches keyed by its colour, not its tone, so fields of one colour share them)
                if (!tone.empty() && tone[ci] && (cls[ci] == 6 || cls[ci] == 14))
                {
                    const uint64_t key = Mix(seed ^ (uint64_t(cls[ci]) << 40) ^ (variant << 32) ^ (uint64_t(mainOf(cls[ci], tone[ci])) << 48) ^ (uint64_t(qu) << 8) ^ uint64_t(qv));
                    return Unit(Mix(key ^ 0x70E5ull)) < 0.25 ? pick(cls[ci], key) : mainOf(cls[ci], tone[ci]);
                }
                return pick(cls[ci], Mix(seed ^ (uint64_t(cls[ci]) << 40) ^ (variant << 32) ^ (uint64_t(qu) << 8) ^ uint64_t(qv)));
            }
            // near a border: how far the place is shaken by what meets there
            bool anySharp = false;
            for (int dr = -1; dr <= 1; dr++)
                for (int dc = -1; dc <= 1; dc++) anySharp |= sharp(classAt(c + dc, r + dr));
            const double reach = anySharp ? 0.35 : 1.35;
            const uint64_t z = Mix(seed ^ 0xB0DE5ull ^ (uint64_t(ci) << 12) ^ (uint64_t(qu) << 4) ^ uint64_t(qv));
            const double wander = (Smooth(seed ^ 0xA11ull, u / 3.0, v / 3.0) - 0.5) * 2.0 * reach;
            const double pu = u + (Unit(z) - 0.5) * 2.0 * reach + wander, pv = v + (Unit(Mix(z)) - 0.5) * 2.0 * reach - wander;
            // the class by the four nearest cells' middles, each weighed by its nearness (so a line of cells drawn
            // diagonally is a smooth band, not steps)
            const double gu = pu - 0.5, gv = pv - 0.5;
            const int c0 = int(std::floor(gu)), r0 = int(std::floor(gv));
            const double fu = gu - c0, fv = gv - r0;
            int ks[4] = { classAt(c0, r0), classAt(c0 + 1, r0), classAt(c0, r0 + 1), classAt(c0 + 1, r0 + 1) };
            const double ws[4] = { (1 - fu) * (1 - fv), fu * (1 - fv), (1 - fu) * fv, fu * fv };
            int best = ks[0];
            double bestW = -1;
            for (int a = 0; a < 4; a++)
            {
                double sum = 0;
                for (int b = 0; b < 4; b++) if (ks[b] == ks[a]) sum += ws[b];
                if (sum > bestW || (sum == bestW && ks[a] < best)) { bestW = sum; best = ks[a]; }
            }
            // a road or a railway (10, 11) only where it has most of the vote: the ATM marks every cell a road crosses,
            // and the original paints it narrower than those cells (about two thirds of a cell)
            if ((best == 10 || best == 11) && bestW < 0.7)
            {
                int other = -1;
                double otherW = -1;
                for (int a = 0; a < 4; a++)
                {
                    if (ks[a] == best) continue;
                    double sum = 0;
                    for (int b = 0; b < 4; b++) if (ks[b] == ks[a]) sum += ws[b];
                    if (sum > otherW) { otherW = sum; other = ks[a]; }
                }
                if (other >= 0) best = other;
            }
            if (!tone.empty())
            {
                // the tone of the nearest of the four cells of the class drawn
                int t = 0;
                double tw = -1;
                const int cs[4][2] = { { c0, r0 }, { c0 + 1, r0 }, { c0, r0 + 1 }, { c0 + 1, r0 + 1 } };
                for (int a = 0; a < 4; a++)
                    if (ks[a] == best && ws[a] > tw)
                    {
                        tw = ws[a];
                        t = tone[size_t(std::clamp(cs[a][1], 0, ch - 1)) * size_t(cw) + size_t(std::clamp(cs[a][0], 0, cw - 1))];
                    }
                if (t) return toned(best, t, Mix(z ^ 0x7E1ull));
            }
            return pick(best, Mix(z ^ 0x7E1ull));
        };
    }
}

// ---- (round 640, docs/PROCEDURAL-MAPS.md phases 3-7, 10) the land itself ----
namespace wow::procmap
{
    namespace
    {
        double Fbm(uint64_t seed, double x, double y, int octaves)
        {
            double sum = 0, amp = 1, total = 0, f = 1;
            for (int o = 0; o < octaves; o++) { sum += amp * Smooth(seed + uint64_t(o) * 7919, x * f, y * f); total += amp; amp *= 0.5; f *= 2; }
            return sum / total;
        }
    }

    Frame FrameOf(std::span<const uint8_t> labels, std::span<const uint8_t> relief, int w, int h, int sector, double aspect, double margin)
    {
        Frame f;
        if (w < 2 || h < 2 || labels.size() < size_t(w) * size_t(h) || sector <= 0) return f;
        int x0 = w, y0 = h, x1 = -1, y1 = -1;
        for (int y = 0; y < h; y++)
            for (int x = 0; x < w; x++)
                if (labels[size_t(y) * size_t(w) + size_t(x)] == sector) { x0 = std::min(x0, x); y0 = std::min(y0, y); x1 = std::max(x1, x); y1 = std::max(y1, y); }
        if (x1 < 0) return f;
        // the sector's box and its margin, widened to the battle map's shape round its middle
        double bw = (x1 - x0 + 1) * margin, bh = (y1 - y0 + 1) * margin;
        aspect = std::clamp(aspect, 0.25, 4.0);
        if (bw / bh < aspect) bw = bh * aspect; else bh = bw / aspect;
        bw = std::max(bw, 8.0);
        bh = std::max(bh, 8.0);
        const double cx = (x0 + x1 + 1) / 2.0, cy = (y0 + y1 + 1) / 2.0;
        f.x0 = int(std::floor(cx - bw / 2));
        f.y0 = int(std::floor(cy - bh / 2));
        f.width = int(std::lround(bw));
        f.height = int(std::lround(bh));
        const size_t n = size_t(f.width) * size_t(f.height);
        f.land.assign(n, 0);
        f.relief.assign(n, 0);
        f.ours.assign(n, 0);
        for (int y = 0; y < f.height; y++)
            for (int x = 0; x < f.width; x++)
            {
                const int ex = f.x0 + x, ey = f.y0 + y;
                if (ex < 0 || ey < 0 || ex >= w || ey >= h) continue;
                const size_t e = size_t(ey) * size_t(w) + size_t(ex), i = size_t(y) * size_t(f.width) + size_t(x);
                f.land[i] = labels[e] != 0;
                f.ours[i] = labels[e] == sector;
                f.relief[i] = e < relief.size() ? relief[e] : 0;
            }
        return f;
    }

    bool Frame::HasRivers() const
    {
        for (uint8_t v : river) if (v) return true;
        return false;
    }

    void AddRivers(Frame& f, std::span<const uint8_t> flow, std::span<const int32_t> down, int w, int h)
    {
        const size_t n = size_t(f.width) * size_t(f.height);
        f.river.assign(n, 0);
        f.riverWay.assign(n, 0);
        if (f.Empty() || w < 1 || h < 1 || flow.size() < size_t(w) * size_t(h) || down.size() < flow.size()) return;
        for (int y = 0; y < f.height; y++)
            for (int x = 0; x < f.width; x++)
            {
                const int ex = f.x0 + x, ey = f.y0 + y;
                if (ex < 0 || ey < 0 || ex >= w || ey >= h) continue;
                const size_t e = size_t(ey) * size_t(w) + size_t(ex), i = size_t(y) * size_t(f.width) + size_t(x);
                if (!flow[e]) continue;
                f.river[i] = flow[e];
                if (down[e] < 0) continue;
                const int dx = int(down[e] % w) - ex, dy = int(down[e] / w) - ey;
                for (int d = 0; d < 8; d++)
                    if (RiverDx[d] == dx && RiverDy[d] == dy) f.riverWay[i] = uint8_t(d + 1);
            }
    }

    void AddTowns(Frame& f, const std::vector<std::array<int, 3>>& places, const std::vector<std::vector<int32_t>>& roads, int w, int h)
    {
        f.places.clear();
        f.roads.clear();
        if (f.Empty() || w < 1 || h < 1) return;
        auto inside = [&](int ex, int ey, int pad) { return ex >= f.x0 - pad && ey >= f.y0 - pad && ex < f.x0 + f.width + pad && ey < f.y0 + f.height + pad; };
        for (const auto& p : places)
            if (inside(p[0], p[1], 0)) f.places.push_back({ p[0] - f.x0 + 0.5, p[1] - f.y0 + 0.5, p[2] });
        for (const auto& road : roads)
        {
            std::vector<std::pair<double, double>> run;
            for (const int32_t i : road)
            {
                if (i < 0 || int64_t(i) >= int64_t(w) * h) continue;
                const int ex = int(i % w), ey = int(i / w);
                if (inside(ex, ey, 1)) run.push_back({ ex - f.x0 + 0.5, ey - f.y0 + 0.5 });
                else if (!run.empty()) { if (run.size() >= 2) f.roads.push_back(std::move(run)); run.clear(); }
            }
            if (run.size() >= 2) f.roads.push_back(std::move(run));
        }
    }

    void AddCover(Frame& f, std::span<const uint8_t> cover, int w, int h)
    {
        f.cover.clear();
        if (f.Empty() || w < 1 || h < 1 || cover.size() < size_t(w) * size_t(h)) return;
        f.cover.assign(size_t(f.width) * size_t(f.height), 0);
        for (int y = 0; y < f.height; y++)
            for (int x = 0; x < f.width; x++)
            {
                const int ex = f.x0 + x, ey = f.y0 + y;
                if (ex >= 0 && ey >= 0 && ex < w && ey < h) f.cover[size_t(y) * size_t(f.width) + size_t(x)] = cover[size_t(ey) * size_t(w) + size_t(ex)];
            }
    }

    void AddRails(Frame& f, const std::vector<std::vector<std::array<double, 2>>>& lines)
    {
        f.rails.clear();
        if (f.Empty()) return;
        auto inside = [&](double ex, double ey) { return ex >= f.x0 - 2 && ey >= f.y0 - 2 && ex <= f.x0 + f.width + 2 && ey <= f.y0 + f.height + 2; };
        for (const auto& line : lines)
        {
            std::vector<std::pair<double, double>> run;
            for (const auto& p : line)
            {
                if (inside(p[0], p[1])) run.push_back({ p[0] - f.x0, p[1] - f.y0 });
                else if (!run.empty()) { if (run.size() >= 2) f.rails.push_back(std::move(run)); run.clear(); }
            }
            if (run.size() >= 2) f.rails.push_back(std::move(run));
        }
    }

    std::vector<std::vector<std::pair<double, double>>> FrameRailsWorld(const Frame& f, int width, int height, int32_t cell)
    {
        std::vector<std::vector<std::pair<double, double>>> out;
        if (f.Empty() || width < 2 || height < 2) return out;
        const double cw = (cell ? cell : 1310982) / 65536.0;
        const double sx = (width - 1) * cw / f.width, sy = (height - 1) * cw / f.height;
        const double lo = 8.0, hiX = (width - 1) * cw - 8.0, hiY = (height - 1) * cw - 8.0;
        auto in = [&](double x, double y) { return x >= lo && y >= lo && x <= hiX && y <= hiY; };
        for (const auto& run : f.rails)
        {
            // the run in world units, cut at the map's edges: each segment clipped (Liang-Barsky), a new piece where it
            // comes back in
            std::vector<std::vector<std::pair<double, double>>> pieces;
            std::vector<std::pair<double, double>> cur;
            for (size_t k = 1; k < run.size(); k++)
            {
                const double ax = run[k - 1].first * sx, ay = run[k - 1].second * sy, bx = run[k].first * sx, by = run[k].second * sy;
                double t0 = 0, t1 = 1;
                const double dx = bx - ax, dy = by - ay;
                const double pp[4] = { -dx, dx, -dy, dy }, qq[4] = { ax - lo, hiX - ax, ay - lo, hiY - ay };
                bool keep = true;
                for (int e = 0; e < 4 && keep; e++)
                {
                    if (pp[e] == 0) { if (qq[e] < 0) keep = false; continue; }
                    const double r = qq[e] / pp[e];
                    if (pp[e] < 0) t0 = std::max(t0, r); else t1 = std::min(t1, r);
                    if (t0 > t1) keep = false;
                }
                if (!keep) { if (cur.size() >= 2) pieces.push_back(cur); cur.clear(); continue; }
                const std::pair<double, double> p0{ ax + dx * t0, ay + dy * t0 }, p1{ ax + dx * t1, ay + dy * t1 };
                if (cur.empty() || std::hypot(cur.back().first - p0.first, cur.back().second - p0.second) > 1e-6)
                {
                    if (cur.size() >= 2) pieces.push_back(cur);
                    cur.clear();
                    cur.push_back(p0);
                }
                cur.push_back(p1);
                if (t1 < 1) { if (cur.size() >= 2) pieces.push_back(cur); cur.clear(); }
            }
            if (cur.size() >= 2) pieces.push_back(cur);
            // each piece's points every 30 world units along it (its ends kept)
            for (const auto& piece : pieces)
            {
                double len = 0;
                for (size_t k = 1; k < piece.size(); k++) len += std::hypot(piece[k].first - piece[k - 1].first, piece[k].second - piece[k - 1].second);
                if (len < 60) continue;
                const int parts = std::max(1, int(std::ceil(len / 30.0)));
                std::vector<std::pair<double, double>> even;
                size_t seg = 1;
                double segStart = 0;
                for (int i = 0; i <= parts; i++)
                {
                    const double want = len * i / parts;
                    while (seg + 1 < piece.size())
                    {
                        const double sl = std::hypot(piece[seg].first - piece[seg - 1].first, piece[seg].second - piece[seg - 1].second);
                        if (segStart + sl >= want) break;
                        segStart += sl;
                        seg++;
                    }
                    const double sl = std::hypot(piece[seg].first - piece[seg - 1].first, piece[seg].second - piece[seg - 1].second);
                    const double t = sl > 0 ? std::clamp((want - segStart) / sl, 0.0, 1.0) : 0.0;
                    even.push_back({ piece[seg - 1].first + (piece[seg].first - piece[seg - 1].first) * t, piece[seg - 1].second + (piece[seg].second - piece[seg - 1].second) * t });
                }
                if (in(even.front().first, even.front().second) || in(even.back().first, even.back().second)) out.push_back(std::move(even));
            }
        }
        return out;
    }

    std::array<double, 16> ClassShares(const landmaker::Land& land)
    {
        std::array<double, 16> s{};
        for (uint8_t a : land.atm) s[a & 15] += 1;
        if (!land.atm.empty()) for (double& v : s) v = v * 100.0 / double(land.atm.size());
        return s;
    }

    const char* MeasureName(int k)
    {
        static const char* const names[MeasureCount] = { "water%", "grass%", "fields%", "rock%", "roads%", "shore%", "trees/1000", "buildings/1000", "mainland%", "slope" };
        return k >= 0 && k < MeasureCount ? names[k] : "?";
    }

    landmaker::Land LandOf(const Terrain& t)
    {
        landmaker::Land l;
        l.width = t.width;
        l.height = t.height;
        l.heights = t.heights;
        l.atm = t.tiles;
        if (t.header[9]) l.cell = int32_t(t.header[9]);
        if (t.header[10]) l.rowStep = int32_t(t.header[10]);
        if (t.header[11]) l.heightScale = int32_t(t.header[11]);
        return l;
    }

    std::array<double, MeasureCount> MeasureMap(const landmaker::Land& land, const std::vector<SceneryObject>& scenery)
    {
        std::array<double, MeasureCount> v{};
        const auto sh = ClassShares(land);
        v[MWater] = sh[1] + sh[2] + sh[3];
        v[MGrass] = sh[4] + sh[5] + sh[7] + sh[15];
        v[MFields] = sh[6] + sh[14];
        v[MRock] = sh[8] + sh[9];
        v[MRoads] = sh[10];
        v[MShore] = sh[12] + sh[13];
        double dry = 0, slope = 0;
        for (uint8_t a : land.atm)
        {
            const int k = a & 15;
            if (k >= 1 && k <= 3) continue;
            dry += 1;
            slope += a >> 4;
        }
        int trees = 0, buildings = 0;
        for (const SceneryObject& o : scenery)
        {
            if (o.type >= 0xD0 && o.type <= 0xDF) trees++;
            if (o.type >= 230 && o.type <= 279 && o.type != 272) buildings++;
        }
        v[MTrees] = dry > 0 ? trees * 1000.0 / dry : 0;
        v[MBuildings] = dry > 0 ? buildings * 1000.0 / dry : 0;
        v[MSlope] = dry > 0 ? slope / dry : 0;
        // the largest piece of dry vertices (side by side)
        const int W = land.width, H = land.height;
        std::vector<int> seen(land.heights.size(), 0);
        size_t best = 0, all = 0;
        for (size_t s0 = 0; s0 < land.heights.size(); s0++)
        {
            if (!land.heights[s0] || seen[s0]) continue;
            std::vector<size_t> qq{ s0 };
            seen[s0] = 1;
            for (size_t k = 0; k < qq.size(); k++)
            {
                const int x = int(qq[k] % size_t(W)), y = int(qq[k] / size_t(W));
                const int nx[4] = { x + 1, x - 1, x, x }, ny[4] = { y, y, y + 1, y - 1 };
                for (int d = 0; d < 4; d++)
                {
                    if (nx[d] < 0 || ny[d] < 0 || nx[d] >= W || ny[d] >= H) continue;
                    const size_t j = size_t(ny[d]) * size_t(W) + size_t(nx[d]);
                    if (land.heights[j] && !seen[j]) { seen[j] = 1; qq.push_back(j); }
                }
            }
            best = std::max(best, qq.size());
            all += qq.size();
        }
        v[MMainLand] = all ? best * 100.0 / double(all) : 0;
        return v;
    }

    Made Make(const Request& q)
    {
        Made m;
        landmaker::Land& L = m.land;
        const int W = std::max(q.width, 16), H = std::max(q.height, 16), CW = W - 1, CH = H - 1;
        L.width = W;
        L.height = H;
        L.cell = q.cell;
        L.rowStep = q.rowStep;
        L.heightScale = q.heightScale;
        const uint64_t seed = Mix(q.seed ^ 0x9C0CEDull);
        auto V = [W](int x, int y) { return size_t(y) * size_t(W) + size_t(x); };
        auto C = [CW](int x, int y) { return size_t(y) * size_t(CW) + size_t(x); };
        const double cellWorld = (q.cell ? q.cell : 1310982) / 65536.0;
        auto toVertex = [&](int wx, int wy) {
            return std::pair<int, int>{ std::clamp(int(std::lround(wx / cellWorld)), 0, W - 1), std::clamp(int(std::lround(wy / cellWorld)), 0, H - 1) };
        };
        // (round 650, docs/PROCEDURAL-MAPS.md phase 14) each stage's time, for the log and wowdump: the clock is only
        // read, never mixed into the map
        auto stageStart = std::chrono::steady_clock::now();
        const auto madeStart = stageStart;
        auto stage = [&](const char* name) {
            const auto now = std::chrono::steady_clock::now();
            m.timings.push_back({ name, std::chrono::duration<double, std::milli>(now - stageStart).count() });
            stageStart = now;
        };

        // ---- phase 4: heights (0-1) and where the land is ----
        std::vector<double> e(size_t(W) * size_t(H));
        std::vector<double> landness(e.size(), 1.0);       // over 0.5: land
        const bool matched = !q.frame.Empty();
        auto frameAt = [&](const std::vector<uint8_t>& layer, double fx, double fy) {
            // bilinear over the frame's pixels (fx, fy the map's fractions)
            const Frame& f = q.frame;
            const double px = std::clamp(fx * f.width - 0.5, 0.0, f.width - 1.0), py = std::clamp(fy * f.height - 0.5, 0.0, f.height - 1.0);
            const int ix = std::min(int(px), f.width - 2), iy = std::min(int(py), f.height - 2);
            const double ax = px - ix, ay = py - iy;
            auto g = [&](int x, int y) { return double(layer[size_t(y) * size_t(f.width) + size_t(x)]); };
            return (g(ix, iy) * (1 - ax) + g(ix + 1, iy) * ax) * (1 - ay) + (g(ix, iy + 1) * (1 - ax) + g(ix + 1, iy + 1) * ax) * ay;
        };
        // a coast of its own (no earth to match): the sea along one side, the side picked by the seed
        // (the side with the fewest land ways in and the most boats' ones; the seed among equals)
        int seaSide = int(Mix(seed ^ 0x5EAull) & 3);
        {
            std::array<double, 4> score{};
            auto weigh = [&](int wx, int wy, double w) {
                const double fx = wx / cellWorld / (W - 1), fy = wy / cellWorld / (H - 1);
                const double d[4] = { fx, 1 - fx, fy, 1 - fy };
                for (int k = 0; k < 4; k++) if (d[k] < 0.3) score[size_t(k)] += w;
            };
            for (const Request::Keep& k : q.keepDry) weigh(k.x, k.y, 1.0);
            for (const auto& [bx, by] : q.boatEntries) weigh(bx, by, -1.5);
            for (int k = 0; k < 4; k++)
            {
                const int side = (int(Mix(seed ^ 0x5EAull) & 3) + k) & 3;
                if (score[size_t(side)] < score[size_t(seaSide)]) seaSide = side;
            }
        }
        const double seaReach = 0.18 + Unit(Mix(seed ^ 0x5EBull)) * 0.17;
        // (mapgen=3, round 642) the ways in and the sites stand on land: the coast drawn round each, a headland about
        // 18 vertices across, so none is left on an island or at the end of a long spit of land
        std::vector<std::pair<int, int>> keepAt;
        if (q.version >= 3)
            for (const Request::Keep& k : q.keepDry) keepAt.push_back(toVertex(k.x, k.y));
        for (int y = 0; y < H; y++)
            for (int x = 0; x < W; x++)
            {
                const double fx = double(x) / (W - 1), fy = double(y) / (H - 1);
                // (mapgen=10, round 653) smoother: the hills in three octaves, not five, and a third of the detail, so
                // the land between the hills lies level as the originals' does rather than rippling everywhere
                const bool smooth10 = q.version >= 10;
                const double hills = Fbm(seed ^ 0x1A2Dull, x / 52.0, y / 52.0, smooth10 ? 3 : 5);
                const double detail = smooth10 ? 0.5 + (Fbm(seed ^ 0xDE7Aull, x / 14.0, y / 14.0, 3) - 0.5) / 3.0 : Fbm(seed ^ 0xDE7Aull, x / 14.0, y / 14.0, 3);
                const double ragged = (Fbm(seed ^ 0xC0A5ull, x / 18.0, y / 18.0, 4) - 0.5) * 0.55;
                double h0, wet;
                if (matched)
                {
                    const double rel = frameAt(q.frame.relief, fx, fy) / 255.0, lnd = frameAt(q.frame.land, fx, fy);
                    h0 = std::clamp(rel * 0.55 + hills * 0.35 + detail * 0.10, 0.0, 1.0);
                    wet = lnd + ragged;
                }
                else
                {
                    h0 = hills * 0.8 + detail * 0.2;
                    wet = 1.0;
                    if (q.coastal)
                    {
                        const double d = seaSide == 0 ? fx : seaSide == 1 ? 1 - fx : seaSide == 2 ? fy : 1 - fy;
                        wet = 0.5 + (d - seaReach) * 2.2 + ragged;
                    }
                    // lakes in the lowest hollows
                    if (hills < 0.24) wet = std::min(wet, 0.5 + (hills - 0.24) * 8.0 + 0.1);
                }
                // (mapgen=9) its edge ragged, 13-24 vertices out, not a round pad
                const double ragHead = q.version >= 9 ? 0.75 + Fbm(seed ^ 0x4EADull, x / 7.0, y / 7.0, 3) * 0.6 : 1.0;
                for (const auto& [kx, ky] : keepAt)
                {
                    const double dk = std::hypot(double(x - kx), double(y - ky)) * ragHead;
                    if (dk < 18) wet = std::max(wet, 0.5 + (18 - dk) * 0.08);
                }
                e[V(x, y)] = h0;
                landness[V(x, y)] = wet;
            }
        // the dry land's heights spread over 4-150 as the originals' gentle maps (round 537's scale)
        double lo = 1e9, hi = -1e9;
        for (size_t i = 0; i < e.size(); i++) if (landness[i] > 0.5) { lo = std::min(lo, e[i]); hi = std::max(hi, e[i]); }
        if (hi <= lo) { lo = 0; hi = 1; }
        L.heights.assign(e.size(), 0);
        for (size_t i = 0; i < e.size(); i++)
            if (landness[i] > 0.5)
            {
                // (mapgen=10, round 653) the height through a curve: the low ground flatter and the hills steeper, as
                // the originals' (a third of their land level, a twentieth steeper than mapgen 9 ever was)
                const double t = (e[i] - lo) / (hi - lo);
                const double shaped = q.version >= 10 ? std::pow(std::clamp(t, 0.0, 1.0), 1.4) : t;
                L.heights[i] = uint8_t(std::clamp(4.0 + shaped * 140.0 * std::min(1.0, (landness[i] - 0.5) * 6.0 + 0.15), 3.0, 255.0));
            }
        // (mapgen=9, round 652) crags: where the earth's cover is rock, ridges raised up to 80 above the land (the
        // originals' rock stands on a few tall, steep ridges; the cover's rock had been painted flat), the cover's rock
        // blurred over ten vertices so a ridge rises from its foot rather than from a pixel's edge
        if (q.version >= 9 && matched && q.frame.cover.size() == size_t(q.frame.width) * size_t(q.frame.height))
        {
            const Frame& f = q.frame;
            std::vector<double> rk(e.size(), 0.0), tmp(e.size(), 0.0);
            for (int y = 0; y < H; y++)
                for (int x = 0; x < W; x++)
                {
                    const int px = std::clamp(int(double(x) / (W - 1) * f.width), 0, f.width - 1), py = std::clamp(int(double(y) / (H - 1) * f.height), 0, f.height - 1);
                    rk[V(x, y)] = f.cover[size_t(py) * size_t(f.width) + size_t(px)] == 4 ? 1.0 : 0.0;     // (warmap::CoverKind rock)
                }
            constexpr int R = 5;
            for (int pass = 0; pass < 2; pass++)
            {
                for (int y = 0; y < H; y++)
                    for (int x = 0; x < W; x++)
                    {
                        double s = 0;
                        for (int d = -R; d <= R; d++) s += rk[V(std::clamp(x + d, 0, W - 1), y)];
                        tmp[V(x, y)] = s / (2 * R + 1);
                    }
                for (int y = 0; y < H; y++)
                    for (int x = 0; x < W; x++)
                    {
                        double s = 0;
                        for (int d = -R; d <= R; d++) s += tmp[V(x, std::clamp(y + d, 0, H - 1))];
                        rk[V(x, y)] = s / (2 * R + 1);
                    }
            }
            for (int y = 0; y < H; y++)
                for (int x = 0; x < W; x++)
                {
                    const size_t i = V(x, y);
                    if (!L.heights[i] || rk[i] <= 0.0) continue;
                    const double ridge = 1.0 - std::abs(2.0 * Fbm(seed ^ 0xC4A6ull, x / 13.0, y / 13.0, 4) - 1.0);
                    const double lift = std::min(1.0, rk[i] * 1.6) * (0.35 + 0.65 * ridge * ridge) * 80.0;
                    L.heights[i] = uint8_t(std::clamp(L.heights[i] + lift, 3.0, 240.0));
                }
        }

        // (mapgen=11, round 654, the owner: "Hills and cliffs first") a few big hills, as the originals' few tall, steep,
        // shaded ones: 2-4 a map, each 14-26 vertices across its foot and 70-120 high, on the highest of 60 places tried
        // (so a matched map's hills stand where the war map's relief is high) clear of the ways in and the bases and the
        // edges; their flanks as steep as vehicles climb (LimitSlopes keeps them so), but on one side, a third of the way
        // round, a scarp three vertices across, slope 6 and 7, crags (class 9 by its slope) no unit is asked to climb.
        // hillFixed marks that scarp, held as it is by LimitSlopes
        std::vector<uint8_t> hillFixed;
        int bigHills = 0;
        if (q.version >= 11)
        {
            hillFixed.assign(e.size(), 0);
            const int count = 2 + int(Mix(seed ^ 0xB16Bull) % 3);
            std::vector<std::array<double, 3>> made;
            for (int k = 0; k < count; k++)
            {
                const uint64_t hz = Mix(seed ^ (0xB16C0ull + uint64_t(k)));
                // (their size by the map's: the originals' are about 200 vertices across; a small map's hills smaller)
                const double scale = std::clamp(std::min(W, H) / 200.0, 0.5, 1.3);
                const double R = (14.0 + Unit(hz) * 12.0) * scale, P = 70.0 + Unit(Mix(hz)) * 50.0;
                int bx = -1, by = -1;
                double best = -1;
                for (int t = 0; t < 60; t++)
                {
                    const uint64_t z = Mix(hz ^ (uint64_t(t) << 20));
                    const double margin = R + 8 * scale;
                    const int x = int(margin + Unit(z) * (W - 2 * margin)), y = int(margin + Unit(Mix(z)) * (H - 2 * margin));
                    if (x < 0 || y < 0 || x >= W || y >= H || !L.heights[V(x, y)]) continue;
                    bool clear = true;
                    for (const auto& [kx, ky] : keepAt) if (std::hypot(double(x - kx), double(y - ky)) < R + 14 * scale) { clear = false; break; }
                    for (const auto& o : made) if (std::hypot(x - o[0], y - o[1]) < R + o[2] + 6) { clear = false; break; }
                    if (!clear) continue;
                    if (e[V(x, y)] > best) { best = e[V(x, y)]; bx = x; by = y; }
                }
                if (bx < 0) continue;
                made.push_back({ double(bx), double(by), R });
                bigHills++;
                const double steepAt = Unit(Mix(hz ^ 0x57EEull)) * 6.283185307179586;
                for (int y = std::max(0, int(by - R - 2)); y <= std::min(H - 1, int(by + R + 2)); y++)
                    for (int x = std::max(0, int(bx - R - 2)); x <= std::min(W - 1, int(bx + R + 2)); x++)
                    {
                        const size_t i = V(x, y);
                        if (!L.heights[i]) continue;
                        const double dx = x - bx, dy = y - by, d = std::hypot(dx, dy), a = std::atan2(dy, dx);
                        // the outline ragged by a noise round it; the steep side a third of the way round, its ends eased
                        const double rag = 0.82 + 0.3 * Fbm(hz ^ 0x4A6ull, std::cos(a) * 2.0 + 7.0, std::sin(a) * 2.0 + 7.0, 2);
                        const double edge = R * rag;
                        double off = std::fabs(std::remainder(a - steepAt, 6.283185307179586));
                        const double wa = std::clamp((1.05 - off) / 0.35, 0.0, 1.0);
                        const double ws = (P / 15.0) * (1.0 - wa) + 3.0 * wa;     // the flank's width
                        const double u = std::clamp((edge - d) / ws, 0.0, 1.0);
                        if (u <= 0) continue;
                        const double top = 0.88 + 0.12 * Fbm(hz ^ 0x70Bull, x / 6.0, y / 6.0, 2);
                        const double lift = P * (u * u * (3 - 2 * u)) * (u >= 1.0 ? top : 1.0);
                        L.heights[i] = uint8_t(std::clamp(L.heights[i] + lift, 3.0, 240.0));
                        if (wa > 0.5 && d > edge - ws - 1.5 && d < edge + 1.5) hillFixed[i] = 1;
                    }
            }
        }

        std::vector<uint8_t> riverV(e.size(), 0), keepV(e.size(), 0), boatV(e.size(), 0), roadC(size_t(CW) * size_t(CH), 0);
        // ---- phase 5: the boats' ways in, sea joined to the edge ----
        auto wetDisc = [&](int vx, int vy, int r) {
            for (int y = std::max(0, vy - r); y <= std::min(H - 1, vy + r); y++)
                for (int x = std::max(0, vx - r); x <= std::min(W - 1, vx + r); x++)
                    if ((x - vx) * (x - vx) + (y - vy) * (y - vy) <= r * r) { L.heights[V(x, y)] = 0; boatV[V(x, y)] = 1; }
        };
        for (const auto& [bx, by] : q.boatEntries)
        {
            auto [vx, vy] = toVertex(bx, by);
            // to the nearest edge, three vertices wide
            const int dl = vx, dr = W - 1 - vx, dt = vy, db = H - 1 - vy, dm = std::min({ dl, dr, dt, db });
            const int sx = dm == dl ? -1 : dm == dr ? 1 : 0, sy = sx ? 0 : dm == dt ? -1 : 1;
            for (int x = vx, y = vy; x >= 0 && y >= 0 && x < W && y < H; x += sx, y += sy) wetDisc(x, y, 2);
            wetDisc(vx, vy, 5);
        }
        // ---- (mapgen=11, round 654) a Martian home as the Grampians: the base on a level ring stepped down to the land ----
        // (the owner: "the same way the original has a special stepped circle in the grampian mountains and the humans a
        // big river") the plateau 4 vertices wider than the base's sites reach (14 at least, a quarter of the map at
        // most), then three rings each 4 vertices across, each 28 lower (slope 5 across a step, which vehicles climb),
        // the land round it eased into the last over 8 vertices. Held by LimitSlopes as they are (hillFixed), kept from
        // the rivers and woods (keepV); the sea under it left the sea
        const auto toV = [&](int wx, int wy) { return toVertex(wx, wy); };
        if (q.version >= 11 && q.capital == 2)
        {
            if (hillFixed.empty()) hillFixed.assign(e.size(), 0);
            const auto [cx, cy] = toV(q.capitalX, q.capitalY);
            const double reach = q.capitalReach / cellWorld;
            const double R0 = std::clamp(reach + 4.0, 14.0, std::min(W, H) / 4.0);
            constexpr int Rings = 3;
            constexpr double Wd = 4.0, Step = 28.0;
            const double Rout = R0 + Rings * Wd;
            double sum = 0;
            int n = 0;
            for (int y = std::max(0, int(cy - Rout - 7)); y <= std::min(H - 1, int(cy + Rout + 7)); y++)
                for (int x = std::max(0, int(cx - Rout - 7)); x <= std::min(W - 1, int(cx + Rout + 7)); x++)
                {
                    const double d = std::hypot(double(x - cx), double(y - cy));
                    if (d > Rout && d <= Rout + 6 && L.heights[V(x, y)]) { sum += L.heights[V(x, y)]; n++; }
                }
            const double base = std::clamp(n ? sum / n : 20.0, 8.0, 200.0 - Rings * Step);
            for (int y = std::max(0, int(cy - Rout - 9)); y <= std::min(H - 1, int(cy + Rout + 9)); y++)
                for (int x = std::max(0, int(cx - Rout - 9)); x <= std::min(W - 1, int(cx + Rout + 9)); x++)
                {
                    const size_t i = V(x, y);
                    const double d = std::hypot(double(x - cx), double(y - cy));
                    uint8_t& hv = L.heights[i];
                    if (d <= R0)
                    {
                        hv = uint8_t(base + Rings * Step);
                        hillFixed[i] = 1;
                        keepV[i] = 1;
                    }
                    else if (d <= Rout)
                    {
                        if (!hv) continue;
                        const int k = std::min(Rings, int(std::ceil((d - R0) / Wd)));
                        hv = uint8_t(base + (Rings - k) * Step);
                        hillFixed[i] = 1;
                        keepV[i] = 1;
                    }
                    else if (d <= Rout + 8 && hv)
                    {
                        const double t = (d - Rout) / 8.0;
                        hv = uint8_t(std::clamp(base * (1 - t) + hv * t, 3.0, 255.0));
                    }
                }
            m.capitalRings = Rings;
        }
        // ---- the places kept dry and gentle: the ways in, the bases' sites ----
        for (const Request::Keep& k : q.keepDry)
        {
            auto [vx, vy] = toVertex(k.x, k.y);
            const int r = std::max(2, k.radius), outer = r + 4;
            double sum = 0;
            int n = 0;
            for (int y = std::max(0, vy - r); y <= std::min(H - 1, vy + r); y++)
                for (int x = std::max(0, vx - r); x <= std::min(W - 1, vx + r); x++) { sum += L.heights[V(x, y)]; n++; }
            const double level = std::max(8.0, n ? sum / n : 8.0);
            for (int y = std::max(0, vy - outer); y <= std::min(H - 1, vy + outer); y++)
                for (int x = std::max(0, vx - outer); x <= std::min(W - 1, vx + outer); x++)
                {
                    const double d = std::sqrt(double((x - vx) * (x - vx) + (y - vy) * (y - vy)));
                    if (d > outer) continue;
                    uint8_t& hv = L.heights[V(x, y)];
                    const double t = d <= r ? 1.0 : 1.0 - (d - r) / (outer - r);
                    hv = uint8_t(std::clamp(hv * (1 - t) + level * t, hv == 0 && t < 0.5 ? 0.0 : 4.0, 255.0));
                    if (d <= r + 1) keepV[V(x, y)] = 1;
                }
        }
        stage("heights");
        // (mapgen=12, round 656) the earth's capital river (flow 4, warmap::RiverFlow's capitalSector: the main stream
        // through the Humans' home, to the sea and up its widest branch), cut after the land is joined (below), as the
        // home's own was in round 654, so the roads bridge it on every map it crosses
        struct Reach { double ax, ay, bx, by, half; };
        std::vector<Reach> thames;
        // ---- phase 5: rivers, down the land from a height to the water or an edge ----
        // (mapgen=5, round 644, phase 2) matching the war map: the earth's own rivers where the frame has them (and no
        // others), each pixel's river a reach to the pixel it runs on to, carved wider downstream and wandering a
        // little; a neighbour's map, made from the same earth, has the same river at their border
        if (q.version >= 5 && matched)
        {
            const Frame& f = q.frame;
            std::vector<Reach> reaches;
            auto vxOf = [&](double px) { return (px + 0.5) / f.width * (W - 1); };
            auto vyOf = [&](double py) { return (py + 0.5) / f.height * (H - 1); };
            if (f.river.size() == size_t(f.width) * size_t(f.height) && f.riverWay.size() == f.river.size())
            {
                std::vector<uint8_t> seen(f.river.size(), 0);
                for (int y = 0; y < f.height; y++)
                    for (int x = 0; x < f.width; x++)
                    {
                        const size_t i = size_t(y) * size_t(f.width) + size_t(x);
                        const int flow = f.river[i];
                        if (!flow) continue;
                        const double half = flow >= 3 ? 3.4 : flow == 2 ? 2.4 : 1.6;
                        double bx = x, by = y;
                        if (const int d = f.riverWay[i]) { bx += RiverDx[d - 1]; by += RiverDy[d - 1]; }
                        if (q.version >= 12 && flow >= 4) thames.push_back({ vxOf(x), vyOf(y), vxOf(bx), vyOf(by), 4.5 });
                        else reaches.push_back({ vxOf(x), vyOf(y), vxOf(bx), vyOf(by), half });
                        if (seen[i]) continue;
                        // a river: its pixels joined (eight ways)
                        m.rivers++;
                        std::vector<size_t> stack{ i };
                        seen[i] = 1;
                        while (!stack.empty())
                        {
                            const size_t c = stack.back();
                            stack.pop_back();
                            const int cx = int(c % size_t(f.width)), cy = int(c / size_t(f.width));
                            for (int d = 0; d < 8; d++)
                            {
                                const int nx = cx + RiverDx[d], ny = cy + RiverDy[d];
                                if (nx < 0 || ny < 0 || nx >= f.width || ny >= f.height) continue;
                                const size_t j = size_t(ny) * size_t(f.width) + size_t(nx);
                                if (f.river[j] && !seen[j]) { seen[j] = 1; stack.push_back(j); }
                            }
                        }
                    }
            }
            // the reaches by blocks of 8 x 8 vertices, each in every block it may touch
            const int B = 8, BW = (W + B - 1) / B, BH = (H + B - 1) / B;
            std::vector<std::vector<uint32_t>> blocks(size_t(BW) * size_t(BH));
            for (uint32_t r = 0; r < reaches.size(); r++)
            {
                const Reach& R = reaches[r];
                const double pad = R.half + 2.0;
                const int bx0 = std::max(0, int(std::floor((std::min(R.ax, R.bx) - pad) / B))), bx1 = std::min(BW - 1, int(std::floor((std::max(R.ax, R.bx) + pad) / B)));
                const int by0 = std::max(0, int(std::floor((std::min(R.ay, R.by) - pad) / B))), by1 = std::min(BH - 1, int(std::floor((std::max(R.ay, R.by) + pad) / B)));
                for (int by = by0; by <= by1; by++)
                    for (int bx = bx0; bx <= bx1; bx++) blocks[size_t(by) * size_t(BW) + size_t(bx)].push_back(r);
            }
            for (int y = 0; y < H; y++)
                for (int x = 0; x < W; x++)
                {
                    const auto& here = blocks[size_t(y / B) * size_t(BW) + size_t(x / B)];
                    if (here.empty() || keepV[V(x, y)]) continue;
                    // the place looked at, shaken by up to a vertex and a half so the river wanders
                    // (mapgen=10, round 653: up to four and a half, broader, so a river running diagonally over many
                    // of the war map's pixels bends rather than running ruler-straight; none at the map's edges, where
                    // a neighbour's map carries it on)
                    double sx = x + (Fbm(seed ^ 0x5177ull, x / 11.0, y / 11.0, 3) - 0.5) * 3.0;
                    double sy = y + (Fbm(seed ^ 0x5178ull, x / 11.0, y / 11.0, 3) - 0.5) * 3.0;
                    if (q.version >= 10)
                    {
                        const double edge = std::clamp(std::min({ x, y, W - 1 - x, H - 1 - y }) / 16.0, 0.0, 1.0);
                        sx = x + ((Fbm(seed ^ 0x5177ull, x / 11.0, y / 11.0, 3) - 0.5) * 3.0 + (Fbm(seed ^ 0x5179ull, x / 24.0, y / 24.0, 2) - 0.5) * 6.0) * edge;
                        sy = y + ((Fbm(seed ^ 0x5178ull, x / 11.0, y / 11.0, 3) - 0.5) * 3.0 + (Fbm(seed ^ 0x517Aull, x / 24.0, y / 24.0, 2) - 0.5) * 6.0) * edge;
                    }
                    // how far outside the nearest river's water (0 or less: in it)
                    double out = 1e9;
                    for (uint32_t r : here)
                    {
                        const Reach& R = reaches[r];
                        const double dx = R.bx - R.ax, dy = R.by - R.ay, len2 = dx * dx + dy * dy;
                        const double t = len2 > 0 ? std::clamp(((sx - R.ax) * dx + (sy - R.ay) * dy) / len2, 0.0, 1.0) : 0.0;
                        const double ex = R.ax + dx * t - sx, ey = R.ay + dy * t - sy;
                        out = std::min(out, std::sqrt(ex * ex + ey * ey) - R.half);
                        if (out <= 0) break;
                    }
                    uint8_t& hv = L.heights[V(x, y)];
                    if (out <= 0) { hv = 0; riverV[V(x, y)] = 1; }
                    // its valley: the land falls gently to the water over seven vertices, not in a cliff
                    else if (hv && out < 7.0) hv = uint8_t(std::min<double>(hv, 5.0 + out * 6.0));
                }
        }
        else
        {
            const int rivers = int("\0\1\1\1\2\2\1\0"[Mix(seed ^ 0x7177ull) & 7]);     // 0-2, one most often
            for (int r = 0; r < rivers; r++)
            {
                const uint64_t rz = Mix(seed ^ (0x7178ull + uint64_t(r)));
                // its way: toward the sea's side on a coast of its own, else a side by the seed; its spring the highest
                // of 40 tries in the third of the map farthest from that side
                const int side = !matched && q.coastal && r == 0 ? seaSide : int((rz >> 3) & 3);
                const int gx = side == 0 ? -1 : side == 1 ? 1 : 0, gy = side == 2 ? -1 : side == 3 ? 1 : 0;
                int sx = W / 2, sy = H / 2, best = -1;
                for (int t = 0; t < 40; t++)
                {
                    const uint64_t z = Mix(rz ^ uint64_t(t));
                    const double a = Unit(z), b = Unit(Mix(z));
                    // along the side: anywhere but the ends; across it: the far third
                    const double along = 0.15 + a * 0.7, across = 0.72 + b * 0.2;
                    int x, y;
                    if (gx) { x = int((gx < 0 ? across : 1 - across) * (W - 1)); y = int(along * (H - 1)); }
                    else { y = int((gy < 0 ? across : 1 - across) * (H - 1)); x = int(along * (W - 1)); }
                    if (L.heights[V(x, y)] > best && !keepV[V(x, y)]) { best = L.heights[V(x, y)]; sx = x; sy = y; }
                }
                const int width = 1 + int((rz >> 40) & 1);
                int x = sx, y = sy, steps = 0;
                while (x > 0 && y > 0 && x < W - 1 && y < H - 1 && steps++ < 4 * (W + H))
                {
                    if (L.heights[V(x, y)] == 0 && !riverV[V(x, y)] && steps > 3) break;   // into the sea or a lake
                    for (int yy = std::max(0, y - width); yy <= std::min(H - 1, y + width); yy++)
                        for (int xx = std::max(0, x - width); xx <= std::min(W - 1, x + width); xx++)
                            if (!keepV[V(xx, yy)] && std::abs(xx - x) + std::abs(yy - y) <= width + 1) { L.heights[V(xx, yy)] = 0; riverV[V(xx, yy)] = 1; }
                    // the next step: down the hills where it can, else on its way; meandering by noise
                    int nx = x + gx, ny = y + gy;
                    double bestScore = 1e18;
                    for (int dy = -1; dy <= 1; dy++)
                        for (int dx = -1; dx <= 1; dx++)
                        {
                            if ((!dx && !dy) || dx * gx + dy * gy < 0) continue;
                            const int ax = x + dx, ay = y + dy;
                            // (mapgen=10: the meander stronger, as the smoother land gives it fewer bends to follow)
                            const double score = e[V(ax, ay)] * 3.0 - (dx * gx + dy * gy) * 0.06 +
                                                 (q.version >= 10 ? Smooth(rz, ax / 7.0, ay / 7.0) * 0.3 : Smooth(rz, ax / 9.0, ay / 9.0) * 0.12);
                            if (score < bestScore) { bestScore = score; nx = ax; ny = ay; }
                        }
                    x = nx;
                    y = ny;
                }
                m.rivers++;
            }
        }
        // ---- (mapgen=3, round 642) each way in and base site on the main land, joined by a broad neck ----
        // A way in or a site the sea or a lake cut off (its place levelled dry above, an island) was joined later by
        // JoinLand's causeway, three cells wide: the arena found a Martian walker stuck on one (REMAINING.md round
        // 641, sector 4 seed 0001), the causeway too narrow and steep for the 3 x 3 cells a vehicle's drive takes. So
        // such a place is joined first by a neck of land nine vertices wide, the shortest way to the main land, its
        // ground running from the place's height to the shore's
        if (q.version >= 3 && !q.keepDry.empty())
        {
            const size_t nv = e.size();
            std::vector<int> piece(nv, -1);
            std::vector<size_t> sizes, queue;
            for (size_t s0 = 0; s0 < nv; s0++)
            {
                if (!L.heights[s0] || piece[s0] >= 0) continue;
                const int id = int(sizes.size());
                queue.assign(1, s0);
                piece[s0] = id;
                for (size_t k = 0; k < queue.size(); k++)
                {
                    const int x = int(queue[k] % size_t(W)), y = int(queue[k] / size_t(W));
                    for (const auto& [dx, dy] : { std::pair<int, int>{ 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } })
                    {
                        const int ax = x + dx, ay = y + dy;
                        if (ax < 0 || ay < 0 || ax >= W || ay >= H) continue;
                        const size_t j = V(ax, ay);
                        if (L.heights[j] && piece[j] < 0) { piece[j] = id; queue.push_back(j); }
                    }
                }
                sizes.push_back(queue.size());
            }
            if (sizes.size() > 1)
            {
                const int mainPiece = int(std::max_element(sizes.begin(), sizes.end()) - sizes.begin());
                // the way from the main land to every vertex (4 ways), and the step it came by
                std::vector<int> from(nv, -2);
                queue.clear();
                for (size_t i = 0; i < nv; i++) if (piece[i] == mainPiece) { from[i] = -1; queue.push_back(i); }
                if (q.version >= 9)
                {
                    // (mapgen=9, round 652) the cheapest way rather than the shortest, each vertex costing 10-40 by a
                    // noise, so a neck wanders as a spit of land does instead of running ruler-straight
                    std::vector<int> cost(nv, INT32_MAX);
                    using Item = std::pair<int, size_t>;
                    std::priority_queue<Item, std::vector<Item>, std::greater<Item>> open;
                    for (size_t i : queue) { cost[i] = 0; open.push({ 0, i }); }
                    while (!open.empty())
                    {
                        const auto [c0, i] = open.top();
                        open.pop();
                        if (c0 != cost[i]) continue;
                        const int x = int(i % size_t(W)), y = int(i / size_t(W));
                        for (const auto& [dx, dy] : { std::pair<int, int>{ 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } })
                        {
                            const int ax = x + dx, ay = y + dy;
                            if (ax < 0 || ay < 0 || ax >= W || ay >= H) continue;
                            const size_t j = V(ax, ay);
                            const int step = 10 + int(Fbm(seed ^ 0x7EC4ull, ax / 10.0, ay / 10.0, 3) * 30.0);
                            if (c0 + step < cost[j]) { cost[j] = c0 + step; from[j] = int(i); open.push({ cost[j], j }); }
                        }
                    }
                    queue.clear();      // (the breadth-first way below then has nothing to do)
                }
                for (size_t k = 0; k < queue.size(); k++)
                {
                    const int x = int(queue[k] % size_t(W)), y = int(queue[k] / size_t(W));
                    for (const auto& [dx, dy] : { std::pair<int, int>{ 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } })
                    {
                        const int ax = x + dx, ay = y + dy;
                        if (ax < 0 || ay < 0 || ax >= W || ay >= H) continue;
                        const size_t j = V(ax, ay);
                        if (from[j] == -2) { from[j] = int(queue[k]); queue.push_back(j); }
                    }
                }
                std::vector<uint8_t> joinedPiece(sizes.size(), 0);
                joinedPiece[size_t(mainPiece)] = 1;
                for (const Request::Keep& k : q.keepDry)
                {
                    auto [vx, vy] = toVertex(k.x, k.y);
                    const int p = piece[V(vx, vy)];
                    if (p < 0 || joinedPiece[size_t(p)]) continue;
                    joinedPiece[size_t(p)] = 1;
                    // the way back to the main land, from the place itself
                    std::vector<size_t> path;
                    for (int i = int(V(vx, vy)); i >= 0; i = from[size_t(i)]) path.push_back(size_t(i));
                    if (path.size() < 2) continue;
                    const double h0 = L.heights[path.front()], h1 = std::max<double>(4, L.heights[path.back()]);
                    for (size_t s1 = 0; s1 < path.size(); s1++)
                    {
                        // (mapgen=9) 3-6 vertices each side along it, not 4 throughout
                        const int Half = q.version >= 9 ? 3 + int(Smooth(seed ^ 0x4A1Full ^ uint64_t(m.necks), double(s1) / 14.0, 0.5) * 4.0) : 4;
                        const int x = int(path[s1] % size_t(W)), y = int(path[s1] / size_t(W));
                        const double t = double(s1) / double(path.size() - 1), level = std::max(4.0, h0 * (1 - t) + h1 * t);
                        for (int yy = std::max(0, y - Half); yy <= std::min(H - 1, y + Half); yy++)
                            for (int xx = std::max(0, x - Half); xx <= std::min(W - 1, x + Half); xx++)
                            {
                                uint8_t& hv = L.heights[V(xx, yy)];     // (a boats' way in kept open)
                                if (!hv && !boatV[V(xx, yy)] && (xx - x) * (xx - x) + (yy - y) * (yy - y) <= Half * Half) { hv = uint8_t(std::lround(level)); riverV[V(xx, yy)] = 0; }
                            }
                    }
                    m.necks++;
                }
            }
        }
        stage("rivers and necks");
        // ---- the shapes made fit to play: one land, banks eased, climbable, drawable ----
        // (mapgen=11, round 654) sea cliffs: the heights before the banks are eased, so a stretch of coast can keep them
        const std::vector<uint8_t> unEased = q.version >= 11 ? L.heights : std::vector<uint8_t>{};
        landmaker::EaseShores(L);
        // (mapgen=11) the held ground (the hills' scarps, a home's ring) not eased: EaseShores knows nothing held
        if (q.version >= 11 && !hillFixed.empty())
            for (size_t i = 0; i < hillFixed.size(); i++)
                if (hillFixed[i] && L.heights[i]) L.heights[i] = std::max(L.heights[i], unEased[i]);
        int cliffCells = 0;
        if (q.version >= 11 && q.coastal)
        {
            // the open sea: water with only water (and no river) seven vertices across round it
            std::vector<uint8_t> open(e.size(), 0);
            for (int y = 3; y < H - 3; y++)
                for (int x = 3; x < W - 3; x++)
                {
                    bool all = true;
                    for (int yy = y - 3; yy <= y + 3 && all; yy++)
                        for (int xx = x - 3; xx <= x + 3; xx++) if (L.heights[V(xx, yy)] || riverV[V(xx, yy)]) { all = false; break; }
                    open[V(x, y)] = all;
                }
            // the land a vertex or two from it (8 ways), on about two fifths of the coast by a noise along it, kept 16
            // vertices from the ways in, the bases and the boats' ways in: the land behind kept at its own height (at
            // least 30) to the water's edge, a cliff face of slope 6 and up, held as it is
            std::vector<uint8_t> nearKeepV(e.size(), 0);
            for (int y = 0; y < H; y++)
                for (int x = 0; x < W; x++)
                    if (keepV[V(x, y)] || boatV[V(x, y)])
                        for (int yy = std::max(0, y - 16); yy <= std::min(H - 1, y + 16); yy += 4)
                            for (int xx = std::max(0, x - 16); xx <= std::min(W - 1, x + 16); xx += 4) nearKeepV[V(xx, yy)] = 1;
            auto nearKept = [&](int x, int y) {
                for (int yy = std::max(0, y - 3); yy <= std::min(H - 1, y + 3); yy++)
                    for (int xx = std::max(0, x - 3); xx <= std::min(W - 1, x + 3); xx++) if (nearKeepV[V(xx, yy)]) return true;
                return false;
            };
            if (hillFixed.empty()) hillFixed.assign(e.size(), 0);
            for (int y = 1; y < H - 1; y++)
                for (int x = 1; x < W - 1; x++)
                {
                    const size_t i = V(x, y);
                    if (!L.heights[i]) continue;
                    int seaAt = 0;
                    for (int r = 1; r <= 2 && !seaAt; r++)
                        for (int yy = std::max(0, y - r); yy <= std::min(H - 1, y + r) && !seaAt; yy++)
                            for (int xx = std::max(0, x - r); xx <= std::min(W - 1, x + r); xx++)
                                if (!L.heights[V(xx, yy)] && !riverV[V(xx, yy)])
                                {
                                    // a water vertex of the open sea's, or beside it
                                    bool sea = false;
                                    for (int y2 = std::max(0, yy - 3); y2 <= std::min(H - 1, yy + 3) && !sea; y2++)
                                        for (int x2 = std::max(0, xx - 3); x2 <= std::min(W - 1, xx + 3); x2++) if (open[V(x2, y2)]) { sea = true; break; }
                                    if (sea) { seaAt = r; break; }
                                }
                    if (!seaAt) continue;
                    if (Fbm(seed ^ 0xC11Full, x / 22.0, y / 22.0, 2) < 0.56 || nearKept(x, y)) continue;
                    const uint8_t want = uint8_t(std::clamp<int>(std::max<int>(unEased[i], 30 + int(Fbm(seed ^ 0xC120ull, x / 9.0, y / 9.0, 2) * 30.0)), 30, 120));
                    L.heights[i] = std::max(L.heights[i], want);
                    hillFixed[i] = 1;
                    cliffCells++;
                }
        }
        L.atm.assign(size_t(CW) * size_t(CH), 4);
        auto wetCell = [&](int x, int y) { return !L.heights[V(x, y)] && !L.heights[V(x + 1, y)] && !L.heights[V(x, y + 1)] && !L.heights[V(x + 1, y + 1)]; };
        auto redoAtm = [&]() {
            for (int y = 0; y < CH; y++)
                for (int x = 0; x < CW; x++) L.atm[C(x, y)] = wetCell(x, y) ? 1 : 4;
        };
        redoAtm();
        m.joined = landmaker::JoinLand(L);
        // ---- (mapgen=11, round 654) a Human home as London: a broad river past the capital ----
        // The Thames' width (nine vertices), on the side of the HQ its base reaches least toward (of 16 ways round), its
        // near bank five vertices past the base's farthest site that way, so the base stands on one bank with the HQ by
        // the water; across the map edge to edge, bending away from the base either side as the Thames round
        // Westminster. A matched map's river there may not go on onto its neighbours' (a capital's own). Cut once the
        // land is joined (JoinLand), so it parts the land as the Thames does: the roads cross it on bridges (or fords)
        // below, not on JoinLand's causeways.
        // (mapgen=12, round 656, the owner: "Carry London river on"; "just make sure things are still fairly random,
        // there is just a nice place for the home bases to go") on a map matching its earth the Thames is the earth's
        // own (its course the earth's drainage, so each earth's its own), carried on over every map it crosses; on the
        // home's map it bends round the base (each point of its course within the base's reach and a bank of it pushed
        // out to that distance, none within 16 vertices of the map's edge, where a neighbour's map carries it on)
        if (q.version >= 12 && !thames.empty())
        {
            std::vector<Reach> course = thames;
            if (q.capital == 1)
            {
                const auto [hx, hy] = toVertex(q.capitalX, q.capitalY);
                const double clear = q.capitalReach / cellWorld + 2.0 + 4.5 + 4.0;
                auto push = [&](double& px, double& py) {
                    const double edge = std::clamp(std::min({ px, py, W - 1 - px, H - 1 - py }) / 16.0 - 1.0, 0.0, 1.0);
                    const double dx = px - hx, dy = py - hy, d = std::hypot(dx, dy);
                    if (d >= clear || edge <= 0) return;
                    const double ux = d > 1e-6 ? dx / d : 1.0, uy = d > 1e-6 ? dy / d : 0.0;
                    px += (hx + ux * clear - px) * edge;
                    py += (hy + uy * clear - py) * edge;
                };
                for (Reach& R : course) { push(R.ax, R.ay); push(R.bx, R.by); }
            }
            std::vector<double> dist(e.size(), 1e9);
            for (const Reach& R : course)
            {
                const double pad = R.half + 7.0;
                const int x0 = std::max(0, int(std::floor(std::min(R.ax, R.bx) - pad))), x1 = std::min(W - 1, int(std::ceil(std::max(R.ax, R.bx) + pad)));
                const int y0 = std::max(0, int(std::floor(std::min(R.ay, R.by) - pad))), y1 = std::min(H - 1, int(std::ceil(std::max(R.ay, R.by) + pad)));
                const double dx = R.bx - R.ax, dy = R.by - R.ay, len2 = dx * dx + dy * dy;
                for (int y = y0; y <= y1; y++)
                    for (int x = x0; x <= x1; x++)
                    {
                        // shaken a little, as the other rivers (none at the edges)
                        const double edge = std::clamp(std::min({ x, y, W - 1 - x, H - 1 - y }) / 16.0, 0.0, 1.0);
                        const double sx = x + (Fbm(seed ^ 0x5177ull, x / 11.0, y / 11.0, 3) - 0.5) * 3.0 * edge;
                        const double sy = y + (Fbm(seed ^ 0x5178ull, x / 11.0, y / 11.0, 3) - 0.5) * 3.0 * edge;
                        const double t = len2 > 0 ? std::clamp(((sx - R.ax) * dx + (sy - R.ay) * dy) / len2, 0.0, 1.0) : 0.0;
                        const double out = std::hypot(R.ax + dx * t - sx, R.ay + dy * t - sy) - R.half;
                        double& dv = dist[V(x, y)];
                        if (out < dv) dv = out;
                    }
            }
            for (size_t i = 0; i < e.size(); i++)
            {
                if (keepV[i] || dist[i] >= 7.0) continue;
                uint8_t& hv = L.heights[i];
                if (dist[i] <= 0) { if (hv || !riverV[i]) m.capitalRiver++; hv = 0; riverV[i] = 1; }
                else if (hv) hv = uint8_t(std::min<double>(hv, 5.0 + dist[i] * 6.0));
            }
        }
        else if (q.version >= 11 && q.capital == 1)
        {
            const auto [hx, hy] = toVertex(q.capitalX, q.capitalY);
            const double reach = q.capitalReach / cellWorld + 2.0;
            std::vector<std::pair<double, double>> base;
            for (const auto& st : q.sites)
            {
                const auto [sx, sy] = toVertex(st[0], st[1]);
                if (std::hypot(double(sx - hx), double(sy - hy)) <= reach) base.push_back({ double(sx), double(sy) });
            }
            constexpr double Half = 4.5;
            // each way scored by the land a strip 24 vertices wide along the river's course has (so it runs through the
            // land, not along a coast cutting a sliver off), less a little for the farther bank
            double bestD = 1e9, bestScore = -1e9, nx = 0, ny = 0;
            const int first = int(Mix(seed ^ 0x7A3E5ull) % 16);
            for (int k = 0; k < 16; k++)
            {
                const double a = 6.283185307179586 * ((first + k) % 16) / 16.0, ux = std::cos(a), uy = std::sin(a);
                double D = 8.0;
                for (const auto& [sx, sy] : base) D = std::max(D, (sx - hx) * ux + (sy - hy) * uy + 6.0);
                const double px = hx + ux * (D + Half), py = hy + uy * (D + Half);
                if (px < Half + 3 || py < Half + 3 || px > W - Half - 4 || py > H - Half - 4) continue;
                int dry = 0, all = 0;
                for (double t = -(W + H); t <= W + H; t += 3)
                    for (double o = -12; o <= 12; o += 4)
                    {
                        const int x = int(std::lround(px - uy * t + ux * o)), y = int(std::lround(py + ux * t + uy * o));
                        if (x < 0 || y < 0 || x >= W || y >= H) continue;
                        all++;
                        if (L.heights[V(x, y)] && !riverV[V(x, y)]) dry++;
                    }
                const double score = (all ? double(dry) / all : 0.0) - D / 400.0;
                if (score > bestScore + 1e-9) { bestScore = score; bestD = D; nx = ux; ny = uy; }
            }
            if (bestD < 1e8)
            {
                const double cx0 = hx + nx * (bestD + Half), cy0 = hy + ny * (bestD + Half), ux = -ny, uy = nx;
                const double phase = Unit(Mix(seed ^ 0x7A3E6ull)) * 6.283185307179586;
                std::vector<double> dist(e.size(), 1e9);
                const double reachOut = Half + 7.0;
                for (double t = -(W + H); t <= W + H; t += 0.5)
                {
                    // away from the base near it, winding either way farther off (the Thames' loops)
                    const double ramp = std::min(1.0, std::fabs(t) / 25.0);
                    const double bend = 8.0 * ramp * ramp + 9.0 * std::sin(t / 21.0 + phase) * std::min(1.0, std::max(0.0, std::fabs(t) - 20.0) / 20.0);
                    const double px = cx0 + ux * t + nx * bend, py = cy0 + uy * t + ny * bend;
                    if (px < -reachOut || py < -reachOut || px > W + reachOut || py > H + reachOut) continue;
                    for (int y = std::max(0, int(py - reachOut)); y <= std::min(H - 1, int(py + reachOut) + 1); y++)
                        for (int x = std::max(0, int(px - reachOut)); x <= std::min(W - 1, int(px + reachOut) + 1); x++)
                        {
                            const double d = std::hypot(x - px, y - py);
                            double& dv = dist[V(x, y)];
                            if (d < dv) dv = d;
                        }
                }
                for (size_t i = 0; i < e.size(); i++)
                {
                    if (keepV[i] || dist[i] >= reachOut) continue;
                    uint8_t& hv = L.heights[i];
                    if (dist[i] <= Half) { if (hv || !riverV[i]) m.capitalRiver++; hv = 0; riverV[i] = 1; }
                    else if (hv) hv = uint8_t(std::min<double>(hv, 5.0 + (dist[i] - Half) * 6.0));
                }
                if (m.capitalRiver) m.rivers++;
            }
        }
        // (mapgen=11) the big hills' scarps, the capital's ring and the sea cliffs held as they are
        landmaker::LimitSlopes(L, q.version >= 11 && !hillFixed.empty() ? &hillFixed : nullptr);
        landmaker::FitDrawable(L, L.heightScale, L.rowStep);

        stage("fitted");
        // ---- phase 7: roads, between the ways in and the bases, the cheapest way (round the hills, a ford over a river) ----
        // (mapgen=6, round 645, phase 2) matching the war map: first the earth's own roads under it, along their
        // course (a little shaken), about two cells wide; the ways in and the bases are joined to them below
        const bool earthTowns = q.version >= 6 && matched;
        if (earthTowns && !q.frame.roads.empty())
        {
            const Frame& f = q.frame;
            auto cx = [&](double px) { return px / f.width * CW; };
            auto cy = [&](double py) { return py / f.height * CH; };
            for (const auto& run : f.roads)
                for (size_t k = 1; k < run.size(); k++)
                {
                    const double ax = cx(run[k - 1].first), ay = cy(run[k - 1].second), bx = cx(run[k].first), by = cy(run[k].second);
                    const double len2 = (bx - ax) * (bx - ax) + (by - ay) * (by - ay);
                    for (int y = std::max(0, int(std::min(ay, by)) - 4); y <= std::min(CH - 1, int(std::max(ay, by)) + 4); y++)
                        for (int x = std::max(0, int(std::min(ax, bx)) - 4); x <= std::min(CW - 1, int(std::max(ax, bx)) + 4); x++)
                        {
                            if (roadC[C(x, y)]) continue;
                            const double px = x + 0.5 + (Fbm(seed ^ 0x40A1ull, x / 13.0, y / 13.0, 3) - 0.5) * 3.0;
                            const double py = y + 0.5 + (Fbm(seed ^ 0x40A2ull, x / 13.0, y / 13.0, 3) - 0.5) * 3.0;
                            const double t = len2 > 0 ? std::clamp(((px - ax) * (bx - ax) + (py - ay) * (by - ay)) / len2, 0.0, 1.0) : 0.0;
                            if (std::hypot(px - (ax + (bx - ax) * t), py - (ay + (by - ay) * t)) > 1.0) continue;
                            // over a river (a bridge or a ford below), never into the sea
                            if (wetCell(x, y) && !riverV[V(x, y)] && !riverV[V(x + 1, y + 1)] && !riverV[V(x + 1, y)] && !riverV[V(x, y + 1)]) continue;
                            roadC[C(x, y)] = 1;
                            m.roads++;
                        }
                }
        }
        if (q.roadEnds.size() >= 2)
        {
            std::vector<std::pair<int, int>> ends;
            for (const auto& [wx, wy] : q.roadEnds)
            {
                auto [vx, vy] = toVertex(wx, wy);
                ends.push_back({ std::clamp(vx, 0, CW - 1), std::clamp(vy, 0, CH - 1) });
            }
            std::vector<uint8_t> joined(ends.size(), 0);
            joined[0] = 1;
            std::vector<double> cost(roadC.size());
            for (int y = 0; y < CH; y++)
                for (int x = 0; x < CW; x++)
                {
                    const int a = L.heights[V(x, y)], b = L.heights[V(x + 1, y)], c = L.heights[V(x, y + 1)], d = L.heights[V(x + 1, y + 1)];
                    const int rise = std::max({ a, b, c, d }) - std::min({ a, b, c, d });
                    const double rock = Fbm(seed ^ 0x40CCull, x / 11.0, y / 11.0, 3);
                    cost[C(x, y)] = wetCell(x, y) ? 30.0 : 1.0 + rise * 0.35 + Smooth(seed ^ 0x40ADull, x / 7.0, y / 7.0) * 0.6 + (rock > 0.64 ? 12.0 : 0.0);
                }
            for (size_t k = 1; k < ends.size(); k++)
            {
                // from each end not yet on the roads to the roads (Dijkstra from the roads laid so far and the first end)
                std::vector<double> dist(roadC.size(), 1e18);
                std::vector<int> from(roadC.size(), -1);
                using Q = std::pair<double, int>;
                std::vector<Q> heap;
                auto push = [&](double d, int i) { heap.push_back({ -d, i }); std::push_heap(heap.begin(), heap.end()); };
                for (size_t i = 0; i < roadC.size(); i++) if (roadC[i]) { dist[i] = 0; push(0, int(i)); }
                const size_t s0 = C(ends[0].first, ends[0].second);
                dist[s0] = 0;
                push(0, int(s0));
                const size_t target = C(ends[k].first, ends[k].second);
                while (!heap.empty())
                {
                    std::pop_heap(heap.begin(), heap.end());
                    const auto [nd, i] = heap.back();
                    heap.pop_back();
                    if (-nd > dist[size_t(i)]) continue;
                    if (size_t(i) == target) break;
                    const int x = i % CW, y = i / CW;
                    static const int dx8[8] = { 1, -1, 0, 0, 1, 1, -1, -1 }, dy8[8] = { 0, 0, 1, -1, 1, -1, 1, -1 };
                    for (int d = 0; d < 8; d++)
                    {
                        const int ax = x + dx8[d], ay = y + dy8[d];
                        if (ax < 0 || ay < 0 || ax >= CW || ay >= CH) continue;
                        const size_t j = C(ax, ay);
                        const double step = cost[j] * (d < 4 ? 1.0 : 1.4142);
                        if (dist[size_t(i)] + step < dist[j]) { dist[j] = dist[size_t(i)] + step; from[j] = i; push(dist[j], int(j)); }
                    }
                }
                if (dist[target] >= 1e17) continue;
                for (int i = int(target); i >= 0 && !roadC[size_t(i)]; i = from[size_t(i)])
                {
                    roadC[size_t(i)] = 1;
                    m.roads++;
                    if (size_t(i) == s0) break;
                }
                roadC[s0] = 1;
            }
            // about two cells wide, as the originals' are (their ATMs mark every cell a road crosses: 4.1% of all cells)
            {
                const std::vector<uint8_t> narrow = roadC;
                for (int y = 0; y < CH; y++)
                    for (int x = 0; x < CW; x++)
                        if (narrow[C(x, y)])
                        {
                            if (x + 1 < CW && !roadC[C(x + 1, y)]) { roadC[C(x + 1, y)] = 1; m.roads++; }
                            if (y + 1 < CH && !roadC[C(x, y + 1)]) { roadC[C(x, y + 1)] = 1; m.roads++; }
                        }
            }
            // a road over water: a ford, the ground raised under it (mapgen=2: a bridge where it's short, below)
            if (q.version < 2)
            for (int y = 0; y < CH; y++)
                for (int x = 0; x < CW; x++)
                    if (roadC[C(x, y)] && wetCell(x, y))
                        for (int dy = 0; dy <= 1; dy++)
                            for (int dx = 0; dx <= 1; dx++) { uint8_t& hv = L.heights[V(x + dx, y + dy)]; hv = std::max<uint8_t>(hv, 3); }
            // its ground made level across: a corner differs from the road's other corners by at most a little
            // (mapgen=11: the hills' scarps, the ring and the cliffs held still, but where a road crosses them)
            if (q.version >= 11 && !hillFixed.empty())
            {
                for (int y = 0; y < CH; y++)
                    for (int x = 0; x < CW; x++)
                        if (roadC[C(x, y)])
                            for (int dy = 0; dy <= 1; dy++)
                                for (int dx = 0; dx <= 1; dx++) hillFixed[V(x + dx, y + dy)] = 0;
                landmaker::LimitSlopes(L, &hillFixed);
            }
            else landmaker::LimitSlopes(L);
        }

        stage("roads");
        // ---- phase 8 (mapgen=2, round 641): settlements, laid out by rules rather than copied ----
        // Farms, villages and at most one town, each on flat dry ground by the roads: their streets (class 10, two
        // cells wide, a town's a grid), their buildings beside the streets at the spacing the originals' have (each
        // type's footprint its model's radius, wowdump --mapgen-buildings), the ground levelled under each, a town's
        // lots paved and its streets lit; then the landmarks (a lighthouse on the coast, a water mill by a river, a
        // windmill on a hill, standing stones, a manor, an abbey or a castle).
        std::vector<uint8_t> settleC(roadC.size(), 0);      // 1 a building's ground (grass, no trees), 2 paved
        std::vector<std::pair<double, double>> centres;     // the settlements' middles (cells), kept clear of woods
        std::vector<double> centreR;
        // (mapgen=3, round 642) the railways' cells: within 4.5 cells of a line's middle (the bed the battle map grades
        // is 3 each side, BattleMap::MadeRailBed), kept clear of buildings and woods
        std::vector<uint8_t> railC;
        // (mapgen=3, round 642) the sea: the wet cells joined to the map's edge (the docks', filled when first wanted)
        std::vector<uint8_t> seaC;
        if (q.version >= 3 && !q.rails.empty())
        {
            railC.assign(roadC.size(), 0);
            constexpr double Reach = 4.5;
            for (const auto& line : q.rails)
                for (size_t i = 1; i < line.size(); i++)
                {
                    const double ax = line[i - 1].first / cellWorld, ay = line[i - 1].second / cellWorld;
                    const double bx = line[i].first / cellWorld, by = line[i].second / cellWorld;
                    const double len2 = (bx - ax) * (bx - ax) + (by - ay) * (by - ay);
                    for (int y = std::max(0, int(std::min(ay, by) - Reach - 1)); y <= std::min(CH - 1, int(std::max(ay, by) + Reach + 1)); y++)
                        for (int x = std::max(0, int(std::min(ax, bx) - Reach - 1)); x <= std::min(CW - 1, int(std::max(ax, bx) + Reach + 1)); x++)
                        {
                            const double px = x + 0.5, py = y + 0.5;
                            const double t = len2 > 0 ? std::clamp(((px - ax) * (bx - ax) + (py - ay) * (by - ay)) / len2, 0.0, 1.0) : 0.0;
                            if (std::hypot(px - (ax + (bx - ax) * t), py - (ay + (by - ay) * t)) <= Reach) railC[C(x, y)] = 1;
                        }
                }
        }
        if (q.version >= 2)
        {
            struct Placed { double x, y, r; int type; };
            std::vector<Placed> placed;
            // each type's footprint (cells): its model's radius as the battle map takes it
            auto radiusOf = [](int type) {
                switch (type)
                {
                case 230: return 2.6; case 231: return 2.9; case 232: return 2.6; case 233: return 2.9; case 234: return 2.0;
                case 235: return 2.2; case 236: return 4.6; case 237: return 1.5; case 238: return 2.2; case 239: return 3.6;
                case 240: return 4.2; case 241: return 6.4; case 242: return 3.6; case 243: return 1.7; case 244: return 2.9;
                case 245: return 0.9; case 246: return 3.4; case 247: return 2.4; case 249: return 1.1; case 250: return 5.7;
                case 251: case 252: return 3.0; case 254: return 2.7; case 255: return 3.9; case 256: return 4.3; case 257: return 0.5;
                case 268: case 269: return 2.0; case 270: case 271: return 1.9;
                case 274: return 0.7; case 275: return 1.2; case 276: return 0.5; case 277: return 0.6; case 279: return 0.7;
                default: return 1.0;
                }
            };
            // the cells' distance from the roads (8 ways, over dry land only)
            std::vector<int> roadDist(roadC.size(), 1 << 20);
            auto fillRoadDist = [&]() {
                std::fill(roadDist.begin(), roadDist.end(), 1 << 20);
                std::vector<int> queue;
                for (size_t i = 0; i < roadC.size(); i++) if (roadC[i]) { roadDist[i] = 0; queue.push_back(int(i)); }
                for (size_t h = 0; h < queue.size(); h++)
                {
                    const int i = queue[h], x = i % CW, y = i / CW;
                    for (int dy = -1; dy <= 1; dy++)
                        for (int dx = -1; dx <= 1; dx++)
                        {
                            const int ax = x + dx, ay = y + dy;
                            if (ax < 0 || ay < 0 || ax >= CW || ay >= CH || wetCell(ax, ay)) continue;
                            int& d = roadDist[C(ax, ay)];
                            if (d > roadDist[size_t(i)] + 1) { d = roadDist[size_t(i)] + 1; queue.push_back(int(C(ax, ay))); }
                        }
                }
            };
            fillRoadDist();
            auto nearKeep = [&](double cx, double cy, double r) {
                for (int y = std::max(0, int(cy - r - 1)); y <= std::min(H - 1, int(cy + r + 1)); y++)
                    for (int x = std::max(0, int(cx - r - 1)); x <= std::min(W - 1, int(cx + r + 1)); x++)
                        if (keepV[V(x, y)] && std::hypot(x - cx, y - cy) <= r + 1) return true;
                return false;
            };
            auto heightRange = [&](double cx, double cy, double r) {
                int lo = 255, hi = 0;
                for (int y = std::max(0, int(cy - r)); y <= std::min(H - 1, int(cy + r) + 1); y++)
                    for (int x = std::max(0, int(cx - r)); x <= std::min(W - 1, int(cx + r) + 1); x++)
                        if (std::hypot(x - cx, y - cy) <= r + 0.5) { lo = std::min<int>(lo, L.heights[V(x, y)]); hi = std::max<int>(hi, L.heights[V(x, y)]); }
                return hi - lo;
            };
            // a building's place is free: on the map, dry, off the streets, clear of the ways in and the others
            auto fits = [&](double cx, double cy, double r, double sepMul, double sepLeast, int maxRange, bool offRoad) {
                if (cx < r + 3 || cy < r + 3 || cx > CW - r - 3 || cy > CH - r - 3) return false;
                for (const Placed& p : placed)
                    if (std::hypot(p.x - cx, p.y - cy) < std::max((p.r + r) * sepMul, sepLeast)) return false;
                for (int y = int(cy - r - 1); y <= int(cy + r + 1); y++)
                    for (int x = int(cx - r - 1); x <= int(cx + r + 1); x++)
                    {
                        if (x < 0 || y < 0 || x >= CW || y >= CH) return false;
                        const double d = std::hypot(x + 0.5 - cx, y + 0.5 - cy);
                        if (d <= r + 0.5 && wetCell(x, y)) return false;
                        if (offRoad && d < r * 0.9 + 0.5 && roadC[C(x, y)]) return false;
                        if (!railC.empty() && d <= r + 0.5 && railC[C(x, y)]) return false;     // (mapgen=3: off the railways)
                    }
                if (nearKeep(cx, cy, r + 1)) return false;
                return heightRange(cx, cy, r) <= maxRange;
            };
            auto put = [&](int type, double cx, double cy, double r) {
                placed.push_back({ cx, cy, r, type });
                SceneryObject o;
                o.type = type;
                o.x = int(std::lround(cx * cellWorld));
                o.y = int(std::lround(cy * cellWorld));
                m.scenery.push_back(o);
                if (type != 272) m.buildings++;
            };
            auto street = [&](int x, int y, int dx, int dy, int len, std::vector<int>& cells) {
                // two cells wide (the cell beside it across the way), stopped at water and the edges
                const int sx = dy != 0 ? 1 : 0, sy = dx != 0 ? 1 : 0;
                for (int t = 0; t < len; t++, x += dx, y += dy)
                {
                    if (x < 2 || y < 2 || x + sx >= CW - 2 || y + sy >= CH - 2 || wetCell(x, y) || wetCell(x + sx, y + sy)) break;
                    for (int k = 0; k <= 1; k++)
                    {
                        const size_t i = C(x + sx * k, y + sy * k);
                        if (!roadC[i]) { roadC[i] = 1; m.roads++; }
                        cells.push_back(int(i));
                    }
                }
            };
            auto linkToRoads = [&](int x, int y, std::vector<int>& cells) {
                // down the roads' distance to the nearest road, two cells wide
                for (int guard = 0; guard < 400 && roadDist[C(x, y)] > 0 && roadDist[C(x, y)] < (1 << 20); guard++)
                {
                    int bx = x, by = y;
                    for (int dy = -1; dy <= 1; dy++)
                        for (int dx = -1; dx <= 1; dx++)
                        {
                            const int ax = x + dx, ay = y + dy;
                            if (ax < 0 || ay < 0 || ax >= CW || ay >= CH) continue;
                            if (roadDist[C(ax, ay)] < roadDist[C(bx, by)]) { bx = ax; by = ay; }
                        }
                    if (bx == x && by == y) break;
                    x = bx; y = by;
                    for (const auto& [ox, oy] : { std::pair<int, int>{ 0, 0 }, { 1, 0 }, { 0, 1 } })
                        if (x + ox < CW && y + oy < CH && !wetCell(x + ox, y + oy))
                        {
                            const size_t i = C(x + ox, y + oy);
                            if (!roadC[i]) { roadC[i] = 1; m.roads++; }
                            cells.push_back(int(i));
                        }
                }
            };

            enum Style { Farm, Village, Town };
            const int area = CW * CH;
            const int count = 1 + area / 25000 + int(Mix(seed ^ 0x5E77ull) % 2);
            const bool haveTown = area >= 30000 && Unit(Mix(seed ^ 0x7043ull)) < 0.45;
            const bool roadsLaid = m.roads > 0;
            // (mapgen=6, round 645) matching the war map: the earth's places on the map, the towns first, each laid
            // within ten cells of its place (in place of the seed's own count and places)
            struct EarthAt { double x, y; Style style; };
            std::vector<EarthAt> earthAt;
            if (earthTowns)
            {
                for (const Frame::Place& p : q.frame.places)
                {
                    const double x = p.x / q.frame.width * CW, y = p.y / q.frame.height * CH;
                    const Style st = p.kind >= 2 ? Town : p.kind == 1 ? Village : Farm;
                    const double R = st == Town ? 16 : st == Village ? 11 : 5;
                    if (x >= R + 4 && y >= R + 4 && x <= CW - R - 4 && y <= CH - R - 4) earthAt.push_back({ x, y, st });
                }
                std::stable_sort(earthAt.begin(), earthAt.end(), [](const EarthAt& a, const EarthAt& b) { return int(a.style) > int(b.style); });
            }
            const int settlementsWanted = earthTowns ? int(earthAt.size()) : count + 2;
            for (int s = 0; s < settlementsWanted; s++)
            {
                const Style style = earthTowns ? earthAt[size_t(s)].style
                                  : s == 0 && haveTown ? Town : s < count ? (Unit(Mix(seed ^ 0x51ull ^ uint64_t(s))) < 0.7 ? Village : Farm) : Farm;
                const double R = style == Town ? 16 : style == Village ? 11 : 5;
                // the site: the flattest dry ground near a road, clear of the ways in and the other settlements
                double best = -1e18;
                int sx = -1, sy = -1;
                for (int t = 0; t < 500; t++)
                {
                    const uint64_t z = Mix(seed ^ 0x517Eull ^ (uint64_t(s) << 20) ^ uint64_t(t));
                    const int x = earthTowns ? int(earthAt[size_t(s)].x + (Unit(z) - 0.5) * 20) : int(R + 4 + Unit(z) * (CW - 2 * R - 8));
                    const int y = earthTowns ? int(earthAt[size_t(s)].y + (Unit(Mix(z)) - 0.5) * 20) : int(R + 4 + Unit(Mix(z)) * (CH - 2 * R - 8));
                    if (x < 4 || y < 4 || x >= CW - 4 || y >= CH - 4 || wetCell(x, y)) continue;
                    bool clear = true;
                    for (size_t c = 0; c < centres.size() && clear; c++)
                        clear = std::hypot(centres[c].first - x, centres[c].second - y) > R + centreR[c] + 10;
                    if (!clear || nearKeep(x, y, R * 0.6)) continue;
                    const int rd = roadDist[C(x, y)];
                    if (roadsLaid && rd > (style == Farm ? 14 : 8)) continue;
                    int wet = 0;
                    for (int dy = -int(R * 0.6); dy <= int(R * 0.6); dy += 2)
                        for (int dx = -int(R * 0.6); dx <= int(R * 0.6); dx += 2)
                            if (x + dx >= 0 && y + dy >= 0 && x + dx < CW && y + dy < CH && wetCell(x + dx, y + dy)) wet++;
                    const double rocky = Fbm(seed ^ 0x40CCull, x / 11.0, y / 11.0, 3) > 0.68 ? 25.0 : 0.0;
                    const double score = -heightRange(x, y, R * 0.7) * 1.0 - wet * 3.0 - rocky - (roadsLaid ? std::abs(rd - (style == Farm ? 5 : 1)) * 1.5 : 0.0) + Unit(Mix(z ^ 2)) * 6;
                    if (score > best) { best = score; sx = x; sy = y; }
                }
                if (sx < 0) continue;
                centres.push_back({ sx + 0.5, sy + 0.5 });
                centreR.push_back(R);
                m.settlements++;
                m.places.push_back({ sx, sy });
                // its streets
                std::vector<int> cells;
                const uint64_t z = Mix(seed ^ 0x57EEull ^ uint64_t(s));
                const bool alongX = (z & 1) != 0;
                const int ax = alongX ? 1 : 0, ay = alongX ? 0 : 1;
                if (style == Town)
                {
                    const int half = int(R);
                    street(sx - ax * half, sy - ay * half, ax, ay, 2 * half, cells);     // the high street
                    const int gap = 9 + int((z >> 8) % 3);
                    for (int k = -half + gap / 2; k < half; k += gap)                   // the cross streets
                    {
                        const int len = int(R * (0.5 + Unit(Mix(z ^ uint64_t(k + 100))) * 0.4));
                        street(sx + ax * k - ay * len, sy + ay * k - ax * len, ay, ax, 2 * len, cells);
                    }
                }
                else if (style == Village)
                {
                    const int half = int(R * 0.8);
                    street(sx - ax * half, sy - ay * half, ax, ay, 2 * half, cells);
                    if ((z >> 4) & 1)
                    {
                        const int sign = ((z >> 5) & 1) ? 1 : -1, len = 5 + int((z >> 6) % 6);
                        street(sx, sy, ay * sign, ax * sign, len, cells);
                    }
                }
                linkToRoads(sx, sy, cells);
                for (int y = std::max(0, int(sy - R)); y <= std::min(CH - 1, int(sy + R)); y++)      // the roads through it
                    for (int x = std::max(0, int(sx - R)); x <= std::min(CW - 1, int(sx + R)); x++)
                        if (roadC[C(x, y)] && std::hypot(x - sx, y - sy) <= R) cells.push_back(int(C(x, y)));
                fillRoadDist();
                std::sort(cells.begin(), cells.end());
                cells.erase(std::unique(cells.begin(), cells.end()), cells.end());
                std::sort(cells.begin(), cells.end(), [&](int a, int b) {
                    // the middle first, the rest by distance give or take a little
                    const double da = std::hypot(a % CW - sx, a / CW - sy) + Unit(Mix(z ^ uint64_t(a))) * 3;
                    const double db = std::hypot(b % CW - sx, b / CW - sy) + Unit(Mix(z ^ uint64_t(b))) * 3;
                    return da < db;
                });
                // its buildings: the kinds by style (weights), a few of them once only
                struct Pick { int type, weight; bool once; };
                static const Pick farm[] = { { 239, 6, true }, { 236, 5, true }, { 238, 3, false }, { 245, 2, false } };
                static const Pick village[] = { { 238, 12, false }, { 254, 9, false }, { 235, 3, true }, { 232, 2, true }, { 244, 2, true },
                                                { 230, 2, true }, { 233, 2, true }, { 240, 1, true }, { 239, 2, false }, { 236, 1, false }, { 245, 2, false } };
                static const Pick town[] = { { 251, 12, false }, { 252, 8, false }, { 247, 6, false }, { 237, 6, false }, { 268, 5, false },
                                             { 270, 3, false }, { 256, 2, false }, { 244, 2, true }, { 234, 2, true }, { 235, 2, true },
                                             { 240, 1, true }, { 233, 2, false }, { 245, 2, false } };
                const Pick* picks = style == Town ? town : style == Village ? village : farm;
                const size_t nPicks = style == Town ? std::size(town) : style == Village ? std::size(village) : std::size(farm);
                const int target = style == Town ? 22 + int((z >> 12) % 18) : style == Village ? 6 + int((z >> 12) % 8) : 2 + int((z >> 12) % 2);
                std::vector<int> used;
                int made = 0;
                const double sepMul = style == Town ? 0.85 : 1.05, sepLeast = style == Town ? 2.5 : style == Village ? 5.0 : 4.0;
                const double gapLo = style == Town ? 0.2 : 1.0, gapHi = style == Town ? 0.6 : 2.6;
                int tries = 0;
                for (size_t ci = 0; ci < cells.size() && made < target && tries < 4000; ci++)
                {
                    const int cx0 = cells[ci] % CW, cy0 = cells[ci] / CW;
                    if (std::hypot(cx0 - sx, cy0 - sy) > R) continue;
                    const uint64_t zz = Mix(z ^ (uint64_t(cells[ci]) << 8));
                    // its kind, by weight (a once-only kind not twice)
                    int total = 0;
                    for (size_t k = 0; k < nPicks; k++) if (!picks[k].once || std::find(used.begin(), used.end(), picks[k].type) == used.end()) total += picks[k].weight;
                    if (!total) break;
                    int roll = int(zz % uint64_t(total)), type = picks[0].type;
                    for (size_t k = 0; k < nPicks; k++)
                    {
                        if (picks[k].once && std::find(used.begin(), used.end(), picks[k].type) != used.end()) continue;
                        if (roll < picks[k].weight) { type = picks[k].type; break; }
                        roll -= picks[k].weight;
                    }
                    for (int d = 0; d < 4; d++)
                    {
                        tries++;
                        static const int ddx[4] = { 1, -1, 0, 0 }, ddy[4] = { 0, 0, 1, -1 };
                        const int dir = int((zz >> 16) + uint64_t(d)) & 3, dx = ddx[dir], dy = ddy[dir];
                        // out from the street to its edge
                        int ex = cx0, ey = cy0, steps = 0;
                        while (steps < 3 && ex + dx >= 0 && ey + dy >= 0 && ex + dx < CW && ey + dy < CH && roadC[C(ex + dx, ey + dy)]) { ex += dx; ey += dy; steps++; }
                        if (steps >= 3) continue;
                        // a shop's look by the street's way (r_l along x, u_d along y)
                        int t = type;
                        if (t == 268 || t == 270) t += dx != 0 ? 1 : 0;
                        const double r = radiusOf(t), gap = gapLo + Unit(Mix(zz ^ uint64_t(d))) * (gapHi - gapLo);
                        const double px = ex + 0.5 + dx * (0.5 + gap + r), py = ey + 0.5 + dy * (0.5 + gap + r);
                        if (std::hypot(px - sx, py - sy) > R + 2) continue;
                        if (!fits(px, py, r, sepMul, sepLeast, style == Town ? 36 : 28, true)) continue;
                        put(t, px, py, r);
                        used.push_back(type);
                        made++;
                        if (t == 256)
                        {
                            // a factory's chimney beside it
                            const double hx = px - dy * (r + 0.8), hy = py + dx * (r + 0.8);
                            if (fits(hx, hy, 0.5, 0.5, 0.0, 40, true)) put(257, hx, hy, 0.5);
                            SceneryObject a;
                            a.type = 690;     // the factory's sound
                            a.x = int(std::lround(px * cellWorld));
                            a.y = int(std::lround(py * cellWorld));
                            m.scenery.push_back(a);
                        }
                        break;
                    }
                }
                // (mapgen=3, round 642) a coastal town's docks (a village's half the time): on the sea's shore nearest its
                // middle, cranes about three cells in from the water and 2.9 apart, a dockyard behind them, the quay
                // paved and joined to the streets, the docks' sound (the originals', wowdump --mapgen-buildings: the
                // cranes 3.0 cells from the water, 2.9 apart, on paving by a road; the dockyards 6 from it)
                if (q.version >= 3 && q.coastal && style != Farm && (style == Town || Unit(Mix(z ^ 0xD0C5ull)) < 0.5))
                {
                    const int reach = int(R) + 20;
                    if (seaC.empty())
                    {
                        seaC.assign(size_t(CW) * size_t(CH), 0);
                        std::vector<std::pair<int, int>> open;
                        for (int y = 0; y < CH; y++)
                            for (int x = 0; x < CW; x++)
                                if ((x == 0 || y == 0 || x == CW - 1 || y == CH - 1) && wetCell(x, y)) { seaC[C(x, y)] = 1; open.push_back({ x, y }); }
                        for (size_t k = 0; k < open.size(); k++)
                            for (const auto& [ox, oy] : { std::pair<int, int>{ 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } })
                            {
                                const int ax = open[k].first + ox, ay = open[k].second + oy;
                                if (ax < 0 || ay < 0 || ax >= CW || ay >= CH || seaC[C(ax, ay)] || !wetCell(ax, ay)) continue;
                                seaC[C(ax, ay)] = 1;
                                open.push_back({ ax, ay });
                            }
                    }
                    double bestD = 1e18;
                    int px0 = -1, py0 = -1;
                    for (int y = std::max(1, sy - reach); y <= std::min(CH - 2, sy + reach); y++)
                        for (int x = std::max(1, sx - reach); x <= std::min(CW - 2, sx + reach); x++)
                        {
                            if (wetCell(x, y) || (!railC.empty() && railC[C(x, y)])) continue;
                            bool shore = false;
                            for (const auto& [ox, oy] : { std::pair<int, int>{ 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } })
                                if (wetCell(x + ox, y + oy) && seaC[C(x + ox, y + oy)] && !riverV[V(x + ox, y + oy)] && !riverV[V(x + ox + 1, y + oy + 1)]) shore = true;
                            if (!shore) continue;
                            // one set of docks to a stretch of shore
                            bool apart = true;
                            for (const auto& [ox, oy] : m.docksAt) apart &= std::hypot(x - ox, y - oy) >= 30;
                            if (!apart) continue;
                            // open water, not a pond: a third of the cells within 10 of it wet
                            int wetNear = 0, around = 0;
                            for (int dy = -10; dy <= 10; dy += 2)
                                for (int dx = -10; dx <= 10; dx += 2)
                                    if (dx * dx + dy * dy <= 100) { around++; wetNear += (x + dx >= 0 && y + dy >= 0 && x + dx < CW && y + dy < CH && wetCell(x + dx, y + dy)) ? 1 : 0; }
                            if (wetNear * 3 < around) continue;
                            const double d = std::hypot(x - sx, y - sy);
                            if (d <= reach && d < bestD) { bestD = d; px0 = x; py0 = y; }
                        }
                    if (px0 >= 0)
                    {
                        // inland: away from the water round it
                        double nx = 0, ny = 0;
                        for (int dy = -3; dy <= 3; dy++)
                            for (int dx = -3; dx <= 3; dx++)
                            {
                                const int ax = px0 + dx, ay = py0 + dy;
                                if (ax >= 0 && ay >= 0 && ax < CW && ay < CH && wetCell(ax, ay)) { nx -= dx; ny -= dy; }
                            }
                        const double nl = std::hypot(nx, ny);
                        if (nl > 0.5)
                        {
                            nx /= nl; ny /= nl;
                            const double tx = -ny, ty = nx, bx = px0 + 0.5, by = py0 + 0.5;
                            const int want = 2 + int((z >> 20) % 2);
                            int cranes = 0;
                            double tLo = 0, tHi = 0;
                            for (const int k : { 0, 1, -1, 2, -2 })
                            {
                                if (cranes >= want) break;
                                const double cx = bx + nx * 3.2 + tx * k * 2.9, cy = by + ny * 3.2 + ty * k * 2.9;
                                if (!fits(cx, cy, radiusOf(243), 0.6, 2.5, 40, true)) continue;
                                put(243, cx, cy, radiusOf(243));
                                cranes++;
                                tLo = std::min(tLo, k * 2.9); tHi = std::max(tHi, k * 2.9);
                            }
                            bool yard = false;
                            for (const double off : { 0.0, 4.0, -4.0, 8.0, -8.0 })
                            {
                                const double dx0 = bx + nx * 8.0 + tx * off, dy0 = by + ny * 8.0 + ty * off;
                                if (!fits(dx0, dy0, radiusOf(246), 0.85, 2.5, 40, true)) continue;
                                put(246, dx0, dy0, radiusOf(246));
                                yard = true;
                                tLo = std::min(tLo, off); tHi = std::max(tHi, off);
                                std::vector<int> link;
                                linkToRoads(int(dx0), int(dy0), link);
                                fillRoadDist();
                                break;
                            }
                            if (cranes || yard)
                            {
                                // the quay: from the water's edge to behind the yard, the cranes' and the yard's width
                                for (int y = std::max(0, py0 - 16); y <= std::min(CH - 1, py0 + 16); y++)
                                    for (int x = std::max(0, px0 - 16); x <= std::min(CW - 1, px0 + 16); x++)
                                    {
                                        const double ux = x + 0.5 - bx, uy = y + 0.5 - by, a = ux * nx + uy * ny, b = ux * tx + uy * ty;
                                        if (a >= -0.5 && a <= (yard ? 10.5 : 5.0) && b >= tLo - 2.5 && b <= tHi + 2.5 && !wetCell(x, y)) settleC[C(x, y)] = 2;
                                    }
                                SceneryObject a;
                                a.type = 692;
                                a.x = int(std::lround((bx + nx * 4) * cellWorld));
                                a.y = int(std::lround((by + ny * 4) * cellWorld));
                                m.scenery.push_back(a);
                                m.docks++;
                                m.docksAt.push_back({ px0, py0 });
                            }
                        }
                    }
                }
                if (style == Town)
                {
                    // the lots paved; lamps along the streets about six cells apart; the town's sound
                    for (const Placed& p : placed)
                        if (std::hypot(p.x - sx, p.y - sy) <= R + 3)
                            for (int y = int(p.y - p.r); y <= int(p.y + p.r); y++)
                                for (int x = int(p.x - p.r); x <= int(p.x + p.r); x++)
                                    if (x >= 0 && y >= 0 && x < CW && y < CH && std::abs(x + 0.5 - p.x) <= p.r * 0.75 && std::abs(y + 0.5 - p.y) <= p.r * 0.75 && !wetCell(x, y)) settleC[C(x, y)] = 2;
                    std::vector<std::pair<double, double>> lamps;
                    for (const int i : cells)
                    {
                        const int x = i % CW, y = i / CW;
                        if (std::hypot(x - sx, y - sy) > R) continue;
                        bool edge = false;
                        for (const auto& [ox, oy] : { std::pair<int, int>{ 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } })
                            if (x + ox >= 0 && y + oy >= 0 && x + ox < CW && y + oy < CH && !roadC[C(x + ox, y + oy)]) edge = true;
                        if (!edge) continue;
                        bool ok = true;
                        for (const auto& [lx, ly] : lamps) if (std::hypot(lx - x, ly - y) < 5.5) { ok = false; break; }
                        for (const Placed& p : placed) if (ok && std::hypot(p.x - (x + 0.5), p.y - (y + 0.5)) < p.r + 0.3) ok = false;
                        if (!ok) continue;
                        lamps.push_back({ double(x), double(y) });
                        put(272, x + 0.5, y + 0.5, 0.0);
                        placed.pop_back();      // (a lamp stands in no one's way)
                        m.lamps++;
                    }
                    SceneryObject a;
                    a.type = 691;
                    a.x = int(std::lround((sx + 0.5) * cellWorld));
                    a.y = int(std::lround((sy + 0.5) * cellWorld));
                    m.scenery.push_back(a);
                }
            }

            // ---- the landmarks ----
            auto landmark = [&](int type, uint64_t salt, double chance, auto&& score) {
                if (Unit(Mix(seed ^ salt)) >= chance) return;
                const double r = radiusOf(type);
                double best = -1e18, bx = -1, by = -1;
                for (int t = 0; t < 600; t++)
                {
                    const uint64_t z = Mix(seed ^ salt ^ (uint64_t(t) << 24));
                    const double x = 4 + r + Unit(z) * (CW - 8 - 2 * r), y = 4 + r + Unit(Mix(z)) * (CH - 8 - 2 * r);
                    bool clear = true;
                    for (size_t c = 0; c < centres.size() && clear; c++) clear = std::hypot(centres[c].first - x, centres[c].second - y) > centreR[c] + r + 3;
                    if (!clear || !fits(x, y, r, 1.2, 8.0, type == 231 ? 60 : 30, true)) continue;
                    const double v = score(int(x), int(y)) + Unit(Mix(z ^ 3)) * 0.5;
                    if (v > best) { best = v; bx = x; by = y; }
                }
                if (bx < 0 || best < -1e17) return;
                put(type, bx, by, r);
                centres.push_back({ bx, by });
                centreR.push_back(r + 1);
                if (type == 279)
                {
                    // standing stones round the circle
                    for (int k = 0; k < 3; k++)
                    {
                        const double a = Unit(Mix(seed ^ salt ^ uint64_t(k + 7))) * 6.2832, d = 2.5 + k * 0.6;
                        const int st = 274 + int(Mix(seed ^ salt ^ uint64_t(k + 17)) % 4);
                        const double hx = bx + std::cos(a) * d, hy = by + std::sin(a) * d;
                        if (fits(hx, hy, radiusOf(st), 1.0, 0.0, 40, true)) put(st, hx, hy, radiusOf(st));
                    }
                }
            };
            auto top = [&](int x, int y) { return double(L.heights[V(x, y)]); };
            auto byWater = [&](int x, int y, bool river) {
                for (int dy = -3; dy <= 3; dy++)
                    for (int dx = -3; dx <= 3; dx++)
                    {
                        const int ax = x + dx, ay = y + dy;
                        if (ax < 0 || ay < 0 || ax >= CW || ay >= CH || !wetCell(ax, ay)) continue;
                        const bool isRiver = riverV[V(ax, ay)] || riverV[V(ax + 1, ay + 1)];
                        if (isRiver == river) return true;
                    }
                return false;
            };
            if (q.coastal) landmark(249, 0x116Bull, 0.6, [&](int x, int y) { return byWater(x, y, false) ? top(x, y) : -1e18; });
            if (m.rivers) landmark(231, 0xA7E2ull, 0.5, [&](int x, int y) { return byWater(x, y, true) ? -std::abs(roadDist[C(x, y)] - 4) : -1e18; });
            landmark(255, 0x3111ull, 0.4, [&](int x, int y) { return top(x, y) - roadDist[C(x, y)] * 0.5; });
            landmark(279, 0x5701ull, 0.5, [&](int x, int y) { return roadDist[C(x, y)] >= 8 ? top(x, y) : -1e18; });
            {
                static const int grand[3] = { 250, 241, 242 };
                const int g = grand[Mix(seed ^ 0x6A4Dull) % 3];
                landmark(g, 0x6A4Eull, 0.35, [&](int x, int y) { return roadDist[C(x, y)] <= 12 ? -heightRange(x, y, 4.0) * 2.0 : -1e18; });
            }

            // ---- the roads over water: a bridge where the crossing is short and has two banks, else a ford ----
            {
                std::vector<uint8_t> seen(roadC.size(), 0);
                for (int y0 = 0; y0 < CH; y0++)
                    for (int x0 = 0; x0 < CW; x0++)
                    {
                        if (seen[C(x0, y0)] || !roadC[C(x0, y0)] || !wetCell(x0, y0)) continue;
                        // the crossing: the road's wet cells joined to this one, and the dry road cells beside them
                        std::vector<int> wet{ int(C(x0, y0)) }, banks;
                        seen[C(x0, y0)] = 1;
                        for (size_t h = 0; h < wet.size(); h++)
                        {
                            const int x = wet[h] % CW, y = wet[h] / CW;
                            for (int dy = -1; dy <= 1; dy++)
                                for (int dx = -1; dx <= 1; dx++)
                                {
                                    const int ax = x + dx, ay = y + dy;
                                    if (ax < 0 || ay < 0 || ax >= CW || ay >= CH) continue;
                                    const size_t j = C(ax, ay);
                                    if (!roadC[j] || seen[j]) continue;
                                    seen[j] = 1;
                                    (wetCell(ax, ay) ? wet : banks).push_back(int(j));
                                }
                        }
                        for (const int b : banks) seen[size_t(b)] = 0;
                        // its two ends: the bank cells farthest apart, each with those beside it
                        auto farthest = [&](int from) {
                            int best = from; double d = -1;
                            for (const int b : banks)
                            {
                                const double e = std::hypot(b % CW - from % CW, b / CW - from / CW);
                                if (e > d) { d = e; best = b; }
                            }
                            return best;
                        };
                        bool bridged = false;
                        if (banks.size() >= 2)
                        {
                            const int b0 = farthest(farthest(banks[0])), b1 = farthest(b0);
                            double ax = 0, ay = 0, bx = 0, by = 0;
                            int na = 0, nb = 0;
                            bool twoBanks = true;
                            for (const int b : banks)
                            {
                                const double da = std::hypot(b % CW - b0 % CW, b / CW - b0 / CW), db = std::hypot(b % CW - b1 % CW, b / CW - b1 / CW);
                                if (da <= db && da <= 4.0) { ax += b % CW; ay += b / CW; na++; }
                                else if (db < da && db <= 4.0) { bx += b % CW; by += b / CW; nb++; }
                                else twoBanks = false;
                            }
                            if (twoBanks && na && nb)
                            {
                                ax = ax / na + 0.5; ay = ay / na + 0.5; bx = bx / nb + 0.5; by = by / nb + 0.5;
                                const double len = std::hypot(bx - ax, by - ay);
                                if (len >= 2.0 && len <= 14)
                                {
                                    bool inTown = false;
                                    for (size_t c = 0; c < centres.size() && c < size_t(m.settlements); c++)
                                        inTown |= centreR[c] >= 16 && std::hypot(centres[c].first - (ax + bx) / 2, centres[c].second - (ay + by) / 2) <= centreR[c] + 4;
                                    SceneryObject o;
                                    o.type = inTown ? 446 : 445;
                                    o.extra[0] = int(std::lround(ax * cellWorld)); o.extra[1] = int(std::lround(ay * cellWorld));
                                    o.extra[2] = int(std::lround(bx * cellWorld)); o.extra[3] = int(std::lround(by * cellWorld));
                                    o.x = (o.extra[0] + o.extra[2]) / 2;
                                    o.y = (o.extra[1] + o.extra[3]) / 2;
                                    m.scenery.push_back(o);
                                    m.bridges++;
                                    bridged = true;
                                }
                            }
                        }
                        if (std::getenv("WOWENGINE_MAPGEN_DEBUG")) std::fprintf(stderr, "crossing at %d,%d: %zu wet, %zu banks, %s\n", x0, y0, wet.size(), banks.size(), bridged ? "bridged" : "ford");
                        if (!bridged)
                            for (const int i : wet)
                                for (int dy = 0; dy <= 1; dy++)
                                    for (int dx = 0; dx <= 1; dx++) { uint8_t& hv = L.heights[V(i % CW + dx, i / CW + dy)]; hv = std::max<uint8_t>(hv, 3); }
                    }
            }

            // ---- (mapgen=3, round 642) the railways over water: a railway bridge where the crossing is short and has
            // a bank each side, else an embankment (the ground raised under the bed, as JoinLand's causeways are), so
            // the track the battle map lays (BattleMap::LayMadeRails) never runs on the water ----
            if (q.version >= 3)
                for (const auto& line : q.rails)
                {
                    // the line's samples a quarter of a cell apart, each wet or dry: wet if the water reaches the bed's
                    // middle anywhere across it (1.5 cells each side), so a bridge spans all the water under the track
                    std::vector<std::pair<double, double>> pts, across;
                    for (size_t i = 1; i < line.size(); i++)
                    {
                        const double ax = line[i - 1].first / cellWorld, ay = line[i - 1].second / cellWorld;
                        const double bx = line[i].first / cellWorld, by = line[i].second / cellWorld;
                        const double len = std::hypot(bx - ax, by - ay);
                        const int n = std::max(1, int(len * 4));
                        for (int k = (i == 1 ? 0 : 1); k <= n; k++)
                        {
                            pts.push_back({ ax + (bx - ax) * k / n, ay + (by - ay) * k / n });
                            across.push_back({ len > 0 ? -(by - ay) / len : 0.0, len > 0 ? (bx - ax) / len : 1.0 });
                        }
                    }
                    auto wetAt = [&](size_t k) {
                        for (const double o : { 0.0, -0.75, 0.75, -1.5, 1.5 })
                        {
                            const int x = std::clamp(int(pts[k].first + across[k].first * o), 0, CW - 1);
                            const int y = std::clamp(int(pts[k].second + across[k].second * o), 0, CH - 1);
                            if (wetCell(x, y)) return true;
                        }
                        return false;
                    };
                    for (size_t i = 0; i < pts.size();)
                    {
                        if (!wetAt(i)) { i++; continue; }
                        size_t j = i;
                        while (j < pts.size() && wetAt(j)) j++;
                        // the run i..j-1 is wet: its banks the samples either side
                        const bool twoBanks = i > 0 && j < pts.size();
                        const auto a = twoBanks ? pts[i - 1] : pts[i], b = twoBanks ? pts[j] : pts[j - 1];
                        const double len = std::hypot(b.first - a.first, b.second - a.second);
                        if (std::getenv("WOWENGINE_MAPGEN_DEBUG")) std::fprintf(stderr, "railway over water %.1f,%.1f to %.1f,%.1f (%s, %.1f cells)\n", a.first, a.second, b.first, b.second, twoBanks ? "two banks" : "an edge", len);
                        if (twoBanks && len >= 1.5 && len <= 16)
                        {
                            // the ends half a cell up each bank, so the bridge's ends stand on the ground
                            const double ux = (b.first - a.first) / std::max(len, 0.01), uy = (b.second - a.second) / std::max(len, 0.01);
                            const double ex0 = a.first - ux * 0.5, ey0 = a.second - uy * 0.5, ex1 = b.first + ux * 0.5, ey1 = b.second + uy * 0.5;
                            SceneryObject o;
                            o.type = 447;
                            o.extra[0] = int(std::lround(ex0 * cellWorld)); o.extra[1] = int(std::lround(ey0 * cellWorld));
                            o.extra[2] = int(std::lround(ex1 * cellWorld)); o.extra[3] = int(std::lround(ey1 * cellWorld));
                            o.x = (o.extra[0] + o.extra[2]) / 2;
                            o.y = (o.extra[1] + o.extra[3]) / 2;
                            m.scenery.push_back(o);
                            m.railBridges++;
                        }
                        else
                        {
                            // an embankment: the bed's vertices raised, three each side, a boats' way in kept open
                            for (size_t k = (i ? i - 1 : 0); k < std::min(pts.size(), j + 1); k++)
                            {
                                const int cx = int(std::lround(pts[k].first)), cy = int(std::lround(pts[k].second));
                                for (int y = std::max(0, cy - 3); y <= std::min(H - 1, cy + 3); y++)
                                    for (int x = std::max(0, cx - 3); x <= std::min(W - 1, cx + 3); x++)
                                        if (!boatV[V(x, y)] && std::hypot(x - pts[k].first, y - pts[k].second) <= 3.2)
                                        {
                                            uint8_t& hv = L.heights[V(x, y)];
                                            hv = std::max<uint8_t>(hv, 4);
                                        }
                            }
                            m.embankments++;
                        }
                        i = j;
                    }
                }

            // ---- the ground under each building levelled, a little round it eased ----
            for (const Placed& p : placed)
            {
                if (p.r <= 0) continue;
                const double inner = p.r + 0.5, outer = p.r + 3.0;
                double sum = 0;
                int n = 0;
                for (int y = std::max(0, int(p.y - inner)); y <= std::min(H - 1, int(p.y + inner) + 1); y++)
                    for (int x = std::max(0, int(p.x - inner)); x <= std::min(W - 1, int(p.x + inner) + 1); x++)
                        if (std::hypot(x - p.x, y - p.y) <= inner && L.heights[V(x, y)]) { sum += L.heights[V(x, y)]; n++; }
                if (!n) continue;
                const double level = std::max(4.0, sum / n);
                for (int y = std::max(0, int(p.y - outer)); y <= std::min(H - 1, int(p.y + outer) + 1); y++)
                    for (int x = std::max(0, int(p.x - outer)); x <= std::min(W - 1, int(p.x + outer) + 1); x++)
                    {
                        uint8_t& hv = L.heights[V(x, y)];
                        if (!hv) continue;
                        const double d = std::hypot(x - p.x, y - p.y);
                        if (d > outer) continue;
                        const double t = d <= inner ? 1.0 : 1.0 - (d - inner) / (outer - inner);
                        hv = uint8_t(std::clamp(hv * (1 - t) + level * t, 1.0, 255.0));
                    }
                for (int y = std::max(0, int(p.y - p.r - 1)); y <= std::min(CH - 1, int(p.y + p.r + 1)); y++)
                    for (int x = std::max(0, int(p.x - p.r - 1)); x <= std::min(CW - 1, int(p.x + p.r + 1)); x++)
                        if (!settleC[C(x, y)] && std::hypot(x + 0.5 - p.x, y + 0.5 - p.y) <= p.r + 1) settleC[C(x, y)] = 1;
            }
            // (mapgen=11: held as above, but under the settlements' ground)
            if (q.version >= 11 && !hillFixed.empty())
            {
                for (int y = 0; y < CH; y++)
                    for (int x = 0; x < CW; x++)
                        if (settleC[C(x, y)])
                            for (int dy = 0; dy <= 1; dy++)
                                for (int dx = 0; dx <= 1; dx++) hillFixed[V(x + dx, y + dy)] = 0;
                landmaker::LimitSlopes(L, &hillFixed);
            }
            else landmaker::LimitSlopes(L);
        }

        stage("settlements");
        // ---- phase 6: each cell's class ----
        // (mapgen=4, round 643) the land build sites' ground, kept from roads and paving (a boat yard's, types 39-41,
        // stands at the water and is left as it is)
        std::vector<uint8_t> siteC;
        if (q.version >= 4 && !q.sites.empty())
        {
            siteC.assign(roadC.size(), 0);
            for (const auto& s : q.sites)
            {
                if (s[2] >= 0x27 && s[2] <= 0x29) continue;
                const double sx = s[0] / cellWorld, sy = s[1] / cellWorld;
                for (int y = std::max(0, int(sy - 3)); y <= std::min(CH - 1, int(sy + 3)); y++)
                    for (int x = std::max(0, int(sx - 3)); x <= std::min(CW - 1, int(sx + 3)); x++)
                        if (std::abs(x + 0.5 - sx) <= 2.5 && std::abs(y + 0.5 - sy) <= 2.5) siteC[C(x, y)] = 1;
            }
        }
        std::vector<int> waterDist(roadC.size(), 1 << 20);
        {
            std::vector<int> queue;
            for (int y = 0; y < CH; y++)
                for (int x = 0; x < CW; x++) if (!wetCell(x, y)) { waterDist[C(x, y)] = 0; queue.push_back(int(C(x, y))); }
            for (size_t h = 0; h < queue.size(); h++)
            {
                const int i = queue[h], x = i % CW, y = i / CW;
                for (int dy = -1; dy <= 1; dy++)
                    for (int dx = -1; dx <= 1; dx++)
                    {
                        const int ax = x + dx, ay = y + dy;
                        if (ax < 0 || ay < 0 || ax >= CW || ay >= CH) continue;
                        int& d = waterDist[C(ax, ay)];
                        if (d > waterDist[size_t(i)] + 1) { d = waterDist[size_t(i)] + 1; queue.push_back(int(C(ax, ay))); }
                    }
            }
        }
        // fields: the land cut into blocks of 8-14 cells, rows of them shifted, some ploughed or heath
        // (mapgen=9) larger, 14-22 by 10-16, as the originals' fields
        const int bw = q.version >= 9 ? 14 + int(Mix(seed ^ 0xF1Eull) % 9) : 9 + int(Mix(seed ^ 0xF1Eull) % 6);
        const int bh = q.version >= 9 ? 10 + int(Mix(seed ^ 0xF1Full) % 7) : 7 + int(Mix(seed ^ 0xF1Full) % 5);
        std::vector<uint8_t> fieldTone;     // (mapgen=9) each field's colour, for the painter
        if (q.version >= 9) fieldTone.assign(size_t(CW) * size_t(CH), 0);
        auto riverCell = [&](int x, int y) { return riverV[V(x, y)] || riverV[V(x + 1, y)] || riverV[V(x, y + 1)] || riverV[V(x + 1, y + 1)]; };
        // (mapgen=7, round 646, phase 2) matching the war map: the earth's land cover under each cell (warmap::LandCover,
        // the frame's pixel), the edges between kinds warped by a noise of up to most of a pixel, so they meet in curves
        // rather than in the war map's squares; -1 none (the cover of the rules alone)
        const bool earthCover = q.version >= 7 && matched && q.frame.cover.size() == size_t(q.frame.width) * size_t(q.frame.height);
        auto coverRaw = [&](int x, int y) -> int {
            if (!earthCover) return -1;
            const Frame& f = q.frame;
            const double wx = (Fbm(seed ^ 0xC0E1ull, x / 9.0, y / 9.0, 2) - 0.5) * 1.8, wy = (Fbm(seed ^ 0xC0E2ull, x / 9.0, y / 9.0, 2) - 0.5) * 1.8;
            const int px = std::clamp(int(std::floor((x + 0.5) / CW * f.width + wx)), 0, f.width - 1);
            const int py = std::clamp(int(std::floor((y + 0.5) / CH * f.height + wy)), 0, f.height - 1);
            const int c = f.cover[size_t(py) * size_t(f.width) + size_t(px)];
            return c == 0 ? 1 : c;      // (the earth's sea where the battle map has land: grass)
        };
        // (mapgen=9) the cover in broader patches: each cell the kind most cells within two of it have (a war map pixel
        // is about half a cell, so the raw cover changed kind every cell or two and the ground came out mottled)
        std::vector<int8_t> coverSmooth;
        if (q.version >= 9 && earthCover)
        {
            std::vector<int8_t> raw(size_t(CW) * size_t(CH));
            for (int y = 0; y < CH; y++)
                for (int x = 0; x < CW; x++) raw[C(x, y)] = int8_t(coverRaw(x, y));
            coverSmooth.assign(raw.size(), 1);
            for (int y = 0; y < CH; y++)
                for (int x = 0; x < CW; x++)
                {
                    int count[8] = {};
                    for (int dy = -2; dy <= 2; dy++)
                        for (int dx = -2; dx <= 2; dx++)
                            count[std::clamp<int>(raw[C(std::clamp(x + dx, 0, CW - 1), std::clamp(y + dy, 0, CH - 1))], 0, 7)]++;
                    int best = raw[C(x, y)];
                    for (int k = 0; k < 8; k++)
                        if (count[k] > count[std::clamp(best, 0, 7)]) best = k;
                    coverSmooth[C(x, y)] = int8_t(best);
                }
        }
        auto coverAt = [&](int x, int y) -> int { return coverSmooth.empty() ? coverRaw(x, y) : coverSmooth[C(x, y)]; };
        enum { CGrass = 1, CFields, CHeath, CRock, CWoods, CMeadow };     // (warmap::CoverKind's)
        // (mapgen=9) the grasses' light and dark, the meadow and the brown in patches 2.5 times as broad: the originals'
        // land changes class between neighbouring cells 2-10 times in 100, mapgen 8's 15-20
        const double broad = q.version >= 9 ? 2.5 : 1.0;
        for (int y = 0; y < CH; y++)
            for (int x = 0; x < CW; x++)
            {
                uint8_t k;
                const int a = L.heights[V(x, y)], b = L.heights[V(x + 1, y)], c = L.heights[V(x, y + 1)], d = L.heights[V(x + 1, y + 1)];
                const uint8_t slope = landmaker::SlopeNibble(a, b, c, d, L.heightScale);
                if (wetCell(x, y)) { const int wd = waterDist[C(x, y)]; k = wd <= 1 ? 3 : wd <= 4 ? 2 : 1; }
                else if (roadC[C(x, y)] && (siteC.empty() || !siteC[C(x, y)])) k = 10;
                else
                {
                    bool byWater = false, byRiver = false;
                    for (int dy = -1; dy <= 1; dy++)
                        for (int dx = -1; dx <= 1; dx++)
                        {
                            const int ax = x + dx, ay = y + dy;
                            if (ax < 0 || ay < 0 || ax >= CW || ay >= CH || !wetCell(ax, ay)) continue;
                            byWater = true;
                            byRiver |= riverCell(ax, ay);
                        }
                    const int top = std::max({ a, b, c, d });
                    const double rock = Fbm(seed ^ 0x40CCull, x / 11.0, y / 11.0, 3);
                    const int row = y / bh, bx = (x + (int(Mix(seed ^ uint64_t(row)) % uint64_t(bw)))) / bw;
                    const uint64_t block = Mix(seed ^ 0xB10Cull ^ (uint64_t(uint32_t(row)) << 32) ^ uint32_t(bx));
                    bool keep = keepV[V(x, y)] != 0;
                    bool town = false;      // (round 641: a settlement's ground, grass round its houses)
                    for (size_t c = 0; c < centres.size() && !town; c++)
                        town = std::hypot(centres[c].first - x, centres[c].second - y) < centreR[c] * 0.9;
                    keep |= town;
                    if (settleC[C(x, y)] == 2 && (siteC.empty() || !siteC[C(x, y)])) k = 10;          // (a town's lot, paved)
                    else if (byWater) k = byRiver ? 13 : 12;
                    else if (settleC[C(x, y)] == 1)               // (a building's ground: grass)
                    {
                        const double g = Smooth(seed ^ 0x6A55ull, x / (16.0 * broad), y / (16.0 * broad));
                        k = g < 0.6 ? 4 : 5;
                    }
                    else if (const int cv = coverAt(x, y); cv >= 0)
                    {
                        // (mapgen=7) by the earth's cover: crags and sheer rock where it's rock (and on the steepest
                        // anywhere), fields in blocks where it's fields (one block in ten left as pasture), heath (ploughland 14, brown 7) where it's heath,
                        // meadow by the water where it's meadow; the woods follow it in phase 10
                        const double g = Smooth(seed ^ 0x6A55ull, x / (16.0 * broad), y / (16.0 * broad)), mead = Smooth(seed ^ 0x3EADull, x / (10.0 * broad), y / (10.0 * broad));
                        if (!keep && cv == CRock && top > 60 && rock > 0.60) k = 8;
                        else if (!keep && (slope >= 6 || (cv == CRock && rock > 0.42) || (top > 100 && rock > 0.78))) k = 9;
                        else if (!town && cv == CFields && Unit(block) < 0.9 && slope <= 6) k = (block >> 20) % 3 == 0 ? 14 : 6;
                        else if (!town && cv == CHeath)
                        {
                            const double hs = q.version >= 9 ? 13.0 : 7.0;     // (mapgen=9: broader)
                            const double hz = Smooth(seed ^ 0x4EA7ull, x / hs, y / hs);
                            k = hz > 0.58 ? 14 : hz > 0.36 ? 7 : 5;
                        }
                        else if (cv == CMeadow) k = mead > 0.3 ? 15 : 4;
                        else
                        {
                            const double brown = Smooth(seed ^ 0xB40Bull, x / (6.0 * broad), y / (6.0 * broad));
                            k = brown > 0.93 && !town ? 7 : mead > 0.86 ? 15 : g < 0.6 ? 4 : 5;
                        }
                    }
                    else if (!keep && top > 100 && rock > 0.75) k = 8;
                    else if (!keep && (slope >= 6 || (top > 80 && rock > 0.70))) k = 9;
                    else if (!town && Unit(block) < 0.32 && Smooth(seed ^ 0xFA4Bull, x / 40.0, y / 40.0) > 0.58 && slope <= 4)
                        k = (block >> 20) % 3 == 0 ? 14 : 6;
                    else
                    {
                        const double g = Smooth(seed ^ 0x6A55ull, x / (16.0 * broad), y / (16.0 * broad)), mead = Smooth(seed ^ 0x3EADull, x / (10.0 * broad), y / (10.0 * broad));
                        const double brown = Smooth(seed ^ 0xB40Bull, x / (6.0 * broad), y / (6.0 * broad));
                        k = brown > 0.93 && !town ? 7 : mead > 0.86 ? 15 : g < 0.6 ? 4 : 5;
                    }
                }
                L.atm[C(x, y)] = uint8_t(k | (k >= 1 && k <= 3 ? 0 : slope << 4));
                m.classCells[k]++;
                if (!fieldTone.empty() && (k == 6 || k == 14))
                {
                    const int row = y / bh, bx = (x + (int(Mix(seed ^ uint64_t(row)) % uint64_t(bw)))) / bw;
                    const uint64_t block = Mix(seed ^ 0xB10Cull ^ (uint64_t(uint32_t(row)) << 32) ^ uint32_t(bx));
                    fieldTone[C(x, y)] = uint8_t(1 + (block >> 40) % 251);
                }
            }

        if (q.version >= 10)
        {
            // (mapgen=10, round 653) the classes tidied as the originals' are: their rock in outcrops (a median of 11
            // cells), their fields in a few large farmlands (a median of about 1,000), brown and meadow in few pieces;
            // mapgen 9's had specks of rock four cells across, fields in pieces of 90 and a scatter of brown. Each
            // piece smaller than its class's least becomes the land round it (the commonest of its neighbours), and a
            // hole of grass inside farmland smaller than that becomes fields; water, roads, shores and the ways in
            // stay as they are
            auto groupOf = [](int k) { return k == 8 || k == 9 ? 1 : k == 6 || k == 14 ? 2 : k == 7 ? 3 : k == 15 ? 4 : k == 4 || k == 5 ? 5 : 0; };
            const int least[6] = { 0, 8, 150, 16, 16, 0 };
            std::vector<int> label(size_t(CW) * size_t(CH), -1), cells;
            int next = 0;
            for (int pass = 0; pass < 2; pass++)          // the pieces, then the holes they leave filled
                for (size_t start = 0; start < label.size(); start++)
                {
                    if (pass == 1 && start == 0) std::fill(label.begin(), label.end(), -1);
                    const int g0 = groupOf(L.atm[start] & 15);
                    if (!g0 || label[start] >= 0) continue;
                    cells.assign(1, int(start));
                    label[start] = next;
                    int count[16] = {};
                    bool onlyFarm = true, fixed = false;
                    for (size_t h = 0; h < cells.size(); h++)
                    {
                        const int x = cells[h] % CW, y = cells[h] / CW;
                        if (keepV[V(x, y)] || settleC[C(x, y)]) fixed = true;
                        for (const auto& [dx, dy] : { std::pair<int, int>{ 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } })
                        {
                            const int ax = x + dx, ay = y + dy;
                            if (ax < 0 || ay < 0 || ax >= CW || ay >= CH) { onlyFarm = false; continue; }
                            const size_t j = C(ax, ay);
                            const int kj = L.atm[j] & 15;
                            if (groupOf(kj) == g0) { if (label[j] < 0) { label[j] = next; cells.push_back(int(j)); } continue; }
                            count[kj]++;
                            if (groupOf(kj) != 2) onlyFarm = false;
                        }
                    }
                    next++;
                    int to = -1;
                    if (pass == 0 && g0 != 5 && int(cells.size()) < least[g0])
                    {
                        int best = 0;
                        for (int k : { 4, 5, 6, 14, 7, 15 })
                            if (groupOf(k) != g0 && count[k] > best) { best = count[k]; to = k; }
                        if (to < 0) to = 4;
                    }
                    else if (pass == 1 && g0 != 2 && g0 != 1 && onlyFarm && !fixed && int(cells.size()) < least[2]) to = count[14] > count[6] ? 14 : 6;
                    if (to < 0) continue;
                    for (int ci : cells) L.atm[size_t(ci)] = uint8_t(to | (L.atm[size_t(ci)] & 0xF0));
                }
            m.classCells.fill(0);
            for (size_t i = 0; i < L.atm.size(); i++) m.classCells[L.atm[i] & 15]++;
            if (!fieldTone.empty())
                for (int y = 0; y < CH; y++)
                    for (int x = 0; x < CW; x++)
                    {
                        const int k = L.atm[C(x, y)] & 15;
                        uint8_t t = 0;
                        if (k == 6 || k == 14)
                        {
                            const int row = y / bh, bx = (x + (int(Mix(seed ^ uint64_t(row)) % uint64_t(bw)))) / bw;
                            t = uint8_t(1 + (Mix(seed ^ 0xB10Cull ^ (uint64_t(uint32_t(row)) << 32) ^ uint32_t(bx)) >> 40) % 251);
                        }
                        fieldTone[C(x, y)] = t;
                    }
        }
        stage("classes");
        // ---- phase 10: the woods (tree circles, as the originals') ----
        {
            std::vector<std::pair<int, int>> woods;
            for (int y = 2; y < CH - 2; y++)
                for (int x = 2; x < CW - 2; x++)
                {
                    const uint8_t k = L.atm[C(x, y)] & 15;
                    if (k != 4 && k != 5 && k != 15) continue;
                    if (keepV[V(x, y)]) continue;
                    bool nearRoad = false;
                    for (int dy = -2; dy <= 2 && !nearRoad; dy++)
                        for (int dx = -2; dx <= 2 && !nearRoad; dx++) nearRoad = roadC[C(x + dx, y + dy)] != 0;
                    if (nearRoad) continue;
                    if (settleC[C(x, y)]) continue;
                    if (!railC.empty() && railC[C(x, y)]) continue;     // (mapgen=3: the railways' cells)
                    bool inSettlement = false;
                    for (size_t c = 0; c < centres.size() && !inSettlement; c++)
                        inSettlement = std::hypot(centres[c].first - x, centres[c].second - y) < centreR[c] * 0.8 + 1;
                    if (inSettlement) continue;
                    if (earthCover)
                    {
                        // (mapgen=7) the woods where the earth's cover has them, a few small copses elsewhere
                        if (coverAt(x, y) == CWoods || Fbm(seed ^ 0x7EE5ull, x / 22.0, y / 22.0, 3) > 0.74) woods.push_back({ x, y });
                        else if (Unit(Mix(seed ^ 0x51A6ull ^ C(x, y))) < 0.0015) woods.push_back({ x, y });
                    }
                    else if (Fbm(seed ^ 0x7EE5ull, x / 22.0, y / 22.0, 3) > 0.60) woods.push_back({ x, y });
                    else if (Unit(Mix(seed ^ 0x51A6ull ^ C(x, y))) < 0.0015) woods.push_back({ x, y });   // lone ones
                }
            // (mapgen=4, round 643) as many as the originals have for the dry land (13.8 to 1,000 dry cells,
            // wowdump --mapgen-check), not about 480 whatever the map's size
            double want = 480.0;
            if (q.version >= 4)
            {
                int dryCells = 0;
                for (int y = 0; y < CH; y++)
                    for (int x = 0; x < CW; x++) dryCells += wetCell(x, y) ? 0 : 1;
                want = dryCells * 13.8 / 1000.0;
            }
            const double p = woods.empty() ? 0 : std::clamp(want / double(woods.size()), 0.04, 0.5);
            const int treesBefore = int(m.scenery.size());
            for (const auto& [x, y] : woods)
            {
                const uint64_t z = Mix(seed ^ 0x7EE6ull ^ C(x, y));
                if (Unit(z) >= p) continue;
                SceneryObject t;
                t.type = (z >> 52) % 7 == 0 ? 0xD0 : 0xD2;
                t.x = int(std::lround((x + 0.5 + (Unit(Mix(z)) - 0.5) * 0.8) * cellWorld));
                t.y = int(std::lround((y + 0.5 + (Unit(Mix(z ^ 1)) - 0.5) * 0.8) * cellWorld));
                t.extra[0] = int((z >> 8) & 0x7FFF);
                m.scenery.push_back(t);
            }
            m.trees = int(m.scenery.size()) - treesBefore;
        }

        stage("woods");
        // ---- phase 9: painted with an original map's looks ----
        const std::span<const Looks> all = OriginalLooks();
        m.looksIndex = q.looksIndex >= 0 && size_t(q.looksIndex) < all.size() ? q.looksIndex : all.empty() ? 0 : int(Mix(seed ^ 0x100Cull) % all.size());
        if (q.version >= 9 && !(q.looksIndex >= 0 && size_t(q.looksIndex) < all.size()))
        {
            // (mapgen=9) one of the originals with a look for fields: on the others the fields fell back to the grasses'
            // colours and couldn't be told from them
            std::vector<int> withFields;
            for (size_t i = 0; i < all.size(); i++) if (all[i][6].count) withFields.push_back(int(i));
            if (!withFields.empty()) m.looksIndex = withFields[size_t(Mix(seed ^ 0x100Cull) % withFields.size())];
        }
        if (!all.empty())
        {
            const landmaker::Painter paint = PainterFor(L, all[size_t(m.looksIndex)], seed, fieldTone);
            m.cls = landmaker::WriteClsPainted(L, paint);
        }
        m.atm = L.atm;
        stage("painted");
        m.totalMs = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - madeStart).count();
        return m;
    }

    IndexedImage MiniMap(const landmaker::Land& land, const Terrain& original, const IndexedImage& mini)
    {
        IndexedImage out{ mini.width, mini.height, std::vector<uint8_t>(mini.pixels.size(), 0) };
        if (mini.width <= 0 || mini.height <= 0 || land.width < 2 || land.height < 2 || original.width < 2 || original.height < 2) return out;
        auto cellOf = [&](int x, int y, int w, int h) {
            const int cx = std::clamp(x * (w - 1) / mini.width, 0, w - 2), cy = std::clamp(y * (h - 1) / mini.height, 0, h - 2);
            return size_t(cy) * size_t(w - 1) + size_t(cx);
        };
        std::array<std::array<int, 256>, 16> count{};
        for (int y = 0; y < mini.height; y++)
            for (int x = 0; x < mini.width; x++)
            {
                const size_t c = cellOf(x, y, original.width, original.height);
                if (c < original.tiles.size()) count[original.tiles[c] & 15][mini.pixels[size_t(y) * size_t(mini.width) + size_t(x)]]++;
            }
        std::array<int, 16> colour{}, seen{};
        for (int k = 0; k < 16; k++)
            for (int p = 1; p < 256; p++)
                if (count[size_t(k)][size_t(p)] > seen[size_t(k)]) { seen[size_t(k)] = count[size_t(k)][size_t(p)]; colour[size_t(k)] = p; }
        // a class the original hasn't: the water's or the grass's
        auto fill = [&](int k) {
            if (seen[size_t(k)]) return colour[size_t(k)];
            const bool wet = k >= 1 && k <= 3;
            for (int alt : wet ? std::array<int, 4>{ 1, 2, 3, 1 } : std::array<int, 4>{ 4, 5, 15, 14 })
                if (seen[size_t(alt)]) return colour[size_t(alt)];
            return wet ? 1 : 2;
        };
        for (int y = 0; y < mini.height; y++)
            for (int x = 0; x < mini.width; x++)
            {
                const size_t c = cellOf(x, y, land.width, land.height);
                out.pixels[size_t(y) * size_t(mini.width) + size_t(x)] = uint8_t(fill(c < land.atm.size() ? land.atm[c] & 15 : 4));
            }
        return out;
    }

    std::vector<Way> WaysIn(std::span<const uint8_t> labels, int w, int h, const Frame& f, int sector, std::span<const int> neighbours,
                            int width, int height, int32_t cell)
    {
        std::vector<Way> ways;
        if (f.Empty() || w < 1 || h < 1 || labels.size() < size_t(w) * size_t(h) || width < 16 || height < 16) return ways;
        // each sector's middle on the war map
        auto middle = [&](int which, double& mx, double& my) {
            double sx = 0, sy = 0, n = 0;
            for (int y = 0; y < h; y++)
                for (int x = 0; x < w; x++)
                    if (labels[size_t(y) * size_t(w) + size_t(x)] == which) { sx += x; sy += y; n++; }
            if (!n) return false;
            mx = sx / n;
            my = sy / n;
            return true;
        };
        double ox = 0, oy = 0;
        if (!middle(sector, ox, oy)) return ways;
        const double cellWorld = (cell ? cell : 1310982) / 65536.0;
        const double pxPerCell = double(f.width) / double(width - 1);
        const double inset = std::min({ 6.0 * pxPerCell, f.width / 4.0, f.height / 4.0 });
        // the ring of frame pixels `inset` in from the edges, in order round it
        std::vector<std::pair<int, int>> ring;
        const int l = int(inset), t = int(inset), r = f.width - 1 - int(inset), b = f.height - 1 - int(inset);
        for (int x = l; x <= r; x++) ring.push_back({ x, t });
        for (int y = t + 1; y <= b; y++) ring.push_back({ r, y });
        for (int x = r - 1; x >= l; x--) ring.push_back({ x, b });
        for (int y = b - 1; y > t; y--) ring.push_back({ l, y });
        auto landAt = [&](int x, int y) { return f.land[size_t(y) * size_t(f.width) + size_t(x)] != 0; };
        auto world = [&](double fx, double fy, int& wx, int& wy) {
            wx = int(std::lround(std::clamp(fx / pxPerCell, 1.0, width - 2.0) * cellWorld));
            wy = int(std::lround(std::clamp(fy / pxPerCell, 1.0, height - 2.0) * cellWorld));
        };
        for (int n : neighbours)
        {
            if (n <= 0) continue;
            double nx = 0, ny = 0;
            if (!middle(n, nx, ny)) continue;
            double dx = nx - ox, dy = ny - oy;
            const double len = std::sqrt(dx * dx + dy * dy);
            if (len <= 0) continue;
            dx /= len;
            dy /= len;
            // from the frame's middle out to the ring
            const double cx = f.width / 2.0, cy = f.height / 2.0;
            double tx = 1e18, ty = 1e18;
            if (dx > 0) tx = (r - cx) / dx; else if (dx < 0) tx = (l - cx) / dx;
            if (dy > 0) ty = (b - cy) / dy; else if (dy < 0) ty = (t - cy) / dy;
            const double tt = std::min(tx, ty);
            const double ex = cx + dx * tt, ey = cy + dy * tt;
            Way way;
            way.neighbour = n;
            double bestLand = 1e18, bestSea = 1e18;
            int lx = int(ex), ly = int(ey), bx = 0, by = 0;
            for (const auto& [x, y] : ring)
            {
                const double d = (x - ex) * (x - ex) + (y - ey) * (y - ey);
                if (landAt(x, y)) { if (d < bestLand) { bestLand = d; lx = x; ly = y; } }
                else if (d < bestSea) { bestSea = d; bx = x; by = y; way.boat = true; }
            }
            world(lx, ly, way.landX, way.landY);
            if (way.boat) world(bx, by, way.boatX, way.boatY);
            else { way.boatX = way.landX; way.boatY = way.landY; }
            ways.push_back(way);
        }
        return ways;
    }
}

// ---- (round 651, phase 16's gates) the match measure ----
namespace wow::procmap
{
    MatchMeasure MatchFrame(const Frame& f, const landmaker::Land& land)
    {
        MatchMeasure m;
        const int CW = land.width - 1, CH = land.height - 1, FW = f.width, FH = f.height;
        if (f.Empty() || CW < 2 || CH < 2 || land.atm.size() < size_t(CW) * size_t(CH) || f.land.size() < size_t(FW) * size_t(FH)) return m;
        auto cellOf = [&](double px, double py) { return std::pair<int, int>{ std::clamp(int(px / FW * CW), 0, CW - 1), std::clamp(int(py / FH * CH), 0, CH - 1) }; };
        auto wetCell = [&](int c, int r) { const int k = land.atm[size_t(r) * size_t(CW) + size_t(c)] & 15; return k >= 1 && k <= 3; };
        auto classAt = [&](int c, int r) { return land.atm[size_t(std::clamp(r, 0, CH - 1)) * size_t(CW) + size_t(std::clamp(c, 0, CW - 1))] & 15; };
        // the map at the frame's scale: each pixel land (most of its cells dry) and its mean height
        std::vector<uint8_t> mapLand(size_t(FW) * size_t(FH), 0);
        std::vector<double> mapHeight(mapLand.size(), 0);
        for (int py = 0; py < FH; py++)
            for (int px = 0; px < FW; px++)
            {
                const auto [c0, r0] = cellOf(px, py);
                const auto [c1e, r1e] = cellOf(px + 1, py + 1);
                const int c1 = std::max(c0 + 1, c1e), r1 = std::max(r0 + 1, r1e);
                int dry = 0, n = 0;
                double sum = 0;
                for (int r = r0; r < r1 && r < CH; r++)
                    for (int c = c0; c < c1 && c < CW; c++, n++)
                    {
                        if (!wetCell(c, r)) dry++;
                        sum += land.heights[size_t(r) * size_t(land.width) + size_t(c)];
                    }
                const size_t i = size_t(py) * size_t(FW) + size_t(px);
                mapLand[i] = n && dry * 2 > n ? 1 : 0;
                mapHeight[i] = n ? sum / n : 0;
            }
        int agree = 0;
        for (size_t i = 0; i < mapLand.size(); i++) agree += (mapLand[i] != 0) == (f.land[i] != 0);
        m.landAgree = 100.0 * agree / double(mapLand.size());
        // the map's coast is its sea's and lakes': a frame pixel is smaller than a cell, so the map's rivers and ponds,
        // a few cells wide, would each be a coast of their own (the frame keeps its rivers apart, in `river`); the
        // water is opened (shrunk then grown back by three cells' worth of pixels, a square), which takes them away
        std::vector<uint8_t> mapSea(mapLand.size());
        {
            const int r = std::max(1, int(std::ceil(3.0 * FW / CW)));
            std::vector<uint8_t> w(mapLand.size()), t(mapLand.size());
            for (size_t i = 0; i < w.size(); i++) w[i] = mapLand[i] ? 0 : 1;
            // a square's min (shrink) or max (grow), rows then columns; outside the frame counts as water
            auto pass = [&](std::vector<uint8_t>& v, bool grow) {
                for (int y = 0; y < FH; y++)
                    for (int x = 0; x < FW; x++)
                    {
                        uint8_t k = grow ? 0 : 1;
                        for (int d = -r; d <= r; d++)
                        {
                            const int xx = x + d;
                            const uint8_t q = xx < 0 || xx >= FW ? uint8_t(!grow) : v[size_t(y) * size_t(FW) + size_t(xx)];
                            k = grow ? std::max(k, q) : std::min(k, q);
                        }
                        t[size_t(y) * size_t(FW) + size_t(x)] = k;
                    }
                for (int y = 0; y < FH; y++)
                    for (int x = 0; x < FW; x++)
                    {
                        uint8_t k = grow ? 0 : 1;
                        for (int d = -r; d <= r; d++)
                        {
                            const int yy = y + d;
                            const uint8_t q = yy < 0 || yy >= FH ? uint8_t(!grow) : t[size_t(yy) * size_t(FW) + size_t(x)];
                            k = grow ? std::max(k, q) : std::min(k, q);
                        }
                        v[size_t(y) * size_t(FW) + size_t(x)] = k;
                    }
            };
            pass(w, false);
            pass(w, true);
            mapSea = w;
        }
        // the coastlines: a land pixel with a sea pixel beside it (4-way)
        auto coast = [&](auto isLand) {
            std::vector<std::pair<int, int>> out;
            for (int y = 0; y < FH; y++)
                for (int x = 0; x < FW; x++)
                {
                    if (!isLand(x, y)) continue;
                    bool edge = false;
                    for (const auto& [dx, dy] : { std::pair{ 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } })
                    {
                        const int nx = x + dx, ny = y + dy;
                        if (nx >= 0 && ny >= 0 && nx < FW && ny < FH && !isLand(nx, ny)) edge = true;
                    }
                    if (edge) out.push_back({ x, y });
                }
            return out;
        };
        const auto a = coast([&](int x, int y) { return f.land[size_t(y) * size_t(FW) + size_t(x)] != 0; });
        const auto b = coast([&](int x, int y) { return mapSea[size_t(y) * size_t(FW) + size_t(x)] == 0; });
        auto meanNearest = [](const std::vector<std::pair<int, int>>& from, const std::vector<std::pair<int, int>>& to) {
            double sum = 0;
            for (const auto& [x, y] : from)
            {
                double best = 1e18;
                for (const auto& [u, v] : to) best = std::min(best, double(x - u) * (x - u) + double(y - v) * (y - v));
                sum += std::sqrt(best);
            }
            return from.empty() ? 0.0 : sum / double(from.size());
        };
        if (!a.empty() && !b.empty()) m.coastDistance = (meanNearest(a, b) + meanNearest(b, a)) / 2;
        else if (!a.empty() || !b.empty()) m.coastDistance = -1;     // one has a coast, the other none
        // relief: the correlation over the pixels land on both
        if (f.relief.size() == mapLand.size())
        {
            double sx = 0, sy = 0, sxx = 0, syy = 0, sxy = 0;
            int n = 0;
            for (size_t i = 0; i < mapLand.size(); i++)
                if (mapLand[i] && f.land[i])
                {
                    const double x = f.relief[i], y = mapHeight[i];
                    sx += x; sy += y; sxx += x * x; syy += y * y; sxy += x * y; n++;
                }
            if (n >= 8)
            {
                const double vx = sxx - sx * sx / n, vy = syy - sy * sy / n;
                if (vx > 1e-9 && vy > 1e-9) m.relief = (sxy - sx * sy / n) / std::sqrt(vx * vy);
            }
        }
        // a place on the frame's edge (in pixels) met on the map's edge: a cell of the class within two pixels' cells
        auto metAtEdge = [&](double px, double py, auto isKind) {
            const auto [c, r] = cellOf(px, py);
            const int reachC = std::max(2, int(2.0 * CW / FW)), reachR = std::max(2, int(2.0 * CH / FH));
            for (int dr = -reachR; dr <= reachR; dr++)
                for (int dc = -reachC; dc <= reachC; dc++)
                    if (isKind(classAt(c + dc, r + dr))) return true;
            return false;
        };
        const bool rivers = f.river.size() == mapLand.size();
        if (rivers)
            for (int y = 0; y < FH; y++)
                for (int x = 0; x < FW; x++)
                {
                    if (x != 0 && y != 0 && x != FW - 1 && y != FH - 1) continue;
                    if (!f.river[size_t(y) * size_t(FW) + size_t(x)] || !f.land[size_t(y) * size_t(FW) + size_t(x)]) continue;
                    m.riverEdges++;
                    if (metAtEdge(x + 0.5, y + 0.5, [](int k) { return k >= 1 && k <= 3; })) m.riverMet++;
                }
        for (const auto& run : f.roads)
            for (size_t i = 1; i < run.size(); i++)
            {
                const auto [x0, y0] = run[i - 1];
                const auto [x1, y1] = run[i];
                const bool in0 = x0 >= 0 && y0 >= 0 && x0 <= FW && y0 <= FH, in1 = x1 >= 0 && y1 >= 0 && x1 <= FW && y1 <= FH;
                if (in0 == in1) continue;
                // where it crosses the edge: the inside point pulled onto the edge
                const double ix = std::clamp(in0 ? x0 : x1, 0.0, double(FW) - 0.01), iy = std::clamp(in0 ? y0 : y1, 0.0, double(FH) - 0.01);
                m.roadEdges++;
                if (metAtEdge(ix, iy, [](int k) { return k == 10; })) m.roadMet++;
            }
        return m;
    }
}

