#include "warmap/Drawing.h"

#include <algorithm>
#include <cmath>

namespace wow::warmap::draw
{
    namespace
    {
        constexpr double Pi = 3.14159265358979323846;
    }

    void Picture::Set(int x, int y, int v, Stroke& stroke)
    {
        const size_t i = size_t(y) * size_t(w) + size_t(x);
        if (labels[i] == v) return;
        stroke.push_back({ uint32_t(i), labels[i] });
        labels[i] = uint8_t(v);
    }

    int Picture::Unused() const
    {
        std::array<bool, 256> used{};
        for (uint8_t v : labels) used[v] = true;
        for (int s = 1; s <= std::min(most, MostSectors); s++) if (!used[size_t(s)]) return s;
        return 0;
    }

    int Picture::Count() const
    {
        std::array<bool, 256> used{};
        for (uint8_t v : labels) used[v] = true;
        int n = 0;
        for (int s = 1; s < 256; s++) n += used[size_t(s)];
        return n;
    }

    void Picture::Swap(Stroke& stroke)
    {
        for (auto it = stroke.rbegin(); it != stroke.rend(); ++it) std::swap(Slot(it->first), it->second);
        std::reverse(stroke.begin(), stroke.end());
    }

    std::array<Middle, 256> Middles(const Picture& p)
    {
        std::array<Middle, 256> m{};
        for (int y = 0; y < p.h; y++)
            for (int x = 0; x < p.w; x++)
            {
                Middle& s = m[p.At(x, y)];
                s.x += x; s.y += y; s.area++;
            }
        for (auto& s : m) if (s.area > 0) { s.x /= s.area; s.y /= s.area; }
        return m;
    }

    uint32_t Shade(uint32_t c, const std::vector<uint8_t>& relief, int w, int h, int x, int y, bool land)
    {
        if (w < 3 || h < 3 || relief.size() != size_t(w) * size_t(h)) return c;
        const int ex = std::clamp(x, 1, w - 2), ey = std::clamp(y, 1, h - 2);
        auto hgt = [&](int u, int v) { return double(relief[size_t(v) * size_t(w) + size_t(u)]); };
        const double slope = (hgt(ex - 1, ey) - hgt(ex + 1, ey)) + (hgt(ex, ey - 1) - hgt(ex, ey + 1));
        const double light = std::clamp((land ? 0.8 + 0.35 * hgt(ex, ey) / 255.0 : 0.85) + slope * 0.012, 0.45, 1.45);
        auto ch8 = [&](int sh) { return uint32_t(std::clamp(int(((c >> sh) & 0xFF) * light), 0, 255)) << sh; };
        return (c & 0xFF000000u) | ch8(16) | ch8(8) | ch8(0);
    }

    double Fuzz(int x, int y)
    {
        auto hash = [](int a, int b) {
            uint32_t k = uint32_t(a) * 374761393u + uint32_t(b) * 668265263u;
            k = (k ^ (k >> 13)) * 1274126177u;
            return double((k ^ (k >> 16)) & 0xFFFF) / 65535.0;
        };
        const int cx = x >> 2, cy = y >> 2;
        const double fx = (x & 3) / 4.0, fy = (y & 3) / 4.0;
        const double a = hash(cx, cy), b = hash(cx + 1, cy), c = hash(cx, cy + 1), d = hash(cx + 1, cy + 1);
        return (a * (1 - fx) + b * fx) * (1 - fy) + (c * (1 - fx) + d * fx) * fy;
    }

    void Dab(Picture& p, Stroke& s, int cx, int cy, int r, int v)
    {
        for (int y = std::max(0, cy - r); y <= std::min(p.h - 1, cy + r); y++)
            for (int x = std::max(0, cx - r); x <= std::min(p.w - 1, cx + r); x++)
                if ((x - cx) * (x - cx) + (y - cy) * (y - cy) <= r * r) p.Set(x, y, v, s);
    }

    void BorderDab(Picture& p, Stroke& s, int cx, int cy, int r, int v) { RaggedDab(p, s, cx, cy, r, v, true); }

