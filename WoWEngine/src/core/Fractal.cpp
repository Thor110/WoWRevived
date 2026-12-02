#include "core/Fractal.h"
#include "core/DetMath.h"

#include <iterator>
#include <cctype>
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>

namespace wow::fractal
{
    namespace
    {
        constexpr double Pi = 3.14159265358979323846;

        uint64_t SplitMix(uint64_t x)
        {
            x += 0x9E3779B97F4A7C15ull;
            x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ull;
            x = (x ^ (x >> 27)) * 0x94D049BB133111EBull;
            return x ^ (x >> 31);
        }

        // ---- exp and log from + - * / (so a field is the same everywhere) ----
        double Exp(double x)
        {
            if (std::isnan(x)) return x;
            if (x > 709) return HUGE_VAL;
            if (x < -745) return 0;
            const double ln2 = 0.69314718055994530942;
            const double k = std::floor(x / ln2 + 0.5);
            const double r = x - k * ln2;      // |r| <= ln2 / 2
            double term = 1, sum = 1;
            for (int n = 1; n < 30; n++) { term = term * r / n; sum += term; }
            return std::ldexp(sum, int(k));
        }
        double Log(double x)
        {
            if (!(x > 0)) return x == 0 ? -HUGE_VAL : NAN;
            if (std::isinf(x)) return x;
            int e = 0;
            double m = std::frexp(x, &e);      // x = m 2^e, m in [0.5, 1)
            if (m < 0.70710678118654752) { m *= 2; e--; }
            // log m = 2 atanh((m - 1) / (m + 1))
            const double s = (m - 1) / (m + 1), s2 = s * s;
            double term = s, sum = 0;
            for (int n = 1; n < 60; n += 2) { sum += term / n; term *= s2; }
            return 2 * sum + e * 0.69314718055994530942;
        }
        double Sin(double x) { return std::fabs(x) < 1e5 ? detmath::Sin(x) : 0; }
        double Cos(double x) { return std::fabs(x) < 1e5 ? detmath::Cos(x) : 1; }

        struct Cx { double re = 0, im = 0; };
        Cx Add(Cx a, Cx b) { return { a.re + b.re, a.im + b.im }; }
        Cx Sub(Cx a, Cx b) { return { a.re - b.re, a.im - b.im }; }
        Cx Mul(Cx a, Cx b) { return { a.re * b.re - a.im * b.im, a.re * b.im + a.im * b.re }; }
        Cx Div(Cx a, Cx b)
        {
            const double d = b.re * b.re + b.im * b.im;
            if (d == 0) return { NAN, NAN };
            return { (a.re * b.re + a.im * b.im) / d, (a.im * b.re - a.re * b.im) / d };
        }
        Cx CExp(Cx a) { const double m = Exp(a.re); return { m * Cos(a.im), m * Sin(a.im) }; }
        Cx CLog(Cx a) { return { Log(std::sqrt(a.re * a.re + a.im * a.im)), detmath::Atan2(a.im, a.re) }; }
        Cx CSin(Cx a) { const double e = Exp(a.im), f = 1 / e; return { Sin(a.re) * (e + f) / 2, Cos(a.re) * (e - f) / 2 }; }
        Cx CCos(Cx a) { const double e = Exp(a.im), f = 1 / e; return { Cos(a.re) * (e + f) / 2, -Sin(a.re) * (e - f) / 2 }; }
        Cx Pow(Cx a, Cx b)
        {
            if (b.im == 0 && b.re == std::floor(b.re) && std::fabs(b.re) <= 64)
            {
                int n = int(b.re);
                Cx r{ 1, 0 }, base = a;
                const bool neg = n < 0;
                n = std::abs(n);
                while (n) { if (n & 1) r = Mul(r, base); base = Mul(base, base); n >>= 1; }
                return neg ? Div({ 1, 0 }, r) : r;
            }
            if (a.re == 0 && a.im == 0) return b.re > 0 ? Cx{ 0, 0 } : Cx{ NAN, NAN };
            return CExp(Mul(b, CLog(a)));
        }

        // a formula's tokens evaluated, z c x y w given (prefix: read from the right with a stack)
        bool Eval(const std::vector<std::string>& tokens, Cx z, Cx c, double x, double y, double, Cx& out)
        {
            Cx st[16];
            int n = 0;
            for (size_t k = tokens.size(); k-- > 0;)
            {
                const std::string& t = tokens[k];
                if (t == "+" || t == "-" || t == "*" || t == "/" || t == "^")
                {
                    if (n < 2) return false;
                    const Cx a = st[n - 1], b = st[n - 2];
                    n -= 2;
                    st[n++] = t == "+" ? Add(a, b) : t == "-" ? Sub(a, b) : t == "*" ? Mul(a, b) : t == "/" ? Div(a, b) : Pow(a, b);
                }
                else if (t == "abs" || t == "conj" || t == "cos" || t == "exp" || t == "log" || t == "sin")
                {
                    if (n < 1) return false;
                    Cx& a = st[n - 1];
                    if (t == "abs") a = { std::fabs(a.re), std::fabs(a.im) };
                    else if (t == "conj") a.im = -a.im;
                    else if (t == "cos") a = CCos(a);
                    else if (t == "exp") a = CExp(a);
                    else if (t == "log") a = CLog(a);
                    else a = CSin(a);
                }
                else
                {
                    if (n >= 16) return false;
                    if (t == "z") st[n++] = z;
                    else if (t == "c") st[n++] = c;
                    else if (t == "i") st[n++] = { 0, 1 };
                    else if (t == "x") st[n++] = { x, 0 };
                    else if (t == "y") st[n++] = { y, 0 };
                    else st[n++] = { std::strtod(t.c_str(), nullptr), 0 };
                }
            }
            if (n != 1) return false;
            out = st[0];
            return true;
        }

