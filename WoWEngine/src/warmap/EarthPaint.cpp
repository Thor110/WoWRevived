#include "warmap/EarthPaint.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <mutex>
#include <queue>
#include <string>

#include "warmap/WarMapData.h"
#include "core/Railways.h"

namespace wow::warmap
{
    namespace
    {
        struct Rgb { double r = 0, g = 0, b = 0; };
        Rgb Of(uint32_t c) { return { double((c >> 16) & 0xFF), double((c >> 8) & 0xFF), double(c & 0xFF) }; }
        double Luminance(const Rgb& c) { return 0.299 * c.r + 0.587 * c.g + 0.114 * c.b; }
        Rgb Mix(const Rgb& a, const Rgb& b, double t) { return { a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t }; }
        Rgb Scale(const Rgb& a, double f) { return { a.r * f, a.g * f, a.b * f }; }

        // the count-weighted mean of a run of indices
        Rgb Mean(const std::vector<uint8_t>& idx, const std::vector<uint64_t>& count, const std::array<uint32_t, 256>& rgb, size_t from, size_t to)
        {
            Rgb sum; double n = 0;
            for (size_t i = from; i < to && i < idx.size(); i++)
            {
                const double w = double(std::max<uint64_t>(1, count[i]));
                const Rgb c = Of(rgb[idx[i]]);
                sum.r += c.r * w; sum.g += c.g * w; sum.b += c.b * w; n += w;
            }
            return n > 0 ? Scale(sum, 1.0 / n) : Rgb{};
        }

        // the nearest of a set of indices to a colour (weighted as the eye weighs them)
        uint8_t Nearest(const Rgb& want, const std::vector<uint8_t>& idx, const std::array<uint32_t, 256>& rgb)
        {
            uint8_t best = idx.empty() ? 0 : idx[0];
            double bestD = 1e30;
            for (uint8_t i : idx)
            {
                const Rgb c = Of(rgb[i]);
                const double dr = c.r - want.r, dg = c.g - want.g, db = c.b - want.b;
                const double d = 0.30 * dr * dr + 0.59 * dg * dg + 0.11 * db * db;
                if (d < bestD) { bestD = d; best = i; }
            }
            return best;
        }

        // (round 531) value noise and its octaves, for the Martian weather (hashing only, so the same everywhere)
        double Lattice(uint32_t seed, int x, int y)
        {
            uint32_t h = seed ^ uint32_t(x) * 0x8DA6B343u ^ uint32_t(y) * 0xD8163841u;
            h ^= h >> 13; h *= 0x5BD1E995u; h ^= h >> 15;
            return double(h & 0xFFFFFF) / double(0x1000000);
        }
        double Noise(uint32_t seed, double x, double y)
        {
            const double fx = std::floor(x), fy = std::floor(y);
            const int ix = int(fx), iy = int(fy);
            double ax = x - fx, ay = y - fy;
            ax = ax * ax * (3 - 2 * ax); ay = ay * ay * (3 - 2 * ay);
            const double a = Lattice(seed, ix, iy), b = Lattice(seed, ix + 1, iy), c = Lattice(seed, ix, iy + 1), d = Lattice(seed, ix + 1, iy + 1);
            return (a * (1 - ax) + b * ax) * (1 - ay) + (c * (1 - ax) + d * ax) * ay;
        }
        double Octaves(uint32_t seed, double x, double y, int n)
        {
            double sum = 0, amp = 0.5, total = 0;
            for (int k = 0; k < n; k++) { sum += amp * Noise(seed + uint32_t(k) * 0x9E3779B9u, x, y); total += amp; x *= 2.03; y *= 2.03; amp *= 0.5; }
            return sum / total;
        }
        double Smooth(double a, double b, double v) { const double t = std::clamp((v - a) / (b - a), 0.0, 1.0); return t * t * (3 - 2 * t); }

        constexpr int Bayer[4][4] = { { 0, 8, 2, 10 }, { 12, 4, 14, 6 }, { 3, 11, 1, 9 }, { 15, 7, 13, 5 } };
    }

    EarthColours MeasureColours(const IndexedImage& map, const IndexedImage& sectors, const uint32_t* normal,
                                size_t mostLand, size_t mostSea, uint64_t rare)
    {
        EarthColours out;
        for (int i = 0; i < 256; i++) out.rgb[size_t(i)] = normal ? (normal[i] & 0xFFFFFFu) : uint32_t(i * 0x010101);
        std::array<uint64_t, 256> land{}, sea{};
        uint64_t landTotal = 0, seaTotal = 0;
        const size_t n = std::min(map.pixels.size(), sectors.pixels.size());
        for (size_t i = 0; i < n; i++)
        {
            const int v = sectors.pixels[i];
            if (v >= 1 && v <= 30) { land[map.pixels[i]]++; landTotal++; }
            else if (v == 0) { sea[map.pixels[i]]++; seaTotal++; }
        }
        auto pick = [&](const std::array<uint64_t, 256>& count, uint64_t total, size_t most, std::vector<uint8_t>& idx, std::vector<uint64_t>& counts) {
            for (int i = 1; i < 256; i++) if (total && count[size_t(i)] * rare >= total) idx.push_back(uint8_t(i));
            std::stable_sort(idx.begin(), idx.end(), [&](uint8_t a, uint8_t b) { return count[a] > count[b]; });
            if (idx.size() > most) idx.resize(most);
            if (idx.empty()) for (int i = 1; i < 256; i++) idx.push_back(uint8_t(i));
            // a colour far from the rest isn't the part's own (Ireland's orange, which the sector map leaves as sea on
            // the Martian map; a town's): one further from the weighted mean than three times the mean distance goes
            {
                Rgb mean; double w = 0;
                for (uint8_t i : idx) { const Rgb c = Of(out.rgb[i]); const double k = double(count[i]); mean.r += c.r * k; mean.g += c.g * k; mean.b += c.b * k; w += k; }
                if (w > 0) mean = Scale(mean, 1.0 / w);
                auto dist = [&](uint8_t i) { const Rgb c = Of(out.rgb[i]); return std::sqrt((c.r - mean.r) * (c.r - mean.r) + (c.g - mean.g) * (c.g - mean.g) + (c.b - mean.b) * (c.b - mean.b)); };
                double avg = 0;
                for (uint8_t i : idx) avg += dist(i) * double(count[i]);
                if (w > 0) avg /= w;
                if (idx.size() > 2) std::erase_if(idx, [&](uint8_t i) { return dist(i) > 3.0 * avg + 8.0; });
            }
            std::stable_sort(idx.begin(), idx.end(), [&](uint8_t a, uint8_t b) { return Luminance(Of(out.rgb[a])) < Luminance(Of(out.rgb[b])); });
            for (uint8_t i : idx) counts.push_back(count[i]);
        };
        pick(land, landTotal, mostLand, out.land, out.landCount);
        pick(sea, seaTotal, mostSea, out.sea, out.seaCount);
        return out;
    }

