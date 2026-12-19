// (round 640) Procedural battle maps: core/ProcMap.h.
#include "core/ProcMap.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>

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

    landmaker::Painter PainterFor(const landmaker::Land& land, const Looks& looksIn, uint64_t seed)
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

    std::array<double, 16> ClassShares(const landmaker::Land& land)
    {
        std::array<double, 16> s{};
        for (uint8_t a : land.atm) s[a & 15] += 1;
        if (!land.atm.empty()) for (double& v : s) v = v * 100.0 / double(land.atm.size());
        return s;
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
        for (int y = 0; y < H; y++)
            for (int x = 0; x < W; x++)
            {
                const double fx = double(x) / (W - 1), fy = double(y) / (H - 1);
                const double hills = Fbm(seed ^ 0x1A2Dull, x / 52.0, y / 52.0, 5);
                const double detail = Fbm(seed ^ 0xDE7Aull, x / 14.0, y / 14.0, 3);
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
                e[V(x, y)] = h0;
                landness[V(x, y)] = wet;
            }
        // the dry land's heights spread over 4-150 as the originals' gentle maps (round 537's scale)
        double lo = 1e9, hi = -1e9;
        for (size_t i = 0; i < e.size(); i++) if (landness[i] > 0.5) { lo = std::min(lo, e[i]); hi = std::max(hi, e[i]); }
        if (hi <= lo) { lo = 0; hi = 1; }
        L.heights.assign(e.size(), 0);
        for (size_t i = 0; i < e.size(); i++)
            if (landness[i] > 0.5) L.heights[i] = uint8_t(std::clamp(4.0 + (e[i] - lo) / (hi - lo) * 140.0 * std::min(1.0, (landness[i] - 0.5) * 6.0 + 0.15), 3.0, 255.0));

        std::vector<uint8_t> riverV(e.size(), 0), keepV(e.size(), 0), roadC(size_t(CW) * size_t(CH), 0);
        // ---- phase 5: the boats' ways in, sea joined to the edge ----
        auto wetDisc = [&](int vx, int vy, int r) {
            for (int y = std::max(0, vy - r); y <= std::min(H - 1, vy + r); y++)
                for (int x = std::max(0, vx - r); x <= std::min(W - 1, vx + r); x++)
                    if ((x - vx) * (x - vx) + (y - vy) * (y - vy) <= r * r) L.heights[V(x, y)] = 0;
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
        // ---- phase 5: rivers, down the land from a height to the water or an edge ----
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
                            const double score = e[V(ax, ay)] * 3.0 - (dx * gx + dy * gy) * 0.06 + Smooth(rz, ax / 9.0, ay / 9.0) * 0.12;
                            if (score < bestScore) { bestScore = score; nx = ax; ny = ay; }
                        }
                    x = nx;
                    y = ny;
                }
                m.rivers++;
            }
        }
        // ---- the shapes made fit to play: one land, banks eased, climbable, drawable ----
        landmaker::EaseShores(L);
        L.atm.assign(size_t(CW) * size_t(CH), 4);
        auto wetCell = [&](int x, int y) { return !L.heights[V(x, y)] && !L.heights[V(x + 1, y)] && !L.heights[V(x, y + 1)] && !L.heights[V(x + 1, y + 1)]; };
        auto redoAtm = [&]() {
            for (int y = 0; y < CH; y++)
                for (int x = 0; x < CW; x++) L.atm[C(x, y)] = wetCell(x, y) ? 1 : 4;
        };
        redoAtm();
        m.joined = landmaker::JoinLand(L);
        landmaker::LimitSlopes(L);
        landmaker::FitDrawable(L, L.heightScale, L.rowStep);

        // ---- phase 7: roads, between the ways in and the bases, the cheapest way (round the hills, a ford over a river) ----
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
            // a road over water: a ford, the ground raised under it
            for (int y = 0; y < CH; y++)
                for (int x = 0; x < CW; x++)
                    if (roadC[C(x, y)] && wetCell(x, y))
                        for (int dy = 0; dy <= 1; dy++)
                            for (int dx = 0; dx <= 1; dx++) { uint8_t& hv = L.heights[V(x + dx, y + dy)]; hv = std::max<uint8_t>(hv, 3); }
            // its ground made level across: a corner differs from the road's other corners by at most a little
            landmaker::LimitSlopes(L);
        }

        // ---- phase 6: each cell's class ----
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
        const int bw = 9 + int(Mix(seed ^ 0xF1Eull) % 6), bh = 7 + int(Mix(seed ^ 0xF1Full) % 5);
        auto riverCell = [&](int x, int y) { return riverV[V(x, y)] || riverV[V(x + 1, y)] || riverV[V(x, y + 1)] || riverV[V(x + 1, y + 1)]; };
        for (int y = 0; y < CH; y++)
            for (int x = 0; x < CW; x++)
            {
                uint8_t k;
                const int a = L.heights[V(x, y)], b = L.heights[V(x + 1, y)], c = L.heights[V(x, y + 1)], d = L.heights[V(x + 1, y + 1)];
                const uint8_t slope = landmaker::SlopeNibble(a, b, c, d, L.heightScale);
                if (wetCell(x, y)) { const int wd = waterDist[C(x, y)]; k = wd <= 1 ? 3 : wd <= 4 ? 2 : 1; }
                else if (roadC[C(x, y)]) k = 10;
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
                    const bool keep = keepV[V(x, y)] != 0;
                    if (byWater) k = byRiver ? 13 : 12;
                    else if (!keep && top > 100 && rock > 0.75) k = 8;
                    else if (!keep && (slope >= 6 || (top > 80 && rock > 0.70))) k = 9;
                    else if (Unit(block) < 0.32 && Smooth(seed ^ 0xFA4Bull, x / 40.0, y / 40.0) > 0.58 && slope <= 4)
                        k = (block >> 20) % 3 == 0 ? 14 : 6;
                    else
                    {
                        const double g = Smooth(seed ^ 0x6A55ull, x / 16.0, y / 16.0), mead = Smooth(seed ^ 0x3EADull, x / 10.0, y / 10.0);
                        const double brown = Smooth(seed ^ 0xB40Bull, x / 6.0, y / 6.0);
                        k = brown > 0.93 ? 7 : mead > 0.86 ? 15 : g < 0.6 ? 4 : 5;
                    }
                }
                L.atm[C(x, y)] = uint8_t(k | (k >= 1 && k <= 3 ? 0 : slope << 4));
                m.classCells[k]++;
            }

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
                    if (Fbm(seed ^ 0x7EE5ull, x / 22.0, y / 22.0, 3) > 0.60) woods.push_back({ x, y });
                    else if (Unit(Mix(seed ^ 0x51A6ull ^ C(x, y))) < 0.0015) woods.push_back({ x, y });   // lone ones
                }
            const double p = woods.empty() ? 0 : std::clamp(480.0 / double(woods.size()), 0.04, 0.5);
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
            m.trees = int(m.scenery.size());
        }

        // ---- phase 9: painted with an original map's looks ----
        const std::span<const Looks> all = OriginalLooks();
        m.looksIndex = q.looksIndex >= 0 && size_t(q.looksIndex) < all.size() ? q.looksIndex : all.empty() ? 0 : int(Mix(seed ^ 0x100Cull) % all.size());
        if (!all.empty())
        {
            const landmaker::Painter paint = PainterFor(L, all[size_t(m.looksIndex)], seed);
            m.cls = landmaker::WriteClsPainted(L, paint);
        }
        m.atm = L.atm;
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
