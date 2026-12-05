// MODERN (round 547): see IobMesh.h.
#include "core/IobMesh.h"
#include <algorithm>
#include <map>
#include <cmath>
#include <cstdint>
#include <cstdio>

namespace wow
{
    namespace
    {
        // the iso projection's two factors (Landscape::ProjectY: 0xB4B10D5D and 0x2C3E63FB)
        const double ProjA = 1.0 + double(int32_t(0xB4B10D5Du)) / 4294967296.0;     // 0.7071
        const double ProjB = double(0x2C3E63FB) / 4294967296.0 * 4.0;                // 0.6913

        // least squares for four unknowns (the normal equations, a little ridge so a flat model still solves)
        struct Solver4
        {
            double n[4][4] = {}, b[4] = {};
            void Add(const double r[4], double v)
            {
                for (int i = 0; i < 4; i++) { b[i] += r[i] * v; for (int j = 0; j < 4; j++) n[i][j] += r[i] * r[j]; }
            }
            bool Solve(double out[4]) const
            {
                double a[4][5];
                for (int i = 0; i < 4; i++) { for (int j = 0; j < 4; j++) a[i][j] = n[i][j] + (i == j ? 1e-9 : 0); a[i][4] = b[i]; }
                for (int c = 0; c < 4; c++)
                {
                    int p = c;
                    for (int r = c + 1; r < 4; r++) if (std::abs(a[r][c]) > std::abs(a[p][c])) p = r;
                    if (std::abs(a[p][c]) < 1e-12) return false;
                    for (int k = 0; k < 5; k++) std::swap(a[c][k], a[p][k]);
                    for (int r = 0; r < 4; r++)
                    {
                        if (r == c) continue;
                        const double f = a[r][c] / a[c][c];
                        for (int k = c; k < 5; k++) a[r][k] -= f * a[c][k];
                    }
                }
                for (int i = 0; i < 4; i++) out[i] = a[i][4] / a[i][i];
                return true;
            }
        };

        struct Box { int x0 = 1 << 30, y0 = 1 << 30, x1 = -(1 << 30), y1 = -(1 << 30); bool Empty() const { return x1 < x0; } };

        // the patches' pixels as IobModel::Picture reads them: rows of [skip][run], run bit 7 a repeated byte, [0][0]
        // or the next patch's data the end
        template <class F> void EachPixel(const IobModel& m, F f)
        {
            std::vector<uint32_t> starts;
            for (const IobPatch& p : m.patches) starts.push_back(p.offset);
            std::sort(starts.begin(), starts.end());
            starts.erase(std::unique(starts.begin(), starts.end()), starts.end());
            starts.push_back(uint32_t(m.patchData.size()));
            for (size_t i = 0; i < m.patches.size(); i++)
            {
                const IobPatch& p = m.patches[i];
                if (p.offset >= m.patchData.size()) continue;
                size_t pos = p.offset;
                const size_t end = *std::upper_bound(starts.begin(), starts.end(), p.offset);
                for (int row = 0; pos + 1 < end; row++)
                {
                    const int skip = m.patchData[pos++], run = m.patchData[pos++];
                    if (skip == 0 && run == 0) break;
                    const int count = run & 0x7F;
                    if (run & 0x80)
                    {
                        if (pos >= end) break;
                        const uint8_t c = m.patchData[pos++];
                        for (int k = 0; k < count; k++) f(i, p.x + skip + k, p.y + row, c);
                    }
                    else
                        for (int k = 0; k < count && pos < end; k++) f(i, p.x + skip + k, p.y + row, m.patchData[pos++]);
                }
            }
        }

        void Cross(const double a[3], const double b[3], double o[3])
        {
            o[0] = a[1] * b[2] - a[2] * b[1]; o[1] = a[2] * b[0] - a[0] * b[2]; o[2] = a[0] * b[1] - a[1] * b[0];
        }
    }