    void RaggedDab(Picture& p, Stroke& s, int cx, int cy, int r, int v, bool landOnly)
    {
        for (int y = std::max(0, cy - r); y <= std::min(p.h - 1, cy + r); y++)
            for (int x = std::max(0, cx - r); x <= std::min(p.w - 1, cx + r); x++)
            {
                const int d2 = (x - cx) * (x - cx) + (y - cy) * (y - cy);
                const double edge = r * (0.65 + 0.35 * Fuzz(x, y));
                if ((p.At(x, y) || !landOnly) && d2 <= edge * edge) p.Set(x, y, v, s);
            }
    }

    void Smooth(Picture& p, Stroke& s, int cx, int cy, int r)
    {
        const std::vector<uint8_t> old = p.labels;
        for (int y = std::max(0, cy - r); y <= std::min(p.h - 1, cy + r); y++)
            for (int x = std::max(0, cx - r); x <= std::min(p.w - 1, cx + r); x++)
            {
                if ((x - cx) * (x - cx) + (y - cy) * (y - cy) > r * r) continue;
                const uint8_t here = old[size_t(y) * size_t(p.w) + size_t(x)];
                if (!here || p.locked[here]) continue;
                std::array<int, 256> votes{};
                int best = here;
                for (int dy = -2; dy <= 2; dy++)
                    for (int dx = -2; dx <= 2; dx++)
                    {
                        if (!p.Inside(x + dx, y + dy)) continue;
                        const uint8_t l = old[size_t(y + dy) * size_t(p.w) + size_t(x + dx)];
                        if (!l || p.locked[l]) continue;
                        if (++votes[l] > votes[size_t(best)]) best = l;
                    }
                p.Set(x, y, best, s);
            }
    }

    bool MoveSector(Picture& p, Stroke& s, int sector, int dx, int dy)
    {
        if (sector < 1 || sector > 255 || p.locked[size_t(sector)] || (dx == 0 && dy == 0)) return false;
        const size_t n = p.labels.size();
        std::vector<uint8_t> next = p.labels;
        constexpr uint8_t Hole = 0xFF;      // (sector numbers stop at MostSectors, far below)
        bool any = false, landed = false;
        for (size_t i = 0; i < n; i++)
            if (p.labels[i] == sector) { next[i] = Hole; any = true; }
        if (!any) return false;
        for (int y = 0; y < p.h; y++)
            for (int x = 0; x < p.w; x++)
            {
                if (p.At(x, y) != sector) continue;
                const int tx = x + dx, ty = y + dy;
                if (!p.Inside(tx, ty)) continue;
                const size_t t = size_t(ty) * size_t(p.w) + size_t(tx);
                const uint8_t was = p.labels[t];
                if (!was || (was != sector && p.locked[was])) continue;     // onto land only, past locked sectors
                next[t] = uint8_t(sector);
                landed = true;
            }
        if (!landed) return false;
        // the holes filled from the sectors round them, a ring at a time (the moved sector too, last of all, where
        // nothing else reaches: a piece cut off by the sea)
        for (int pass = 0; pass < p.w + p.h; pass++)
        {
            std::vector<std::pair<size_t, uint8_t>> fill;
            for (int y = 0; y < p.h; y++)
                for (int x = 0; x < p.w; x++)
                {
                    const size_t i = size_t(y) * size_t(p.w) + size_t(x);
                    if (next[i] != Hole) continue;
                    std::array<int, 256> votes{};
                    int best = 0;
                    for (int ny = -1; ny <= 1; ny++)
                        for (int nx = -1; nx <= 1; nx++)
                        {
                            if (!p.Inside(x + nx, y + ny)) continue;
                            const uint8_t l = next[size_t(y + ny) * size_t(p.w) + size_t(x + nx)];
                            if (!l || l == Hole || l == sector) continue;
                            if (++votes[l] > votes[size_t(best)]) best = l;
                        }
                    if (best) fill.push_back({ i, uint8_t(best) });
                }
            if (fill.empty()) break;
            for (const auto& [i, v] : fill) next[i] = v;
        }
        for (uint8_t& l : next) if (l == Hole) l = uint8_t(sector);
        for (int y = 0; y < p.h; y++)
            for (int x = 0; x < p.w; x++)
            {
                const size_t i = size_t(y) * size_t(p.w) + size_t(x);
                if (next[i] != p.labels[i]) p.Set(x, y, next[i], s);
            }
        return true;
    }