    std::vector<uint32_t> Drainage(const std::vector<float>& height, const std::vector<uint8_t>& land, int w, int h, std::vector<int32_t>* downstream)
    {
        const size_t n = size_t(w) * size_t(h);
        std::vector<uint32_t> acc(n, 0);
        if (height.size() < n || land.size() < n) return acc;
        // the flood: from every sea pixel next to land, outwards to the highest, each pixel of land taking as where
        // it drains the pixel it was reached from; a hollow is raised to its rim (a hair above, so the order holds)
        std::vector<int32_t> to(n, -1);
        std::vector<uint8_t> seen(n, 0);
        std::vector<float> level(height.begin(), height.begin() + std::ptrdiff_t(n));
        using Item = std::pair<float, uint32_t>;
        std::priority_queue<Item, std::vector<Item>, std::greater<Item>> open;
        for (int y = 0; y < h; y++)
            for (int x = 0; x < w; x++)
            {
                const size_t i = size_t(y) * size_t(w) + size_t(x);
                if (land[i] && x > 0 && y > 0 && x < w - 1 && y < h - 1) continue;
                seen[i] = 1;
                if (!land[i]) level[i] = -1.0f;
                open.push({ level[i], uint32_t(i) });
            }
        std::vector<uint32_t> order;
        order.reserve(n);
        constexpr int dx[8] = { 1, -1, 0, 0, 1, 1, -1, -1 }, dy[8] = { 0, 0, 1, -1, 1, -1, 1, -1 };
        while (!open.empty())
        {
            const auto [lv, i] = open.top();
            open.pop();
            if (land[i]) order.push_back(i);
            const int x = int(i % uint32_t(w)), y = int(i / uint32_t(w));
            for (int k = 0; k < 8; k++)
            {
                const int nx = x + dx[k], ny = y + dy[k];
                if (nx < 0 || ny < 0 || nx >= w || ny >= h) continue;
                const size_t j = size_t(ny) * size_t(w) + size_t(nx);
                if (seen[j]) continue;
                seen[j] = 1;
                if (!land[j]) continue;
                // (a hollow's floor isn't flat: a little of each pixel's own hash, so a river wanders across it
                // rather than running in a ruled line)
                uint32_t hsh = uint32_t(j) * 2654435761u; hsh ^= hsh >> 15; hsh *= 2246822519u; hsh ^= hsh >> 13;
                level[j] = std::max(level[j], lv + 1e-3f + float(hsh & 0xFFFF) / 65535.0f * 0.6f);
                to[j] = int32_t(i);
                open.push({ level[j], uint32_t(j) });
            }
        }
        // the counts: the last reached (the highest) first, each adding itself and what came to it to where it drains
        for (auto it = order.rbegin(); it != order.rend(); ++it)
        {
            acc[*it] += 1;
            if (to[*it] >= 0 && land[size_t(to[*it])]) acc[size_t(to[*it])] += acc[*it];
        }
        if (downstream) *downstream = std::move(to);
        return acc;
    }

    KeyColours KeysOf(const EarthColours& c)
    {
        auto pack = [](const Rgb& v) {
            auto ch = [](double x) { return uint32_t(std::clamp(std::lround(x), 0L, 255L)); };
            return (ch(v.r) << 16) | (ch(v.g) << 8) | ch(v.b);
        };
        KeyColours k;
        if (c.land.empty() || c.sea.empty()) return k;
        // the land's: the commonest (the plains), and the darker third (hill country); the sea's: its brightest third
        // (the shallows) and its darkest third (the deeps), each weighted by how often it's used
        size_t commonest = 0;
        for (size_t i = 1; i < c.land.size() && i < c.landCount.size(); i++) if (c.landCount[i] > c.landCount[commonest]) commonest = i;
        std::vector<uint64_t> lc = c.landCount, sc = c.seaCount;
        lc.resize(c.land.size(), 1); sc.resize(c.sea.size(), 1);
        k.plains = c.plains ? *c.plains : pack(Mean(c.land, lc, c.rgb, commonest > 0 ? commonest - 1 : 0, commonest + 2));
        k.hills = c.hills ? *c.hills : pack(Mean(c.land, lc, c.rgb, 0, std::max<size_t>(1, c.land.size() / 3)));
        k.shallow = c.shallow ? *c.shallow : pack(Mean(c.sea, sc, c.rgb, c.sea.size() - std::max<size_t>(1, c.sea.size() / 3), c.sea.size()));
        k.deep = c.deep ? *c.deep : pack(Mean(c.sea, sc, c.rgb, 0, std::max<size_t>(1, c.sea.size() / 3)));
        return k;
    }

    std::string ApplyColoursText(EarthColours& c, const std::string& text)
    {
        std::string problems;
        size_t at = 0, lineNo = 0;
        while (at < text.size())
        {
            size_t end = text.find('\n', at);
            if (end == std::string::npos) end = text.size();
            std::string line = text.substr(at, end - at);
            at = end + 1;
            lineNo++;
            if (const size_t hash = line.find(" #"); hash != std::string::npos && line.compare(0, 6, "plains") && line.compare(0, 5, "hills") &&
                line.compare(0, 7, "shallow") && line.compare(0, 4, "deep")) line.resize(hash);
            while (!line.empty() && (line.back() == '\r' || line.back() == ' ' || line.back() == '\t')) line.pop_back();
            size_t s = line.find_first_not_of(" \t");
            if (s == std::string::npos || line[s] == '#') continue;
            line = line.substr(s);
            const size_t sp = line.find_first_of(" \t");
            const std::string key = line.substr(0, sp), rest = sp == std::string::npos ? "" : line.substr(sp + 1);
            auto bad = [&](const char* why) { problems += "line " + std::to_string(lineNo) + ": " + why + "\n"; };
            if (key == "land" || key == "sea")
            {
                std::vector<uint8_t> idx;
                size_t p = 0;
                bool ok = true;
                while (p < rest.size())
                {
                    while (p < rest.size() && (rest[p] == ' ' || rest[p] == '\t' || rest[p] == ',')) p++;
                    if (p >= rest.size()) break;
                    char* e = nullptr;
                    const long v = std::strtol(rest.c_str() + p, &e, 10);
                    if (e == rest.c_str() + p || v < 1 || v > 255) { ok = false; break; }
                    idx.push_back(uint8_t(v));
                    p = size_t(e - rest.c_str());
                }
                if (!ok || idx.empty()) { bad("indices 1-255 expected"); continue; }
                std::stable_sort(idx.begin(), idx.end(), [&](uint8_t a, uint8_t b) { return Luminance(Of(c.rgb[a])) < Luminance(Of(c.rgb[b])); });
                auto& to = key == "land" ? c.land : c.sea;
                auto& counts = key == "land" ? c.landCount : c.seaCount;
                to = idx;
                counts.assign(idx.size(), 1);
            }
            else if (key == "plains" || key == "hills" || key == "shallow" || key == "deep")
            {
                std::string v = rest;
                while (!v.empty() && v.front() == ' ') v.erase(v.begin());
                if (!v.empty() && v.front() == '#') v.erase(v.begin());
                char* e = nullptr;
                const unsigned long rgb = std::strtoul(v.c_str(), &e, 16);
                if (v.size() < 6 || e != v.c_str() + 6 || rgb > 0xFFFFFF) { bad("a colour #RRGGBB expected"); continue; }
                (key == "plains" ? c.plains : key == "hills" ? c.hills : key == "shallow" ? c.shallow : c.deep) = uint32_t(rgb);
            }
            else bad("unknown word (land, sea, plains, hills, shallow, deep)");
        }
        return problems;
    }

    std::string ColoursText(const EarthColours& c)
    {
        const KeyColours k = KeysOf(c);
        char buf[64];
        std::string out = "# a side's colours for made earths painted from their relief (WoW Engine, round 526)\n"
                          "# land / sea: the palette indices the painting may use; plains / hills / shallow / deep: the look's\n"
                          "# four key colours, the nearest of the indices taken for each pixel\nland";
        for (uint8_t i : c.land) out += " " + std::to_string(i);
        out += "\nsea";
        for (uint8_t i : c.sea) out += " " + std::to_string(i);
        std::snprintf(buf, sizeof buf, "\nplains #%06X\nhills #%06X\nshallow #%06X\ndeep #%06X\n", k.plains, k.hills, k.shallow, k.deep);
        return out + buf;
    }

    std::vector<ReliefLook::Tint> ParseTints(const std::string& text)
    {
        std::vector<ReliefLook::Tint> out;
        size_t at = 0;
        while (at <= text.size())
        {
            size_t end = text.find(',', at);
            if (end == std::string::npos) end = text.size();
            const std::string piece = text.substr(at, end - at);
            at = end + 1;
            ReliefLook::Tint t;
            unsigned rgb = 0;
            char tail = 0;
            if (std::sscanf(piece.c_str(), "%d:%d:%d:%6x%c", &t.x, &t.y, &t.r, &rgb, &tail) == 4 && t.r > 0 && t.x >= 0 && t.y >= 0)
            {
                t.rgb = rgb & 0xFFFFFFu;
                out.push_back(t);
            }
            if (end == text.size()) break;
        }
        return out;
    }