        std::vector<std::string> Tokens(const std::string& s)
        {
            std::vector<std::string> out;
            std::istringstream in(s);
            for (std::string t; in >> t;) out.push_back(t);
            return out;
        }

        double Angle(const std::string& s)
        {
            if (s.rfind("360/", 0) == 0) { const double n = std::strtod(s.c_str() + 4, nullptr); return n > 0 ? 360.0 / n : 90; }
            return std::strtod(s.c_str(), nullptr);
        }

        // a box fitted round points, the field drawn into keeping its shape (a margin of 2)
        struct Fit
        {
            double minX = 1e300, minY = 1e300, maxX = -1e300, maxY = -1e300, s = 1, ox = 0, oy = 0;
            void Add(double x, double y)
            {
                if (!std::isfinite(x) || !std::isfinite(y)) return;
                minX = std::min(minX, x); maxX = std::max(maxX, x); minY = std::min(minY, y); maxY = std::max(maxY, y);
            }
            void Into(int w, int h)
            {
                if (minX > maxX) { minX = maxX = minY = maxY = 0; }
                const double bw = std::max(1e-12, maxX - minX), bh = std::max(1e-12, maxY - minY);
                s = std::min((w - 4) / bw, (h - 4) / bh);
                ox = (w - bw * s) / 2 - minX * s;
                oy = (h - bh * s) / 2 + maxY * s;   // y up
            }
            int X(double x) const { return int(std::floor(x * s + ox)); }
            int Y(double y) const { return int(std::floor(oy - y * s)); }
        };

        void Plot(Field& f, int x, int y, uint8_t v = 255)
        {
            if (x < 0 || y < 0 || x >= f.width || y >= f.height) return;
            uint8_t& p = f.v[size_t(y) * size_t(f.width) + size_t(x)];
            p = std::max(p, v);
        }
        void Line(Field& f, int x0, int y0, int x1, int y1)
        {
            const int dx = std::abs(x1 - x0), dy = -std::abs(y1 - y0), sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1;
            int err = dx + dy, guard = 0;
            while (guard++ < 100000)
            {
                Plot(f, x0, y0);
                if (x0 == x1 && y0 == y1) break;
                const int e2 = 2 * err;
                if (e2 >= dy) { err += dy; x0 += sx; }
                if (e2 <= dx) { err += dx; y0 += sy; }
            }
        }

        // the next symbol on the path after `i` (skipping ignored ones and whole branches); 0 at a branch's end
        char RightOf(const std::string& w, size_t i, const std::string& ignore)
        {
            for (size_t k = i + 1; k < w.size(); k++)
            {
                const char c = w[k];
                if (c == '[')
                {
                    int depth = 1;
                    while (++k < w.size() && depth) { if (w[k] == '[') depth++; else if (w[k] == ']') depth--; }
                    k--;
                    continue;
                }
                if (c == ']') return 0;
                if (ignore.find(c) != std::string::npos || !std::isalpha(static_cast<unsigned char>(c))) continue;
                return c;
            }
            return 0;
        }
        // the symbol before `i` on its path (whole branches passed over; a branch's start leads back to its parent)
        char LeftOf(const std::string& w, size_t i, const std::string& ignore)
        {
            for (size_t k = i; k-- > 0;)
            {
                const char c = w[k];
                if (c == ']')
                {
                    int depth = 1;
                    while (k-- > 0 && depth) { if (w[k] == ']') depth++; else if (w[k] == '[') depth--; }
                    k++;
                    continue;
                }
                if (c == '[') continue;
                if (ignore.find(c) != std::string::npos || !std::isalpha(static_cast<unsigned char>(c))) continue;
                return c;
            }
            return 0;
        }

    }