    namespace
    {
        // the picture as IobModel::Picture lays it out (its origin the least x and y, no more than 0), each patch's
        // pixel box in the patches' own places, and the see-through pixels beside drawn ones filled from them (twice)
        bool MakePicture(const IobModel& m, IndexedImage& pic, std::vector<Box>& boxes, int& minX, int& minY)
        {
            boxes.assign(m.patches.size(), Box{});
            minX = minY = 0;
            int maxX = 0, maxY = 0;
            EachPixel(m, [&](size_t i, int x, int y, uint8_t) {
                Box& b = boxes[i];
                b.x0 = std::min(b.x0, x); b.x1 = std::max(b.x1, x); b.y0 = std::min(b.y0, y); b.y1 = std::max(b.y1, y);
                minX = std::min(minX, x); minY = std::min(minY, y); maxX = std::max(maxX, x + 1); maxY = std::max(maxY, y + 1);
            });
            pic.width = maxX - minX;
            pic.height = maxY - minY;
            if (pic.width <= 0 || pic.height <= 0) return false;
            pic.pixels.assign(size_t(pic.width) * size_t(pic.height), 0);
            EachPixel(m, [&](size_t, int x, int y, uint8_t c) { pic.pixels[size_t(y - minY) * size_t(pic.width) + size_t(x - minX)] = c; });
            for (int pass = 0; pass < 2; pass++)
            {
                std::vector<uint8_t> next = pic.pixels;
                for (int y = 0; y < pic.height; y++)
                    for (int x = 0; x < pic.width; x++)
                    {
                        if (pic.pixels[size_t(y) * size_t(pic.width) + size_t(x)]) continue;
                        static const int dx[4] = { 1, -1, 0, 0 }, dy[4] = { 0, 0, 1, -1 };
                        for (int n = 0; n < 4; n++)
                        {
                            const int xx = x + dx[n], yy = y + dy[n];
                            if (xx < 0 || yy < 0 || xx >= pic.width || yy >= pic.height) continue;
                            if (const uint8_t c = pic.pixels[size_t(yy) * size_t(pic.width) + size_t(xx)]) { next[size_t(y) * size_t(pic.width) + size_t(x)] = c; break; }
                        }
                    }
                pic.pixels.swap(next);
            }
            return true;
        }
    }