    std::string TintsText(const std::vector<ReliefLook::Tint>& tints)
    {
        std::string out;
        char buf[48];
        for (const auto& t : tints)
        {
            std::snprintf(buf, sizeof buf, "%s%d:%d:%d:%06X", out.empty() ? "" : ",", t.x, t.y, t.r, t.rgb);
            out += buf;
        }
        return out;
    }

    std::vector<float> BroadRelief(const Geography& g)
    {
        const int W = g.width, H = g.height;
        const size_t n = size_t(W) * size_t(H);
        if (W <= 0 || H <= 0 || g.relief.size() < n) return {};
        // the relief blurred (two box passes of 5 pixels each way): its broad hills light the land, the relief's own
        // grain only a little over them, so the shading reads as hills rather than as a crinkled sheet
        std::vector<float> broad(n);
        {
            std::vector<float> tmp(n);
            for (size_t i = 0; i < n; i++) broad[i] = float(g.relief[i]);
            const int r = 5;
            for (int pass = 0; pass < 2; pass++)
            {
                for (int y = 0; y < H; y++)
                {
                    double sum = 0; int n = 0;
                    for (int x = -r; x <= r; x++) if (x >= 0 && x < W) { sum += broad[size_t(y) * W + size_t(x)]; n++; }
                    for (int x = 0; x < W; x++)
                    {
                        tmp[size_t(y) * W + size_t(x)] = float(sum / n);
                        const int out_ = x - r, in_ = x + r + 1;
                        if (out_ >= 0) { sum -= broad[size_t(y) * W + size_t(out_)]; n--; }
                        if (in_ < W) { sum += broad[size_t(y) * W + size_t(in_)]; n++; }
                    }
                }
                for (int x = 0; x < W; x++)
                {
                    double sum = 0; int n = 0;
                    for (int y = -r; y <= r; y++) if (y >= 0 && y < H) { sum += tmp[size_t(y) * W + size_t(x)]; n++; }
                    for (int y = 0; y < H; y++)
                    {
                        broad[size_t(y) * W + size_t(x)] = float(sum / n);
                        const int out_ = y - r, in_ = y + r + 1;
                        if (out_ >= 0) { sum -= tmp[size_t(out_) * W + size_t(x)]; n--; }
                        if (in_ < H) { sum += tmp[size_t(in_) * W + size_t(x)]; n++; }
                    }
                }
            }
        }
        return broad;
    }

    RiverLayer RiverFlow(const Geography& g, int riverArea, const std::vector<float>* broadIn, int capitalSector)
    {
        RiverLayer out;
        const int W = g.width, H = g.height;
        const size_t n = size_t(W) * size_t(H);
        if (riverArea <= 0 || W <= 0 || H <= 0 || g.relief.size() < n || g.labels.size() < n) return out;
        std::vector<float> own;
        if (!broadIn || broadIn->size() < n) { own = BroadRelief(g); broadIn = &own; }
        const std::vector<float>& broad = *broadIn;
        std::vector<uint8_t> isLand(n);
        for (size_t i = 0; i < n; i++) isLand[i] = g.labels[i] != 0 ? 1 : 0;
        std::vector<float> field(n);
        for (size_t i = 0; i < n; i++) field[i] = broad[i] * 0.85f + float(g.relief[i]) * 0.15f;
        std::vector<int32_t> to;
        const auto acc = Drainage(field, isLand, W, H, &to);
        out.flow.assign(n, 0);
        out.down.assign(n, -1);
        const uint32_t a = uint32_t(riverArea);
        for (size_t i = 0; i < n; i++)
        {
            if (!isLand[i] || acc[i] < a) continue;
            out.flow[i] = acc[i] >= a * 16 ? 3 : acc[i] >= a * 4 ? 2 : 1;
            out.down[i] = to.size() > i ? to[i] : -1;
        }
        // (round 656) the capital's river
        if (capitalSector > 0 && to.size() == n)
        {
            size_t start = n;
            uint32_t most = 0;
            for (size_t i = 0; i < n; i++)
                if (isLand[i] && g.labels[i] == capitalSector && acc[i] > most) { most = acc[i]; start = i; }
            if (start < n)
            {
                std::vector<size_t> course{ start };
                // up its largest branch for twice the sector's breadth (a sector of the mean land's share: its
                // breadth the root of its pixels), so it rises beyond the home rather than in it
                uint64_t home = 0;
                for (size_t i = 0; i < n; i++) home += isLand[i] && g.labels[i] == capitalSector;
                const size_t length = size_t(2.0 * std::sqrt(double(home))) + 8;
                for (size_t c = start, steps = 0; steps < length; steps++)
                {
                    size_t best = n;
                    uint32_t bm = 0;
                    const int cx = int(c % size_t(W)), cy = int(c / size_t(W));
                    for (int dy = -1; dy <= 1; dy++)
                        for (int dx = -1; dx <= 1; dx++)
                        {
                            const int x = cx + dx, y = cy + dy;
                            if ((!dx && !dy) || x < 0 || y < 0 || x >= W || y >= H) continue;
                            const size_t j = size_t(y) * size_t(W) + size_t(x);
                            if (isLand[j] && to[j] == int32_t(c) && acc[j] > bm) { bm = acc[j]; best = j; }
                        }
                    if (best == n) break;
                    course.push_back(best);
                    c = best;
                }
                for (size_t c = start, steps = 0; steps < n && to[c] >= 0 && isLand[size_t(to[c])]; steps++)
                {
                    c = size_t(to[c]);
                    course.push_back(c);
                }
                for (const size_t c : course) { out.flow[c] = 4; out.down[c] = to[c]; }
            }
        }
        return out;
    }

    int BattleRiverArea(const Geography& g)
    {
        uint64_t land = 0;
        for (uint8_t l : g.labels) land += l != 0;
        return int(std::max<uint64_t>(2000, land / uint64_t(std::max(1, g.count)) / 6));
    }