    std::optional<Ruleset> Parse(std::string_view text, std::string* error)
    {
        auto fail = [&](const std::string& why) -> std::optional<Ruleset> { if (error) *error = why; return std::nullopt; };
        std::vector<std::string> lines;
        {
            std::string line;
            for (char c : text)
            {
                if (c == '\r') continue;
                if (c == '\n') { lines.push_back(line); line.clear(); }
                else line += c;
            }
            if (!line.empty()) lines.push_back(line);
        }
        if (lines.empty() || lines[0].rfind("sieve-fractal-v", 0) != 0) return fail("not a sieve-fractal ruleset");
        Ruleset r;
        r.version = std::atoi(lines[0].c_str() + 15);
        if (r.version < 1 || r.version > 6) return fail("version " + lines[0].substr(15) + " not known");
        int fline = 0;      // a v6 flow's x, y, z or an attractor's x, y in turn
        for (size_t i = 1; i < lines.size(); i++)
        {
            const std::string& l = lines[i];
            if (l.empty()) continue;
            const size_t sp = l.find(' ');
            const std::string key = l.substr(0, sp), rest = sp == std::string::npos ? std::string() : l.substr(sp + 1);
            const std::vector<std::string> t = Tokens(rest);
            if (key == "substitution") r.family = Family::Substitution;
            else if (key == "lsystem")
            {
                r.family = Family::LSystem;
                if (t.empty()) return fail("lsystem with no angle");
                r.angle = Angle(t[0]);
                if (t.size() >= 3 && t[1] == "scale") r.scale = std::strtod(t[2].c_str(), nullptr);
            }
            else if (key == "scale" && !t.empty()) r.scale = std::strtod(t[0].c_str(), nullptr);
            else if (key == "seed" && !t.empty()) r.seed = std::strtoull(t[0].c_str(), nullptr, 10);
            else if (key == "ignore") r.ignore = rest;
            else if (key == "define" && t.size() >= 3 && !t[0].empty())
            {
                const double v = std::strtod(t[2].c_str(), nullptr);
                if (t[1] == "turn") r.turns[t[0][0]] = v;
                else r.scales[t[0][0]] = v;
            }
            else if (key == "axiom") r.axiom = rest;
            else if (key == "rule")
            {
                if (t.size() < 2) return fail("rule without a word: " + l);
                Rule rule;
                std::string pred = t[0];
                if (const size_t lt = pred.find('<'); lt != std::string::npos) { rule.left = pred[0]; pred = pred.substr(lt + 1); }
                if (const size_t gt = pred.find('>'); gt != std::string::npos) { rule.right = pred[gt + 1]; pred = pred.substr(0, gt); }
                if (pred.size() != 1) return fail("rule's symbol: " + l);
                rule.symbol = pred[0];
                rule.word = t[1];
                r.rules.push_back(rule);
            }
            else if (key == "ifs") r.family = Family::Ifs;
            else if (key == "map")
            {
                if (t.size() != 6) return fail("map wants six numbers: " + l);
                std::array<double, 6> m{};
                for (int k = 0; k < 6; k++) m[size_t(k)] = std::strtod(t[size_t(k)].c_str(), nullptr);
                r.maps.push_back(m);
            }
            else if (key == "escape" || key == "converge") { r.family = key == "escape" ? Family::Escape : Family::Converge; r.formula = t; }
            else if (key == "julia" && t.size() >= 2) { r.julia = true; r.juliaRe = std::strtod(t[0].c_str(), nullptr); r.juliaIm = std::strtod(t[1].c_str(), nullptr); }
            else if (key == "view" && t.size() >= 3) { r.viewX = std::strtod(t[0].c_str(), nullptr); r.viewY = std::strtod(t[1].c_str(), nullptr); r.viewSpan = std::strtod(t[2].c_str(), nullptr); }
            else if (key == "elementary" && !t.empty()) { r.family = Family::Elementary; r.elementary = std::clamp(std::atoi(t[0].c_str()), 0, 255); }
            else if (key == "life" && !t.empty())
            {
                r.family = Family::Life;
                const std::string& bs = t[0];
                const size_t slash = bs.find('/');
                if (bs.empty() || bs[0] != 'B' || slash == std::string::npos) return fail("life's rule: " + l);
                for (size_t k = 1; k < slash; k++) r.birth |= uint16_t(1u << (bs[k] - '0'));
                for (size_t k = slash + 2; k < bs.size(); k++) r.survive |= uint16_t(1u << (bs[k] - '0'));
            }
            else if (key == "start" && !t.empty())
            {
                std::string row;
                for (char c : t[0]) { if (c == '/') { r.start.push_back(row); row.clear(); } else row += c; }
                r.start.push_back(row);
            }
            else if (key == "attractor") r.family = Family::Attractor;
            else if (key == "flow") { r.family = Family::Flow; if (!t.empty()) r.step = std::strtod(t[0].c_str(), nullptr); }
            else if (key == "aggregate") { r.family = Family::Aggregate; if (!t.empty()) r.seed = std::strtoull(t[0].c_str(), nullptr, 10); }
            else if (key == "x") { r.fx = t; fline++; }
            else if (key == "y") { r.fy = t; fline++; }
            else if (key == "z") { r.fz = t; fline++; }
            else if (key == "from")
            {
                r.hasFrom = true;
                for (size_t k = 0; k < t.size() && k < 3; k++) r.from[k] = std::strtod(t[k].c_str(), nullptr);
            }
            else return fail("line not known: " + l);
        }
        if ((r.family == Family::LSystem || r.family == Family::Substitution) && r.axiom.empty()) return fail("no axiom");
        if (r.family == Family::Ifs && r.maps.empty()) return fail("an ifs with no maps");
        if (r.family == Family::Flow && !r.hasFrom) { r.from[0] = r.from[1] = r.from[2] = 1; }
        (void)fline;
        return r;
    }