    void Roughen(Picture& p, Stroke& s, int cx, int cy, int r, int seed)
    {
        const std::vector<uint8_t> old = p.labels;
        const int a = std::max(2, r / 4);
        auto at = [&](int x, int y) { return old[size_t(y) * size_t(p.w) + size_t(x)]; };
        for (int y = std::max(0, cy - r); y <= std::min(p.h - 1, cy + r); y++)
            for (int x = std::max(0, cx - r); x <= std::min(p.w - 1, cx + r); x++)
            {
                if ((x - cx) * (x - cx) + (y - cy) * (y - cy) > r * r) continue;
                const uint8_t here = at(x, y);
                if (!here || p.locked[here]) continue;
                bool border = false;
                for (int dy = -a; dy <= a && !border; dy += std::max(1, a / 2))
                    for (int dx = -a; dx <= a && !border; dx += std::max(1, a / 2))
                        if (p.Inside(x + dx, y + dy) && at(x + dx, y + dy) && at(x + dx, y + dy) != here) border = true;
                if (!border) continue;
                const int sx = std::clamp(x + int((Fuzz(x * 3 + seed * 131, y * 3) - 0.5) * 2 * a), 0, p.w - 1);
                const int sy = std::clamp(y + int((Fuzz(x * 3 + 57, y * 3 + seed * 71 + 77) - 0.5) * 2 * a), 0, p.h - 1);
                const uint8_t from = at(sx, sy);
                if (from && !p.locked[from]) p.Set(x, y, from, s);
            }
    }

    bool Mirror(Picture& p, Stroke& s, bool topToBottom)
    {
        // a point of the second half and its mirror in the first, along the axis chosen
        const int across = topToBottom ? p.h : p.w, half = across / 2;
        auto index = [&](int a, int b) { return topToBottom ? size_t(a) * size_t(p.w) + size_t(b) : size_t(b) * size_t(p.w) + size_t(a); };
        const int along = topToBottom ? p.w : p.h;
        std::array<bool, 256> first{}, middle{};
        for (int a = 0; a < half; a++)
            for (int b = 0; b < along; b++) first[p.labels[index(a, b)]] = true;
        for (int b = 0; b < along; b++) middle[p.labels[index(half - 1, b)]] = true;
        first[0] = false;
        std::array<uint8_t, 256> to{};
        std::array<bool, 256> taken = first;
        int next = 1;
        for (int l = 1; l < 256; l++)
        {
            if (!first[size_t(l)]) continue;
            if (middle[size_t(l)]) { to[size_t(l)] = uint8_t(l); continue; }
            while (next <= p.most && taken[size_t(next)]) next++;
            if (next > p.most) return false;
            to[size_t(l)] = uint8_t(next);
            taken[size_t(next)] = true;
        }
        for (int a = across - half; a < across; a++)
            for (int b = 0; b < along; b++)
            {
                const uint8_t src = p.labels[index(across - 1 - a, b)];
                const size_t i = index(a, b);
                const uint8_t v = src ? to[src] : 0;
                if (p.labels[i] != v) { s.push_back({ uint32_t(i), p.labels[i] }); p.labels[i] = v; }
            }
        // fair homes: the other side's the mirror of the one on the first half
        for (int side = 0; side < 2; side++)
        {
            const uint8_t h = p.homes[size_t(side)];
            if (!h || !first[h] || middle[h]) continue;
            const uint8_t other = to[h];
            if (p.homes[size_t(1 - side)] != other) { s.push_back({ HomeSlot + uint32_t(1 - side), p.homes[size_t(1 - side)] }); p.homes[size_t(1 - side)] = other; }
            break;
        }
        return true;
    }

    void Line(Picture& p, Stroke& s, int x0, int y0, int x1, int y1, int r, int v, bool border)
    {
        const int steps = std::max(1, int(std::max(std::abs(x1 - x0), std::abs(y1 - y0)) / std::max(1.0, r * 0.5)));
        for (int k = 1; k <= steps; k++)
        {
            const int x = x0 + (x1 - x0) * k / steps, y = y0 + (y1 - y0) * k / steps;
            if (border) BorderDab(p, s, x, y, r, v); else Dab(p, s, x, y, r, v);
        }
    }