    IobMesh BuildIobMesh(const IobModel& m, int halfWidth, int offsetY)
    {
        IobMesh out;
        std::vector<Box> boxes;
        int minX = 0, minY = 0;
        if (!MakePicture(m, out.picture, boxes, minX, minY)) return out;

        // the patches that are triangles of known points
        std::vector<size_t> use;
        for (size_t i = 0; i < m.patches.size(); i++)
        {
            const auto& n = m.patches[i].normals;
            if (!boxes[i].Empty() && n[0] < m.points.size() && n[1] < m.points.size() && n[2] < m.points.size()) use.push_back(i);
        }
        if (use.size() < 3) return out;
        auto point = [&](size_t i, int k) { const auto& p = m.points[m.patches[i].normals[k]]; return std::array<double, 3>{ double(p[0]), double(p[1]), double(p[2]) }; };

        // the affine map, first from each triangle's middle to its box's, then each box edge from the corner that
        // reaches it, a few times over
        double M[2][4] = {};
        for (int r = 0; r < 2; r++)
        {
            Solver4 s;
            for (size_t i : use)
            {
                double row[4] = { 0, 0, 0, 1 };
                for (int k = 0; k < 3; k++) { const auto p = point(i, k); for (int j = 0; j < 3; j++) row[j] += p[size_t(j)] / 3.0; }
                const Box& b = boxes[i];
                s.Add(row, r == 0 ? (b.x0 + b.x1 + 1) * 0.5 : (b.y0 + b.y1 + 1) * 0.5);
            }
            if (!s.Solve(M[r])) return out;
        }
        auto project = [&](int r, const std::array<double, 3>& p) { return M[r][0] * p[0] + M[r][1] * p[1] + M[r][2] * p[2] + M[r][3]; };
        double sum = 0;
        int count = 0;
        for (int pass = 0; pass < 12; pass++)
        {
            sum = 0;
            count = 0;
            double next[2][4];
            for (int r = 0; r < 2; r++)
            {
                Solver4 s;
                for (size_t i : use)
                {
                    int lo = 0, hi = 0;
                    double vlo = 1e300, vhi = -1e300;
                    for (int k = 0; k < 3; k++)
                    {
                        const double v = project(r, point(i, k));
                        if (v < vlo) { vlo = v; lo = k; }
                        if (v > vhi) { vhi = v; hi = k; }
                    }
                    const Box& b = boxes[i];
                    const double want0 = r == 0 ? b.x0 : b.y0, want1 = (r == 0 ? b.x1 : b.y1) + 1;
                    sum += (vlo - want0) * (vlo - want0) + (vhi - want1) * (vhi - want1);
                    count += 2;
                    const auto pl = point(i, lo), ph = point(i, hi);
                    const double rl[4] = { pl[0], pl[1], pl[2], 1 }, rh[4] = { ph[0], ph[1], ph[2], 1 };
                    s.Add(rl, want0);
                    s.Add(rh, want1);
                }
                if (!s.Solve(next[r])) return out;
            }
            std::copy(&next[0][0], &next[0][0] + 8, &M[0][0]);
        }
        out.rms = count ? std::sqrt(sum / count) : 0;

        // the map's turning part as the game's view of a turned and scaled model: L = G (s R), G's rows (1, 0, 0)
        // and (0, a, -b); with g = |(0, a, -b)| the rows of L / (1, g) are s times two orthonormal rows (the nearest
        // such: (L' L'^T)^-1/2 L')
        const double a = ProjA, b = ProjB, g = std::sqrt(a * a + b * b);
        double l1[3] = { M[0][0], M[0][1], M[0][2] }, l2[3] = { M[1][0] / g, M[1][1] / g, M[1][2] / g };
        const double p11 = l1[0] * l1[0] + l1[1] * l1[1] + l1[2] * l1[2], p22 = l2[0] * l2[0] + l2[1] * l2[1] + l2[2] * l2[2];
        const double p12 = l1[0] * l2[0] + l1[1] * l2[1] + l1[2] * l2[2];
        const double det = p11 * p22 - p12 * p12;
        if (!(det > 1e-12)) return out;
        const double sd = std::sqrt(det), st = std::sqrt(p11 + p22 + 2 * sd);
        // S = sqrt(P) = (P + sd I) / st; its inverse
        const double s11 = (p11 + sd) / st, s22 = (p22 + sd) / st, s12 = p12 / st;
        const double sdet = s11 * s22 - s12 * s12;
        const double i11 = s22 / sdet, i22 = s11 / sdet, i12 = -s12 / sdet;
        double n1[3], n2[3];
        for (int j = 0; j < 3; j++) { n1[j] = i11 * l1[j] + i12 * l2[j]; n2[j] = i12 * l1[j] + i22 * l2[j]; }
        const double scale = (s11 + s22) * 0.5;
        double n3[3];
        Cross(n1, n2, n3);
        // the view's own axes: q1 across, q2 up the picture, q3 along the view
        const double q[3][3] = { { 1, 0, 0 }, { 0, a / g, -b / g }, { 0, b / g, a / g } };
        double best[3][3] = {};
        double upright = -1;
        for (int sign = -1; sign <= 1; sign += 2)
        {
            const double rows[3][3] = { { n1[0], n1[1], n1[2] }, { n2[0], n2[1], n2[2] }, { sign * n3[0], sign * n3[1], sign * n3[2] } };
            double A[3][3];
            for (int i = 0; i < 3; i++)
                for (int j = 0; j < 3; j++) A[i][j] = scale * (q[0][i] * rows[0][j] + q[1][i] * rows[1][j] + q[2][i] * rows[2][j]);
            // the model's y (its height) as near up or down as it can be
            const double len = std::sqrt(A[0][1] * A[0][1] + A[1][1] * A[1][1] + A[2][1] * A[2][1]);
            const double v = len > 0 ? std::abs(A[2][1]) / len : 0;
            if (v > upright) { upright = v; std::copy(&A[0][0], &A[0][0] + 9, &best[0][0]); }
        }
        // made to project exactly as the fit does (the depth as the turned model has it): A += G+ (L - G A)
        const double gp[3][2] = { { 1, 0 }, { 0, a / (g * g) }, { 0, -b / (g * g) } };
        double GA[2][3];
        for (int j = 0; j < 3; j++) { GA[0][j] = best[0][j]; GA[1][j] = a * best[1][j] - b * best[2][j]; }
        double A[3][3];
        for (int i = 0; i < 3; i++)
            for (int j = 0; j < 3; j++) A[i][j] = best[i][j] + gp[i][0] * (M[0][j] - GA[0][j]) + gp[i][1] * (M[1][j] - GA[1][j]);
        const double d[3] = { 0, b / g, a / g };       // along the view: the picture doesn't change
        // the offset: the fit's constant, and the patches' own place from the object's screen point (-halfWidth,
        // offsetY), along the view so the lowest point stands on the ground (height 0)
        const double cx = M[0][3] - halfWidth, cy = M[1][3] + offsetY;
        double t[3] = { gp[0][0] * cx, gp[1][1] * cy, gp[2][1] * cy };
        double lowest = 1e300;
        for (const auto& p : m.points)
            lowest = std::min(lowest, A[2][0] * p[0] + A[2][1] * p[1] + A[2][2] * p[2] + t[2]);
        const double k = -lowest / d[2];
        for (int j = 0; j < 3; j++) t[j] += k * d[j];
        for (size_t i : use)
        {
            IobMesh::Face f;
            f.patch = int(i);
            for (int c = 0; c < 3; c++)
            {
                const auto p = point(i, c);
                IobMesh::Corner& o = f.c[size_t(c)];
                o.x = A[0][0] * p[0] + A[0][1] * p[1] + A[0][2] * p[2] + t[0];
                o.y = A[1][0] * p[0] + A[1][1] * p[1] + A[1][2] * p[2] + t[1];
                o.z = A[2][0] * p[0] + A[2][1] * p[1] + A[2][2] * p[2] + t[2];
                o.u = project(0, p) - minX;
                o.v = project(1, p) - minY;
            }
            out.faces.push_back(f);
        }
        out.scale = scale;
        out.ok = std::isfinite(out.rms) && out.rms <= 6.0 && scale > 0;
        return out;
    }
}