    std::string Grow(const Ruleset& r, int steps, size_t limit)
    {
        std::string w = r.axiom;
        std::map<char, std::vector<const Rule*>> bySymbol;
        bool contexts = false;
        for (const Rule& rule : r.rules) { bySymbol[rule.symbol].push_back(&rule); contexts = contexts || rule.left || rule.right; }
        for (int step = 0; step < steps; step++)
        {
            std::string next;
            next.reserve(w.size() * 2);
            for (size_t i = 0; i < w.size(); i++)
            {
                const char c = w[i];
                auto it = bySymbol.find(c);
                if (it == bySymbol.end()) { next += c; continue; }
                const std::vector<const Rule*>& all = it->second;
                const Rule* pick = nullptr;
                if (all.size() == 1 && !contexts) pick = all[0];
                else
                {
                    std::vector<const Rule*> with, without;
                    char left = 0, right = 0;
                    bool leftDone = false, rightDone = false;
                    for (const Rule* rule : all)
                    {
                        if (!rule->left && !rule->right) { without.push_back(rule); continue; }
                        if (rule->left && !leftDone) { left = LeftOf(w, i, r.ignore); leftDone = true; }
                        if (rule->right && !rightDone) { right = RightOf(w, i, r.ignore); rightDone = true; }
                        if ((!rule->left || rule->left == left) && (!rule->right || rule->right == right)) with.push_back(rule);
                    }
                    const std::vector<const Rule*>& from = with.empty() ? without : with;
                    if (!from.empty())
                        pick = from.size() == 1 ? from[0] : from[size_t(SplitMix(r.seed ^ (uint64_t(step) << 40) ^ uint64_t(i)) % from.size())];
                }
                if (pick) next += pick->word;
                else next += c;
                if (next.size() > limit) return w;      // the step that would pass the limit isn't taken
            }
            w = std::move(next);
        }
        return w;
    }

    std::vector<std::array<double, 4>> Lines(const Ruleset& r, const std::string& word)
    {
        // a turtle in three dimensions: its place, heading (H), left (L) and up (U)
        struct Turtle { double p[3], h[3], l[3], u[3], step; bool swapped; };
        Turtle t{ { 0, 0, 0 }, { 0, 1, 0 }, { -1, 0, 0 }, { 0, 0, 1 }, 1, false };
        std::vector<Turtle> stack;
        std::vector<std::array<double, 6>> lines3;
        bool threeD = false;
        const double a = r.angle * Pi / 180;
        auto rot = [](double* x, double* y, double ang) {
            // turn the pair of axes x, y by ang in their plane
            const double c = Cos(ang), s = Sin(ang);
            for (int k = 0; k < 3; k++) { const double nx = x[k] * c + y[k] * s, ny = -x[k] * s + y[k] * c; x[k] = nx; y[k] = ny; }
        };
        for (char c : word)
        {
            switch (c)
            {
            case 'F': case 'G': case 'f':
            {
                double np[3];
                for (int k = 0; k < 3; k++) np[k] = t.p[k] + t.h[k] * t.step;
                if (c != 'f') lines3.push_back({ t.p[0], t.p[1], t.p[2], np[0], np[1], np[2] });
                std::copy(np, np + 3, t.p);
                break;
            }
            case '+': rot(t.h, t.l, t.swapped ? -a : a); break;        // left about up
            case '-': rot(t.h, t.l, t.swapped ? a : -a); break;
            case '&': rot(t.h, t.u, -a); threeD = true; break;           // pitch down about left
            case '^': rot(t.h, t.u, a); threeD = true; break;
            case '\\': rot(t.l, t.u, a); threeD = true; break;           // roll about the heading
            case '/': rot(t.l, t.u, -a); threeD = true; break;
            case '|': rot(t.h, t.l, Pi); break;
            case '!': t.swapped = !t.swapped; break;
            case '"': if (r.scale > 0) t.step = std::clamp(t.step * r.scale, 1e-60, 1e60); break;
            case '\'': if (r.scale > 0) t.step = std::clamp(t.step / r.scale, 1e-60, 1e60); break;
            case '[': stack.push_back(t); break;
            case ']': if (!stack.empty()) { t = stack.back(); stack.pop_back(); } break;
            default:
                if (c >= '0' && c <= '9')
                {
                    if (auto it = r.turns.find(c); it != r.turns.end()) rot(t.h, t.l, it->second * Pi / 180);
                    else if (auto s = r.scales.find(c); s != r.scales.end()) t.step = std::clamp(t.step * s->second, 1e-60, 1e60);
                }
                break;
            }
        }
        std::vector<std::array<double, 4>> out;
        out.reserve(lines3.size());
        if (!threeD)
        {
            for (const auto& l : lines3) out.push_back({ l[0], l[1], l[3], l[4] });
            return out;
        }
        // seen from a fixed side: 30 degrees about the first heading (y), then 20 about the first up (z)
        const double c1 = Cos(30 * Pi / 180), s1 = Sin(30 * Pi / 180), c2 = Cos(20 * Pi / 180), s2 = Sin(20 * Pi / 180);
        auto view = [&](double x, double y, double z, double& ox, double& oy) {
            const double x1 = x * c1 + z * s1, z1 = -x * s1 + z * c1;
            const double x2 = x1 * c2 - y * s2, y2 = x1 * s2 + y * c2;
            (void)z1;
            ox = x2; oy = y2;
        };
        for (const auto& l : lines3)
        {
            std::array<double, 4> o{};
            view(l[0], l[1], l[2], o[0], o[1]);
            view(l[3], l[4], l[5], o[2], o[3]);
            out.push_back(o);
        }
        return out;
    }