    void Flood(Picture& p, Stroke& s, int sx, int sy, int v)
    {
        if (!p.Inside(sx, sy)) return;
        const int from = p.At(sx, sy);
        if (from == v) return;
        std::vector<uint32_t> queue{ uint32_t(size_t(sy) * size_t(p.w) + size_t(sx)) };
        p.Set(sx, sy, v, s);
        for (size_t q = 0; q < queue.size(); q++)
        {
            const int x = int(queue[q] % uint32_t(p.w)), y = int(queue[q] / uint32_t(p.w));
            const int nx[4] = { x - 1, x + 1, x, x }, ny[4] = { y, y, y - 1, y + 1 };
            for (int k = 0; k < 4; k++)
                if (p.Inside(nx[k], ny[k]) && p.At(nx[k], ny[k]) == from)
                {
                    p.Set(nx[k], ny[k], v, s);
                    queue.push_back(uint32_t(size_t(ny[k]) * size_t(p.w) + size_t(nx[k])));
                }
        }
    }

    int PlugIn(Picture& p, Stroke& s, int cx, int cy)
    {
        const int v = p.Unused();
        if (!v) return 0;
        size_t land = 0;
        for (uint8_t l : p.labels) land += l != 0;
        const int count = std::max(1, p.Count());
        const double r = std::max(6.0, std::sqrt(double(std::max<size_t>(land, 1)) / count / Pi) * 0.9), r2 = r * 2.4;
        const std::vector<uint8_t> old = p.labels;
        // an outline of a few waves round it, their phases from where it's placed: smooth, never a circle
        const double phase[3] = { Fuzz(cx, cy) * 2 * Pi, Fuzz(cy + 17, cx + 5) * 2 * Pi, Fuzz(cx + 91, cy + 33) * 2 * Pi };
        for (int y = std::max(0, int(cy - r2)); y <= std::min(p.h - 1, int(cy + r2)); y++)
            for (int x = std::max(0, int(cx - r2)); x <= std::min(p.w - 1, int(cx + r2)); x++)
            {
                const double dx = x - cx, dy = y - cy, d = std::sqrt(dx * dx + dy * dy);
                if (d >= r2 || p.locked[old[size_t(y) * size_t(p.w) + size_t(x)]]) continue;
                const double t = std::atan2(dy, dx);
                const double rr = r * (1 + 0.13 * std::sin(3 * t + phase[0]) + 0.08 * std::sin(5 * t + phase[1]) + 0.04 * std::sin(11 * t + phase[2]));
                if (d < rr) { p.Set(x, y, v, s); continue; }
                // the ring [rr, r2) shows what lay within r2 before, pressed outward
                const double from = (d - rr) / (r2 - rr) * r2;
                const int sx = std::clamp(int(std::lround(cx + dx / d * from)), 0, p.w - 1), sy = std::clamp(int(std::lround(cy + dy / d * from)), 0, p.h - 1);
                p.Set(x, y, old[size_t(sy) * size_t(p.w) + size_t(sx)], s);
            }
        return v;
    }

    bool PlaceHome(Picture& p, Stroke& s, int side, int v)
    {
        if (side < 0 || side > 1 || v < 1 || p.homes[size_t(side)] == v) return false;
        const uint8_t was = p.homes[size_t(side)];
        if (p.homes[size_t(1 - side)] == v) { s.push_back({ HomeSlot + uint32_t(1 - side), p.homes[size_t(1 - side)] }); p.homes[size_t(1 - side)] = was; }
        s.push_back({ HomeSlot + uint32_t(side), was });
        p.homes[size_t(side)] = uint8_t(v);
        return true;
    }