    EarthTowns TownsAndRoads(const Geography& g)
    {
        EarthTowns out;
        const int W = g.width, H = g.height;
        const size_t n = size_t(W) * size_t(H);
        if (W < 8 || H < 8 || g.labels.size() < n || g.relief.size() < n) return out;
        const std::vector<float> broad = BroadRelief(g);
        const RiverLayer rivers = RiverFlow(g, BattleRiverArea(g), &broad);
        auto at = [&](int x, int y) { return size_t(y) * size_t(W) + size_t(x); };
        auto hashOf = [](uint64_t v) { v ^= v >> 33; v *= 0xff51afd7ed558ccdull; v ^= v >> 33; v *= 0xc4ceb9fe1a85ec53ull; v ^= v >> 33; return v; };
        // the sectors' land
        std::vector<uint64_t> landOf(size_t(SectorCapacity) + 1, 0);
        uint64_t land = 0;
        for (size_t i = 0; i < n; i++)
            if (g.labels[i] && g.labels[i] <= SectorCapacity) { landOf[g.labels[i]]++; land++; }
        if (!land) return out;
        const double mean = double(land) / std::max(1, g.count);
        const double spacing = std::max(6.0, std::sqrt(mean / 3.0) * 0.75);
        // how near water each pixel is (the sea or a river), and the sea alone, in pixels up to 12
        std::vector<uint8_t> wetNear(n, 255), seaNear(n, 255);
        for (int pass = 0; pass < 2; pass++)
        {
            std::vector<uint8_t>& nearOf = pass == 0 ? wetNear : seaNear;
            std::vector<int32_t> queue;
            for (size_t i = 0; i < n; i++)
                if (!g.labels[i] || (pass == 0 && i < rivers.flow.size() && rivers.flow[i])) { nearOf[i] = 0; queue.push_back(int32_t(i)); }
            for (size_t h = 0; h < queue.size(); h++)
            {
                const int i = queue[h], x = i % W, y = i / W;
                if (nearOf[size_t(i)] >= 12) continue;
                for (const auto& [dx, dy] : { std::pair<int, int>{ 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } })
                {
                    const int ax = x + dx, ay = y + dy;
                    if (ax < 0 || ay < 0 || ax >= W || ay >= H) continue;
                    uint8_t& d = nearOf[at(ax, ay)];
                    if (d > nearOf[size_t(i)] + 1) { d = uint8_t(nearOf[size_t(i)] + 1); queue.push_back(int32_t(at(ax, ay))); }
                }
            }
        }
        // the candidates, every few pixels: flat, low, by water but not in it, away from the sector's edge
        struct Cand { double score; int x, y, sector; };
        std::vector<Cand> cands;
        const int step = std::max(2, int(spacing / 4));
        for (int y = 4; y < H - 4; y += step)
            for (int x = 4; x < W - 4; x += step)
            {
                const size_t i = at(x, y);
                const int s = g.labels[i];
                if (!s || s > SectorCapacity || (i < rivers.flow.size() && rivers.flow[i])) continue;
                // a fifth of the spacing inside its sector (so a town isn't on a border), off the coast
                bool inside = true;
                const int d = std::max(3, int(spacing / 5));
                for (const auto& [dx, dy] : { std::pair<int, int>{ d, 0 }, { -d, 0 }, { 0, d }, { 0, -d }, { d, d }, { -d, -d }, { d, -d }, { -d, d } })
                {
                    const int ax = x + dx, ay = y + dy;
                    if (ax < 0 || ay < 0 || ax >= W || ay >= H || g.labels[at(ax, ay)] != s) inside = false;
                }
                if (!inside) continue;
                const double slope = std::abs(broad[at(x + 2, y)] - broad[at(x - 2, y)]) + std::abs(broad[at(x, y + 2)] - broad[at(x, y - 2)]);
                const int wn = wetNear[i];
                const double water = wn < 2 || seaNear[i] < 4 ? -4.0 : wn <= 8 ? 3.0 : 0.0;
                const double score = -slope * 0.6 - broad[i] * 0.02 + water + double(hashOf(uint64_t(i) * 0x9E37ull + 0x70E5ull) % 1000) / 250.0;
                cands.push_back({ score, x, y, s });
            }
        std::sort(cands.begin(), cands.end(), [](const Cand& a, const Cand& b) { return a.score != b.score ? a.score > b.score : (a.y != b.y ? a.y < b.y : a.x < b.x); });
        std::vector<int> perSector(size_t(SectorCapacity) + 1, 0);
        for (const Cand& c : cands)
        {
            const int want = std::max(1, int(std::lround(double(landOf[size_t(c.sector)]) / mean * 3.0)));
            if (perSector[size_t(c.sector)] >= want) continue;
            bool clear = true;
            for (const EarthPlace& p : out.places)
                if (std::hypot(double(p.x - c.x), double(p.y - c.y)) < spacing) { clear = false; break; }
            if (!clear) continue;
            EarthPlace p;
            p.x = c.x; p.y = c.y; p.sector = c.sector;
            const uint64_t z = hashOf(uint64_t(at(c.x, c.y)) ^ 0x7043ull);
            // the sector's best: a town where it has at least half the mean land, else a village; the rest villages
            // (seven in ten) and farms
            p.kind = perSector[size_t(c.sector)] == 0 ? (double(landOf[size_t(c.sector)]) >= mean * 0.5 ? 2 : 1) : (z % 10 < 7 ? 1 : 0);
            perSector[size_t(c.sector)]++;
            out.places.push_back(p);
        }
        // the joins: each sector's places by the shortest tree, then each two sectors sharing a border by their
        // nearest places
        std::vector<std::pair<int, int>> joins;
        for (int s = 1; s <= g.count && s <= SectorCapacity; s++)
        {
            std::vector<int> mine;
            for (int k = 0; k < int(out.places.size()); k++) if (out.places[size_t(k)].sector == s) mine.push_back(k);
            if (mine.size() < 2) continue;
            std::vector<uint8_t> in(mine.size(), 0);
            in[0] = 1;
            for (size_t added = 1; added < mine.size(); added++)
            {
                double best = 1e18; int ba = -1, bb = -1;
                for (size_t a = 0; a < mine.size(); a++)
                    if (in[a])
                        for (size_t b = 0; b < mine.size(); b++)
                            if (!in[b])
                            {
                                const EarthPlace &pa = out.places[size_t(mine[a])], &pb = out.places[size_t(mine[b])];
                                const double d = std::hypot(double(pa.x - pb.x), double(pa.y - pb.y));
                                if (d < best) { best = d; ba = int(a); bb = int(b); }
                            }
                if (bb < 0) break;
                in[size_t(bb)] = 1;
                joins.push_back({ mine[size_t(ba)], mine[size_t(bb)] });
            }
        }
        for (int a = 1; a <= g.count && a <= SectorCapacity; a++)
            for (int b = a + 1; b <= g.count && b <= SectorCapacity; b++)
            {
                if (!g.adjacent[size_t(a)][size_t(b)]) continue;
                double best = 1e18; int ka = -1, kb = -1;
                for (int i = 0; i < int(out.places.size()); i++)
                    for (int j = 0; j < int(out.places.size()); j++)
                        if (out.places[size_t(i)].sector == a && out.places[size_t(j)].sector == b)
                        {
                            const double d = std::hypot(double(out.places[size_t(i)].x - out.places[size_t(j)].x), double(out.places[size_t(i)].y - out.places[size_t(j)].y));
                            if (d < best) { best = d; ka = i; kb = j; }
                        }
                if (ka >= 0) joins.push_back({ ka, kb });
            }
        // each road the cheapest way: A* over the pixels within a box round its ends; the roads laid before cost
        // little, so the later ones share them
        std::vector<uint8_t> onRoad(n, 0);
        std::vector<double> dist;
        std::vector<int32_t> from;
        for (const auto& [ia, ib] : joins)
        {
            const EarthPlace &pa = out.places[size_t(ia)], &pb = out.places[size_t(ib)];
            const int pad = int(std::hypot(double(pa.x - pb.x), double(pa.y - pb.y)) * 0.5) + 16;
            const int x0 = std::max(1, std::min(pa.x, pb.x) - pad), x1 = std::min(W - 2, std::max(pa.x, pb.x) + pad);
            const int y0 = std::max(1, std::min(pa.y, pb.y) - pad), y1 = std::min(H - 2, std::max(pa.y, pb.y) + pad);
            const int bw = x1 - x0 + 1, bh = y1 - y0 + 1;
            dist.assign(size_t(bw) * size_t(bh), 1e18);
            from.assign(dist.size(), -1);
            auto local = [&](int x, int y) { return size_t(y - y0) * size_t(bw) + size_t(x - x0); };
            using Item = std::pair<double, int32_t>;
            std::priority_queue<Item, std::vector<Item>, std::greater<Item>> open;
            auto guess = [&](int x, int y) { return std::hypot(double(x - pb.x), double(y - pb.y)) * 0.3; };
            dist[local(pa.x, pa.y)] = 0;
            open.push({ guess(pa.x, pa.y), int32_t(local(pa.x, pa.y)) });
            const size_t target = local(pb.x, pb.y);
            constexpr int dx8[8] = { 1, -1, 0, 0, 1, 1, -1, -1 }, dy8[8] = { 0, 0, 1, -1, 1, -1, 1, -1 };
            while (!open.empty())
            {
                const auto [f, li] = open.top();
                open.pop();
                const int lx = li % bw, ly = li / bw, x = lx + x0, y = ly + y0;
                if (f - guess(x, y) > dist[size_t(li)] + 1e-9) continue;
                if (size_t(li) == target) break;
                for (int d = 0; d < 8; d++)
                {
                    const int ax = x + dx8[d], ay = y + dy8[d];
                    if (ax < x0 || ay < y0 || ax > x1 || ay > y1) continue;
                    const size_t e = at(ax, ay);
                    if (!g.labels[e]) continue;                     // never the sea
                    double c = onRoad[e] ? 0.3 : 1.0 + std::abs(double(broad[e]) - double(broad[at(x, y)])) * 4.0;
                    if (e < rivers.flow.size() && rivers.flow[e] && !onRoad[e]) c += 12.0;
                    if (seaNear[e] < 4 && !onRoad[e]) c += 3.0;         // (not along the shore)
                    c *= d < 4 ? 1.0 : 1.4142;
                    const size_t lj = local(ax, ay);
                    if (dist[size_t(li)] + c < dist[lj]) { dist[lj] = dist[size_t(li)] + c; from[lj] = li; open.push({ dist[lj] + guess(ax, ay), int32_t(lj) }); }
                }
            }
            if (dist[target] >= 1e17) continue;
            std::vector<int32_t> road;
            for (int32_t li = int32_t(target); li >= 0; li = from[size_t(li)])
            {
                const int x = li % bw + x0, y = li / bw + y0;
                road.push_back(int32_t(at(x, y)));
                onRoad[at(x, y)] = 1;
            }
            std::reverse(road.begin(), road.end());
            out.roads.push_back(std::move(road));
        }
        return out;
    }