    int AutoDepth(const Ruleset& r, size_t budget)
    {
        switch (r.family)
        {
        case Family::LSystem:
        case Family::Substitution:
        {
            std::string w = r.axiom;
            int d = 0;
            for (; d < 16; d++)
            {
                Ruleset once = r;
                once.axiom = w;
                std::string next = Grow(once, 1, budget);
                if (next.size() > budget || next == w) break;
                w = std::move(next);
            }
            return d;
        }
        case Family::Ifs:
        {
            size_t count = 1, total = 1;
            int d = 0;
            while (d < 30) { count *= std::max<size_t>(1, r.maps.size()); if (total + count > budget) break; total += count; d++; }
            return d;
        }
        case Family::Escape: case Family::Converge: return 6;
        case Family::Elementary: return 128;
        case Family::Life: return 64;
        case Family::Attractor: case Family::Flow: return 6;
        case Family::Aggregate: return 9;
        }
        return 4;
    }

    Field Draw(const Ruleset& r, int width, int height, int depth, size_t budget)
    {
        Field f;
        f.width = std::max(4, width);
        f.height = std::max(4, height);
        f.v.assign(size_t(f.width) * size_t(f.height), 0);
        const bool chosen = depth < 0;
        if (depth < 0) depth = AutoDepth(r, budget);
        switch (r.family)
        {
        case Family::LSystem:
        {
            // at -1, as deep as keeps its lines apart: no more drawn steps than a sixth of the field's cells
            if (chosen)
            {
                const size_t most = std::min(budget, size_t(f.width) * size_t(f.height) / 6);
                std::string w = r.axiom;
                int d = 0;
                for (; d < depth; d++)
                {
                    Ruleset once = r;
                    once.axiom = w;
                    std::string next = Grow(once, 1, budget);
                    const size_t draws = size_t(std::count(next.begin(), next.end(), 'F') + std::count(next.begin(), next.end(), 'G'));
                    if (draws > most && d > 0) break;
                    w = std::move(next);
                }
                depth = d;
            }
            const std::string w = Grow(r, depth, budget);
            const auto lines = Lines(r, w);
            Fit fit;
            for (const auto& l : lines) { fit.Add(l[0], l[1]); fit.Add(l[2], l[3]); }
            fit.Into(f.width, f.height);
            for (const auto& l : lines)
                if (std::isfinite(l[0]) && std::isfinite(l[1]) && std::isfinite(l[2]) && std::isfinite(l[3]))
                    Line(f, fit.X(l[0]), fit.Y(l[1]), fit.X(l[2]), fit.Y(l[3]));
            break;
        }
        case Family::Substitution:
        {
            // each step's word a band, one under another; a symbol other than 0 drawn
            std::vector<std::string> steps{ r.axiom };
            for (int d = 0; d < depth; d++) { Ruleset once = r; once.axiom = steps.back(); steps.push_back(Grow(once, 1, budget)); }
            const int bands = int(steps.size());
            for (int y = 0; y < f.height; y++)
            {
                const std::string& w = steps[size_t(std::min(bands - 1, y * bands / f.height))];
                for (int x = 0; x < f.width; x++)
                {
                    const char c = w[size_t(std::min(w.size() - 1, size_t(x) * w.size() / size_t(f.width)))];
                    if (c != '0') Plot(f, x, y);
                }
            }
            break;
        }
        case Family::Ifs:
        {
            // the first map's fixed point, and its images under every sequence of up to `depth` maps
            const auto& m0 = r.maps[0];
            double px = 0, py = 0;
            const double det = (1 - m0[0]) * (1 - m0[3]) - m0[1] * m0[2];
            if (std::fabs(det) > 1e-12) { px = (m0[4] * (1 - m0[3]) + m0[1] * m0[5]) / det; py = ((1 - m0[0]) * m0[5] + m0[2] * m0[4]) / det; }
            std::vector<std::array<double, 2>> level{ { px, py } }, all{ { px, py } };
            for (int d = 0; d < depth; d++)
            {
                std::vector<std::array<double, 2>> next;
                next.reserve(level.size() * r.maps.size());
                for (const auto& p : level)
                    for (const auto& m : r.maps) next.push_back({ m[0] * p[0] + m[1] * p[1] + m[4], m[2] * p[0] + m[3] * p[1] + m[5] });
                all.insert(all.end(), next.begin(), next.end());
                level = std::move(next);
                if (all.size() > budget) break;
            }
            Fit fit;
            for (const auto& p : all) fit.Add(p[0], p[1]);
            fit.Into(f.width, f.height);
            for (const auto& p : all) Plot(f, fit.X(p[0]), fit.Y(p[1]));
            break;
        }
        case Family::Escape:
        case Family::Converge:
        {
            const int most = 4 << std::clamp(depth, 0, 10);
            const double span = r.viewSpan / std::min(f.width, f.height);
            for (int y = 0; y < f.height; y++)
                for (int x = 0; x < f.width; x++)
                {
                    const Cx p{ r.viewX + (x - f.width / 2.0) * span, r.viewY - (y - f.height / 2.0) * span };
                    Cx z = r.julia ? p : Cx{ 0, 0 }, c = r.julia ? Cx{ r.juliaRe, r.juliaIm } : p;
                    int k = 0;
                    bool gone = false;
                    for (; k < most; k++)
                    {
                        Cx nz;
                        if (!Eval(r.formula, z, c, 0, 0, 0, nz) || !std::isfinite(nz.re) || !std::isfinite(nz.im)) { gone = true; break; }
                        if (r.family == Family::Escape) { if (nz.re * nz.re + nz.im * nz.im > 1e6) { gone = true; break; } }
                        else if (std::hypot(nz.re - z.re, nz.im - z.im) < 1e-9) { gone = true; z = nz; break; }
                        z = nz;
                    }
                    // the set itself high, the outside by how long it stayed
                    const uint8_t v = r.family == Family::Escape ? (gone ? uint8_t(std::min(200, 8 + k * 192 / most)) : 255)
                                                                 : (gone ? uint8_t(255 - std::min(250, k * 250 / most)) : 0);
                    f.v[size_t(y) * size_t(f.width) + size_t(x)] = v;
                }
            break;
        }
        case Family::Elementary:
        {
            const int gens = std::min(depth, 1024), wide = 2 * gens + 65;
            std::vector<uint8_t> row(size_t(wide), 0);
            const std::string start = r.start.empty() ? "1" : r.start[0];
            for (size_t k = 0; k < start.size(); k++) row[size_t(gens) + k] = start[k] == '1';
            uint8_t outside = 0;
            Fit fit;
            fit.Add(0, 0); fit.Add(wide, -gens);
            fit.Into(f.width, f.height);
            for (int g = 0; g <= gens; g++)
            {
                for (int x = 0; x < wide; x++)
                    if (row[size_t(x)])
                        for (int yy = fit.Y(-g); yy < std::max(fit.Y(-g) + 1, fit.Y(-g - 1)); yy++)
                            for (int xx = fit.X(x); xx < std::max(fit.X(x) + 1, fit.X(x + 1)); xx++) Plot(f, xx, yy);
                std::vector<uint8_t> next(static_cast<size_t>(wide), 0);
                for (int x = 0; x < wide; x++)
                {
                    const int l = x > 0 ? row[size_t(x - 1)] : outside, c = row[size_t(x)], rr = x + 1 < wide ? row[size_t(x + 1)] : outside;
                    next[size_t(x)] = uint8_t((r.elementary >> (l * 4 + c * 2 + rr)) & 1);
                }
                outside = uint8_t((r.elementary >> (outside * 7)) & 1);
                row = std::move(next);
            }
            break;
        }
        case Family::Life:
        {
            const int gens = std::min(depth, 1024);
            int rows = int(r.start.size()), cols = 0;
            for (const auto& s : r.start) cols = std::max(cols, int(s.size()));
            const int W = cols + 2 * gens + 2, H = rows + 2 * gens + 2;
            std::vector<uint8_t> cell(size_t(W) * size_t(H), 0), next(cell.size());
            for (int y = 0; y < rows; y++)
                for (int x = 0; x < int(r.start[size_t(y)].size()); x++)
                    cell[size_t(y + gens + 1) * size_t(W) + size_t(x + gens + 1)] = r.start[size_t(y)][size_t(x)] == '1';
            std::vector<uint8_t> lastLive = cell;     // (a rule that dies out: drawn at its last live generation)
            for (int g = 0; g < gens; g++)
            {
                for (int y = 0; y < H; y++)
                    for (int x = 0; x < W; x++)
                    {
                        int n = 0;
                        for (int dy = -1; dy <= 1; dy++)
                            for (int dx = -1; dx <= 1; dx++)
                                if ((dx || dy) && x + dx >= 0 && y + dy >= 0 && x + dx < W && y + dy < H) n += cell[size_t(y + dy) * size_t(W) + size_t(x + dx)];
                        const bool alive = cell[size_t(y) * size_t(W) + size_t(x)];
                        next[size_t(y) * size_t(W) + size_t(x)] = uint8_t(alive ? (r.survive >> n) & 1 : (r.birth >> n) & 1);
                    }
                cell.swap(next);
                if (std::find(cell.begin(), cell.end(), uint8_t(1)) != cell.end()) lastLive = cell;
            }
            cell = lastLive;
            Fit fit;
            for (int y = 0; y < H; y++)
                for (int x = 0; x < W; x++)
                    if (cell[size_t(y) * size_t(W) + size_t(x)]) { fit.Add(x - 1, -y + 1); fit.Add(x + 2, -y - 2); }
            fit.Into(f.width, f.height);
            for (int y = 0; y < H; y++)
                for (int x = 0; x < W; x++)
                    if (cell[size_t(y) * size_t(W) + size_t(x)])
                        for (int yy = fit.Y(-y); yy < std::max(fit.Y(-y) + 1, fit.Y(-y - 1)); yy++)
                            for (int xx = fit.X(x); xx < std::max(fit.X(x) + 1, fit.X(x + 1)); xx++) Plot(f, xx, yy);
            break;
        }
        case Family::Attractor:
        case Family::Flow:
        {
            std::vector<std::array<double, 2>> pts;
            const size_t count = size_t(1024) << std::clamp(depth, 0, 8);
            double x = r.from[0], y = r.from[1], z = r.from[2];
            auto d = [&](const std::vector<std::string>& fm, double a, double b, double c) {
                Cx o;
                if (fm.empty() || !Eval(fm, { c, 0 }, {}, a, b, c, o)) return double(NAN);
                return o.re;
            };
            for (size_t k = 0; k < count + 64; k++)
            {
                if (r.family == Family::Attractor)
                {
                    const double nx = d(r.fx, x, y, 0), ny = d(r.fy, x, y, 0);
                    x = nx; y = ny;
                }
                else
                {
                    // the classical Runge-Kutta step
                    const double h = r.step;
                    const double k1x = d(r.fx, x, y, z), k1y = d(r.fy, x, y, z), k1z = d(r.fz, x, y, z);
                    const double k2x = d(r.fx, x + h / 2 * k1x, y + h / 2 * k1y, z + h / 2 * k1z), k2y = d(r.fy, x + h / 2 * k1x, y + h / 2 * k1y, z + h / 2 * k1z), k2z = d(r.fz, x + h / 2 * k1x, y + h / 2 * k1y, z + h / 2 * k1z);
                    const double k3x = d(r.fx, x + h / 2 * k2x, y + h / 2 * k2y, z + h / 2 * k2z), k3y = d(r.fy, x + h / 2 * k2x, y + h / 2 * k2y, z + h / 2 * k2z), k3z = d(r.fz, x + h / 2 * k2x, y + h / 2 * k2y, z + h / 2 * k2z);
                    const double k4x = d(r.fx, x + h * k3x, y + h * k3y, z + h * k3z), k4y = d(r.fy, x + h * k3x, y + h * k3y, z + h * k3z), k4z = d(r.fz, x + h * k3x, y + h * k3y, z + h * k3z);
                    x += h / 6 * (k1x + 2 * k2x + 2 * k3x + k4x);
                    y += h / 6 * (k1y + 2 * k2y + 2 * k3y + k4y);
                    z += h / 6 * (k1z + 2 * k2z + 2 * k3z + k4z);
                }
                if (!std::isfinite(x) || !std::isfinite(y) || !std::isfinite(z)) break;
                if (r.family == Family::Attractor ? k >= 64 : true)
                {
                    if (r.family == Family::Flow)
                    {
                        // seen from the same side as a 3D L-system
                        const double c1 = Cos(30 * Pi / 180), s1 = Sin(30 * Pi / 180), c2 = Cos(20 * Pi / 180), s2 = Sin(20 * Pi / 180);
                        const double x1 = x * c1 + z * s1;
                        pts.push_back({ x1 * c2 - y * s2, x1 * s2 + y * c2 });
                    }
                    else pts.push_back({ x, y });
                }
            }
            Fit fit;
            for (const auto& p : pts) fit.Add(p[0], p[1]);
            fit.Into(f.width, f.height);
            if (r.family == Family::Flow)
                for (size_t k = 1; k < pts.size(); k++) Line(f, fit.X(pts[k - 1][0]), fit.Y(pts[k - 1][1]), fit.X(pts[k][0]), fit.Y(pts[k][1]));
            else
                for (const auto& p : pts) Plot(f, fit.X(p[0]), fit.Y(p[1]));
            break;
        }
        case Family::Aggregate:
        {
            // diffusion-limited aggregation from one cell, particles let go on a circle round the cluster
            const int particles = 16 << std::clamp(depth, 0, 11);
            const int R = int(std::sqrt(double(particles)) * 2.2) + 12, S = 2 * R + 1;
            std::vector<uint8_t> grid(size_t(S) * size_t(S), 0);
            auto at = [&](int x, int y) -> uint8_t& { return grid[size_t(y + R) * size_t(S) + size_t(x + R)]; };
            at(0, 0) = 1;
            uint64_t state = r.seed ? r.seed : 1;
            auto next = [&]() { state = SplitMix(state); return state; };
            double reach = 1;
            for (int p = 0; p < particles; p++)
            {
                const double rr = std::min(double(R - 2), reach + 5);
                const double ang = double(next() % 4096) * 2 * Pi / 4096;
                int x = int(std::lround(rr * Cos(ang))), y = int(std::lround(rr * Sin(ang)));
                for (int guard = 0; guard < 200000; guard++)
                {
                    bool touch = false;
                    for (int dy = -1; dy <= 1 && !touch; dy++)
                        for (int dx = -1; dx <= 1 && !touch; dx++)
                            if ((dx == 0) != (dy == 0) && std::abs(x + dx) < R && std::abs(y + dy) < R && at(x + dx, y + dy)) touch = true;
                    if (touch) { at(x, y) = uint8_t(1 + std::min(254, p * 254 / particles)); reach = std::max(reach, std::sqrt(double(x * x + y * y))); break; }
                    switch (next() & 3) { case 0: x++; break; case 1: x--; break; case 2: y++; break; default: y--; break; }
                    if (x * x + y * y > (reach + 20) * (reach + 20) || std::abs(x) >= R - 1 || std::abs(y) >= R - 1)
                    {
                        const double a2 = double(next() % 4096) * 2 * Pi / 4096;
                        x = int(std::lround(rr * Cos(a2))); y = int(std::lround(rr * Sin(a2)));
                    }
                }
            }
            Fit fit;
            fit.Add(-reach - 1, -reach - 1); fit.Add(reach + 1, reach + 1);
            fit.Into(f.width, f.height);
            for (int y = -R; y < R; y++)
                for (int x = -R; x < R; x++)
                    if (std::abs(x) < R && std::abs(y) < R && at(x, y))
                        for (int yy = fit.Y(y); yy < std::max(fit.Y(y) + 1, fit.Y(y - 1)); yy++)
                            for (int xx = fit.X(x); xx < std::max(fit.X(x) + 1, fit.X(x + 1)); xx++) Plot(f, xx, yy);
            break;
        }
        }
                return f;
    }