    int Split(Picture& p, Stroke& s, int sector)
    {
        if (sector < 1 || sector > 255 || p.locked[size_t(sector)]) return 0;
        const int v = p.Unused();
        if (!v) return 0;
        std::vector<uint32_t> at;
        double mx = 0, my = 0;
        for (size_t i = 0; i < p.labels.size(); i++)
            if (p.labels[i] == sector) { at.push_back(uint32_t(i)); mx += double(i % size_t(p.w)); my += double(i / size_t(p.w)); }
        if (at.size() < 2) return 0;
        mx /= double(at.size()); my /= double(at.size());
        double xx = 0, xy = 0, yy = 0;
        for (uint32_t i : at)
        {
            const double dx = double(i % uint32_t(p.w)) - mx, dy = double(i / uint32_t(p.w)) - my;
            xx += dx * dx; xy += dx * dy; yy += dy * dy;
        }
        // its longest way (the main axis), cut across at the middle so the halves are the same size; the cut ragged
        const double angle = 0.5 * std::atan2(2 * xy, xx - yy), c = std::cos(angle), sn = std::sin(angle);
        const double r = std::sqrt(double(at.size()) / Pi);
        std::vector<std::pair<double, uint32_t>> along;
        along.reserve(at.size());
        for (uint32_t i : at)
        {
            const int x = int(i % uint32_t(p.w)), y = int(i / uint32_t(p.w));
            along.push_back({ (x - mx) * c + (y - my) * sn + (Fuzz(x * 2 + 7, y * 2 + 3) - 0.5) * r * 0.3, i });
        }
        const size_t half = along.size() / 2;
        std::nth_element(along.begin(), along.begin() + std::ptrdiff_t(half), along.end());
        for (size_t k = half; k < along.size(); k++)
        {
            const uint32_t i = along[k].second;
            p.Set(int(i % uint32_t(p.w)), int(i / uint32_t(p.w)), v, s);
        }
        return v;
    }

    int BreakUp(Picture& p, Stroke& s, int sector, int parts)
    {
        if (sector < 1 || sector > 255 || p.locked[size_t(sector)]) return 0;
        std::vector<int> mine{ sector };
        for (int k = 1; k < std::clamp(parts, 2, 4); k++)
        {
            // the largest of the parts so far
            std::array<size_t, 256> area{};
            for (uint8_t l : p.labels) area[l]++;
            int biggest = mine.front();
            for (int m : mine) if (area[size_t(m)] > area[size_t(biggest)]) biggest = m;
            const int n = Split(p, s, biggest);
            if (!n) break;
            mine.push_back(n);
        }
        return int(mine.size()) - 1;
    }

    bool Merge(Picture& p, Stroke& s, int from, int into)
    {
        if (from == into || from < 1 || into < 1 || from > 255 || into > 255 || p.locked[size_t(from)] || p.locked[size_t(into)]) return false;
        bool any = false, there = false;
        for (uint8_t l : p.labels) { any |= l == from; there |= l == into; }
        if (!any || !there) return false;
        for (size_t i = 0; i < p.labels.size(); i++)
            if (p.labels[i] == from) { s.push_back({ uint32_t(i), p.labels[i] }); p.labels[i] = uint8_t(into); }
        for (int side = 0; side < 2; side++)
            if (p.homes[size_t(side)] == from)
            {
                s.push_back({ HomeSlot + uint32_t(side), p.homes[size_t(side)] });
                p.homes[size_t(side)] = p.homes[size_t(1 - side)] == into ? 0 : uint8_t(into);
            }
        return true;
    }

    void Renumber(Picture& p, Stroke& s)
    {
        const auto mid = Middles(p);
        std::vector<int> present;
        double land = 0;
        for (int l = 1; l < 256; l++) if (mid[size_t(l)].area > 0) { present.push_back(l); land += mid[size_t(l)].area; }
        if (present.empty()) return;
        const double band = std::max(1.0, std::sqrt(land / double(present.size())));
        std::stable_sort(present.begin(), present.end(), [&](int a, int b) {
            const int ra = int(mid[size_t(a)].y / band), rb = int(mid[size_t(b)].y / band);
            return ra != rb ? ra < rb : mid[size_t(a)].x < mid[size_t(b)].x;
        });
        std::array<uint8_t, 256> to{};
        for (int l = 0; l < 256; l++) to[size_t(l)] = uint8_t(l);
        for (size_t k = 0; k < present.size(); k++) to[size_t(present[k])] = uint8_t(k + 1);
        for (size_t i = 0; i < p.labels.size(); i++)
            if (to[p.labels[i]] != p.labels[i]) { s.push_back({ uint32_t(i), p.labels[i] }); p.labels[i] = to[p.labels[i]]; }
        for (int side = 0; side < 2; side++)
            if (p.homes[size_t(side)] && to[p.homes[size_t(side)]] != p.homes[size_t(side)])
            {
                s.push_back({ HomeSlot + uint32_t(side), p.homes[size_t(side)] });
                p.homes[size_t(side)] = to[p.homes[size_t(side)]];
            }
        std::array<bool, 256> locked{};
        for (int l = 0; l < 256; l++) if (p.locked[size_t(l)]) locked[to[size_t(l)]] = true;
        p.locked = locked;
    }