    EarthTowns TownsOf(const Geography& g)
    {
        static std::mutex lock;
        static std::string key;
        static EarthTowns towns;
        std::lock_guard<std::mutex> hold(lock);
        const std::string k = g.line + "/" + std::to_string(g.width) + "x" + std::to_string(g.height) + "/" + std::to_string(g.count);
        if (k != key) { towns = TownsAndRoads(g); key = k; }
        return towns;
    }

    std::vector<uint8_t> LandCover(const Geography& g)
    {
        const int W = g.width, H = g.height;
        const size_t n = size_t(W) * size_t(H);
        std::vector<uint8_t> out(n, CoverSea);
        if (W < 8 || H < 8 || g.labels.size() < n || g.relief.size() < n) return out;
        const std::vector<float> broad = BroadRelief(g);
        const RiverLayer rivers = RiverFlow(g, BattleRiverArea(g), &broad);
        const EarthTowns towns = TownsOf(g);
        auto at = [&](int x, int y) { return size_t(y) * size_t(W) + size_t(x); };
        auto bAt = [&](int x, int y) { return double(broad[at(std::clamp(x, 0, W - 1), std::clamp(y, 0, H - 1))]); };
        // the earth's own noise: its line's hash (FNV-1a), so two earths of one shape differ
        uint32_t seed = 2166136261u;
        for (const char ch : g.line) { seed ^= uint8_t(ch); seed *= 16777619u; }
        seed ^= uint32_t(W) * 0x9E3779B1u ^ uint32_t(H) * 0x85EBCA77u;
        std::vector<size_t> land;
        double lo = 1e9, hi = -1e9;
        for (size_t i = 0; i < n; i++)
            if (g.labels[i] && g.labels[i] <= SectorCapacity) { land.push_back(i); lo = std::min(lo, double(broad[i])); hi = std::max(hi, double(broad[i])); }
        if (land.empty()) return out;
        const double span = std::max(1.0, hi - lo);
        const double mean = double(land.size()) / std::max(1, g.count);
        const double spacing = std::max(6.0, std::sqrt(mean / 3.0) * 0.75);
        // how near water (the sea or a river) and how near a town or road each pixel is, in pixels (4-way)
        const int farmCap = std::clamp(int(spacing * 1.2), 4, 250);
        std::vector<uint8_t> wetNear(n, 255), farmNear(n, 255);
        for (int pass = 0; pass < 2; pass++)
        {
            std::vector<uint8_t>& nearOf = pass == 0 ? wetNear : farmNear;
            const int cap = pass == 0 ? 8 : farmCap;
            std::vector<int32_t> queue;
            auto seedAt = [&](size_t i, uint8_t d) { if (nearOf[i] > d) { nearOf[i] = d; queue.push_back(int32_t(i)); } };
            if (pass == 0)
            {
                for (size_t i = 0; i < n; i++)
                    if (!g.labels[i] || (i < rivers.flow.size() && rivers.flow[i])) seedAt(i, 0);
            }
            else
            {
                for (const auto& road : towns.roads)
                    for (const int32_t i : road) if (size_t(i) < n) seedAt(size_t(i), 0);
                for (const EarthPlace& p : towns.places)
                    if (p.x >= 0 && p.y >= 0 && p.x < W && p.y < H) seedAt(at(p.x, p.y), 0);
            }
            // (a breadth-first spread from the seeds, in the order they were found: the same on every machine)
            for (size_t h = 0; h < queue.size(); h++)
            {
                const int i = queue[h], x = i % W, y = i / W;
                if (nearOf[size_t(i)] >= cap) continue;
                for (const auto& [dx, dy] : { std::pair<int, int>{ 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } })
                {
                    const int ax = x + dx, ay = y + dy;
                    if (ax < 0 || ay < 0 || ax >= W || ay >= H) continue;
                    uint8_t& d = nearOf[at(ax, ay)];
                    if (d > nearOf[size_t(i)] + 1) { d = uint8_t(nearOf[size_t(i)] + 1); queue.push_back(int32_t(at(ax, ay))); }
                }
            }
        }
        // each land pixel's height (0-1 over the land's range), slope (against the land's 90th percentile) and four
        // noises at the sector's scale
        const size_t L = land.size();
        std::vector<double> hN(L), sN(L);
        for (size_t k = 0; k < L; k++)
        {
            const int x = int(land[k] % size_t(W)), y = int(land[k] / size_t(W));
            hN[k] = (double(broad[land[k]]) - lo) / span;
            sN[k] = std::abs(bAt(x + 2, y) - bAt(x - 2, y)) + std::abs(bAt(x, y + 2) - bAt(x, y - 2));
        }
        {
            std::vector<double> s = sN;
            const size_t k90 = std::min(L - 1, L * 9 / 10);
            std::nth_element(s.begin(), s.begin() + std::ptrdiff_t(k90), s.end());
            const double p90 = std::max(1e-6, s[k90]);
            for (double& v : sN) v = std::min(2.0, v / p90);
        }
        auto noise = [&](int k, size_t i, double scale) {
            const int x = int(i % size_t(W)), y = int(i / size_t(W));
            return Octaves(seed + uint32_t(k) * 0x632BE5ABu, x / scale, y / scale, 3);
        };
        // the kinds by rank: the best `share` of the land not yet taken, by each kind's score (ties by the pixel's
        // place, so the choice is one and the same everywhere)
        std::vector<uint8_t> kind(L, CoverGrass);
        auto take = [&](uint8_t as, double share, auto&& score, auto&& allowed) {
            std::vector<std::pair<double, size_t>> c;
            for (size_t k = 0; k < L; k++)
                if (kind[k] == CoverGrass && allowed(k)) c.push_back({ score(k), k });
            const size_t want = std::min(c.size(), size_t(double(L) * share));
            if (!want) return;
            auto better = [](const std::pair<double, size_t>& a, const std::pair<double, size_t>& b) { return a.first != b.first ? a.first > b.first : a.second < b.second; };
            std::nth_element(c.begin(), c.begin() + std::ptrdiff_t(want - 1), c.end(), better);
            for (size_t j = 0; j < want; j++) kind[c[j].second] = as;
        };
        auto river = [&](size_t k) { return land[k] < rivers.flow.size() && rivers.flow[land[k]] != 0; };
        const double fCap = double(farmCap);
        take(CoverRock, 0.05, [&](size_t k) { return hN[k] * 1.0 + sN[k] * 0.5 + noise(1, land[k], spacing * 0.3) * 0.5; },
             [&](size_t k) { return !river(k) && farmNear[land[k]] > 2; });
        take(CoverFields, 0.16, [&](size_t k) { return -std::min(1.0, farmNear[land[k]] / fCap) * 1.2 - hN[k] * 0.8 - sN[k] * 0.4 + noise(2, land[k], spacing * 0.5) * 0.6; },
             [&](size_t k) { return !river(k); });
        take(CoverHeath, 0.10, [&](size_t k) { return hN[k] * 1.2 + noise(3, land[k], spacing * 0.4) * 0.6 - (farmNear[land[k]] < farmCap / 3 ? 0.5 : 0.0); },
             [&](size_t k) { return !river(k); });
        take(CoverWoods, 0.12, [&](size_t k) { return noise(4, land[k], spacing * 0.35) + sN[k] * 0.2 + std::min(1.0, farmNear[land[k]] / fCap) * 0.2; },
             [&](size_t k) { return !river(k) && farmNear[land[k]] > 1; });
        for (size_t k = 0; k < L; k++)
        {
            if (kind[k] == CoverGrass && wetNear[land[k]] <= 2 && hN[k] < 0.35) kind[k] = CoverMeadow;
            out[land[k]] = kind[k];
        }
        return out;
    }