    Field Soften(const Field& f, int radius, int passes)
    {
        Field cur = f;
        if (radius <= 0) return cur;
        std::vector<uint32_t> tmp(cur.v.size());
        for (int p = 0; p < passes; p++)
        {
            for (int y = 0; y < cur.height; y++)
            {
                uint32_t sum = 0;
                const int W = cur.width;
                for (int x = -radius; x <= radius; x++) sum += cur.At(x, y);
                for (int x = 0; x < W; x++)
                {
                    tmp[size_t(y) * size_t(W) + size_t(x)] = sum;
                    sum += cur.At(x + radius + 1, y);
                    sum -= cur.At(x - radius, y);
                }
            }
            Field out = cur;
            const uint32_t den = uint32_t(2 * radius + 1) * uint32_t(2 * radius + 1);
            for (int x = 0; x < cur.width; x++)
            {
                auto t = [&](int y) -> uint32_t { return y < 0 || y >= cur.height ? 0 : tmp[size_t(y) * size_t(cur.width) + size_t(x)]; };
                uint32_t sum = 0;
                for (int y = -radius; y <= radius; y++) sum += t(y);
                for (int y = 0; y < cur.height; y++)
                {
                    out.v[size_t(y) * size_t(cur.width) + size_t(x)] = uint8_t(std::min<uint32_t>(255, sum / den));
                    sum += t(y + radius + 1);
                    sum -= t(y - radius);
                }
            }
            cur = std::move(out);
        }
        // stretched back to the full range
        uint8_t most = 0;
        for (uint8_t v : cur.v) most = std::max(most, v);
        if (most) for (uint8_t& v : cur.v) v = uint8_t(unsigned(v) * 255u / most);
        return cur;
    }