    int StrayPieces(const Picture& p)
    {
        std::vector<int> comp(p.labels.size(), -1);
        std::vector<int> compLabel, compSize;
        std::vector<bool> touches;
        std::vector<uint32_t> queue;
        for (size_t start = 0; start < p.labels.size(); start++)
        {
            if (!p.labels[start] || comp[start] >= 0) continue;
            const int id = int(compLabel.size());
            compLabel.push_back(p.labels[start]); compSize.push_back(0); touches.push_back(false);
            queue.assign(1, uint32_t(start));
            comp[start] = id;
            for (size_t q = 0; q < queue.size(); q++)
            {
                const int x = int(queue[q] % uint32_t(p.w)), y = int(queue[q] / uint32_t(p.w));
                compSize.back()++;
                const int nx[4] = { x - 1, x + 1, x, x }, ny[4] = { y, y, y - 1, y + 1 };
                for (int k = 0; k < 4; k++)
                {
                    if (!p.Inside(nx[k], ny[k])) continue;
                    const size_t n = size_t(ny[k]) * size_t(p.w) + size_t(nx[k]);
                    if (p.labels[n] == p.labels[start]) { if (comp[n] < 0) { comp[n] = id; queue.push_back(uint32_t(n)); } }
                    else if (p.labels[n]) touches.back() = true;
                }
            }
        }
        std::array<int, 256> largest{};
        largest.fill(-1);
        for (size_t c = 0; c < compLabel.size(); c++)
            if (largest[size_t(compLabel[c])] < 0 || compSize[c] > compSize[size_t(largest[size_t(compLabel[c])])]) largest[size_t(compLabel[c])] = int(c);
        std::array<bool, 256> stray{};
        for (size_t c = 0; c < compLabel.size(); c++)
            if (int(c) != largest[size_t(compLabel[c])] && touches[c]) stray[size_t(compLabel[c])] = true;
        return int(std::count(stray.begin(), stray.end(), true));
    }

    uint32_t NextRandom(uint32_t& state)
    {
        if (!state) state = 2463534242u;
        state ^= state << 13; state ^= state >> 17; state ^= state << 5;
        return state;
    }

    bool RandomLand(const Picture& p, uint32_t& state, int& x, int& y)
    {
        if (p.w <= 0 || p.h <= 0) return false;
        for (int tries = 0; tries < 20000; tries++)
        {
            x = int(NextRandom(state) % uint32_t(p.w));
            y = int(NextRandom(state) % uint32_t(p.h));
            if (p.At(x, y) && !p.locked[p.At(x, y)]) return true;
        }
        return false;
    }

    // ---- the jelly ----

    double Jelly::Warp(int x, int y, int k) const
    {
        return (Fuzz(x / 10 + k * 997 + int(warp % 4096u), y / 10 + k * 331 + int((warp >> 12) % 4096u)) - 0.5) * radius * 0.35;
    }

    // the seed a point of the land goes to: the nearest by weight, its place a little warped so the borders are ragged
    // as a made earth's, and (keep) cheaper for the sector that had it
    int Jelly::Nearest(int x, int y) const
    {
        const double px = x + Warp(x, y, 1), py = y + Warp(x, y, 2);
        const int had = before[size_t(y) * size_t(w) + size_t(x)];
        const double pull = keep * radius * radius * 0.6;
        int best = 0;
        double bestCost = 1e300;
        for (size_t i = 0; i < seeds.size(); i++)
        {
            const Seed& s = seeds[i];
            double c = (px - s.x) * (px - s.x) + (py - s.y) * (py - s.y) - s.w;
            if (s.label == had) c -= pull;
            if (c < bestCost) { bestCost = c; best = int(i); }
        }
        return best;
    }