namespace wow
{
    bool ExportIobObj(const IobModel& m, const IobMesh& mesh, const std::string& mtlName, const std::string& texture,
                      std::string& obj, std::string& mtl)
    {
        if (!mesh.ok || mesh.faces.empty() || mesh.picture.width <= 0 || mesh.picture.height <= 0) return false;
        // one OBJ point (and texture place) for each of the model's points a face uses, in the faces' order
        std::vector<int> index(m.points.size(), 0);
        std::string v, vt, f;
        int next = 1;
        char line[160];
        for (const IobMesh::Face& face : mesh.faces)
        {
            int at[3];
            for (int k = 0; k < 3; k++)
            {
                const size_t p = m.patches[size_t(face.patch)].normals[k];
                if (!index[p])
                {
                    const IobMesh::Corner& c = face.c[size_t(k)];
                    std::snprintf(line, sizeof line, "v %.4f %.4f %.4f\n", c.x, c.z, c.y);
                    v += line;
                    std::snprintf(line, sizeof line, "vt %.6f %.6f\n", c.u / mesh.picture.width, 1.0 - c.v / mesh.picture.height);
                    vt += line;
                    index[p] = next++;
                }
                at[k] = index[p];
            }
            std::snprintf(line, sizeof line, "f %d/%d %d/%d %d/%d\n", at[0], at[0], at[1], at[1], at[2], at[2]);
            f += line;
        }
        obj = "# WoWEngine: a building (IOB) as a mesh, world units from its ground point, y up (docs/MODELS.md)\n";
        obj += "mtllib " + mtlName + "\no building\n" + v + vt + "usemtl picture\n" + f;
        mtl = "newmtl picture\nmap_Kd " + texture + "\n";
        return true;
    }