    namespace
    {
        std::vector<Template>& Store() { static std::vector<Template> t; return t; }
    }

    void SetTemplates(std::vector<Template> templates)
    {
        std::sort(templates.begin(), templates.end(), [](const Template& a, const Template& b) { return a.name < b.name; });
        Store() = std::move(templates);
    }
    const std::vector<Template>& Templates() { return Store(); }
    const Template* Find(std::string_view name)
    {
        for (const Template& t : Store()) if (t.name == name) return &t;
        return nullptr;
    }

    std::vector<Template> LoadFolder(const std::string& folder)
    {
        namespace fs = std::filesystem;
        std::vector<Template> out;
        std::error_code ec;
        if (!fs::is_directory(folder, ec)) return out;
        std::map<std::string, std::pair<std::string, std::string>> chart;
        {
            std::ifstream in(fs::path(folder) / "chart.txt", std::ios::binary);
            std::string line, last;
            while (std::getline(in, line))
            {
                if (!line.empty() && line.back() == '\r') line.pop_back();
                if (line.rfind("fractal ", 0) == 0)
                {
                    const size_t sp = line.find(' ', 8);
                    last = line.substr(8, sp == std::string::npos ? std::string::npos : sp - 8);
                    chart[last].first = sp == std::string::npos ? last : line.substr(sp + 1);
                }
                else if (line.rfind("source ", 0) == 0 && !last.empty()) chart[last].second = line.substr(7);
            }
        }
        for (const auto& e : fs::directory_iterator(folder, ec))
        {
            if (!e.is_regular_file(ec) || e.path().extension() != ".fractal") continue;
            std::ifstream in(e.path(), std::ios::binary);
            Template t;
            t.text.assign(std::istreambuf_iterator<char>(in), {});
            t.name = e.path().stem().string();
            auto c = chart.find(t.name);
            t.title = c != chart.end() ? c->second.first : t.name;
            t.source = c != chart.end() ? c->second.second : std::string();
            out.push_back(std::move(t));
        }
        std::sort(out.begin(), out.end(), [](const Template& a, const Template& b) { return a.name < b.name; });
        return out;
    }
}