    std::vector<EarthRailway> EarthRailways(const Geography& g, uint64_t seed, int percent)
    {
        std::vector<EarthRailway> out;
        const int W = g.width, H = g.height;
        const size_t n = size_t(W) * size_t(H);
        if (percent <= 0 || W < 8 || H < 8 || g.labels.size() < n || g.relief.size() < n) return out;
        const EarthTowns towns = TownsOf(g);
        if (towns.places.empty()) return out;
        const std::vector<float> broad = BroadRelief(g);
        const RiverLayer rivers = RiverFlow(g, BattleRiverArea(g), &broad);
        auto at = [&](int x, int y) { return size_t(y) * size_t(W) + size_t(x); };
        std::vector<uint8_t> onRoad(n, 0), onRail(n, 0);
        for (const auto& road : towns.roads)
            for (const int32_t i : road) if (size_t(i) < n) onRoad[size_t(i)] = 1;
        // each sector's chief place: its town, else its largest (the first found of the largest kind)
        std::vector<int> chief(size_t(SectorCapacity) + 1, -1);
        for (int k = 0; k < int(towns.places.size()); k++)
        {
            const EarthPlace& p = towns.places[size_t(k)];
            if (p.sector < 1 || p.sector > SectorCapacity) continue;
            int& c = chief[size_t(p.sector)];
            if (c < 0 || towns.places[size_t(c)].kind < p.kind) c = k;
        }
        std::vector<double> dist;
        std::vector<int32_t> from;
        for (int a = 1; a <= g.count && a <= SectorCapacity; a++)
            for (int b = a + 1; b <= g.count && b <= SectorCapacity; b++)
            {
                if (!g.adjacent[size_t(a)][size_t(b)] || !railways::Linked(seed, a, b, percent)) continue;
                if (chief[size_t(a)] < 0 || chief[size_t(b)] < 0) continue;
                const EarthPlace &pa = towns.places[size_t(chief[size_t(a)])], &pb = towns.places[size_t(chief[size_t(b)])];
                const int pad = int(std::hypot(double(pa.x - pb.x), double(pa.y - pb.y)) * 0.5) + 16;
                const int x0 = std::max(1, std::min(pa.x, pb.x) - pad), x1 = std::min(W - 2, std::max(pa.x, pb.x) + pad);
                const int y0 = std::max(1, std::min(pa.y, pb.y) - pad), y1 = std::min(H - 2, std::max(pa.y, pb.y) + pad);
                const int bw = x1 - x0 + 1, bh = y1 - y0 + 1;
                dist.assign(size_t(bw) * size_t(bh), 1e18);
                from.assign(dist.size(), -1);
                auto local = [&](int x, int y) { return size_t(y - y0) * size_t(bw) + size_t(x - x0); };
                using Item = std::pair<double, int32_t>;
                std::priority_queue<Item, std::vector<Item>, std::greater<Item>> open;
                auto guess = [&](int x, int y) { return std::hypot(double(x - pb.x), double(y - pb.y)) * 0.3; };
                dist[local(pa.x, pa.y)] = 0;
                open.push({ guess(pa.x, pa.y), int32_t(local(pa.x, pa.y)) });
                const size_t target = local(pb.x, pb.y);
                constexpr int dx8[8] = { 1, -1, 0, 0, 1, 1, -1, -1 }, dy8[8] = { 0, 0, 1, -1, 1, -1, 1, -1 };
                while (!open.empty())
                {
                    const auto [f, li] = open.top();
                    open.pop();
                    const int x = li % bw + x0, y = li / bw + y0;
                    if (f - guess(x, y) > dist[size_t(li)] + 1e-9) continue;
                    if (size_t(li) == target) break;
                    for (int d = 0; d < 8; d++)
                    {
                        const int ax = x + dx8[d], ay = y + dy8[d];
                        if (ax < x0 || ay < y0 || ax > x1 || ay > y1) continue;
                        const size_t e = at(ax, ay);
                        if (!g.labels[e]) continue;     // (never the sea)
                        double c = onRail[e] ? 0.3 : (1.0 + std::abs(double(broad[e]) - double(broad[at(x, y)])) * 10.0) * (onRoad[e] ? 0.7 : 1.0);
                        if (e < rivers.flow.size() && rivers.flow[e] && !onRail[e]) c += 6.0;      // (a bridge)
                        if (d >= 4) c *= 1.4142;
                        const size_t lj = local(ax, ay);
                        if (dist[size_t(li)] + c < dist[lj]) { dist[lj] = dist[size_t(li)] + c; from[lj] = li; open.push({ dist[lj] + guess(ax, ay), int32_t(lj) }); }
                    }
                }
                if (dist[target] >= 1e17) continue;
                std::vector<std::array<double, 2>> path;
                for (int32_t li = int32_t(target); li >= 0; li = from[size_t(li)])
                {
                    const int x = li % bw + x0, y = li / bw + y0;
                    path.push_back({ x + 0.5, y + 0.5 });
                    onRail[at(x, y)] = 1;
                }
                std::reverse(path.begin(), path.end());
                // smoothed: two running means of seven, the ends kept where they are
                for (int pass = 0; pass < 2 && path.size() > 7; pass++)
                {
                    std::vector<std::array<double, 2>> sm = path;
                    for (size_t i = 1; i + 1 < path.size(); i++)
                    {
                        const size_t r = std::min<size_t>({ 3, i, path.size() - 1 - i });
                        double sx = 0, sy = 0;
                        for (size_t j = i - r; j <= i + r; j++) { sx += path[j][0]; sy += path[j][1]; }
                        sm[i] = { sx / double(2 * r + 1), sy / double(2 * r + 1) };
                    }
                    path = std::move(sm);
                }
                EarthRailway rail;
                rail.points = std::move(path);
                rail.a = a; rail.b = b;
                out.push_back(std::move(rail));
            }
        return out;
    }

    std::vector<EarthRailway> RailwaysOf(const Geography& g, uint64_t seed, int percent)
    {
        static std::mutex lock;
        static std::string key;
        static std::vector<EarthRailway> rails;
        std::lock_guard<std::mutex> hold(lock);
        const std::string k = g.line + "/" + std::to_string(g.width) + "x" + std::to_string(g.height) + "/" + std::to_string(g.count) + "/" +
                              std::to_string(seed) + "/" + std::to_string(percent);
        if (k != key) { rails = EarthRailways(g, seed, percent); key = k; }
        return rails;
    }

    std::vector<uint8_t> CoverOf(const Geography& g)
    {
        static std::mutex lock;
        static std::string key;
        static std::vector<uint8_t> cover;
        std::lock_guard<std::mutex> hold(lock);
        const std::string k = g.line + "/" + std::to_string(g.width) + "x" + std::to_string(g.height) + "/" + std::to_string(g.count);
        if (k != key) { cover = LandCover(g); key = k; }
        return cover;
    }

