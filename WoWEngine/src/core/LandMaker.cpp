// (round 372) A battle map from numbers: core/LandMaker.h.
#include "core/LandMaker.h"

#include "core/TerrainView.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <climits>
#include <cmath>
#include <cstring>
#include <exception>
#include <functional>
#include <map>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace wow::landmaker
{
    namespace
    {
        int32_t Mul(int32_t a, int32_t b) { return int32_t(uint32_t(a) * uint32_t(b)); }
        void Put32(std::vector<uint8_t>& out, size_t at, uint32_t v) { for (int i = 0; i < 4; i++) out[at + size_t(i)] = uint8_t(v >> (8 * i)); }

        uint64_t Mix(uint64_t z)
        {
            z += 0x9E3779B97F4A7C15ull;
            z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
            z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
            return z ^ (z >> 31);
        }
    }

    namespace
    {
        double Lattice(uint64_t seed, int x, int y) { return double(Mix(seed ^ Mix((uint64_t(uint32_t(x)) << 32) | uint32_t(y))) >> 11) * (1.0 / 9007199254740992.0); }
        double Noise(uint64_t seed, double x, double y)
        {
            const double fx0 = std::floor(x), fy0 = std::floor(y);
            const int ix = int(fx0), iy = int(fy0);
            const double fx = x - fx0, fy = y - fy0, sx = fx * fx * (3 - 2 * fx), sy = fy * fy * (3 - 2 * fy);
            const double a = Lattice(seed, ix, iy), b = Lattice(seed, ix + 1, iy), c = Lattice(seed, ix, iy + 1), d = Lattice(seed, ix + 1, iy + 1);
            const double t = a + (b - a) * sx, u = c + (d - c) * sx;
            return t + (u - t) * sy;
        }
        double Fbm(uint64_t seed, double x, double y, int octaves)
        {
            double sum = 0, amp = 1, total = 0, f = 1;
            for (int o = 0; o < octaves; o++) { sum += amp * Noise(seed + uint64_t(o) * 7919, x * f, y * f); total += amp; amp *= 0.5; f *= 2; }
            return sum / total;
        }
    }

    Land MakeLand(uint64_t seed, int width, int height, int water, int32_t heightScale)
    {
        Land l;
        l.width = width;
        l.height = height;
        l.heightScale = heightScale;
        std::vector<double> e(size_t(width) * size_t(height));
        for (int y = 0; y < height; y++)
            for (int x = 0; x < width; x++) e[size_t(y) * size_t(width) + size_t(x)] = Fbm(Mix(seed ^ 0x1A2Dull), x / 48.0, y / 48.0, 5);
        std::vector<double> sorted = e;
        std::sort(sorted.begin(), sorted.end());
        // (round 535) water 0: no sea of its own at all (made battle maps: the original's water is kept instead)
        const double sea = water <= 0 ? sorted.front() - 1.0 : sorted[std::min(sorted.size() - 1, sorted.size() * size_t(std::clamp(water, 0, 95)) / 100)];
        const double top = sorted.back();
        l.heights.resize(e.size());
        for (size_t i = 0; i < e.size(); i++)
            l.heights[i] = e[i] <= sea ? 0 : uint8_t(std::clamp(4.0 + (e[i] - sea) / std::max(1e-9, top - sea) * 140.0, 0.0, 255.0));
        l.atm.resize(size_t(width - 1) * size_t(height - 1));
        for (int y = 0; y + 1 < height; y++)
            for (int x = 0; x + 1 < width; x++)
            {
                const int h0 = l.heights[size_t(y) * size_t(width) + size_t(x)], h1 = l.heights[size_t(y) * size_t(width) + size_t(x + 1)];
                const int h2 = l.heights[size_t(y + 1) * size_t(width) + size_t(x)], h3 = l.heights[size_t(y + 1) * size_t(width) + size_t(x + 1)];
                const bool wet = h0 == 0 && h1 == 0 && h2 == 0 && h3 == 0;
                const int type = wet ? 1 : Noise(Mix(seed ^ 0x7E77ull), x / 20.0, y / 20.0) < 0.5 ? 4 : 5;
                l.atm[size_t(y) * size_t(width - 1) + size_t(x)] = uint8_t(type | (wet ? 0 : SlopeNibble(h0, h1, h2, h3, l.heightScale) << 4));
            }
        JoinLand(l);
        return l;
    }

    // (round 438, the owner: "make sure they can traverse the new terrain easily and properly": an arena on made land
    // found Human vehicles deployed on a pocket of land the made water had cut off, never reached and never moving)
    int JoinLandOnce(Land& l);
    void MatchHeights(Land& l, const Terrain& original)
    {
        std::vector<uint8_t> want;
        for (uint8_t v : original.heights) if (v) want.push_back(v);
        std::vector<size_t> dry;
        for (size_t i = 0; i < l.heights.size(); i++) if (l.heights[i]) dry.push_back(i);
        if (want.empty() || dry.empty()) return;
        std::sort(want.begin(), want.end());
        // (stable: equal heights keep their order, so the same land comes out the same everywhere)
        std::stable_sort(dry.begin(), dry.end(), [&](size_t a, size_t b) { return l.heights[a] < l.heights[b]; });
        for (size_t r = 0; r < dry.size(); r++)
            l.heights[dry[r]] = std::max<uint8_t>(1, want[std::min(want.size() - 1, r * want.size() / dry.size())]);
    }

    int RestoreBuiltGround(Land& l, const Terrain& original, const std::vector<SceneryObject>& scenery, int inner, int outer, std::vector<uint8_t>* fixed)
    {
        const int w = l.width, h = l.height;
        if (original.width != w || original.height != h || original.heights.size() < size_t(w) * size_t(h) || outer <= inner) return 0;
        const int64_t cell = original.header[9] ? int64_t(original.header[9]) : 1310982;
        // each vertex's distance (in vertices, Chebyshev) to the nearest built place, up to `outer`
        std::vector<int> d(size_t(w) * size_t(h), outer);
        auto mark = [&](int wx, int wy) {
            const int vx = int((int64_t(wx) << 16) / cell), vy = int((int64_t(wy) << 16) / cell);
            for (int y = std::max(0, vy - outer); y <= std::min(h - 1, vy + outer); y++)
                for (int x = std::max(0, vx - outer); x <= std::min(w - 1, vx + outer); x++)
                {
                    int& here = d[size_t(y) * size_t(w) + size_t(x)];
                    here = std::min(here, std::max(std::abs(x - vx), std::abs(y - vy)));
                }
        };
        for (const SceneryObject& o : scenery)
        {
            if (UnseenScenery(o.type) || (o.type >= 0xCF && o.type <= 0xE5)) continue;    // (trees stand on any ground)
            if (o.type >= 445 && o.type <= 447) { mark(o.extra[0], o.extra[1]); mark(o.extra[2], o.extra[3]); continue; }
            mark(o.x, o.y);
        }
        int changed = 0;
        if (fixed) fixed->assign(d.size(), 0);
        for (size_t i = 0; i < d.size(); i++)
        {
            if (d[i] >= outer) continue;
            if (fixed && d[i] <= inner) (*fixed)[i] = 1;
            const double t = d[i] <= inner ? 1.0 : double(outer - d[i]) / double(outer - inner);
            const int made = l.heights[i], was = original.heights[i];
            // the water stays as it is (the made land keeps the original's anyway); land the original's again
            if (made == 0 || was == 0) continue;
            const int v = std::clamp(int(std::lround(made + (was - made) * t)), 1, 255);
            if (v != made) { l.heights[i] = uint8_t(v); changed++; }
        }
        return changed;
    }

    namespace
    {
        // (round 541, out of EaseShores) a chamfer distance from the water (height 0), in tenths of a vertex (10
        // straight, 14 diagonal), two passes; 1 << 20 where there's none
        constexpr int FarFromWater = 1 << 20;
        std::vector<int> WaterDistance(const Land& l)
        {
            const int w = l.width, h = l.height;
            std::vector<int> d(size_t(w) * size_t(h), FarFromWater);
            for (size_t i = 0; i < d.size(); i++) if (l.heights[i] == 0) d[i] = 0;
            auto relax = [&](int x, int y, int dx, int dy, int cost) {
                const int nx = x + dx, ny = y + dy;
                if (nx < 0 || ny < 0 || nx >= w || ny >= h) return;
                int& here = d[size_t(y) * size_t(w) + size_t(x)];
                here = std::min(here, d[size_t(ny) * size_t(w) + size_t(nx)] + cost);
            };
            for (int y = 0; y < h; y++)
                for (int x = 0; x < w; x++) { relax(x, y, -1, 0, 10); relax(x, y, 0, -1, 10); relax(x, y, -1, -1, 14); relax(x, y, 1, -1, 14); }
            for (int y = h - 1; y >= 0; y--)
                for (int x = w - 1; x >= 0; x--) { relax(x, y, 1, 0, 10); relax(x, y, 0, 1, 10); relax(x, y, 1, 1, 14); relax(x, y, -1, 1, 14); }
            return d;
        }
    }

    int KeepHighlands(Land& l, const Terrain& original, int percent, int inner, int outer, std::vector<uint8_t>* fixed)
    {
        const int w = l.width, h = l.height;
        if (original.width != w || original.height != h || original.heights.size() < size_t(w) * size_t(h) || outer <= inner) return 0;
        const uint32_t mask = original.header[13] ? original.header[13] : 0xFF;
        std::vector<int> dry;
        for (size_t i = 0; i < size_t(w) * size_t(h); i++) if (original.heights[i] & mask) dry.push_back(int(original.heights[i] & mask));
        if (dry.size() < 16) return 0;
        std::sort(dry.begin(), dry.end());
        // (round 541: above the lowest dry ground at least, so a flat map isn't all "high")
        const int high = std::max(dry[std::min(dry.size() - 1, dry.size() * size_t(100 - std::clamp(percent, 1, 99)) / 100)], dry.front() + 1);
        // each vertex's distance (Chebyshev, in vertices, up to `outer`) to the original's high ground
        std::vector<int> d(size_t(w) * size_t(h), outer);
        for (int y = 0; y < h; y++)
            for (int x = 0; x < w; x++)
            {
                if (int(original.heights[size_t(y) * size_t(w) + size_t(x)] & mask) < high) continue;
                for (int yy = std::max(0, y - outer); yy <= std::min(h - 1, y + outer); yy++)
                    for (int xx = std::max(0, x - outer); xx <= std::min(w - 1, x + outer); xx++)
                    {
                        int& here = d[size_t(yy) * size_t(w) + size_t(xx)];
                        here = std::min(here, std::max(std::abs(xx - x), std::abs(yy - y)));
                    }
            }
        // (round 541) no higher by the water than its banks are eased (EaseShores' 3 + 5 a vertex): the original's high
        // ground by a lake it holds above the sea, the made water at the sea's level, would meet it in a cliff
        const std::vector<int> wd = WaterDistance(l);
        int changed = 0;
        for (size_t i = 0; i < d.size(); i++)
        {
            if (d[i] >= outer) continue;
            const int made = l.heights[i], was = int(original.heights[i] & mask);
            if (made == 0 || was == 0) continue;
            const double t = d[i] <= inner ? 1.0 : double(outer - d[i]) / double(outer - inner);
            int v = std::clamp(int(std::lround(made + (was - made) * t)), 1, 255);
            const int cap = wd[i] >= FarFromWater ? 255 : std::clamp(3 + 5 * wd[i] / 10, 1, 255);
            const bool capped = v > std::max(cap, made);
            if (capped) v = std::max(cap, made);
            if (fixed && fixed->size() == d.size() && d[i] <= inner && !capped) (*fixed)[i] = 1;
            if (v != made) { l.heights[i] = uint8_t(v); changed++; }
        }
        return changed;
    }

    int FitDrawable(Land& l, int32_t heightScale, int32_t rowStep, int maxRows)
    {
        const int w = l.width, h = l.height;
        if (w < 2 || h < 2 || l.heights.size() < size_t(w) * size_t(h) || heightScale <= 0) return 0;
        auto proj = [&](int r, int c) { return (int64_t(r) * rowStep - int64_t(l.heights[size_t(r) * size_t(w) + size_t(c)]) * heightScale) >> 16; };
        int lowered = 0;
        for (int pass = 0; pass < 64; pass++)
        {
            bool any = false;
            for (int r = 0; r + 1 < h; r++)
                for (int c = 0; c + 1 < w; c++)
                {
                    const int corners[4][2] = { { r, c }, { r, c + 1 }, { r + 1, c }, { r + 1, c + 1 } };
                    int64_t top = INT64_MAX, bottom = INT64_MIN;
                    int hi = 0;
                    for (int k = 0; k < 4; k++)
                    {
                        const int64_t p = proj(corners[k][0], corners[k][1]);
                        if (p < top) { top = p; hi = k; }
                        bottom = std::max(bottom, p);
                    }
                    if (bottom - top <= maxRows) continue;
                    // the highest corner lowered so its row on screen is within maxRows of the lowest's
                    uint8_t& v = l.heights[size_t(corners[hi][0]) * size_t(w) + size_t(corners[hi][1])];
                    if (v <= 1) continue;
                    const int64_t want = (int64_t(corners[hi][0]) * rowStep - ((bottom - maxRows) << 16) + heightScale - 1) / heightScale;
                    const int nv = int(std::clamp<int64_t>(want, 1, int64_t(v) - 1));
                    v = uint8_t(nv);
                    lowered++;
                    any = true;
                }
            if (!any) break;
        }
        return lowered;
    }

    int LimitSlopes(Land& l, const std::vector<uint8_t>* fixed, int rise)
    {
        const int w = l.width, h = l.height;
        if (w < 2 || h < 2 || l.heights.size() < size_t(w) * size_t(h)) return 0;
        if (rise <= 0) rise = std::max(1, ClimbableRise(l.heightScale) / 2);
        auto isFixed = [&](size_t i) { return fixed && i < fixed->size() && (*fixed)[i]; };
        auto held = [&](size_t i) { return l.heights[i] == 0 || isFixed(i); };
        // the lower envelope: each vertex no higher than any other's height plus `rise` a step (8-way), exact in a
        // forward and a back pass; then the upper one from the fixed vertices alone (none lower than a fixed one's
        // height less `rise` a step); the larger of the two, both no steeper than `rise` a step
        constexpr int None = -(1 << 20);
        std::vector<int> lo(l.heights.begin(), l.heights.end()), up(l.heights.size(), None);
        for (size_t i = 0; i < up.size(); i++) if (isFixed(i)) up[i] = l.heights[i];
        auto both = [&](int x, int y, int dx, int dy) {
            const int nx = x + dx, ny = y + dy;
            if (nx < 0 || ny < 0 || nx >= w || ny >= h) return;
            const size_t i = size_t(y) * size_t(w) + size_t(x), n = size_t(ny) * size_t(w) + size_t(nx);
            if (held(i)) return;
            lo[i] = std::min(lo[i], lo[n] + rise);
            if (up[n] != None) up[i] = std::max(up[i], up[n] - rise);
        };
        for (int y = 0; y < h; y++)
            for (int x = 0; x < w; x++) { both(x, y, -1, 0); both(x, y, 0, -1); both(x, y, -1, -1); both(x, y, 1, -1); }
        for (int y = h - 1; y >= 0; y--)
            for (int x = w - 1; x >= 0; x--) { both(x, y, 1, 0); both(x, y, 0, 1); both(x, y, 1, 1); both(x, y, -1, 1); }
        int changed = 0;
        for (size_t i = 0; i < lo.size(); i++)
        {
            if (held(i)) continue;
            const uint8_t nv = uint8_t(std::clamp(std::max(lo[i], up[i]), 1, 255));
            if (nv != l.heights[i]) { l.heights[i] = nv; changed++; }
        }
        return changed;
    }

    int EaseShores(Land& l, int base, int rise)
    {
        const int w = l.width, h = l.height;
        if (w < 2 || h < 2 || l.heights.size() < size_t(w) * size_t(h)) return 0;
        constexpr int Far = FarFromWater;
        const std::vector<int> d = WaterDistance(l);
        int lowered = 0;
        for (size_t i = 0; i < d.size(); i++)
        {
            if (l.heights[i] == 0 || d[i] >= Far) continue;
            const int cap = std::clamp(base + rise * d[i] / 10, 1, 255);
            if (l.heights[i] > cap) { l.heights[i] = uint8_t(cap); lowered++; }
        }
        return lowered;
    }

    int JoinLand(Land& l)
    {
        int all = 0;
        for (int pass = 0; pass < 4; pass++)
        {
            const int joined = JoinLandOnce(l);
            all += joined;
            if (joined == 0) break;
        }
        return all;
    }

    int JoinLandOnce(Land& l)
    {
        const int cw = l.width - 1, ch = l.height - 1;
        if (cw <= 0 || ch <= 0) return 0;
        const size_t n = size_t(cw) * size_t(ch);
        // (crossable: dry and no steeper than OBJ.ojd record 11 lets the ground classes 1-4 climb, slope 6, the ATM's 5: a strip of steep shore joins
        // nothing for a vehicle)
        auto ground = [&](size_t i) { const int t = l.atm[i] & 15; return (t < 1 || t > 3) && (l.atm[i] >> 4) <= 5; };
        // (and wide enough for a vehicle: the deployment and the drive take a block of 3 x 3 cells round it, so a
        // strip one cell wide joins nothing either)
        std::vector<char> wide(n, 0);
        for (int y = 0; y < ch; y++)
            for (int x = 0; x < cw; x++)
            {
                bool ok = true;
                for (int dy = -1; dy <= 1 && ok; dy++)
                    for (int dx = -1; dx <= 1 && ok; dx++)
                    {
                        const int nx = std::clamp(x + dx, 0, cw - 1), ny = std::clamp(y + dy, 0, ch - 1);
                        ok = ground(size_t(ny) * size_t(cw) + size_t(nx));
                    }
                wide[size_t(y) * size_t(cw) + size_t(x)] = ok;
            }
        auto dry = [&](size_t i) { return wide[i] != 0; };
        // the dry cells' pieces, joined side to side
        std::vector<int> piece(n, -1);
        std::vector<size_t> sizes;
        std::vector<size_t> q;
        for (size_t s = 0; s < n; s++)
        {
            if (!dry(s) || piece[s] >= 0) continue;
            const int id = int(sizes.size());
            q.assign(1, s);
            piece[s] = id;
            for (size_t k = 0; k < q.size(); k++)
            {
                const int x = int(q[k] % size_t(cw)), y = int(q[k] / size_t(cw));
                for (auto [dx, dy] : { std::pair{ 1, 0 }, std::pair{ -1, 0 }, std::pair{ 0, 1 }, std::pair{ 0, -1 } })
                {
                    const int nx = x + dx, ny = y + dy;
                    if (nx < 0 || ny < 0 || nx >= cw || ny >= ch) continue;
                    const size_t j = size_t(ny) * size_t(cw) + size_t(nx);
                    if (dry(j) && piece[j] < 0) { piece[j] = id; q.push_back(j); }
                }
            }
            sizes.push_back(q.size());
        }
        int joined = 0;
        if (sizes.size() > 1)
        {
        const int main = int(std::max_element(sizes.begin(), sizes.end()) - sizes.begin());
        // the way across the water from the main land to every cell, and the step it came by
        std::vector<int> from(n, -2);
        q.clear();
        for (size_t i = 0; i < n; i++) if (piece[i] == main) { from[i] = -1; q.push_back(i); }
        for (size_t k = 0; k < q.size(); k++)
        {
            const int x = int(q[k] % size_t(cw)), y = int(q[k] / size_t(cw));
            for (auto [dx, dy] : { std::pair{ 1, 0 }, std::pair{ -1, 0 }, std::pair{ 0, 1 }, std::pair{ 0, -1 } })
            {
                const int nx = x + dx, ny = y + dy;
                if (nx < 0 || ny < 0 || nx >= cw || ny >= ch) continue;
                const size_t j = size_t(ny) * size_t(cw) + size_t(nx);
                if (from[j] == -2) { from[j] = int(q[k]); q.push_back(j); }
            }
        }
        // each other piece: a small one goes under the water; a larger one gets a causeway, three cells wide, to the
        // main land by the shortest way (its corners raised to the shore's height)
        constexpr size_t Small = 40;
        std::vector<size_t> nearest(sizes.size(), n);
        for (size_t i = 0; i < n; i++)
        {
            const int p = piece[i];
            if (p < 0 || p == main) continue;
            if (nearest[size_t(p)] == n) nearest[size_t(p)] = i;
        }
        // (the nearest cell of each piece by the walk's order: the first reached)
        std::vector<int> order(n, 0);
        for (size_t k = 0; k < q.size(); k++) order[q[k]] = int(k);
        for (size_t i = 0; i < n; i++)
        {
            const int p = piece[i];
            if (p < 0 || p == main) continue;
            if (order[i] < order[nearest[size_t(p)]]) nearest[size_t(p)] = i;
        }
        for (size_t p = 0; p < sizes.size(); p++)
        {
            if (int(p) == main || nearest[p] == n) continue;
            // (only a pocket the water cuts off goes under it: a small flat hilltop among steep slopes stays as it is)
            bool shore = false;
            for (size_t i = 0; i < n && !shore; i++)
                if (piece[i] == int(p))
                {
                    const int cx = int(i % size_t(cw)), cy = int(i / size_t(cw));
                    for (auto [dx, dy] : { std::pair{ 1, 0 }, std::pair{ -1, 0 }, std::pair{ 0, 1 }, std::pair{ 0, -1 } })
                    {
                        const int nx = cx + dx, ny = cy + dy;
                        if (nx < 0 || ny < 0 || nx >= cw || ny >= ch) continue;
                        const int t = l.atm[size_t(ny) * size_t(cw) + size_t(nx)] & 15;
                        if (t >= 1 && t <= 3) { shore = true; break; }
                    }
                }
            if (sizes[p] < Small && !shore) continue;
            if (sizes[p] < Small)
            {
                for (size_t i = 0; i < n; i++)
                    if (piece[i] == int(p))
                    {
                        const int cx = int(i % size_t(cw)), cy = int(i / size_t(cw));
                        for (int vy = cy; vy <= cy + 1; vy++)
                            for (int vx = cx; vx <= cx + 1; vx++) l.heights[size_t(vy) * size_t(l.width) + size_t(vx)] = 0;
                    }
                continue;
            }
            // the way, a ramp: its heights blended from the pocket's end to the main land's, never under the shore's 6, a
            // road four vertices wide laid flat across it
            std::vector<int> way;
            for (int at = int(nearest[p]); at >= 0; at = from[size_t(at)])
            {
                way.push_back(at);
                if (piece[size_t(at)] == main) break;
            }
            auto heightAt = [&](int cell) { return int(l.heights[size_t(cell / cw) * size_t(l.width) + size_t(cell % cw)]); };
            const int h0 = std::max(6, heightAt(way.front())), h1 = std::max(6, heightAt(way.back()));
            const int steps = std::max<int>(1, int(way.size()) - 1);
            for (size_t k = 0; k < way.size(); k++)
            {
                const int cx = way[k] % cw, cy = way[k] / cw;
                const uint8_t target = uint8_t(std::clamp(h0 + (h1 - h0) * int(k) / steps, 6, 255));
                for (int vy = cy - 1; vy <= cy + 2; vy++)
                    for (int vx = cx - 1; vx <= cx + 2; vx++)
                        if (vx >= 0 && vy >= 0 && vx < l.width && vy < l.height) l.heights[size_t(vy) * size_t(l.width) + size_t(vx)] = target;
            }
            joined++;
        }
        }
        // every cell's type and slope again from its corners (a dry cell keeps its type, a new one is 4)
        for (int y = 0; y < ch; y++)
            for (int x = 0; x < cw; x++)
            {
                const int h0 = l.heights[size_t(y) * size_t(l.width) + size_t(x)], h1 = l.heights[size_t(y) * size_t(l.width) + size_t(x + 1)];
                const int h2 = l.heights[size_t(y + 1) * size_t(l.width) + size_t(x)], h3 = l.heights[size_t(y + 1) * size_t(l.width) + size_t(x + 1)];
                uint8_t& a = l.atm[size_t(y) * size_t(cw) + size_t(x)];
                const bool wet = h0 == 0 && h1 == 0 && h2 == 0 && h3 == 0;
                const int was = a & 15;
                const int type = wet ? 1 : (was == 4 || was == 5) ? was : 4;
                a = uint8_t(type | (wet ? 0 : SlopeNibble(h0, h1, h2, h3, l.heightScale) << 4));
            }
        return joined;
    }

    int LargestSeaSquare(const Land& land)
    {
        const int cw = land.width - 1, ch = land.height - 1;
        if (cw <= 0 || ch <= 0) return 0;
        std::vector<int> run(size_t(cw) * size_t(ch), 0);
        int best = 0;
        for (int y = 0; y < ch; y++)
            for (int x = 0; x < cw; x++)
            {
                const size_t i = size_t(y) * size_t(cw) + size_t(x);
                const int t = land.atm[i] & 15;
                if (t < 1 || t > 3) continue;
                run[i] = x && y ? 1 + std::min({ run[i - 1], run[i - size_t(cw)], run[i - size_t(cw) - 1] }) : 1;
                best = std::max(best, run[i]);
            }
        return best;
    }

    Land MakeSeaLand(uint64_t seed, int width, int height, int water)
    {
        Land l = MakeLand(seed, width, height, water);
        for (int more = water + 2; more <= 60 && LargestSeaSquare(l) < ShipRoom; more += 2) l = MakeLand(seed, width, height, more);
        return l;
    }

    IndexedImage MakeMiniMap(const Land& land, const Terrain& original, const IndexedImage& mini)
    {
        IndexedImage out{ mini.width, mini.height, std::vector<uint8_t>(mini.pixels.size(), 0) };
        if (mini.width <= 0 || mini.height <= 0) return out;
        auto cellOf = [&](int x, int y, int w, int h) {
            const int cx = std::clamp(x * (w - 1) / mini.width, 0, w - 2), cy = std::clamp(y * (h - 1) / mini.height, 0, h - 2);
            return size_t(cy) * size_t(w - 1) + size_t(cx);
        };
        auto wetType = [](uint8_t b) { const int t = b & 15; return t >= 1 && t <= 3; };
        std::array<int, 256> wetCount{}, dryCount{};
        for (int y = 0; y < mini.height; y++)
            for (int x = 0; x < mini.width; x++)
            {
                const size_t c = cellOf(x, y, original.width, original.height);
                const uint8_t p = mini.pixels[size_t(y) * size_t(mini.width) + size_t(x)];
                if (c < original.tiles.size()) (wetType(original.tiles[c]) ? wetCount : dryCount)[p]++;
            }
        const uint8_t wet = uint8_t(std::max_element(wetCount.begin(), wetCount.end()) - wetCount.begin());
        const uint8_t dry = uint8_t(std::max_element(dryCount.begin(), dryCount.end()) - dryCount.begin());
        for (int y = 0; y < mini.height; y++)
            for (int x = 0; x < mini.width; x++)
            {
                const size_t i = size_t(y) * size_t(mini.width) + size_t(x);
                const size_t c = cellOf(x, y, land.width, land.height), o = cellOf(x, y, original.width, original.height);
                const bool ours = c < land.atm.size() && wetType(land.atm[c]);
                const bool theirs = o < original.tiles.size() && wetType(original.tiles[o]);
                out.pixels[i] = ours ? (wetCount[wet] ? wet : mini.pixels[i]) : (!theirs ? mini.pixels[i] : dry);
            }
        return out;
    }

    uint8_t SlopeNibble(int h0, int h1, int h2, int h3, int32_t heightScale)
    {
        const int d = std::max({ h0, h1, h2, h3 }) - std::min({ h0, h1, h2, h3 });
        const int64_t world = (int64_t(d) * std::max<int32_t>(1, heightScale)) >> 16;
        // the steps' lower ends (round 537: each the rise at which most of the original's cells have that slope)
        static constexpr int64_t Step[] = { 1, 2, 4, 8, 21, 41, 75, 140, 260, 480, 900, 1700, 3200, 6000, 11000 };
        int n = 0;
        while (n < 15 && world >= Step[n]) n++;
        return uint8_t(n);
    }

    int ClimbableRise(int32_t heightScale)
    {
        return std::max(1, int((int64_t(40) << 16) / std::max<int32_t>(1, heightScale)));
    }

    Ground GroundImage(const Terrain& t)
    {
        Ground g;
        const TerrainTiles tiles = TerrainTiles::Load(t);
        const int w = t.width, h = t.height;
        const int32_t cell = int32_t(t.header[9]), rowStep = int32_t(t.header[10]), hs = int32_t(t.header[11]);
        const int hOff = int32_t(t.header[12]);
        auto proj = [&](int row, size_t v) { return ((Mul(row, rowStep) - Mul(int32_t(t.heights[v] & tiles.heightMask), hs)) >> 16) - hOff; };
        // the picture's extent: every corner's projected y
        int top = 1 << 30, bottom = -(1 << 30);
        for (int row = 0; row < h; row++)
            for (int col = 0; col < w; col++) { const int y = proj(row, size_t(row) * size_t(w) + size_t(col)); top = std::min(top, y); bottom = std::max(bottom, y); }
        g.width = (Mul(cell, w) >> 16) + 4;
        g.height = bottom - top + 300;
        g.texels.assign(size_t(g.width) * size_t(g.height), 0);
        g.water.assign(g.texels.size(), 0);
        g.cls.assign(g.texels.size(), 0);
        auto classAt = [&](int r, int c) { return t.tiles.size() >= size_t(w - 1) * size_t(h - 1) ? t.tiles[size_t(r) * size_t(w - 1) + size_t(c)] & 15 : 4; };
        for (int row = 0; row + 1 < h; row++)
            for (int tri = 0; tri < w * 2 - 2; tri++)
            {
                const int col = tri >> 1;
                const size_t v = size_t(row) * size_t(w) + size_t(col);
                const size_t ti = size_t(w * 2 - 2) * size_t(row) + size_t(tri);
                if (ti >= tiles.map.size()) continue;
                const uint16_t tile = tiles.map[ti];
                if (tile == 0xFFFF || tile >= tiles.offsets.size()) continue;
                const uint32_t off = tiles.offsets[tile];
                if (off + 4 > tiles.patches.size()) continue;
                const uint8_t* p = &tiles.patches[off];
                int y;
                switch (p[3] & 3)
                {
                case 0: y = proj(row, v); break;
                case 1: y = proj(row, v + 1); break;
                case 2: y = proj(row + 1, v + size_t(w)) - int8_t(p[1]); break;
                default: y = proj(row + 1, v + size_t(w) + 1) - int8_t(p[1]); break;
                }
                y -= top;
                const int x = Mul(cell, col) >> 16;
                const int atm = size_t(row) * size_t(w - 1) + size_t(col) < t.tiles.size() ? t.tiles[size_t(row) * size_t(w - 1) + size_t(col)] & 15 : 4;
                const bool wet = atm >= 1 && atm <= 3;
                bool inside = t.tiles.size() >= size_t(w - 1) * size_t(h - 1);
                for (int dr = -1; dr <= 1 && inside; dr++)
                    for (int dc = -1; dc <= 1 && inside; dc++)
                    {
                        const int rr = std::clamp(row + dr, 0, h - 2), cc = std::clamp(col + dc, 0, w - 2);
                        if (classAt(rr, cc) != atm) inside = false;
                    }
                const uint8_t* r = p + 4;
                const uint8_t* end = tiles.patches.data() + tiles.patches.size();
                for (int line = 0; line < p[1] && r + 2 <= end; line++)
                {
                    const int x0 = x + r[0], raw = r[1], count = raw & 0x7F;
                    const bool run = (raw & 0x80) != 0;
                    const uint8_t* tx = r + 2;
                    r += 2 + (run ? 1 : count);
                    if (r > end) break;
                    const int yy = y + line;
                    if (yy < 0 || yy >= g.height) continue;
                    for (int i = 0; i < count; i++)
                    {
                        const int xx = x0 + i;
                        if (xx < 0 || xx >= g.width) continue;
                        const size_t at = size_t(yy) * size_t(g.width) + size_t(xx);
                        g.texels[at] = run ? tx[0] : tx[i];
                        g.water[at] = wet ? 1 : 0;
                        g.cls[at] = uint8_t(atm | (inside ? 0x80 : 0));
                    }
                }
            }
        return g;
    }

    int GroundTop(const Terrain& t)
    {
        const int32_t rowStep = int32_t(t.header[10]), hs = int32_t(t.header[11]);
        const uint32_t mask = t.header[13] ? t.header[13] : 0xFF;
        int top = 1 << 30;
        for (int row = 0; row < t.height; row++)
            for (int col = 0; col < t.width; col++)
                top = std::min(top, ((Mul(row, rowStep) - Mul(int32_t(t.heights[size_t(row) * size_t(t.width) + size_t(col)] & mask), hs)) >> 16) - int32_t(t.header[12]));
        return top;
    }

    std::vector<uint8_t> RepaintCls(const std::vector<uint8_t>& cls, const Terrain& t, const std::function<uint8_t(int, int, uint8_t)>& repaint,
                                    int* changed, int* shared)
    {
        if (changed) *changed = 0;
        if (shared) *shared = 0;
        constexpr size_t HeaderBytes = 0x44;
        const TerrainTiles tiles = TerrainTiles::Load(t);
        const int w = t.width, h = t.height;
        const int32_t cell = int32_t(t.header[9]), rowStep = int32_t(t.header[10]), hs = int32_t(t.header[11]);
        const int hOff = int32_t(t.header[12]);
        const size_t offsAt = HeaderBytes + t.header[15];
        if (offsAt + tiles.offsets.size() * 4 > cls.size()) return cls;
        // the same picture GroundImage draws: its corners' projected y, the top at 0
        auto proj = [&](int row, size_t v) { return ((Mul(row, rowStep) - Mul(int32_t(t.heights[v] & tiles.heightMask), hs)) >> 16) - hOff; };
        int top = 1 << 30;
        for (int row = 0; row < h; row++)
            for (int col = 0; col < w; col++) top = std::min(top, proj(row, size_t(row) * size_t(w) + size_t(col)));
        std::vector<int> uses(tiles.offsets.size(), 0);
        for (uint16_t m : tiles.map)
            if (m < uses.size()) uses[m]++;
        std::vector<uint8_t> out = cls;
        const uint8_t* end = tiles.patches.data() + tiles.patches.size();
        for (int row = 0; row + 1 < h; row++)
            for (int tri = 0; tri < w * 2 - 2; tri++)
            {
                const int col = tri >> 1;
                const size_t v = size_t(row) * size_t(w) + size_t(col);
                const size_t ti = size_t(w * 2 - 2) * size_t(row) + size_t(tri);
                if (ti >= tiles.map.size()) continue;
                const uint16_t tile = tiles.map[ti];
                if (tile == 0xFFFF || tile >= tiles.offsets.size()) continue;
                const uint32_t off = tiles.offsets[tile];
                if (off + 4 > tiles.patches.size()) continue;
                const uint8_t* p = &tiles.patches[off];
                int y;
                switch (p[3] & 3)
                {
                case 0: y = proj(row, v); break;
                case 1: y = proj(row, v + 1); break;
                case 2: y = proj(row + 1, v + size_t(w)) - int8_t(p[1]); break;
                default: y = proj(row + 1, v + size_t(w) + 1) - int8_t(p[1]); break;
                }
                y -= top;
                const int x = Mul(cell, col) >> 16;
                // the patch again, each line as it was or, where a texel changes, written out texel by texel
                std::vector<uint8_t> patch(p, p + 4);
                bool differs = false;
                const uint8_t* r = p + 4;
                for (int line = 0; line < p[1] && r + 2 <= end; line++)
                {
                    const int x0 = x + r[0], raw = r[1], count = raw & 0x7F;
                    const bool run = (raw & 0x80) != 0;
                    const uint8_t* tx = r + 2;
                    const uint8_t* next = r + 2 + (run ? 1 : count);
                    if (next > end) break;
                    std::vector<uint8_t> texels(static_cast<size_t>(count));
                    bool lineDiffers = false;
                    for (int i = 0; i < count; i++)
                    {
                        const uint8_t was = run ? tx[0] : tx[i];
                        texels[size_t(i)] = repaint(x0 + i, y + line, was);
                        lineDiffers |= texels[size_t(i)] != was;
                    }
                    if (lineDiffers)
                    {
                        patch.push_back(r[0]);
                        patch.push_back(uint8_t(count));
                        patch.insert(patch.end(), texels.begin(), texels.end());
                    }
                    else patch.insert(patch.end(), r, next);
                    differs |= lineDiffers;
                    r = next;
                }
                if (!differs) continue;
                if (uses[tile] != 1) { if (shared) ++*shared; continue; }      // another half cell draws it as it is
                const uint32_t at = uint32_t(out.size() - (HeaderBytes + t.header[16]));
                out.insert(out.end(), patch.begin(), patch.end());
                for (int b = 0; b < 4; b++) out[offsAt + size_t(tile) * 4 + size_t(b)] = uint8_t(at >> (8 * b));
                if (changed) ++*changed;
            }
        return out;
    }

    namespace
    {
        thread_local int alignedTop = 1 << 30;
        thread_local const Terrain* drapeFrom = nullptr;     // (round 535) WriteClsDraped's original
        thread_local const std::vector<int16_t>* drapeShift = nullptr;    // (round 539) each cell's shift to its painting
        thread_local const Painter* painter = nullptr;      // (round 640) WriteClsPainted's rule
        std::atomic<int> writeThreads{ 0 };                 // (round 650) SetWriteThreads'
    }

    void SetWriteThreads(int threads) { writeThreads.store(std::max(0, threads)); }

    std::vector<uint8_t> WriteClsPainted(const Land& land, const Painter& paint, const Terrain* keep)
    {
        painter = &paint;
        std::vector<uint8_t> out;
        try { out = WriteCls(land, Ground{ 1, 1, { 1 }, { 0 }, { 4 } }, 0); }
        catch (...) { painter = nullptr; throw; }
        painter = nullptr;
        // (an original's own land repainted: its top edge and projected height kept, so it sits where it did)
        if (keep) { for (int i : { 5, 6, 7, 8, 12 }) Put32(out, size_t(i) * 4, keep->header[i]); }
        return out;
    }

    std::vector<uint8_t> WriteClsDraped(const Land& land, const Ground& ground, const Terrain& original, uint64_t seed,
                                        const std::vector<int16_t>* shifts)
    {
        drapeFrom = &original;
        drapeShift = shifts;
        std::vector<uint8_t> out = WriteCls(land, ground, seed);
        drapeFrom = nullptr;
        drapeShift = nullptr;
        return out;
    }

    void CloneGround(Ground& g, int fromX, int fromY, int toX, int toY, int radius)
    {
        struct T { int dx, dy; uint8_t texel, water; };
        std::vector<T> taken;
        for (int dy = -radius; dy <= radius; dy++)
            for (int dx = -radius; dx <= radius; dx++)
            {
                if (dx * dx + dy * dy > radius * radius) continue;
                const int x = fromX + dx, y = fromY + dy;
                if (x < 0 || y < 0 || x >= g.width || y >= g.height) continue;
                const size_t i = size_t(y) * size_t(g.width) + size_t(x);
                if (g.texels[i]) taken.push_back({ dx, dy, g.texels[i], g.water[i] });
            }
        for (const T& t : taken)
        {
            const int x = toX + t.dx, y = toY + t.dy;
            if (x < 0 || y < 0 || x >= g.width || y >= g.height) continue;
            const size_t i = size_t(y) * size_t(g.width) + size_t(x);
            g.texels[i] = t.texel;
            g.water[i] = t.water;
        }
    }

    double StripLength(const StripStroke& k, double rowScale)
    {
        const double ry = rowScale > 0 ? rowScale : 1.0;
        return std::hypot(double(k.d1x - k.d0x), double(k.d1y - k.d0y) / ry);
    }

    void LayStrip(Ground& g, const Ground& src, const StripStroke& k, double rowScale)
    {
        // (round 611: the source may be another map's ground, of its own size; each pixel taken is checked against it)
        if (g.width <= 0 || src.width <= 0 || src.height <= 0 || k.width < 2) return;
        const double ry = rowScale > 0 ? rowScale : 1.0;
        // the source and the path in the land's plane (x as it is, y the picture's over the rows' scale)
        const double ax = k.s0x, ay = k.s0y / ry, bx = k.s1x, by = k.s1y / ry;
        const double cx = k.d0x, cy = k.d0y / ry, ex = k.d1x, ey = k.d1y / ry;
        const double ls = std::hypot(bx - ax, by - ay), ld = std::hypot(ex - cx, ey - cy);
        if (ls < 2) return;
        const double sx = (bx - ax) / ls, sy = (by - ay) / ls;          // along the source, and across it
        const double dx = ld > 0 ? (ex - cx) / ld : sx, dy = ld > 0 ? (ey - cy) / ld : sy;
        const double half = k.width / 2.0;
        const int x0 = std::max(0, int(std::floor(std::min(cx, ex) - half - 1))), x1 = std::min(g.width - 1, int(std::ceil(std::max(cx, ex) + half + 1)));
        const int y0 = std::max(0, int(std::floor((std::min(cy, ey) - half - 1) * ry))), y1 = std::min(g.height - 1, int(std::ceil((std::max(cy, ey) + half + 1) * ry)));
        for (int py = y0; py <= y1; py++)
            for (int px = x0; px <= x1; px++)
            {
                const double fx = px - cx, fy = py / ry - cy;
                const double t = fx * dx + fy * dy, o = -fx * dy + fy * dx;
                if (std::abs(o) > half || std::abs(o) < k.inner) continue;
                if (t < 0 && t * t + o * o > half * half) continue;                         // the rounded ends
                if (t > ld && (t - ld) * (t - ld) + o * o > half * half) continue;
                double along = std::fmod(k.phase + t, ls);
                if (along < 0) along += ls;
                const double qx = ax + sx * along - sy * o, qy = (ay + sy * along + sx * o) * ry;
                const int ix = int(std::lround(qx)), iy = int(std::lround(qy));
                if (ix < 0 || iy < 0 || ix >= src.width || iy >= src.height) continue;
                const size_t from = size_t(iy) * size_t(src.width) + size_t(ix), to = size_t(py) * size_t(g.width) + size_t(px);
                if (!src.texels[from] || !g.texels[to]) continue;       // (nothing drawn there: left as it is)
                g.texels[to] = src.texels[from];
            }
    }

    std::vector<uint8_t> WriteClsAligned(const Land& land, const Ground& ground, int groundTop, const Terrain* keep)
    {
        alignedTop = groundTop;
        std::vector<uint8_t> out = WriteCls(land, ground, 0);
        alignedTop = 1 << 30;
        // (the map's own top edge and projected height kept, so it sits where it did: header 0x14 to 0x20, 0x30)
        if (keep) { for (int i : { 5, 6, 7, 8, 12 }) Put32(out, size_t(i) * 4, keep->header[i]); }
        return out;
    }

    std::vector<uint8_t> WriteCls(const Land& land, const Ground& ground, uint64_t seed, int variants)
    {
        const int w = land.width, h = land.height;
        constexpr int Mask = 0xF8;
        auto height = [&](int row, int col) { return int(land.heights[size_t(row) * size_t(w) + size_t(col)]); };
        auto proj = [&](int row, int col) { return (Mul(row, land.rowStep) - Mul(height(row, col) & Mask, land.heightScale)) >> 16; };

        // the texture blocks: large square pieces of the original's ground all land, or all water (and drawn); each
        // pixel of the new ground takes the texel at its own place in its block, so the ground runs on unbroken
        // within a block, and the blocks' seams wander (the war map's painting's way)
        constexpr int B = 160;
        std::vector<std::pair<int, int>> landBlocks, waterBlocks;
        for (int y = 0; y + B <= ground.height; y += B / 2)
            for (int x = 0; x + B <= ground.width; x += B / 2)
            {
                int land0 = 0, wet = 0, n = 0;
                for (int sy = 0; sy < B; sy += 4)
                    for (int sx = 0; sx < B; sx += 4, n++)
                    {
                        const size_t i = size_t(y + sy) * size_t(ground.width) + size_t(x + sx);
                        if (!ground.texels[i]) continue;
                        if (ground.water[i]) wet++; else land0++;
                    }
                if (land0 == n) landBlocks.push_back({ x, y });
                if (wet == n) waterBlocks.push_back({ x, y });
            }
        if (landBlocks.empty()) landBlocks.push_back({ 0, 0 });
        if (waterBlocks.empty()) waterBlocks = landBlocks;
        (void)variants;
        // the new ground over one unbroken stretch of the original's, at an offset the seed picks, so its fields and
        // roads run on as they were painted; where the new land meets the original's water (or the new water its
        // land), the texel from a block of the right kind, tiled
        const int spanX = std::max(1, ground.width - (Mul(land.cell, w) >> 16) - 8);
        const int spanY = std::max(1, ground.height - (Mul(land.rowStep, h) >> 16) - 400);
        const bool aligned = alignedTop != (1 << 30);
        const int offX = aligned ? 0 : int(Mix(seed ^ 0x0FF5E7ull) % uint64_t(spanX));
        const int offY = aligned ? -alignedTop - 400 : int(Mix(seed ^ 0x0FF5E8ull) % uint64_t(spanY));
        const auto landBlock = landBlocks[size_t(Mix(seed ^ 0x1A4Dull) % landBlocks.size())];
        const auto waterBlock = waterBlocks[size_t(Mix(seed ^ 0x5EAull) % waterBlocks.size())];
        auto texelAt = [&](int X, int Y, bool wet) {
            const int gx = X + offX, gy = Y + offY;
            if (gx >= 0 && gy >= 0 && gx < ground.width && gy < ground.height)
            {
                const size_t i = size_t(gy) * size_t(ground.width) + size_t(gx);
                if (ground.texels[i] && (ground.water[i] != 0) == wet) return ground.texels[i];
            }
            const auto [sx, sy] = wet ? waterBlock : landBlock;
            const int ox = ((X % B) + B) % B, oy = ((Y % B) + B) % B;
            const uint8_t t = ground.texels[size_t(sy + oy) * size_t(ground.width) + size_t(sx + ox)];
            return t ? t : uint8_t(1);
        };

        // (round 535) draped: each pixel's texel the original's at the same place on the ground (its column and row
        // through the original's own heights to its picture), where the made cell is water or land as the original's
        const Terrain* drape = drapeFrom && drapeFrom->width == w && drapeFrom->height == h ? drapeFrom : nullptr;
        int drapeTop = 0, drapeOff = 0;
        uint32_t drapeMask = 0xFF;
        double drapeCell = 0, drapeRow = 0, drapeHs = 0;
        if (drape)
        {
            drapeTop = GroundTop(*drape);
            drapeOff = int32_t(drape->header[12]);
            drapeMask = drape->header[13] ? drape->header[13] : 0xFF;
            drapeCell = int32_t(drape->header[9]) / 65536.0;
            drapeRow = int32_t(drape->header[10]) / 65536.0;
            drapeHs = int32_t(drape->header[11]) / 65536.0;
        }
        auto drapedTexel = [&](double u, double v) -> uint8_t {
            const int c0 = std::clamp(int(u), 0, w - 2), r0 = std::clamp(int(v), 0, h - 2);
            const double fu = std::clamp(u - c0, 0.0, 1.0), fv = std::clamp(v - r0, 0.0, 1.0);
            auto H = [&](int r, int c) { return double(drape->heights[size_t(r) * size_t(w) + size_t(c)] & drapeMask); };
            const double hh = (H(r0, c0) * (1 - fu) + H(r0, c0 + 1) * fu) * (1 - fv) + (H(r0 + 1, c0) * (1 - fu) + H(r0 + 1, c0 + 1) * fu) * fv;
            const int gx = int(std::floor(u * drapeCell)), gy = int(std::floor(v * drapeRow - hh * drapeHs)) - drapeOff - drapeTop;
            if (gx < 0 || gy < 0 || gx >= ground.width || gy >= ground.height) return 0;
            return ground.texels[size_t(gy) * size_t(ground.width) + size_t(gx)];
        };

        // every half cell's patch, the same bytes kept once
        // (round 650, docs/PROCEDURAL-MAPS.md phase 14) each row's patches made on threads of their own (the rules are
        // the same for every pixel and read nothing another row writes), then kept once in the same order as before,
        // so the file is byte for byte the same however many threads made it
        const std::vector<int16_t>* const shiftsHere = drapeShift;   // (thread_local: read here, for the threads)
        const Painter* const paintHere = painter;
        std::vector<std::string> made(size_t(w * 2 - 2) * size_t(std::max(0, h - 1)));     // empty: left out
        std::vector<uint8_t> madeWet(made.size(), 0);
        struct V { int x, y, corner; double h = 0; };
        auto makeRow = [&](int row) {
            for (int col = 0; col + 1 < w; col++)
            {
                const int x0 = Mul(land.cell, col) >> 16, x1 = Mul(land.cell, col + 1) >> 16;
                const V tl{ x0, proj(row, col), 0, double(height(row, col)) }, tr{ x1, proj(row, col + 1), 1, double(height(row, col + 1)) };
                const V bl{ x0, proj(row + 1, col), 2, double(height(row + 1, col)) }, br{ x1, proj(row + 1, col + 1), 3, double(height(row + 1, col + 1)) };
                // (a shore: some corners at the water's level and some not) each pixel wet or dry by its own height
                const bool shore = std::min({ tl.h, tr.h, bl.h, br.h }) < 1.0 && std::max({ tl.h, tr.h, bl.h, br.h }) >= 1.0;
                const int type = land.atm[size_t(row) * size_t(w - 1) + size_t(col)] & 15;
                const bool wet = type >= 1 && type <= 3;
                bool sameKind = false;
                int sdx = 0, sdy = 0;     // (round 539) the cell it takes its painting from (a town moved)
                if (drape)
                {
                    size_t ci = size_t(row) * size_t(w - 1) + size_t(col);
                    if (shiftsHere && shiftsHere->size() == size_t(w - 1) * size_t(h - 1) * 2)
                    {
                        sdx = (*shiftsHere)[ci * 2];
                        sdy = (*shiftsHere)[ci * 2 + 1];
                        const int sc = col + sdx, sr = row + sdy;
                        if (sc < 0 || sr < 0 || sc >= w - 1 || sr >= h - 1) sdx = sdy = 0;
                        else ci = size_t(sr) * size_t(w - 1) + size_t(sc);
                    }
                    const int was = ci < drape->tiles.size() ? drape->tiles[ci] & 15 : 4;
                    sameKind = (was >= 1 && was <= 3) == wet;
                }
                for (int half = 0; half < 2; half++)
                {
                    // even: the lower-left triangle (top left, bottom left, bottom right); odd: the upper-right
                    V t[3] = { tl, half == 0 ? bl : tr, br };
                    std::sort(t, t + 3, [](const V& a, const V& b) { return a.y != b.y ? a.y < b.y : a.x < b.x; });
                    const int top = t[0].y, bottom = t[2].y, rows = bottom - top;
                    if (rows <= 0 || rows > 127) continue;
                    V a, b, c;
                    int split = 0;
                    bool flag = false;
                    if (t[0].y == t[1].y)
                    {
                        a = t[0].x <= t[1].x ? t[0] : t[1];
                        c = t[0].x <= t[1].x ? t[1] : t[0];
                        b = t[2];
                    }
                    else
                    {
                        a = t[0];
                        const V m = t[1], e = t[2];
                        // the middle corner right of the line from the top to the bottom: it's the right side's
                        const long cross = long(e.x - a.x) * long(m.y - a.y) - long(e.y - a.y) * long(m.x - a.x);
                        flag = cross < 0;
                        if (flag) { b = e; c = m; } else { b = m; c = e; }
                        split = m.y - a.y;
                    }
                    // the corner it hangs from: a top corner at its top, else a bottom corner at its bottom
                    int hang = a.corner;
                    if (hang > 1)
                    {
                        if (t[2].corner < 2) continue;      // (too steep to draw: left out, as a cliff's face)
                        hang = t[2].corner;
                    }
                    std::string bytes(4, '\0');
                    int widest = 0;
                    for (int line = 0; line < rows; line++)
                    {
                        // the triangle's span on this row, at its middle
                        const double yc = top + line + 0.5;
                        double lo = 1e9, hi = -1e9;
                        for (int e = 0; e < 3; e++)
                        {
                            const V& p = t[e];
                            const V& q = t[(e + 1) % 3];
                            if ((yc < p.y) == (yc < q.y)) continue;
                            const double x = p.x + (q.x - p.x) * (yc - p.y) / double(q.y - p.y);
                            lo = std::min(lo, x);
                            hi = std::max(hi, x);
                        }
                        int xs = 0, count = 0;
                        if (hi >= lo)
                        {
                            xs = std::max(x0, int(lo + 0.5));
                            const int xe = std::min(x1, int(hi + 0.5));
                            count = std::clamp(xe - xs, 0, 127);
                        }
                        const int offset = xs - x0;
                        bytes.push_back(char(uint8_t(offset)));
                        bytes.push_back(char(uint8_t(count)));
                        for (int i = 0; i < count; i++)
                        {
                            if (paintHere)
                            {
                                // (round 640) the pixel's place on the ground from its triangle's corners (barycentric)
                                const double px = xs + i + 0.5, py = yc;
                                const double d = double(t[1].y - t[2].y) * (t[0].x - t[2].x) + double(t[2].x - t[1].x) * (t[0].y - t[2].y);
                                double l0 = 1.0 / 3, l1 = 1.0 / 3;
                                if (d != 0)
                                {
                                    l0 = (double(t[1].y - t[2].y) * (px - t[2].x) + double(t[2].x - t[1].x) * (py - t[2].y)) / d;
                                    l1 = (double(t[2].y - t[0].y) * (px - t[2].x) + double(t[0].x - t[2].x) * (py - t[2].y)) / d;
                                }
                                const double l2 = 1 - l0 - l1;
                                const double u = col + l0 * (t[0].corner & 1) + l1 * (t[1].corner & 1) + l2 * (t[2].corner & 1);
                                const double v = row + l0 * (t[0].corner >> 1) + l1 * (t[1].corner >> 1) + l2 * (t[2].corner >> 1);
                                const double hh = l0 * t[0].h + l1 * t[1].h + l2 * t[2].h;
                                const uint8_t tx = (*paintHere)(std::clamp(u, double(col), double(col + 1)), std::clamp(v, double(row), double(row + 1)), hh);
                                bytes.push_back(char(tx ? tx : uint8_t(1)));
                                continue;
                            }
                            if (sameKind)
                            {
                                // the pixel's place on the ground from its triangle's corners (barycentric)
                                const double px = xs + i + 0.5, py = yc;
                                const double d = double(t[1].y - t[2].y) * (t[0].x - t[2].x) + double(t[2].x - t[1].x) * (t[0].y - t[2].y);
                                if (d != 0)
                                {
                                    const double l0 = (double(t[1].y - t[2].y) * (px - t[2].x) + double(t[2].x - t[1].x) * (py - t[2].y)) / d;
                                    const double l1 = (double(t[2].y - t[0].y) * (px - t[2].x) + double(t[0].x - t[2].x) * (py - t[2].y)) / d;
                                    const double l2 = 1 - l0 - l1;
                                    const double u = col + l0 * (t[0].corner & 1) + l1 * (t[1].corner & 1) + l2 * (t[2].corner & 1);
                                    const double v = row + l0 * (t[0].corner >> 1) + l1 * (t[1].corner >> 1) + l2 * (t[2].corner >> 1);
                                    int pdx = sdx, pdy = sdy;
                                    if (shiftsHere && shiftsHere->size() == size_t(w - 1) * size_t(h - 1) * 2)
                                    {
                                        // (round 539) the moved places' edges dithered: each pixel takes the shift of a
                                        // cell up to a cell and a quarter off, so a moved town's square fades into the
                                        // ground round it rather than meeting it at a straight seam
                                        const uint64_t z = Mix((uint64_t(row) << 40) ^ (uint64_t(col) << 24) ^ (uint64_t(half) << 22) ^ (uint64_t(line) << 10) ^ uint64_t(i) ^ seed);
                                        const double ju = (double(z & 0xFFFF) / 65535.0 - 0.5) * 2.5, jv = (double((z >> 16) & 0xFFFF) / 65535.0 - 0.5) * 2.5;
                                        const int jc = std::clamp(int(std::floor(u + ju)), 0, w - 2), jr = std::clamp(int(std::floor(v + jv)), 0, h - 2);
                                        const size_t ji = (size_t(jr) * size_t(w - 1) + size_t(jc)) * 2;
                                        pdx = (*shiftsHere)[ji];
                                        pdy = (*shiftsHere)[ji + 1];
                                        const int sc = int(u) + pdx, sr = int(v) + pdy;
                                        if (sc < 0 || sr < 0 || sc >= w - 1 || sr >= h - 1) { pdx = sdx; pdy = sdy; }
                                    }
                                    if (const uint8_t tx = drapedTexel(u + pdx, v + pdy)) { bytes.push_back(char(tx)); continue; }
                                }
                            }
                            bool here = wet;
                            if (shore)
                            {
                                // the height at the pixel, from its triangle's corners (barycentric)
                                const double px = xs + i + 0.5, py = yc;
                                const double d = double(t[1].y - t[2].y) * (t[0].x - t[2].x) + double(t[2].x - t[1].x) * (t[0].y - t[2].y);
                                if (d != 0)
                                {
                                    const double l0 = (double(t[1].y - t[2].y) * (px - t[2].x) + double(t[2].x - t[1].x) * (py - t[2].y)) / d;
                                    const double l1 = (double(t[2].y - t[0].y) * (px - t[2].x) + double(t[0].x - t[2].x) * (py - t[2].y)) / d;
                                    here = l0 * t[0].h + l1 * t[1].h + (1 - l0 - l1) * t[2].h < 2.0;
                                }
                            }
                            bytes.push_back(char(texelAt(xs + i, top + line + 400, here)));
                        }
                        widest = std::max(widest, offset + count);
                    }
                    bytes[0] = char(uint8_t((widest & 0x7F) | (flag ? 0x80 : 0)));
                    bytes[1] = char(uint8_t(rows));
                    bytes[2] = char(uint8_t(split));
                    bytes[3] = char(uint8_t(hang | (a.corner << 2) | (b.corner << 4) | (c.corner << 6)));
                    const size_t slot = size_t(w * 2 - 2) * size_t(row) + size_t(col * 2 + half);
                    madeWet[slot] = wet ? 1 : 0;
                    made[slot] = std::move(bytes);
                }
            }
        };
        const int rowCount = std::max(0, h - 1);
        const int asked = writeThreads.load();
        int threads = asked > 0 ? asked : int(std::thread::hardware_concurrency());
        threads = std::clamp(threads, 1, 16);
        if (rowCount < 16) threads = 1;
        if (threads == 1)
            for (int row = 0; row < rowCount; row++) makeRow(row);
        else
        {
            std::atomic<int> next{ 0 };
            std::exception_ptr failed;
            std::mutex failedLock;
            std::vector<std::thread> pool;
            for (int t = 0; t < threads; t++)
                pool.emplace_back([&] {
                    try { for (int row; (row = next.fetch_add(1)) < rowCount;) makeRow(row); }
                    catch (...)
                    {
                        std::lock_guard<std::mutex> hold(failedLock);
                        if (!failed) failed = std::current_exception();
                        next.store(rowCount);
                    }
                });
            for (std::thread& t : pool) t.join();
            if (failed) std::rethrow_exception(failed);
        }
        std::map<std::string, uint16_t> known, shapes;
        std::vector<std::string> patches;
        std::vector<uint16_t> map(made.size(), 0xFFFF);
        for (size_t slot = 0; slot < made.size(); slot++)
        {
            if (made[slot].empty()) continue;
            const std::string& bytes = made[slot];
            const bool wet = madeWet[slot] != 0;
            auto it = known.find(bytes);
            uint16_t index;
            // its shape alone (the four header bytes and each row's place and length), for when the file is full
            std::string shape = bytes.substr(0, 4) + (wet ? "w" : "l");
            for (size_t at = 4; at + 1 < bytes.size();) { shape += bytes[at]; shape += bytes[at + 1]; at += 2 + size_t(uint8_t(bytes[at + 1]) & 0x7F); }
            if (it != known.end()) index = it->second;
            else if (patches.size() >= 0xFFFE)
            {
                // the file's limit (65,535 patches): a patch of the same shape already written stands in
                auto same = shapes.find(shape);
                if (same == shapes.end()) continue;
                index = same->second;
            }
            else
            {
                index = uint16_t(patches.size());
                known.emplace(bytes, index);
                shapes.emplace(shape, index);
                patches.push_back(bytes);
            }
            map[slot] = index;
        }

        // the file: header, heights, the patch map, the offsets, the patches
        const size_t count = size_t(w) * size_t(h);
        std::vector<uint8_t> out(0x44 + count, 0);
        int minY = 1 << 30, maxY = -(1 << 30);
        for (int row = 0; row < h; row++)
            for (int col = 0; col < w; col++) { minY = std::min(minY, proj(row, col)); maxY = std::max(maxY, proj(row, col)); }
        Put32(out, 0x00, uint32_t(w));
        Put32(out, 0x04, uint32_t(h));
        Put32(out, 0x08, uint32_t(count));
        Put32(out, 0x0C, uint32_t((w - 1) * (h - 1) * 2));
        Put32(out, 0x10, uint32_t((Mul(land.cell, w - 1) >> 16) + 1));
        Put32(out, 0x14, uint32_t(maxY - minY));
        Put32(out, 0x18, uint32_t(-minY));
        Put32(out, 0x1C, uint32_t(-minY + 2));
        Put32(out, 0x20, 2);
        Put32(out, 0x24, uint32_t(land.cell));
        Put32(out, 0x28, uint32_t(land.rowStep));
        Put32(out, 0x2C, uint32_t(land.heightScale));
        Put32(out, 0x30, 0);
        Put32(out, 0x34, uint32_t(Mask));
        std::memcpy(out.data() + 0x44, land.heights.data(), count);
        const size_t mapAt = count;
        for (uint16_t m : map) { out.push_back(uint8_t(m)); out.push_back(uint8_t(m >> 8)); }
        const size_t offsAt = out.size() - 0x44;
        uint32_t at = 0;
        for (const std::string& p : patches) { for (int i = 0; i < 4; i++) out.push_back(uint8_t(at >> (8 * i))); at += uint32_t(p.size()); }
        const size_t patchAt = out.size() - 0x44;
        for (const std::string& p : patches) out.insert(out.end(), p.begin(), p.end());
        Put32(out, 0x38, uint32_t(mapAt));
        Put32(out, 0x3C, uint32_t(offsAt));
        Put32(out, 0x40, uint32_t(patchAt));
        return out;
    }

    namespace
    {
        std::vector<SceneryObject> KeepOn(const std::vector<uint8_t>& tiles, int vw, int vh, int64_t cell, const std::vector<SceneryObject>& original, SceneryKept* counts,
                                          const std::vector<uint8_t>* borrowedTiles);
    }

    std::vector<SceneryObject> KeepScenery(const Terrain& made, const std::vector<SceneryObject>& original, SceneryKept* counts, const Terrain* borrowed)
    {
        const bool same = borrowed && borrowed->width == made.width && borrowed->height == made.height;
        return KeepOn(made.tiles, made.width, made.height, made.header[9] ? int64_t(made.header[9]) : 1310982, original, counts, same ? &borrowed->tiles : nullptr);
    }

    std::vector<SceneryObject> KeepScenery(const Land& made, const std::vector<SceneryObject>& original, SceneryKept* counts, const Terrain* borrowed)
    {
        const bool same = borrowed && borrowed->width == made.width && borrowed->height == made.height;
        return KeepOn(made.atm, made.width, made.height, made.cell > 0 ? int64_t(made.cell) : 1310982, original, counts, same ? &borrowed->tiles : nullptr);
    }

    namespace
    {
    std::vector<SceneryObject> KeepOn(const std::vector<uint8_t>& tiles, int vw, int vh, int64_t cell, const std::vector<SceneryObject>& original, SceneryKept* counts,
                                      const std::vector<uint8_t>* borrowedTiles)
    {
        std::vector<SceneryObject> out;
        SceneryKept n;
        const int cw = vw - 1, ch = vh - 1;
        if (cw < 1 || ch < 1 || tiles.size() < size_t(cw) * size_t(ch)) { if (counts) *counts = n; return original; }
        auto at = [&](int cx, int cy) { return tiles[size_t(cy) * size_t(cw) + size_t(cx)]; };
        auto dry = [&](int cx, int cy) {
            if (cx < 0 || cy < 0 || cx >= cw || cy >= ch) return false;
            const int type = at(cx, cy) & 0xF;
            return type != 1 && type != 2 && type != 3 && type != 8;
        };
        auto slope = [&](int cx, int cy) { return at(cx, cy) >> 4; };
        auto cellOf = [&](int world) { return int((int64_t(world) << 16) / cell); };
        auto middleOf = [&](int c) { return int((int64_t(c) * cell + cell / 2) >> 16); };    // a cell's middle, world units
        for (const SceneryObject& o : original)
        {
            const int cx = cellOf(o.x), cy = cellOf(o.y);
            const bool tree = o.type >= 0xCF && o.type <= 0xE5;
            if (UnseenScenery(o.type)) { out.push_back(o); n.kept++; n.each.push_back(0); continue; }
            if (o.type >= 445 && o.type <= 447)
            {
                auto endWet = [&](int x, int y) {
                    const int ex = cellOf(x), ey = cellOf(y);
                    if (ex < 0 || ey < 0 || ex >= cw || ey >= ch) return false;
                    const int type = at(ex, ey) & 0xF;
                    return type >= 1 && type <= 3;
                };
                if (!endWet(o.extra[0], o.extra[1]) && !endWet(o.extra[2], o.extra[3])) { out.push_back(o); n.kept++; n.each.push_back(0); }
                else { n.dropped++; n.each.push_back(2); }
                continue;
            }
            if (tree)
            {
                auto fits = [&](int x, int y) { return dry(x, y) && slope(x, y) <= 5; };
                if (fits(cx, cy)) { out.push_back(o); n.kept++; n.each.push_back(0); continue; }
                // the nearest cell that fits, ring by ring (the first found on the nearest ring, read row by row)
                bool found = false;
                for (int r = 1; r <= 4 && !found; r++)
                    for (int y = cy - r; y <= cy + r && !found; y++)
                        for (int x = cx - r; x <= cx + r && !found; x++)
                        {
                            if (std::max(std::abs(x - cx), std::abs(y - cy)) != r || !fits(x, y)) continue;
                            SceneryObject m = o;
                            m.x = middleOf(x);
                            m.y = middleOf(y);
                            out.push_back(m);
                            n.moved++;
                            n.each.push_back(1);
                            found = true;
                        }
                if (!found) { n.dropped++; n.each.push_back(2); }
                continue;
            }
            // (round 537) or in the water where the original stood it in the water too
            auto wetBoth = [&]() {
                if (!borrowedTiles || cx < 0 || cy < 0 || cx >= cw || cy >= ch || borrowedTiles->size() < tiles.size()) return false;
                const int a = at(cx, cy) & 0xF, b = (*borrowedTiles)[size_t(cy) * size_t(cw) + size_t(cx)] & 0xF;
                return a >= 1 && a <= 3 && b >= 1 && b <= 3;
            };
            const bool fits = dry(cx, cy) || wetBoth();
            if (fits) { out.push_back(o); n.kept++; n.each.push_back(0); }
            else { n.dropped++; n.each.push_back(2); }
        }
        if (counts) *counts = n;
        return out;
    }
    }

    // (round 539, V034-PLAN.md 3.4, lands=3) the original's towns moved by the seed
    namespace
    {
        bool BridgeType(int t) { return t >= 445 && t <= 447; }
        bool TreeType(int t) { return t >= 0xCF && t <= 0xE5; }
        int64_t CellOf(const Terrain& t) { return t.header[9] ? int64_t(int32_t(t.header[9])) : 1310982; }
        bool InMove(const TownMove& m, int cx, int cy, int side)    // side 0 the town's place, 1 the place it goes to
        {
            const int ox = side ? m.dx : 0, oy = side ? m.dy : 0;
            return cx >= m.x0 + ox && cx < m.x1 + ox && cy >= m.y0 + oy && cy < m.y1 + oy;
        }
    }

    std::vector<TownMove> PlanTownMoves(uint64_t seed, const Terrain& original, const std::vector<SceneryObject>& scenery,
                                        const std::vector<std::pair<int, int>>& keepClear, int margin, bool moveTowns, int newTowns)
    {
        std::vector<TownMove> moves;
        const int cw = original.width - 1, ch = original.height - 1;
        if (cw < 8 || ch < 8 || original.tiles.size() < size_t(cw) * size_t(ch)) return moves;
        const int64_t cell = CellOf(original);
        auto toCell = [&](int w, int lim) { return std::clamp(int((int64_t(w) << 16) / cell), 0, lim - 1); };
        // the built things (houses, lamps, fences, walls: not trees, bridges or the unseen markers), grouped where
        // they stand within 6 cells of each other
        struct P { int x, y; };
        std::vector<P> built, bridgeEnds, clear;
        for (const SceneryObject& o : scenery)
        {
            if (BridgeType(o.type))
            {
                for (int e = 0; e < 3; e++)
                {
                    const int wx = e == 0 ? o.x : o.extra[e == 1 ? 0 : 2], wy = e == 0 ? o.y : o.extra[e == 1 ? 1 : 3];
                    bridgeEnds.push_back({ toCell(wx, cw), toCell(wy, ch) });
                }
                continue;
            }
            if (UnseenScenery(o.type) || TreeType(o.type)) continue;
            built.push_back({ toCell(o.x, cw), toCell(o.y, ch) });
        }
        for (const auto& [wx, wy] : keepClear) clear.push_back({ toCell(wx, cw), toCell(wy, ch) });
        std::vector<int> group(built.size());
        for (size_t i = 0; i < built.size(); i++) group[i] = int(i);
        auto find = [&](int i) { while (group[size_t(i)] != i) i = group[size_t(i)] = group[size_t(group[size_t(i)])]; return i; };
        for (size_t i = 0; i < built.size(); i++)
            for (size_t j = i + 1; j < built.size(); j++)
                if (std::max(std::abs(built[i].x - built[j].x), std::abs(built[i].y - built[j].y)) <= 6) group[size_t(find(int(i)))] = find(int(j));
        struct Box { int x0, y0, x1, y1, n = 0; };
        std::map<int, Box> boxes;
        for (size_t i = 0; i < built.size(); i++)
        {
            auto [it, fresh] = boxes.try_emplace(find(int(i)), Box{ built[i].x, built[i].y, built[i].x + 1, built[i].y + 1 });
            Box& b = it->second;
            b.x0 = std::min(b.x0, built[i].x); b.y0 = std::min(b.y0, built[i].y);
            b.x1 = std::max(b.x1, built[i].x + 1); b.y1 = std::max(b.y1, built[i].y + 1);
            b.n++;
        }
        std::vector<Box> towns;
        for (auto& [k, b] : boxes)
        {
            b.x0 = std::max(1, b.x0 - margin); b.y0 = std::max(1, b.y0 - margin);
            b.x1 = std::min(cw - 1, b.x1 + margin); b.y1 = std::min(ch - 1, b.y1 + margin);
            towns.push_back(b);
        }
        // the largest first (the most room left for it); ties by place, so the order is the same everywhere
        std::sort(towns.begin(), towns.end(), [](const Box& a, const Box& b) {
            const int sa = (a.x1 - a.x0) * (a.y1 - a.y0), sb = (b.x1 - b.x0) * (b.y1 - b.y0);
            return sa != sb ? sa > sb : (a.y0 != b.y0 ? a.y0 < b.y0 : a.x0 < b.x0);
        });
        auto dryIn = [&](int x0, int y0, int x1, int y1) {
            for (int y = y0; y < y1; y++)
                for (int x = x0; x < x1; x++)
                {
                    const int t = original.tiles[size_t(y) * size_t(cw) + size_t(x)] & 15;
                    if ((t >= 1 && t <= 3) || t == 8) return false;
                }
            return true;
        };
        auto anyIn = [](const std::vector<P>& ps, int x0, int y0, int x1, int y1) {
            for (const P& p : ps) if (p.x >= x0 && p.x < x1 && p.y >= y0 && p.y < y1) return true;
            return false;
        };
        // every town's place taken (those that stay as well): nothing is moved onto another town
        std::vector<Box> taken = towns;
        auto overlaps = [&](int x0, int y0, int x1, int y1, int gap) {
            for (const Box& b : taken)
                if (x0 < b.x1 + gap && b.x0 < x1 + gap && y0 < b.y1 + gap && b.y0 < y1 + gap) return true;
            return false;
        };
        uint64_t r = Mix(seed ^ 0x546F776E4D6F7665ull);     // "TownMove"
        // (round 541) the original's high ground, as KeepHighlands keeps it (its top 12%): no town is put on it or
        // moved off it (the two kept grounds would meet in a cliff too steep to draw)
        const uint32_t hmask = original.header[13] ? original.header[13] : 0xFF;
        int highLine = 256;
        if (original.heights.size() >= size_t(original.width) * size_t(original.height))
        {
            std::vector<int> dryH;
            for (uint8_t v : original.heights) if (v & hmask) dryH.push_back(int(v & hmask));
            if (dryH.size() >= 16)
            {
                std::sort(dryH.begin(), dryH.end());
                highLine = std::max(dryH[std::min(dryH.size() - 1, dryH.size() * 88 / 100)], dryH.front() + 1);
            }
        }
        auto lowIn = [&](int x0, int y0, int x1, int y1) {
            for (int y = std::max(0, y0 - 3); y <= std::min(original.height - 1, y1 + 3); y++)
                for (int x = std::max(0, x0 - 3); x <= std::min(original.width - 1, x1 + 3); x++)
                    if (int(original.heights[size_t(y) * size_t(original.width) + size_t(x)] & hmask) >= highLine) return false;
            return true;
        };
        // a free square of a box's size: dry, clear of every town (2 cells), the bridges' ends and the kept-clear places
        auto place = [&](const Box& b, bool copy) {
            const int bw = b.x1 - b.x0, bh = b.y1 - b.y0;
            for (int attempt = 0; attempt < 400; attempt++)
            {
                r = Mix(r);
                const int tx = 1 + int(r % uint64_t(std::max(1, cw - 1 - bw)));
                const int ty = 1 + int((r >> 32) % uint64_t(std::max(1, ch - 1 - bh)));
                if (tx + bw > cw - 1 || ty + bh > ch - 1) continue;
                if (overlaps(tx, ty, tx + bw, ty + bh, 2)) continue;
                if (!dryIn(tx, ty, tx + bw, ty + bh) || !lowIn(tx, ty, tx + bw, ty + bh)) continue;
                if (anyIn(bridgeEnds, tx - 1, ty - 1, tx + bw + 1, ty + bh + 1)) continue;
                if (anyIn(clear, tx - 6, ty - 6, tx + bw + 6, ty + bh + 6)) continue;
                TownMove m{ b.x0, b.y0, b.x1, b.y1, tx - b.x0, ty - b.y0 };
                m.copy = copy;
                moves.push_back(m);
                taken.push_back({ tx, ty, tx + bw, ty + bh });
                return true;
            }
            return false;
        };
        std::vector<Box> movable;
        for (const Box& b : towns)
        {
            const int bw = b.x1 - b.x0, bh = b.y1 - b.y0;
            // a city (a third of the map or more), a town by the water or a bridge stays
            if (bw * 3 > cw || bh * 3 > ch) continue;
            if (!dryIn(b.x0, b.y0, b.x1, b.y1) || anyIn(bridgeEnds, b.x0 - 1, b.y0 - 1, b.x1 + 1, b.y1 + 1)) continue;
            if (!lowIn(b.x0, b.y0, b.x1, b.y1)) continue;
            movable.push_back(b);
            if (moveTowns) place(b, false);
        }
        // (round 541, lands=4) new villages: copies of the original's own (its villages, two built things or more,
        // before its lone farms), `newTowns` percent as many as could move, each where the seed finds room
        if (newTowns > 0 && !movable.empty())
        {
            std::vector<Box> sources;
            for (const Box& b : movable) if (b.n >= 2) sources.push_back(b);
            if (sources.empty()) sources = movable;
            const int want = std::max(1, int((int64_t(movable.size()) * newTowns + 50) / 100));
            for (int k = 0; k < want; k++)
            {
                r = Mix(r);
                place(sources[size_t(r % sources.size())], true);
            }
        }
        return moves;
    }

    std::vector<int16_t> TownShifts(const std::vector<TownMove>& moves, int cellsW, int cellsH)
    {
        std::vector<int16_t> out(size_t(cellsW) * size_t(cellsH) * 2, 0);
        for (const TownMove& m : moves)
            for (int y = m.y0; y < m.y1; y++)
                for (int x = m.x0; x < m.x1; x++)
                {
                    const int ax = x + m.dx, ay = y + m.dy;
                    if (x < 0 || y < 0 || x >= cellsW || y >= cellsH || ax < 0 || ay < 0 || ax >= cellsW || ay >= cellsH) continue;
                    const size_t here = (size_t(y) * size_t(cellsW) + size_t(x)) * 2, there = (size_t(ay) * size_t(cellsW) + size_t(ax)) * 2;
                    if (!m.copy) { out[here] = int16_t(m.dx); out[here + 1] = int16_t(m.dy); }    // the town's old place: the open ground's painting
                    out[there] = int16_t(-m.dx); out[there + 1] = int16_t(-m.dy);       // its new place (or its copy's): the town's
                }
        return out;
    }

    Terrain MovedOriginal(const Terrain& original, const std::vector<TownMove>& moves)
    {
        Terrain t = original;
        const int w = original.width, cw = w - 1;
        for (const TownMove& m : moves)
        {
            // the vertices round the cells and the cells, each swapped with its place moved
            for (int y = m.y0; y <= m.y1; y++)
                for (int x = m.x0; x <= m.x1; x++)
                {
                    const int ax = x + m.dx, ay = y + m.dy;
                    if (ax < 0 || ay < 0 || ax >= w || ay >= original.height || x >= w || y >= original.height) continue;
                    const bool cellToo = x < m.x1 && y < m.y1 && ax < cw && ay < original.height - 1 && t.tiles.size() >= size_t(cw) * size_t(original.height - 1);
                    if (m.copy)
                    {
                        // (round 541) a new village: the original's ground copied, the original's own left as it is
                        t.heights[size_t(ay) * size_t(w) + size_t(ax)] = original.heights[size_t(y) * size_t(w) + size_t(x)];
                        if (cellToo) t.tiles[size_t(ay) * size_t(cw) + size_t(ax)] = original.tiles[size_t(y) * size_t(cw) + size_t(x)];
                        continue;
                    }
                    std::swap(t.heights[size_t(y) * size_t(w) + size_t(x)], t.heights[size_t(ay) * size_t(w) + size_t(ax)]);
                    if (cellToo) std::swap(t.tiles[size_t(y) * size_t(cw) + size_t(x)], t.tiles[size_t(ay) * size_t(cw) + size_t(ax)]);
                }
        }
        return t;
    }

    std::vector<SceneryObject> MoveScenery(const std::vector<SceneryObject>& scenery, const std::vector<TownMove>& moves, const Terrain& original)
    {
        std::vector<SceneryObject> out;
        const int64_t cell = CellOf(original);
        const int cw = original.width - 1, ch = original.height - 1;
        auto cellOf = [&](const SceneryObject& o, int& cx, int& cy) {
            cx = int((int64_t(o.x) << 16) / cell); cy = int((int64_t(o.y) << 16) / cell);
            return cx >= 0 && cy >= 0 && cx < cw && cy < ch;
        };
        // (round 541) what stood where a new village goes (trees, a lone lamp in the fields) gives it room
        for (const SceneryObject& o : scenery)
        {
            int cx = 0, cy = 0;
            bool under = false;
            if (!BridgeType(o.type) && !UnseenScenery(o.type) && cellOf(o, cx, cy))
                for (const TownMove& m : moves) if (m.copy && InMove(m, cx, cy, 1)) { under = true; break; }
            if (!under) out.push_back(o);
        }
        for (SceneryObject& o : out)
        {
            if (BridgeType(o.type)) continue;      // (a bridge stays over its river; no move takes in its ends)
            int cx = 0, cy = 0;
            if (!cellOf(o, cx, cy)) continue;
            for (const TownMove& m : moves)
            {
                if (m.copy) continue;
                int sx = 0, sy = 0;
                if (InMove(m, cx, cy, 0)) { sx = m.dx; sy = m.dy; }
                else if (InMove(m, cx, cy, 1)) { sx = -m.dx; sy = -m.dy; }
                else continue;
                o.x += int((int64_t(sx) * cell) >> 16);
                o.y += int((int64_t(sy) * cell) >> 16);
                break;
            }
        }
        // (round 541) the new villages' things, after the rest (the list's order kept for what was there)
        for (const TownMove& m : moves)
        {
            if (!m.copy) continue;
            for (const SceneryObject& o : scenery)
            {
                int cx = 0, cy = 0;
                if (BridgeType(o.type) || !cellOf(o, cx, cy) || !InMove(m, cx, cy, 0)) continue;
                SceneryObject c = o;
                c.x += int((int64_t(m.dx) * cell) >> 16);
                c.y += int((int64_t(m.dy) * cell) >> 16);
                out.push_back(c);
            }
        }
        return out;
    }

    // (round 570, V034-PLAN.md 5.5 / 5.9) the borrowed map at a larger size, for a made map that size
    Terrain Enlarged(const Terrain& t, int width, int height)
    {
        if (width <= t.width && height <= t.height) return t;
        width = std::max(width, t.width);
        height = std::max(height, t.height);
        Terrain e;
        e.width = width;
        e.height = height;
        e.heightScale = t.heightScale;
        e.yBase = t.yBase;
        std::copy(std::begin(t.header), std::end(t.header), std::begin(e.header));
        e.header[0] = uint32_t(width);
        e.header[1] = uint32_t(height);
        e.header[2] = uint32_t(width) * uint32_t(height);
        const int64_t cell = t.header[9] ? int64_t(t.header[9]) : 1310982;
        e.header[4] = uint32_t((int64_t(width - 1) * cell) >> 16);
        const double fx = double(t.width - 1) / double(width - 1), fy = double(t.height - 1) / double(height - 1);
        const uint32_t mask = t.header[13] ? t.header[13] : 0xFF;
        const bool smooth = (mask & 0xFF) == 0xFF;
        e.heights.assign(size_t(width) * size_t(height), 0);
        if (t.heights.size() >= size_t(t.width) * size_t(t.height))
            for (int y = 0; y < height; y++)
                for (int x = 0; x < width; x++)
                {
                    const double sx = x * fx, sy = y * fy;
                    const int x0 = std::min(int(sx), t.width - 1), y0 = std::min(int(sy), t.height - 1);
                    const int x1 = std::min(x0 + 1, t.width - 1), y1 = std::min(y0 + 1, t.height - 1);
                    auto h = [&](int vx, int vy) { return t.heights[size_t(vy) * size_t(t.width) + size_t(vx)]; };
                    const int nx = std::min(int(std::lround(sx)), t.width - 1), ny = std::min(int(std::lround(sy)), t.height - 1);
                    uint8_t v = h(nx, ny);
                    // between the original's own heights; the water (0) kept where the nearest of them is water
                    if (smooth && v != 0)
                    {
                        const double ax = sx - x0, ay = sy - y0;
                        const double top = h(x0, y0) * (1 - ax) + h(x1, y0) * ax, bottom = h(x0, y1) * (1 - ax) + h(x1, y1) * ax;
                        v = uint8_t(std::clamp(int(std::lround(top * (1 - ay) + bottom * ay)), 1, 255));
                    }
                    e.heights[size_t(y) * size_t(width) + size_t(x)] = v;
                }
        const int cw = t.width - 1, ch = t.height - 1, nw = width - 1, nh = height - 1;
        if (t.tiles.size() >= size_t(cw) * size_t(ch))
        {
            e.tiles.assign(size_t(nw) * size_t(nh), 2);
            for (int y = 0; y < nh; y++)
                for (int x = 0; x < nw; x++)
                {
                    const int cx = std::min(cw - 1, int((x + 0.5) * double(cw) / double(nw)));
                    const int cy = std::min(ch - 1, int((y + 0.5) * double(ch) / double(nh)));
                    e.tiles[size_t(y) * size_t(nw) + size_t(x)] = t.tiles[size_t(cy) * size_t(cw) + size_t(cx)];
                }
        }
        e.triangles = nw * nh * 2;
        return e;
    }

    std::vector<SceneryObject> ScaledScenery(const std::vector<SceneryObject>& list, double sx, double sy)
    {
        std::vector<SceneryObject> out = list;
        for (SceneryObject& o : out)
        {
            o.x = int(ScaleWorld(double(o.x), sx));
            o.y = int(ScaleWorld(double(o.y), sy));
            if (o.type >= 445 && o.type <= 447)
            {
                o.extra[0] = int(ScaleWorld(double(o.extra[0]), sx));
                o.extra[1] = int(ScaleWorld(double(o.extra[1]), sy));
                o.extra[2] = int(ScaleWorld(double(o.extra[2]), sx));
                o.extra[3] = int(ScaleWorld(double(o.extra[3]), sy));
            }
        }
        return out;
    }
}