    // the seeds (every unlocked sector but skip, at its middle, its target its own area) and the land they share
    int Jelly::Begin(const Picture& p, int skip, std::array<Middle, 256>& mid, double& land)
    {
        on = false; frame = 0; added = 0; sector = 0;
        w = p.w; h = p.h;
        before = p.labels;
        seeds.clear(); cells.clear(); owner.clear();
        mid = Middles(p);
        land = 0;
        for (int l = 1; l < 256; l++)
        {
            if (p.locked[size_t(l)] || mid[size_t(l)].area <= 0) continue;
            land += mid[size_t(l)].area;
            if (l == skip) continue;
            Seed s;
            s.label = l; s.x = mid[size_t(l)].x; s.y = mid[size_t(l)].y; s.target = mid[size_t(l)].area;
            seeds.push_back(s);
        }
        const double n = double(std::max<size_t>(1, seeds.size()));
        radius = std::sqrt(std::max(1.0, land) / n / Pi);
        return int(seeds.size());
    }

    void Jelly::Kick(double cx, double cy, double strength)
    {
        for (Seed& s : seeds)
        {
            const double dx = s.x - cx, dy = s.y - cy, d = std::max(1.0, std::sqrt(dx * dx + dy * dy));
            const double kick = radius * strength * std::exp(-d / (radius * 2.5));
            s.vx += dx / d * kick; s.vy += dy / d * kick;
        }
    }

    // the land's grid (a few pixels a cell, so a frame is quick on a large earth); locked sectors' cells left out
    void Jelly::Grid()
    {
        step = std::max(2, std::max(w, h) / 600);
        gw = (w + step - 1) / step; gh = (h + step - 1) / step;
        std::array<bool, 256> free{};
        for (const Seed& s : seeds) free[size_t(s.label)] = true;
        for (int gy = 0; gy < gh; gy++)
            for (int gx = 0; gx < gw; gx++)
            {
                const uint8_t l = before[size_t(std::min(h - 1, gy * step)) * size_t(w) + size_t(std::min(w - 1, gx * step))];
                if (l && (free[l] || l == sector)) cells.push_back(gy * gw + gx);
            }
        owner.assign(size_t(gw) * size_t(gh), 0);
        on = !seeds.empty();
    }

    int Jelly::StartAdd(const Picture& p, int cx, int cy)
    {
        if (!p.Inside(cx, cy) || !p.At(cx, cy)) return NotLand;
        if (p.locked[p.At(cx, cy)]) return Locked;
        const int v = p.Unused();
        if (!v) return Full;
        std::array<Middle, 256> mid;
        double land = 0;
        Begin(p, -1, mid, land);
        const double n = double(seeds.size() + 1), share = (land - land / n) / std::max(1.0, land);
        radius = std::sqrt(std::max(1.0, land) / n / Pi);
        for (Seed& s : seeds) s.target *= share;
        Kick(cx, cy, 0.6);
        Seed fresh;
        fresh.label = v; fresh.x = cx; fresh.y = cy; fresh.target = land / n;
        seeds.push_back(fresh);
        added = v;
        Grid();
        return Started;
    }

    int Jelly::StartRemove(const Picture& p, int which)
    {
        if (which < 1 || which > 255) return NoSector;
        if (p.locked[size_t(which)]) return Locked;
        std::array<Middle, 256> mid;
        double land = 0;
        Begin(p, which, mid, land);
        if (mid[size_t(which)].area <= 0) { seeds.clear(); return NoSector; }
        if (seeds.empty()) return TooFew;
        const double rest = land - mid[size_t(which)].area;
        for (Seed& s : seeds) s.target *= land / std::max(1.0, rest);
        Kick(mid[size_t(which)].x, mid[size_t(which)].y, -0.4);
        sector = which;
        Grid();
        return Started;
    }

    int Jelly::StartEven(const Picture& p)
    {
        std::array<Middle, 256> mid;
        double land = 0;
        if (Begin(p, -1, mid, land) < 2) { seeds.clear(); return TooFew; }
        for (Seed& s : seeds) s.target = land / double(seeds.size());
        Grid();
        return Started;
    }

