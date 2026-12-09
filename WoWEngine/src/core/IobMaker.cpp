#include "core/IobMaker.h"
#include "core/IsoObject.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace wow
{
    namespace
    {
        // Landscape::ProjectY's (as core/IobMesh's)
        const double ProjA = 1.0 + double(int32_t(0xB4B10D5Du)) / 4294967296.0;     // 0.7071
        const double ProjB = double(0x2C3E63FB) / 4294967296.0 * 4.0;                // 0.6913

        using V3 = std::array<double, 3>;
        V3 Sub(const V3& a, const V3& b) { return { a[0] - b[0], a[1] - b[1], a[2] - b[2] }; }
        double Dot(const V3& a, const V3& b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
        V3 Cross(const V3& a, const V3& b) { return { a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0] }; }
        V3 Norm(const V3& a) { const double l = std::sqrt(Dot(a, a)); return l > 0 ? V3{ a[0] / l, a[1] / l, a[2] / l } : V3{ 0, 0, 0 }; }

        struct Frame
        {
            V3 n, s, t, o;      // outward normal, the paint's axes, its origin
            bool ok = false;
        };

        Frame FrameOf(const MadeFace& f)
        {
            Frame fr;
            if (f.corners.size() < 3) return fr;
            const V3& o = f.corners[0];
            V3 n{ 0, 0, 0 };
            for (size_t i = 1; i + 1 < f.corners.size(); i++)
            {
                const V3 c = Cross(Sub(f.corners[i], o), Sub(f.corners[i + 1], o));
                n = { n[0] + c[0], n[1] + c[1], n[2] + c[2] };
            }
            n = Norm(n);
            if (Dot(n, n) == 0) return fr;
            if (Dot(n, Sub(o, f.inside)) < 0) n = { -n[0], -n[1], -n[2] };
            fr.n = n;
            fr.o = o;
            fr.s = Norm(Sub(f.corners[1], o));
            fr.t = Norm(Cross(n, fr.s));
            // t towards the rest of the face
            double side = 0;
            for (const V3& c : f.corners) side += Dot(Sub(c, o), fr.t);
            if (side < 0) fr.t = { -fr.t[0], -fr.t[1], -fr.t[2] };
            fr.ok = true;
            return fr;
        }

        void Put16(std::vector<uint8_t>& b, size_t at, int v) { b[at] = uint8_t(v); b[at + 1] = uint8_t(v >> 8); }
        void Put32(std::vector<uint8_t>& b, size_t at, uint32_t v) { for (int k = 0; k < 4; k++) b[at + size_t(k)] = uint8_t(v >> (8 * k)); }
    }

    MadeIob MakeIob(const std::vector<MadeFace>& faces, double depthSouth)
    {
        MadeIob out;
        const V3 toEye = Norm({ 0, ProjB, ProjA });     // along which a point keeps its place on the screen
        std::vector<Frame> frames;
        for (const MadeFace& f : faces) frames.push_back(FrameOf(f));

        // the picture's bounds, from the faces the view sees
        double minX = 1e9, maxX = -1e9, minY = 1e9, maxY = -1e9, south = 0;
        for (size_t i = 0; i < faces.size(); i++)
            for (const V3& c : faces[i].corners)
            {
                south = std::max(south, c[1]);
                if (!frames[i].ok || Dot(frames[i].n, toEye) <= 1e-6) continue;
                const double sx = c[0], sy = ProjA * c[1] - ProjB * c[2];
                minX = std::min(minX, sx); maxX = std::max(maxX, sx); minY = std::min(minY, sy); maxY = std::max(maxY, sy);
            }
        if (minX > maxX) return out;
        const int half = int(std::ceil(std::max(-minX, maxX))) + 1;
        const int width = 2 * half + 1, left = -half;
        const int top = int(std::floor(minY)) - 1, height = int(std::ceil(maxY)) - top + 2;

        // every pixel the nearest face's
        const size_t count = size_t(width) * size_t(height);
        std::vector<int> owner(count, -1);
        std::vector<double> depth(count, -std::numeric_limits<double>::infinity());
        std::vector<uint8_t> colour(count, 0);
        for (size_t i = 0; i < faces.size(); i++)
        {
            const Frame& fr = frames[i];
            const double nd = Dot(fr.n, toEye);
            if (!fr.ok || nd <= 1e-6 || !faces[i].paint) continue;
            std::vector<std::array<double, 2>> poly;
            double x0 = 1e9, x1 = -1e9, y0 = 1e9, y1 = -1e9;
            for (const V3& c : faces[i].corners)
            {
                poly.push_back({ c[0], ProjA * c[1] - ProjB * c[2] });
                x0 = std::min(x0, poly.back()[0]); x1 = std::max(x1, poly.back()[0]);
                y0 = std::min(y0, poly.back()[1]); y1 = std::max(y1, poly.back()[1]);
            }
            // the polygon's turn, so "inside" is the same side of every edge
            double area = 0;
            for (size_t k = 0; k < poly.size(); k++)
            {
                const auto& a = poly[k]; const auto& b = poly[(k + 1) % poly.size()];
                area += a[0] * b[1] - b[0] * a[1];
            }
            const double turn = area >= 0 ? 1 : -1;
            const double planeD = Dot(fr.n, fr.o);
            for (int py = std::max(0, int(std::floor(y0)) - top); py <= std::min(height - 1, int(std::ceil(y1)) - top); py++)
                for (int px = std::max(0, int(std::floor(x0)) - left); px <= std::min(width - 1, int(std::ceil(x1)) - left); px++)
                {
                    const double sx = left + px + 0.5, sy = top + py + 0.5;
                    bool in = true;
                    for (size_t k = 0; k < poly.size() && in; k++)
                    {
                        const auto& a = poly[k]; const auto& b = poly[(k + 1) % poly.size()];
                        const double e = ((b[0] - a[0]) * (sy - a[1]) - (b[1] - a[1]) * (sx - a[0])) * turn;
                        const double len = std::hypot(b[0] - a[0], b[1] - a[1]);
                        if (e < -0.02 * len) in = false;
                    }
                    if (!in) continue;
                    // the point of the face there: (sx, sy / a, 0) moved along toEye
                    const V3 p0{ sx, sy / ProjA, 0 };
                    const double k = (planeD - Dot(fr.n, p0)) / nd;
                    const V3 p{ p0[0] + toEye[0] * k, p0[1] + toEye[1] * k, p0[2] + toEye[2] * k };
                    const size_t at = size_t(py) * size_t(width) + size_t(px);
                    if (k <= depth[at]) continue;
                    const V3 d = Sub(p, fr.o);
                    const uint8_t c = faces[i].paint(Dot(d, fr.s), Dot(d, fr.t));
                    if (!c) continue;
                    depth[at] = k; owner[at] = int(i); colour[at] = c;
                }
        }

        // the patches: each face's pixels, in pieces of at most 127 x 255
        struct Piece { int face, x, y, w, h; std::vector<uint8_t> rows; };
        std::vector<Piece> pieces;
        for (size_t i = 0; i < faces.size(); i++)
        {
            int bx0 = width, bx1 = -1, by0 = height, by1 = -1;
            for (int py = 0; py < height; py++)
                for (int px = 0; px < width; px++)
                    if (owner[size_t(py) * size_t(width) + size_t(px)] == int(i))
                    { bx0 = std::min(bx0, px); bx1 = std::max(bx1, px); by0 = std::min(by0, py); by1 = std::max(by1, py); }
            if (bx1 < 0) continue;
            for (int cy = by0; cy <= by1; cy += 255)
                for (int cx = bx0; cx <= bx1; cx += 127)
                {
                    const int ex = std::min(bx1, cx + 126), ey = std::min(by1, cy + 254);
                    // runs of rows that have the face's pixels, each a patch (a patch's row can't be empty)
                    Piece pc{ int(i), cx, 0, ex - cx + 1, 0, {} };
                    const auto finish = [&] {
                        if (pc.h == 0) return;
                        pc.rows.push_back(0); pc.rows.push_back(0);
                        pieces.push_back(pc);
                        pc.rows.clear(); pc.h = 0;
                    };
                    for (int py = cy; py <= ey; py++)
                    {
                        int a = -1, b = -1;
                        for (int px = cx; px <= ex; px++)
                            if (owner[size_t(py) * size_t(width) + size_t(px)] == int(i)) { if (a < 0) a = px; b = px; }
                        if (a < 0) { finish(); continue; }
                        if (pc.h == 0) pc.y = py;
                        pc.h++;
                        pc.rows.push_back(uint8_t(a - cx));
                        pc.rows.push_back(uint8_t(b - a + 1));
                        for (int px = a; px <= b; px++)
                        {
                            const size_t at = size_t(py) * size_t(width) + size_t(px);
                            pc.rows.push_back(owner[at] == int(i) ? colour[at] : 0);
                        }
                    }
                    finish();
                }
        }
        if (pieces.empty()) return out;

        // the points: every face's corners, the model's own way (x, height up negative, y)
        std::vector<std::array<int16_t, 3>> points;
        std::vector<int> firstPoint;
        for (const MadeFace& f : faces)
        {
            firstPoint.push_back(int(points.size()));
            for (const V3& c : f.corners)
                points.push_back({ int16_t(std::lround(c[0])), int16_t(std::lround(-c[2])), int16_t(std::lround(c[1])) });
        }

        // the header's places: patch (0, 0) at (screen x - half width, screen y + offset y)
        if (depthSouth < 0) depthSouth = south;
        IobModel probe;
        probe.field16 = int(std::lround(depthSouth * std::sqrt(2.0)));
        const int depthWord = IsoObject::Depth(probe);
        const int field12 = int(int16_t(depthWord >> 1)) - top;

        const size_t pointBytes = points.size() * 6, normalBytes = pieces.size() * 3, indexBytes = pieces.size() * 18;
        std::vector<uint8_t>& b = out.bytes;
        b.assign(0x22 + pointBytes + normalBytes + indexBytes, 0);
        Put16(b, 0, 1);
        Put32(b, 0x02, uint32_t(points.size()));
        Put32(b, 0x06, uint32_t(pieces.size()));
        Put32(b, 0x0A, 0);
        Put32(b, 0x0E, uint32_t(width));
        Put32(b, 0x12, uint32_t(field12));
        Put32(b, 0x16, uint32_t(probe.field16));
        Put32(b, 0x1A, uint32_t(pointBytes));
        Put32(b, 0x1E, uint32_t(pointBytes + normalBytes));
        size_t pos = 0x22;
        for (const auto& p : points) { Put16(b, pos, p[0]); Put16(b, pos + 2, p[1]); Put16(b, pos + 4, p[2]); pos += 6; }
        for (const Piece& pc : pieces)
        {
            // the game's normal: (-x, -up, -south) of the face's outward one
            const V3& n = frames[size_t(pc.face)].n;
            b[pos++] = uint8_t(int8_t(std::lround(-n[0] * 127)));
            b[pos++] = uint8_t(int8_t(std::lround(-n[2] * 127)));
            b[pos++] = uint8_t(int8_t(std::lround(-n[1] * 127)));
        }
        const size_t indexAt = pos;
        size_t dataAt = b.size() - 0x22;
        for (size_t k = 0; k < pieces.size(); k++)
        {
            const Piece& pc = pieces[k];
            const size_t o = indexAt + k * 18;
            b[o] = uint8_t(pc.w);
            b[o + 1] = uint8_t(pc.h);
            b[o + 2] = 0;               // no split: the three levels are the same
            b[o + 3] = 1;               // texel 0 see-through
            Put16(b, o + 4, pc.x);
            Put16(b, o + 6, pc.y);
            const int fp = firstPoint[size_t(pc.face)];
            for (int c = 0; c < 3; c++) Put16(b, o + 8 + size_t(c) * 2, fp + c);
            Put32(b, o + 14, uint32_t(dataAt));
            b.insert(b.end(), pc.rows.begin(), pc.rows.end());
            dataAt += pc.rows.size();
        }
        out.model = IobModel::Load(b);

        // Walk about: every face in a texture of its own, two texels a unit, packed in shelves
        constexpr double Texels = 2.0;
        constexpr int AtlasWidth = 1024;
        struct Place { int x = 0, y = 0, w = 0, h = 0; double s0 = 0, t0 = 0; };
        std::vector<Place> places(faces.size());
        int shelfX = 0, shelfY = 0, shelfH = 0;
        for (size_t i = 0; i < faces.size(); i++)
        {
            const Frame& fr = frames[i];
            if (!fr.ok || !faces[i].paint) continue;
            double s0 = 1e9, s1 = -1e9, t0 = 1e9, t1 = -1e9;
            for (const V3& c : faces[i].corners)
            {
                const V3 d = Sub(c, fr.o);
                s0 = std::min(s0, Dot(d, fr.s)); s1 = std::max(s1, Dot(d, fr.s));
                t0 = std::min(t0, Dot(d, fr.t)); t1 = std::max(t1, Dot(d, fr.t));
            }
            Place& pl = places[i];
            pl.w = std::min(AtlasWidth - 2, int(std::ceil((s1 - s0) * Texels)) + 2);
            pl.h = int(std::ceil((t1 - t0) * Texels)) + 2;
            pl.s0 = s0; pl.t0 = t0;
            if (shelfX + pl.w > AtlasWidth) { shelfX = 0; shelfY += shelfH; shelfH = 0; }
            pl.x = shelfX; pl.y = shelfY;
            shelfX += pl.w; shelfH = std::max(shelfH, pl.h);
        }
        IndexedImage& atlas = out.mesh.picture;
        atlas.width = AtlasWidth;
        atlas.height = std::max(1, shelfY + shelfH);
        atlas.pixels.assign(size_t(atlas.width) * size_t(atlas.height), 0);
        for (size_t i = 0; i < faces.size(); i++)
        {
            const Frame& fr = frames[i];
            if (!fr.ok || !faces[i].paint) continue;
            const Place& pl = places[i];
            // one texel round the face's box too, so sampling at its edge never reads a neighbour's
            for (int y = 0; y < pl.h; y++)
                for (int x = 0; x < pl.w; x++)
                {
                    const double s = pl.s0 + (std::clamp(x, 1, pl.w - 2) - 1 + 0.5) / Texels;
                    const double t = pl.t0 + (std::clamp(y, 1, pl.h - 2) - 1 + 0.5) / Texels;
                    atlas.pixels[size_t(pl.y + y) * size_t(atlas.width) + size_t(pl.x + x)] = faces[i].paint(s, t);
                }
            // a fan of triangles, wound so Walk about's slope light (the negated cross of the first two edges) is outward
            const auto corner = [&](const V3& c) {
                const V3 d = Sub(c, fr.o);
                IobMesh::Corner k;
                k.x = c[0]; k.y = c[1]; k.z = c[2];
                k.u = pl.x + 1 + (Dot(d, fr.s) - pl.s0) * Texels;
                k.v = pl.y + 1 + (Dot(d, fr.t) - pl.t0) * Texels;
                return k;
            };
            for (size_t k = 1; k + 1 < faces[i].corners.size(); k++)
            {
                IobMesh::Face f;
                f.patch = -1;
                f.c = { corner(faces[i].corners[0]), corner(faces[i].corners[k]), corner(faces[i].corners[k + 1]) };
                const V3 e1{ f.c[1].x - f.c[0].x, f.c[1].y - f.c[0].y, f.c[1].z - f.c[0].z };
                const V3 e2{ f.c[2].x - f.c[0].x, f.c[2].y - f.c[0].y, f.c[2].z - f.c[0].z };
                const V3 c = Cross(e1, e2);
                if (Dot(V3{ -c[0], -c[1], -c[2] }, fr.n) < 0) std::swap(f.c[1], f.c[2]);
                out.mesh.faces.push_back(f);
            }
        }
        out.mesh.ok = !out.mesh.faces.empty();
        out.mesh.scale = 1;
        return out;
    }
}
