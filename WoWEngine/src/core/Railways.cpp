#include "core/Railways.h"

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace wow::railways
{
    namespace
    {
        // the points of a line further than `tolerance` from the line between its ends kept (Douglas and Peucker)
        void Simplify(const std::vector<std::array<double, 2>>& in, size_t a, size_t b, double tolerance, std::vector<std::array<double, 2>>& out)
        {
            double worst = -1;
            size_t at = a;
            const double dx = in[b][0] - in[a][0], dy = in[b][1] - in[a][1], len = std::max(1e-9, std::hypot(dx, dy));
            for (size_t i = a + 1; i < b; i++)
            {
                const double d = std::abs((in[i][0] - in[a][0]) * dy - (in[i][1] - in[a][1]) * dx) / len;
                if (d > worst) { worst = d; at = i; }
            }
            if (worst > tolerance)
            {
                Simplify(in, a, at, tolerance, out);
                Simplify(in, at, b, tolerance, out);
            }
            else out.push_back(in[b]);
        }

        // The bed in cells, each cell's type at its top left vertex, and the band followed along it: from a point
        // well inside a stretch of band, a step of two cells on, then the band's run across there (along the
        // normal, half a cell at a time) gives its middle and its width; a track's band is 3 to 11 cells across.
        // Where the run isn't a track's (a crossing road, a bridge's ends, a yard) the line goes straight on, up to
        // twenty cells, to find the band again past it.
        struct Bed
        {
            int w = 0, h = 0;
            std::vector<uint8_t> on;        // the bed
            std::vector<int> owner;         // the line that has gone along this cell (-1 none)
            bool At(double x, double y) const
            {
                const int cx = int(std::floor(x)), cy = int(std::floor(y));
                return cx >= 0 && cy >= 0 && cx < w && cy < h && on[size_t(cy) * size_t(w) + size_t(cx)];
            }
            // the run of bed across (x, y) along (nx, ny), cells: its middle's offset and its width, the run that
            // reaches nearest the point
            bool Run(double x, double y, double nx, double ny, double& middle, double& width) const
            {
                constexpr double Step = 0.5, Reach = 10;
                double bestLo = 0, bestHi = 0, bestGap = 1e9;
                double lo = 0;
                bool in = false;
                for (double t = -Reach; t <= Reach + 1e-9; t += Step)
                {
                    const bool b = At(x + nx * t, y + ny * t);
                    if (b && !in) { lo = t; in = true; }
                    if ((!b || t + Step > Reach + 1e-9) && in)
                    {
                        const double hi = b ? t : t - Step, gap = hi < 0 ? -hi : lo > 0 ? lo : 0;
                        if (gap < bestGap) { bestGap = gap; bestLo = lo; bestHi = hi; }
                        in = false;
                    }
                }
                if (bestGap > 1.5) return false;
                middle = (bestLo + bestHi) / 2;
                width = bestHi - bestLo + Step;
                return true;
            }
        };
        constexpr double MinWidth = 3, MaxWidth = 11;

        // the band's direction round a cell: the long axis of the bed cells within 10 cells, if it's long enough
        bool Axis(const Bed& bed, int cx, int cy, double& dx, double& dy)
        {
            double n = 0, mx = 0, my = 0, sxx = 0, syy = 0, sxy = 0;
            constexpr int R = 10;
            for (int y = cy - R; y <= cy + R; y++)
                for (int x = cx - R; x <= cx + R; x++)
                    if ((x - cx) * (x - cx) + (y - cy) * (y - cy) <= R * R && bed.At(x + 0.5, y + 0.5)) { n++; mx += x; my += y; }
            if (n < 40) return false;
            mx /= n; my /= n;
            for (int y = cy - R; y <= cy + R; y++)
                for (int x = cx - R; x <= cx + R; x++)
                    if ((x - cx) * (x - cx) + (y - cy) * (y - cy) <= R * R && bed.At(x + 0.5, y + 0.5))
                    { sxx += (x - mx) * (x - mx); syy += (y - my) * (y - my); sxy += (x - mx) * (y - my); }
            const double tr = sxx + syy, det = sxx * syy - sxy * sxy, l1 = tr / 2 + std::sqrt(std::max(0.0, tr * tr / 4 - det)), l2 = tr - l1;
            if (l1 < 3 * std::max(l2, 1e-9)) return false;
            dx = sxy; dy = l1 - sxx;
            if (std::abs(dx) + std::abs(dy) < 1e-9) { dx = sxx >= syy ? 1 : 0; dy = sxx >= syy ? 0 : 1; }
            const double len = std::hypot(dx, dy);
            dx /= len; dy /= len;
            return true;
        }

        // followed one way from (x, y) along (dx, dy): its points, cells, not the first
        std::vector<std::array<double, 2>> Follow(Bed& bed, int id, double x, double y, double dx, double dy, int& good, int& steps)
        {
            std::vector<std::array<double, 2>> out;
            constexpr double Step = 2;
            int gap = 0;
            size_t lastGood = 0;
            for (int n = 0; n < 4000; n++)
            {
                const double px = x + dx * Step, py = y + dy * Step;
                if (px < 0 || py < 0 || px >= bed.w || py >= bed.h) break;
                double middle, width;
                // (a middle more than a cell to the side is the band's edge or something else's: the line keeps on)
                if (bed.Run(px, py, -dy, dx, middle, width) && width >= MinWidth && width <= MaxWidth && std::abs(middle) <= 1.0)
                {
                    const double qx = px - dy * middle, qy = py + dx * middle;
                    // another line's ground: the two join here
                    const int cx = int(qx), cy = int(qy);
                    const int o = bed.owner[size_t(cy) * size_t(bed.w) + size_t(cx)];
                    out.push_back({ qx, qy });
                    lastGood = out.size();
                    good++;
                    steps = int(out.size());
                    if (o >= 0 && o != id && n > 2) break;
                    // the way on: eased toward where the middle went
                    double ndx = qx - x, ndy = qy - y;
                    const double len = std::hypot(ndx, ndy);
                    if (len > 0) { ndx /= len; ndy /= len; dx = dx * 0.5 + ndx * 0.5; dy = dy * 0.5 + ndy * 0.5; const double l = std::hypot(dx, dy); dx /= l; dy /= l; }
                    x = qx; y = qy;
                    gap = 0;
                }
                else
                {
                    if (++gap > 10) break;
                    out.push_back({ px, py });
                    x = px; y = py;
                }
            }
            out.resize(lastGood);
            return out;
        }
    }

    std::vector<Line> Trace(const Landscape& land)
    {
        std::vector<Line> lines;
        Bed bed;
        bed.w = land.Width(); bed.h = land.Height();
        if (bed.w < 3 || bed.h < 3) return lines;
        const double cell = double(land.Cell()) / 65536.0;
        bed.on.assign(size_t(bed.w) * size_t(bed.h), 0);
        bed.owner.assign(bed.on.size(), -1);
        for (int y = 0; y < bed.h; y++)
            for (int x = 0; x < bed.w; x++)
                bed.on[size_t(y) * size_t(bed.w) + size_t(x)] = (land.At(x, y).atm & 15) == TrackType;
        // each stretch of band not gone along yet, in the map's order, followed both ways from where it's found
        for (int cy = 0; cy < bed.h; cy++)
            for (int cx = 0; cx < bed.w; cx++)
            {
                const size_t i = size_t(cy) * size_t(bed.w) + size_t(cx);
                if (!bed.on[i] || bed.owner[i] >= 0) continue;
                double dx, dy, middle, width;
                if (!Axis(bed, cx, cy, dx, dy)) continue;
                const double sx0 = cx + 0.5, sy0 = cy + 0.5;
                if (!bed.Run(sx0, sy0, -dy, dx, middle, width) || width < MinWidth + 1 || width > MaxWidth) continue;
                const double sx = sx0 - dy * middle, sy = sy0 + dx * middle;
                if (bed.owner[size_t(int(sy)) * size_t(bed.w) + size_t(int(sx))] >= 0) continue;
                const int id = int(lines.size());
                int good = 0, stepsBack = 0, stepsOn = 0;
                std::vector<std::array<double, 2>> back = Follow(bed, id, sx, sy, -dx, -dy, good, stepsBack);
                std::vector<std::array<double, 2>> pts(back.rbegin(), back.rend());
                pts.push_back({ sx, sy });
                for (const auto& p : Follow(bed, id, sx, sy, dx, dy, good, stepsOn)) pts.push_back(p);
                // (mostly over band: a line that went on more by guess than by band isn't a railway's)
                const bool solid = good * 4 >= int(pts.size() - 1) * 3;
                // the cells it went along (its band, 4 cells either way) taken, so it isn't found again
                for (size_t k = 0; k < pts.size(); k++)
                {
                    const auto& a = pts[k];
                    const auto& b = pts[std::min(k + 1, pts.size() - 1)];
                    for (double t = 0; t <= 1.0; t += 0.25)
                    {
                        const double px = a[0] + (b[0] - a[0]) * t, py = a[1] + (b[1] - a[1]) * t;
                        for (int y = int(py) - 4; y <= int(py) + 4; y++)
                            for (int x = int(px) - 4; x <= int(px) + 4; x++)
                                if (x >= 0 && y >= 0 && x < bed.w && y < bed.h && (x - px) * (x - px) + (y - py) * (y - py) <= 20.25)
                                {
                                    int& o = bed.owner[size_t(y) * size_t(bed.w) + size_t(x)];
                                    if (o < 0) o = id;
                                }
                    }
                }
                double length = 0;
                for (size_t k = 1; k < pts.size(); k++) length += std::hypot(pts[k][0] - pts[k - 1][0], pts[k][1] - pts[k - 1][1]);
                Line line;
                if (length >= 15 && solid)
                {
                    // a line ending within a few cells of the map's edge runs on to it, as the band does
                    for (int end = 0; end < 2 && pts.size() >= 2; end++)
                    {
                        const auto a = end ? pts.back() : pts.front();
                        const auto b = end ? pts[pts.size() - std::min<size_t>(pts.size(), 4)] : pts[std::min<size_t>(pts.size() - 1, 3)];
                        const double ex = a[0] - b[0], ey = a[1] - b[1], len = std::hypot(ex, ey);
                        if (len < 1) continue;
                        double t = 1e18;
                        if (ex > 0) t = std::min(t, (bed.w - a[0]) / (ex / len)); else if (ex < 0) t = std::min(t, a[0] / (-ex / len));
                        if (ey > 0) t = std::min(t, (bed.h - a[1]) / (ey / len)); else if (ey < 0) t = std::min(t, a[1] / (-ey / len));
                        if (t > 0.25 && t < 8)
                        {
                            const std::array<double, 2> e{ a[0] + ex / len * t, a[1] + ey / len * t };
                            if (end) pts.push_back(e); else pts.insert(pts.begin(), e);
                        }
                    }
                    for (auto& p : pts) { p[0] *= cell; p[1] *= cell; }
                    line.points.push_back(pts[0]);
                    Simplify(pts, 0, pts.size() - 1, 0.5 * cell, line.points);
                }
                lines.push_back(std::move(line));
            }
        // (ids are the lines' places while following: the short ones left out only now)
        std::vector<Line> kept;
        for (auto& l : lines) if (l.points.size() >= 2) kept.push_back(std::move(l));
        return kept;
    }

    double Length(const Line& line)
    {
        double s = 0;
        for (size_t i = 1; i < line.points.size(); i++)
            s += std::hypot(line.points[i][0] - line.points[i - 1][0], line.points[i][1] - line.points[i - 1][1]);
        return s;
    }

    std::array<double, 2> At(const Line& line, double along)
    {
        if (line.points.empty()) return { 0, 0 };
        if (along <= 0) return line.points.front();
        for (size_t i = 1; i < line.points.size(); i++)
        {
            const auto& a = line.points[i - 1];
            const auto& b = line.points[i];
            const double len = std::hypot(b[0] - a[0], b[1] - a[1]);
            if (along <= len && len > 0) return { a[0] + (b[0] - a[0]) * along / len, a[1] + (b[1] - a[1]) * along / len };
            along -= len;
        }
        return line.points.back();
    }

    Near Nearest(const std::vector<Line>& lines, double x, double y)
    {
        Near best;
        for (size_t l = 0; l < lines.size(); l++)
        {
            double s = 0;
            const auto& p = lines[l].points;
            for (size_t i = 1; i < p.size(); i++)
            {
                const double dx = p[i][0] - p[i - 1][0], dy = p[i][1] - p[i - 1][1], len2 = dx * dx + dy * dy, len = std::sqrt(len2);
                if (len2 > 0)
                {
                    const double t = std::clamp(((x - p[i - 1][0]) * dx + (y - p[i - 1][1]) * dy) / len2, 0.0, 1.0);
                    const double qx = p[i - 1][0] + dx * t, qy = p[i - 1][1] + dy * t, d = std::hypot(x - qx, y - qy);
                    if (!best.found || d < best.distance) best = { true, l, s + len * t, qx, qy, d };
                }
                s += len;
            }
        }
        return best;
    }

    bool Straight(const Line& line, double along, double half, double tolerance, double& dx, double& dy)
    {
        if (along - half < 0 || along + half > Length(line)) return false;
        const auto a = At(line, along - half), b = At(line, along + half);
        const double cx = b[0] - a[0], cy = b[1] - a[1], len = std::hypot(cx, cy);
        if (len < half) return false;
        dx = cx / len; dy = cy / len;
        // the points between (and the chord's ends' own neighbours are on it), each within the tolerance
        double s = 0;
        for (size_t i = 0; i < line.points.size(); i++)
        {
            if (i) s += std::hypot(line.points[i][0] - line.points[i - 1][0], line.points[i][1] - line.points[i - 1][1]);
            if (s <= along - half || s >= along + half) continue;
            const double d = std::abs((line.points[i][0] - a[0]) * dy - (line.points[i][1] - a[1]) * dx);
            if (d > tolerance) return false;
        }
        return true;
    }

    namespace
    {
        uint64_t Mix(uint64_t x)
        {
            x += 0x9E3779B97F4A7C15ull;
            x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ull;
            x = (x ^ (x >> 27)) * 0x94D049BB133111EBull;
            return x ^ (x >> 31);
        }
        double Unit(uint64_t& state) { state = Mix(state); return double(state >> 11) / double(1ull << 53); }
        std::array<double, 2> EdgePoint(const Exit& e, double w, double h, double inset)
        {
            const double at = std::clamp(e.at, 0.1, 0.9);
            switch (e.edge & 3)
            {
            case 0: return { at * w, inset };
            case 1: return { w - inset, at * h };
            case 2: return { at * w, h - inset };
            default: return { inset, at * h };
            }
        }
    }

    bool Linked(uint64_t seed, int a, int b, int percent)
    {
        if (percent <= 0 || a == b) return false;
        if (percent >= 100) return true;
        const uint64_t lo = uint64_t(std::min(a, b)), hi = uint64_t(std::max(a, b));
        return int(Mix(seed ^ Mix(0x7261696Cull + lo * 64 + hi)) % 100) < percent;     // ("rail")
    }

    Exit EdgeExit(double x, double y, double w, double h)
    {
        const double d[4] = { y, w - x, h - y, x };
        int best = 0;
        for (int i = 1; i < 4; i++) if (d[i] < d[best]) best = i;
        Exit e;
        e.edge = best;
        e.at = best % 2 == 0 ? (w > 0 ? x / w : 0.5) : (h > 0 ? y / h : 0.5);
        e.at = std::clamp(e.at, 0.0, 1.0);
        return e;
    }

    std::vector<Line> PlanFromPlaces(uint64_t seed, const std::vector<std::array<int, 2>>& places, double w, double h)
    {
        std::vector<Exit> exits;
        for (const auto& e : places)
        {
            const Exit x = EdgeExit(e[0], e[1], w, h);
            bool same = false;
            for (const auto& o : exits) if (o.edge == x.edge && std::abs(o.at - x.at) < 0.08) same = true;
            if (!same) exits.push_back(x);
        }
        return Plan(seed, exits, w, h);
    }

    std::vector<Line> Plan(uint64_t seed, const std::vector<Exit>& exits, double w, double h, double inset)
    {
        std::vector<Line> out;
        if (exits.empty() || w <= 2 * inset || h <= 2 * inset) return out;
        uint64_t state = Mix(seed ^ 0x6A756E6374ull);      // ("junct")
        const std::array<double, 2> j{ w * (0.35 + 0.3 * Unit(state)), h * (0.35 + 0.3 * Unit(state)) };
        // a gentle bend: the leg's middle moved aside by up to an eighth of its length
        auto bend = [&](const std::array<double, 2>& from, const std::array<double, 2>& to) {
            const double dx = to[0] - from[0], dy = to[1] - from[1], len = std::hypot(dx, dy);
            const double off = (Unit(state) - 0.5) * 0.25 * len;
            return std::array<double, 2>{ (from[0] + to[0]) / 2 - dy / std::max(len, 1.0) * off, (from[1] + to[1]) / 2 + dx / std::max(len, 1.0) * off };
        };
        // (round 612, the owner: "the overlapping there works just fine in a diamond cross there so it should
        // elsewhere as well") the exits paired into lines running through the junction, the most nearly opposite
        // pair first, so railways cross there as the original's do rather than end in a heap; one left over runs on
        // through to the opposite edge. Each line a smooth curve (Catmull-Rom) through its exits, its bends and the
        // junction, given as points about every 30 world units: what's laid is exactly the line the stations snap to.
        std::vector<std::array<double, 2>> ends;
        for (const Exit& e : exits) ends.push_back(EdgePoint(e, w, h, inset));
        std::vector<bool> used(ends.size(), false);
        auto dir = [&](const std::array<double, 2>& p) { const double dx = p[0] - j[0], dy = p[1] - j[1], l = std::max(std::hypot(dx, dy), 1.0); return std::array<double, 2>{ dx / l, dy / l }; };
        std::vector<std::pair<std::array<double, 2>, std::array<double, 2>>> pairs;
        for (;;)
        {
            int bi = -1, bk = -1;
            double best = 2;
            for (size_t i = 0; i < ends.size(); i++)
                for (size_t k = i + 1; k < ends.size(); k++)
                {
                    if (used[i] || used[k]) continue;
                    const auto a = dir(ends[i]), b = dir(ends[k]);
                    const double dot = a[0] * b[0] + a[1] * b[1];
                    if (dot < best) { best = dot; bi = int(i); bk = int(k); }
                }
            if (bi < 0) break;
            used[size_t(bi)] = used[size_t(bk)] = true;
            pairs.push_back({ ends[size_t(bi)], ends[size_t(bk)] });
        }
        // the one left over runs on to the edge point most nearly straight on from it, clear of every other exit (a
        // quarter of the map's shorter side), so it doesn't run beside another line to the same edge
        for (size_t i = 0; i < ends.size(); i++)
            if (!used[i])
            {
                const auto from = dir(ends[i]);
                std::array<double, 2> bestEnd{};
                double bestScore = -1e9;
                for (int edge = 0; edge < 4; edge++)
                    for (int k = 1; k <= 9; k++)
                    {
                        const std::array<double, 2> p = EdgePoint(Exit{ edge, k / 10.0 }, w, h, inset);
                        const auto d = dir(p);
                        double score = -(d[0] * from[0] + d[1] * from[1]);
                        for (const auto& e : ends)
                            if (std::hypot(p[0] - e[0], p[1] - e[1]) < 0.25 * std::min(w, h)) score -= 10;
                        if (score > bestScore) { bestScore = score; bestEnd = p; }
                    }
                pairs.push_back({ ends[i], bestEnd });
            }
        for (const auto& [a, b] : pairs)
        {
            const std::vector<std::array<double, 2>> c{ a, bend(a, j), j, bend(j, b), b };
            Line l;
            l.points.push_back(c[0]);
            for (size_t k = 0; k + 1 < c.size(); k++)
            {
                const auto& p0 = c[k == 0 ? 0 : k - 1];
                const auto& p1 = c[k];
                const auto& p2 = c[k + 1];
                const auto& p3 = c[std::min(k + 2, c.size() - 1)];
                const int n = std::max(1, int(std::ceil(std::hypot(p2[0] - p1[0], p2[1] - p1[1]) / 30)));
                for (int q = 1; q <= n; q++)
                {
                    const double t = double(q) / n, t2 = t * t, t3 = t2 * t;
                    std::array<double, 2> pt{};
                    for (int d = 0; d < 2; d++)
                        pt[size_t(d)] = 0.5 * (2 * p1[size_t(d)] + (-p0[size_t(d)] + p2[size_t(d)]) * t + (2 * p0[size_t(d)] - 5 * p1[size_t(d)] + 4 * p2[size_t(d)] - p3[size_t(d)]) * t2
                                               + (-p0[size_t(d)] + 3 * p1[size_t(d)] - 3 * p2[size_t(d)] + p3[size_t(d)]) * t3);
                    if (q == n) pt = p2;       // (each control point itself, the junction among them)
                    l.points.push_back(pt);
                }
            }
            out.push_back(std::move(l));
        }
        return out;
    }

    bool StraightStretch(const std::vector<Line>& lines, double half, std::array<double, 2>& a, std::array<double, 2>& b)
    {
        double bestScore = -1;
        for (const Line& l : lines)
        {
            const double len = Length(l);
            if (len < 2 * half + 40) continue;
            for (double along = half + 20; along <= len - half - 20; along += 20)
            {
                double dx = 0, dy = 0;
                if (!Straight(l, along, half, 6, dx, dy)) continue;
                const double score = len - std::abs(along - len / 2);      // (the longest line's, nearest its middle)
                if (score > bestScore) { bestScore = score; a = At(l, along - half); b = At(l, along + half); }
            }
        }
        return bestScore >= 0;
    }

    size_t ClearOfLines(std::vector<SceneryObject>& list, const std::vector<Line>& lines, double bed, double cell)
    {
        if (lines.empty()) return 0;
        const size_t before = list.size();
        std::erase_if(list, [&](const SceneryObject& o) {
            const bool building = o.type >= 230 && o.type <= 279, circle = o.type >= 0xCF && o.type <= 0xD4;
            if (!building && !circle) return false;
            const Near n = Nearest(lines, o.x, o.y);
            return n.found && n.distance < bed + (building ? 3.0 : 1.5) * cell;
        });
        return before - list.size();
    }
}