    IobMesh IobMeshFromPieces(const IobModel& m, const std::vector<MeshPiece>& pieces, std::vector<std::string>& warnings)
    {
        IobMesh out;
        std::vector<Box> boxes;
        int minX = 0, minY = 0;
        if (!MakePicture(m, out.picture, boxes, minX, minY)) { warnings.push_back("the IOB has no picture"); return out; }
        int noUv = 0;
        for (const MeshPiece& piece : pieces)
            for (const MeshPiece::Triangle& t : piece.triangles)
            {
                IobMesh::Face face;
                face.patch = -1;
                bool good = true;
                for (int k = 0; k < 3; k++)
                {
                    if (t.point[k] < 0 || size_t(t.point[k]) >= piece.points.size()) { good = false; break; }
                    const auto& p = piece.points[size_t(t.point[k])];
                    IobMesh::Corner& c = face.c[size_t(k)];
                    c.x = p[0]; c.y = p[2]; c.z = p[1];
                    c.u = double(t.uv[k][0]) * out.picture.width;
                    c.v = (1.0 - double(t.uv[k][1])) * out.picture.height;
                }
                if (!good) continue;
                if (!t.hasUv) noUv++;
                out.faces.push_back(face);
            }
        if (noUv) warnings.push_back(std::to_string(noUv) + " triangles without texture places (drawn from the picture's corner)");
        if (out.faces.empty()) { warnings.push_back("no triangles"); return out; }
        out.ok = true;
        out.scale = 1;
        return out;
    }

    void CloseIobMesh(IobMesh& mesh, int how)
    {
        if (!mesh.ok || how <= 0 || mesh.faces.empty()) return;
        for (const IobMesh::Face& f : mesh.faces) if (f.patch < 0 || f.kind != 0) return;
        const std::vector<IobMesh::Face> own = mesh.faces;
        double y0 = 1e300, y1 = -1e300;
        for (const IobMesh::Face& f : own) for (const auto& c : f.c) { y0 = std::min(y0, c.y); y1 = std::max(y1, c.y); }
        const double middle = (y0 + y1) * 0.5;
        for (const IobMesh::Face& f : own)
        {
            IobMesh::Face m = f;
            m.kind = 1;
            for (auto& c : m.c) c.y = 2 * middle - c.y;
            std::swap(m.c[1], m.c[2]);      // (the winding kept outward)
            mesh.faces.push_back(m);
        }
        if (how < 2) return;
        // the open edges: used by one face of the picture's own (corners matched to a sixteenth of a unit)
        auto key = [](const IobMesh::Corner& c) {
            return std::array<long long, 3>{ std::llround(c.x * 16), std::llround(c.y * 16), std::llround(c.z * 16) };
        };
        std::map<std::pair<std::array<long long, 3>, std::array<long long, 3>>, int> uses;
        auto edgeKey = [&](const IobMesh::Corner& a, const IobMesh::Corner& b) {
            auto ka = key(a), kb = key(b);
            if (kb < ka) std::swap(ka, kb);
            return std::make_pair(ka, kb);
        };
        for (const IobMesh::Face& f : own) for (int k = 0; k < 3; k++) uses[edgeKey(f.c[size_t(k)], f.c[size_t((k + 1) % 3)])]++;
        for (const IobMesh::Face& f : own)
            for (int k = 0; k < 3; k++)
            {
                const IobMesh::Corner& a = f.c[size_t(k)];
                const IobMesh::Corner& b = f.c[size_t((k + 1) % 3)];
                const IobMesh::Corner& o = f.c[size_t((k + 2) % 3)];
                if (uses[edgeKey(a, b)] != 1) continue;
                if (a.z < 0.5 && b.z < 0.5) continue;                 // (on the ground already)
                const double ex = b.x - a.x, ey = b.y - a.y, len = std::hypot(ex, ey);
                if (len < 0.5) continue;                               // (upright: nothing to drop)
                // the edge's outside, across the map: away from the face's third corner
                double nx = ey / len, ny = -ex / len;
                if (nx * (o.x - a.x) + ny * (o.y - a.y) > 0) { nx = -nx; ny = -ny; }
                if (ny > 0.2) continue;                                // (toward the game's camera: it drew what's there)
                IobMesh::Corner a0 = a, b0 = b;
                a0.z = 0; b0.z = 0;
                IobMesh::Face w1, w2;
                w1.patch = w2.patch = f.patch;
                w1.kind = w2.kind = 2;
                w1.c = { a, b, b0 };
                w2.c = { a, b0, a0 };
                mesh.faces.push_back(w1);
                mesh.faces.push_back(w2);
            }
    }
}