    int Jelly::StartGrow(const Picture& p, int which, double by)
    {
        if (which < 1 || which > 255) return NoSector;
        if (p.locked[size_t(which)]) return Locked;
        std::array<Middle, 256> mid;
        double land = 0;
        if (Begin(p, -1, mid, land) < 2) { seeds.clear(); return TooFew; }
        const double area = mid[size_t(which)].area;
        if (area <= 0) { seeds.clear(); return NoSector; }
        const double now = std::clamp(area * by, land / double(seeds.size()) * 0.15, land * 0.85);
        for (Seed& s : seeds) s.target = s.label == which ? now : s.target * (land - now) / std::max(1.0, land - area);
        Kick(mid[size_t(which)].x, mid[size_t(which)].y, by > 1 ? 0.3 : -0.3);
        sector = which;
        Grid();
        return Started;
    }

    int Jelly::StartShake(const Picture& p, uint32_t seed)
    {
        std::array<Middle, 256> mid;
        double land = 0;
        if (Begin(p, -1, mid, land) < 1) return TooFew;
        uint32_t r = seed ? seed : 1;
        warp = NextRandom(r);
        for (Seed& s : seeds)
        {
            const double t = double(NextRandom(r) % 6283u) / 1000.0;
            s.vx = std::cos(t) * radius * 0.35; s.vy = std::sin(t) * radius * 0.35;
        }
        Grid();
        return Started;
    }

    bool Jelly::Step(Picture& p, Stroke& s)
    {
        if (!on) return true;
        const double cell = double(step) * step;
        std::vector<double> a(seeds.size(), 0), mx(seeds.size(), 0), my(seeds.size(), 0);
        for (int c : cells)
        {
            const int x = std::min(w - 1, (c % gw) * step), y = std::min(h - 1, (c / gw) * step);
            const int o = Nearest(x, y);
            owner[size_t(c)] = uint8_t(o);
            a[size_t(o)] += cell; mx[size_t(o)] += x * cell; my[size_t(o)] += y * cell;
        }
        const double r2 = radius * radius;
        for (size_t i = 0; i < seeds.size(); i++)
        {
            Seed& e = seeds[i];
            // its size: the weight pushed up when it's too small, down when too large
            e.w += 0.35 * r2 * (e.target - a[i]) / std::max(1.0, e.target);
            // its place: a spring towards the middle of what it has, a little damped, so it wobbles
            if (a[i] > 0)
            {
                e.vx = e.vx * 0.82 + (mx[i] / a[i] - e.x) * 0.18;
                e.vy = e.vy * 0.82 + (my[i] / a[i] - e.y) * 0.18;
            }
            e.x += e.vx; e.y += e.vy;
        }
        const bool last = ++frame >= frames;
        std::array<bool, 256> moves{};
        for (const Seed& e : seeds) moves[size_t(e.label)] = true;
        if (sector) moves[size_t(sector)] = true;
        // the drawing as it stands: the grid's owners on every land pixel that moves (the last frame: each its own)
        for (int y = 0; y < h; y++)
            for (int x = 0; x < w; x++)
            {
                const size_t i = size_t(y) * size_t(w) + size_t(x);
                if (!before[i] || !moves[before[i]]) continue;
                const int o = last ? Nearest(x, y) : owner[size_t(y / step) * size_t(gw) + size_t(x / step)];
                p.labels[i] = uint8_t(seeds[size_t(o)].label);
            }
        if (!last) return false;
        on = false;
        for (size_t i = 0; i < p.labels.size(); i++)
            if (p.labels[i] != before[i]) s.push_back({ uint32_t(i), before[i] });
        // a home on a sector taken out goes back to the generator's choice
        if (sector && added == 0)
        {
            bool gone = true;
            for (uint8_t l : p.labels) if (l == sector) { gone = false; break; }
            if (gone)
                for (int side = 0; side < 2; side++)
                    if (p.homes[size_t(side)] == sector)
                    {
                        s.push_back({ HomeSlot + uint32_t(side), p.homes[size_t(side)] });
                        p.homes[size_t(side)] = 0;
                    }
        }
        before.clear(); before.shrink_to_fit();
        return true;
    }
}