    std::vector<uint8_t> PaintRelief(const Geography& g, const EarthColours& c, const ReliefLook& look)
    {
        const int W = g.width, H = g.height;
        std::vector<uint8_t> out(size_t(W) * size_t(H));
        if (g.relief.size() < out.size() || g.labels.size() < out.size() || c.land.empty() || c.sea.empty()) return out;
        auto relief = [&](int x, int y) {
            x = std::clamp(x, 0, W - 1); y = std::clamp(y, 0, H - 1);
            return double(g.relief[size_t(y) * size_t(W) + size_t(x)]);
        };
        const std::vector<float> broad = BroadRelief(g);
        auto smooth = [&](int x, int y) {
            x = std::clamp(x, 0, W - 1); y = std::clamp(y, 0, H - 1);
            return double(broad[size_t(y) * size_t(W) + size_t(x)]);
        };
        // (round 525) the rivers: the land's drainage over the broad relief (RiverFlow), each river pixel one to three
        // wide downstream
        std::vector<uint8_t> river;
        if (look.riverArea != 0)
        {
            const RiverLayer layer = RiverFlow(g, look.riverArea < 0 ? BattleRiverArea(g) : look.riverArea, &broad, look.capitalRiver ? g.humanHome : 0);
            river.assign(out.size(), 0);
            for (int y = 0; y < H; y++)
                for (int x = 0; x < W; x++)
                {
                    const uint8_t f = layer.flow[size_t(y) * size_t(W) + size_t(x)];
                    if (!f) continue;
                    const int r = f >= 3 ? 1 : 0, extra = f >= 2 ? 1 : 0;
                    for (int yy = y - r; yy <= y + r + extra; yy++)
                        for (int xx = x - r; xx <= x + r + extra; xx++)
                            if (xx >= 0 && yy >= 0 && xx < W && yy < H) river[size_t(yy) * size_t(W) + size_t(xx)] = 1;
                }
        }
        // (round 645) the earth's towns (a dot three pixels across) and roads (a pixel wide)
        std::vector<uint8_t> townMark;
        if (look.towns)
        {
            townMark.assign(out.size(), 0);
            const EarthTowns towns = TownsOf(g);
            for (const auto& road : towns.roads)
                for (const int32_t i : road) if (size_t(i) < townMark.size()) townMark[size_t(i)] = 1;
            for (const EarthPlace& p : towns.places)
                for (int yy = p.y - 1; yy <= p.y + 1; yy++)
                    for (int xx = p.x - 1; xx <= p.x + 1; xx++)
                        if (xx >= 0 && yy >= 0 && xx < W && yy < H && (p.kind > 0 || (xx == p.x && yy == p.y))) townMark[size_t(yy) * size_t(W) + size_t(xx)] = 2;
        }
        // (round 647) the earth's railways: each segment walked a quarter pixel at a time, every fourth pixel along
        // left out
        if (look.railPercent > 0)
        {
            if (townMark.empty()) townMark.assign(out.size(), 0);
            for (const EarthRailway& r : RailwaysOf(g, look.railSeed, look.railPercent))
            {
                int step = 0;
                long last = -1;
                for (size_t k = 1; k < r.points.size(); k++)
                {
                    const double ax = r.points[k - 1][0], ay = r.points[k - 1][1], bx = r.points[k][0], by = r.points[k][1];
                    const int parts = std::max(1, int(std::hypot(bx - ax, by - ay) * 4));
                    for (int t = 0; t <= parts; t++)
                    {
                        const int x = int(ax + (bx - ax) * t / parts), y = int(ay + (by - ay) * t / parts);
                        if (x < 0 || y < 0 || x >= W || y >= H) continue;
                        const long i = long(y) * W + x;
                        if (i == last) continue;
                        last = i;
                        if (step++ % 4 != 3 && g.labels[size_t(i)]) townMark[size_t(i)] = 3;
                    }
                }
            }
        }
        // (round 646) the earth's land cover
        const std::vector<uint8_t> cover = look.cover ? CoverOf(g) : std::vector<uint8_t>{};
        // the land's key colours: the commonest (the plains), and the darker third (hill country); the sea's
        // shallows (its brightest third) and its deeps (its darkest third), each weighted by how often it's used
        const KeyColours keys = KeysOf(c);
        const Rgb plains = Of(keys.plains), hills = Of(keys.hills), shallow = Of(keys.shallow), deep = Of(keys.deep);
        // (round 527) the painted colours: each pixel's pull towards them, the later disc over the earlier
        std::vector<float> tintW;
        std::vector<uint32_t> tintRgb;
        if (!look.tints.empty())
        {
            tintW.assign(out.size(), 0.0f);
            tintRgb.assign(out.size(), 0);
            for (const auto& t : look.tints)
                for (int y = std::max(0, t.y - t.r); y <= std::min(H - 1, t.y + t.r); y++)
                    for (int x = std::max(0, t.x - t.r); x <= std::min(W - 1, t.x + t.r); x++)
                    {
                        const double d2 = (double(x - t.x) * (x - t.x) + double(y - t.y) * (y - t.y)) / (double(t.r) * t.r);
                        if (d2 >= 1.0) continue;
                        const float w = float((1.0 - d2) * (1.0 - d2) * 0.9);
                        const size_t i = size_t(y) * size_t(W) + size_t(x);
                        // (blended with what's there, so overlapping discs mix)
                        const Rgb had = Of(tintRgb[i]), now = Of(t.rgb);
                        const float total = tintW[i] + w * (1.0f - tintW[i]);
                        const double share = total > 0 ? double(w) / double(total) : 1.0;
                        const Rgb mix = Mix(had, now, std::clamp(share, 0.0, 1.0));
                        tintRgb[i] = (uint32_t(std::clamp(mix.r, 0.0, 255.0)) << 16) | (uint32_t(std::clamp(mix.g, 0.0, 255.0)) << 8) | uint32_t(std::clamp(mix.b, 0.0, 255.0));
                        tintW[i] = std::min(0.9f, total);
                    }
        }
        // a painted colour may be one the side's map never uses (its snow, its sand): where the brush is strong the
        // nearest is taken from the whole palette (1-255; the 89-level table tints every index alike)
        bool wide = false;      // (round 531: a pixel the weather covers strongly may take any of the palette's colours)
        std::vector<uint8_t> every;
        for (int i = 1; i < 256; i++) every.push_back(uint8_t(i));
        auto choose = [&](size_t i, const Rgb& want, const std::vector<uint8_t>& own) {
            return Nearest(want, (wide || (!tintW.empty() && tintW[i] > 0.35f)) ? every : own, c.rgb);
        };
        auto tinted = [&](size_t i, Rgb c) {
            if (tintW.empty() || tintW[i] <= 0) return c;
            // the painted colour keeps the shading: its brightness follows what the pixel had
            const Rgb t = Of(tintRgb[i]);
            const double lt = std::max(1.0, Luminance(t)), lc = Luminance(c);
            const Rgb shaded = Scale(t, std::clamp(lc / lt, 0.4, 1.6) * 0.5 + 0.5);
            return Mix(c, shaded, double(tintW[i]));
        };
        // the land's height range, so a low earth and a high one both use the whole ramp
        double lo = 255, hi = 0;
        for (size_t i = 0; i < out.size(); i++)
            if (g.labels[i] != 0) { lo = std::min(lo, double(g.relief[i])); hi = std::max(hi, double(g.relief[i])); }
        const double span = std::max(1.0, hi - lo);
        // the light from the north west, 45 degrees up
        const double lx = -0.5, ly = -0.5, lz = 0.7071;
        const double z = 2.5 * 255.0 / span;      // the relief's heights against the map's pixels
        const Projection& projection = g.projection;     // (round 529) the grid's (round 532: the earth's own)
        // (round 531, 3.2c) the Martian weather: a field of cloud (noise warped by noise, turned round a few vortices,
        // so it swirls) and one of haze, worked out every other pixel and filled between
        std::vector<float> cloudF, hazeF;
        const int fw = W / 2 + 2, fh = H / 2 + 2;
        if (look.weather > 0)
        {
            cloudF.assign(size_t(fw) * size_t(fh), 0.0f);
            hazeF.assign(size_t(fw) * size_t(fh), 0.0f);
            const uint32_t s = look.weatherSeed * 0x2545F491u + 0x6A09E667u;
            struct Vortex { double x, y, r, turn; };
            std::vector<Vortex> vortices;
            for (int k = 0; k < 7; k++)
                vortices.push_back({ Lattice(s, k, 1) * W, Lattice(s, k, 2) * H, 120 + Lattice(s, k, 3) * 260, (Lattice(s, k, 4) - 0.5) * 7.0 });
            for (int fy = 0; fy < fh; fy++)
                for (int fx = 0; fx < fw; fx++)
                {
                    double x = fx * 2.0, y = fy * 2.0;
                    for (const Vortex& v : vortices)
                    {
                        const double dx = x - v.x, dy = y - v.y, a = v.turn * std::exp(-(dx * dx + dy * dy) / (v.r * v.r));
                        const double c = std::cos(a), sn = std::sin(a);
                        x = v.x + dx * c - dy * sn;
                        y = v.y + dx * sn + dy * c;
                    }
                    const double px = x / 300.0, py = y / 300.0;
                    const double qx = Octaves(s + 1, px, py, 4), qy = Octaves(s + 2, px + 5.2, py + 1.3, 4);
                    const double rx = Octaves(s + 3, px + 4 * qx + 1.7, py + 4 * qy + 9.2, 4), ry = Octaves(s + 4, px + 4 * qx + 8.3, py + 4 * qy + 2.8, 4);
                    const double f = Octaves(s + 5, px + 3.5 * rx, py + 3.5 * ry, 5);
                    // (soft: the original's wisps are blurred, a broad veil under them)
                    const double veil = Octaves(s + 7, px * 0.6, py * 0.6, 3);
                    cloudF[size_t(fy) * size_t(fw) + size_t(fx)] = float(0.75 * Smooth(0.42, 0.86, f) + 0.25 * Smooth(0.35, 0.75, veil));
                    // the haze lies at the map's edges, as the original's orange does (along its top and its west)
                    const double edge = std::min(std::min(fx * 2.0, double(W) - fx * 2.0), std::min(fy * 2.0, double(H) - fy * 2.0));
                    const double nearEdge = 1.0 - Smooth(80.0, 520.0, edge);
                    hazeF[size_t(fy) * size_t(fw) + size_t(fx)] = float(Smooth(0.42, 0.85, Octaves(s + 6, x / 1100.0, y / 1100.0, 3)) * (0.25 + 0.75 * nearEdge));
                }
        }
        auto weatherAt = [&](int x, int y, double& cl, double& hz) {
            const double gx = x * 0.5, gy = y * 0.5;
            const int x0 = std::min(int(gx), fw - 2), y0 = std::min(int(gy), fh - 2);
            const double ax = gx - x0, ay = gy - y0;
            auto at = [&](const std::vector<float>& f) {
                const size_t i = size_t(y0) * size_t(fw) + size_t(x0);
                return (f[i] * (1 - ax) + f[i + 1] * ax) * (1 - ay) + (f[i + size_t(fw)] * (1 - ax) + f[i + size_t(fw) + 1] * ax) * ay;
            };
            cl = at(cloudF); hz = at(hazeF);
        };
        const Rgb cloudColour = Of(0x9A86B4), hazeColour = Of(0xA5493A);    // (the original's wisps and its orange)
        for (int y = 0; y < H; y++)
            for (int x = 0; x < W; x++)
            {
                const size_t i = size_t(y) * size_t(W) + size_t(x);
                const double d = (double(Bayer[y & 3][x & 3]) / 16.0 - 0.47) * 18.0 * look.dither;
                if (g.labels[i] == 0)
                {
                    // the sea: shallow by the coast, deeper away from it
                    const double depth = std::clamp(relief(x, y) / std::max(1.0, look.shallows), 0.0, 1.0);
                    Rgb want = tinted(i, Mix(shallow, deep, depth));
                    wide = false;
                    if (look.weather > 0)
                    {
                        double cl, hz;
                        weatherAt(x, y, cl, hz);
                        const double wc = std::clamp(cl * 0.6 * look.weather, 0.0, 0.9), wh = std::clamp(hz * 0.7 * look.weather, 0.0, 0.9);
                        want = Mix(Mix(want, hazeColour, wh), cloudColour, wc);
                        wide = wc > 0.3 || wh > 0.3;
                    }
                    // (round 529, 3.2b) the original's paper rows and its grid, as the Human map has them
                    if (look.paperRows) want = Scale(want, (y & 1) ? 1.08 : 0.97);
                    if (look.grid)
                        if (const double w = GridWeight(projection, look.gridLook, x, y); w > 0) want = Scale(want, 1.0 - 0.2 * w);
                    want.r += d; want.g += d; want.b += d;
                    out[i] = choose(i, want, c.sea);
                    continue;
                }
                if (look.borders && g.sectorMap.size() == out.size() && g.sectorMap[i] > g.borderBase) { out[i] = c.land.front(); continue; }
                if (!townMark.empty() && (townMark[i] == 2 || townMark[i] == 3)) { out[i] = c.land.front(); continue; }
                if (!townMark.empty() && townMark[i] == 1)
                {
                    Rgb want = Scale(hills, 0.85);
                    want.r += d; want.g += d; want.b += d;
                    out[i] = Nearest(want, c.land, c.rgb);
                    continue;
                }
                if (!river.empty() && river[i])
                {
                    Rgb want = Mix(shallow, deep, 0.35);
                    want.r += d; want.g += d; want.b += d;
                    out[i] = Nearest(want, c.sea, c.rgb);
                    continue;
                }
                // the slope (a Sobel over the neighbours two pixels off), its light against the sun's
                auto at = [&](int xx, int yy) { return smooth(xx, yy) * 0.8 + relief(xx, yy) * 0.2; };
                const double gx = (at(x + 2, y - 2) + 2 * at(x + 2, y) + at(x + 2, y + 2)) -
                                  (at(x - 2, y - 2) + 2 * at(x - 2, y) + at(x - 2, y + 2));
                const double gy = (at(x - 2, y + 2) + 2 * at(x, y + 2) + at(x + 2, y + 2)) -
                                  (at(x - 2, y - 2) + 2 * at(x, y - 2) + at(x + 2, y - 2));
                double nx = -gx * z / (16.0 * 255.0) * 40.0, ny = -gy * z / (16.0 * 255.0) * 40.0, nz = 1.0;
                const double len = std::sqrt(nx * nx + ny * ny + nz * nz);
                nx /= len; ny /= len; nz /= len;
                const double lit = std::clamp(nx * lx + ny * ly + nz * lz, 0.0, 1.0) / lz;      // 1 on the flat
                const double h = (smooth(x, y) - lo) / span;
                Rgb want = Mix(plains, hills, std::clamp(h * h * 1.6 * look.heightTint, 0.0, 1.0));
                // (round 646) the land cover's tint, under the light
                if (!cover.empty())
                    switch (cover[i])
                    {
                    case CoverFields: want = Mix(Scale(want, 1.12), Of(0xB8A860), 0.12); break;
                    case CoverHeath: want = Mix(Scale(Mix(want, hills, 0.4), 0.94), Of(0x6E5444), 0.12); break;
                    case CoverRock: want = Mix(want, Of(0x9C9A90), 0.35); break;
                    case CoverWoods: want = Mix(Scale(want, 0.8), Of(0x2E4A26), 0.15); break;
                    case CoverMeadow: want = Mix(Scale(want, 1.04), Of(0x5C8C44), 0.08); break;
                    default: break;
                    }
                want = tinted(i, Scale(want, 1.0 + (lit - 1.0) * 0.9 * look.light));
                wide = false;
                if (look.weather > 0)
                {
                    // (over the land the wisps thinner, the land's light kept under them)
                    double cl, hz;
                    weatherAt(x, y, cl, hz);
                    const double wc = std::clamp(cl * 0.35 * look.weather, 0.0, 0.6), wh = std::clamp(hz * 0.45 * look.weather, 0.0, 0.6);
                    want = Mix(Mix(want, hazeColour, wh), Scale(cloudColour, std::clamp(lit, 0.7, 1.2)), wc);
                    wide = wc > 0.3 || wh > 0.3;
                }
                want.r += d; want.g += d; want.b += d;
                out[i] = choose(i, want, c.land);
            }
        return out;
    }
}
