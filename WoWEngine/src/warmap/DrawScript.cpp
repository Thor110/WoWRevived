#include "warmap/DrawScript.h"

#include <algorithm>
#include <cmath>
#include <cctype>
#include <cstdlib>
#include <sstream>

namespace wow::warmap::draw
{
    namespace
    {
        std::string Lower(std::string s)
        {
            for (char& c : s) c = char(std::tolower(static_cast<unsigned char>(c)));
            return s;
        }

        // a number, or a share of the earth's width or height ("40%")
        bool Number(const std::string& word, double whole, double& out)
        {
            if (word.empty()) return false;
            char* end = nullptr;
            const double v = std::strtod(word.c_str(), &end);
            if (end == word.c_str()) return false;
            if (*end == '%' && end[1] == 0) { out = v / 100.0 * whole; return true; }
            if (*end != 0) return false;
            out = v;
            return true;
        }

        struct Runner
        {
            Picture& p;
            Stroke& stroke;
            uint32_t random;
            double keep = 0.5;

            bool X(const std::string& w, int& x) const { double v; if (!Number(w, p.w, v)) return false; x = std::clamp(int(v), 0, std::max(0, p.w - 1)); return true; }
            bool Y(const std::string& w, int& y) const { double v; if (!Number(w, p.h, v)) return false; y = std::clamp(int(v), 0, std::max(0, p.h - 1)); return true; }
            static bool Int(const std::string& w, int& n) { double v; if (!Number(w, 100, v)) return false; n = int(v); return true; }
            // a sector: its number, or "random" (any drawn, unlocked)
            bool Sector(const std::string& w, int& s)
            {
                if (w == "random")
                {
                    const auto mid = Middles(p);
                    std::vector<int> there;
                    for (int l = 1; l < 256; l++) if (mid[size_t(l)].area > 0 && !p.locked[size_t(l)]) there.push_back(l);
                    if (there.empty()) return false;
                    s = there[NextRandom(random) % uint32_t(there.size())];
                    return true;
                }
                return Int(w, s) && s >= 1 && s <= 255;
            }
            bool Jellied(int started, Jelly& j)
            {
                if (started != Jelly::Started) return false;
                j.Run(p, stroke);
                return true;
            }
            Jelly NewJelly() const { Jelly j; j.keep = keep; return j; }

            bool Do(const std::vector<std::string>& w)
            {
                const std::string& c = w[0];
                const size_t n = w.size();
                int x = 0, y = 0, x1 = 0, y1 = 0, s = 0, t = 0, r = 0;
                if (c == "repeat" && n >= 3)
                {
                    if (!Int(w[1], t) || t < 0 || t > 1000) return false;
                    const std::vector<std::string> rest(w.begin() + 2, w.end());
                    bool all = true;
                    for (int k = 0; k < t; k++) all = Do(rest) && all;
                    return all;
                }
                if (c == "seed" && n == 2) { if (!Int(w[1], s)) return false; random = uint32_t(s) ? uint32_t(s) : 1; return true; }
                if (c == "keep" && n == 2) { double v; if (!Number(w[1], 100, v)) return false; keep = std::clamp(v / 100.0, 0.0, 1.0); return true; }
                if (c == "add")
                {
                    Jelly j = NewJelly();
                    if (n == 2 && w[1] == "random") { if (!RandomLand(p, random, x, y)) return false; return Jellied(j.StartAdd(p, x, y), j); }
                    if (n == 3 && w[1] == "at")
                    {
                        if (!Sector(w[2], s)) return false;
                        const auto mid = Middles(p);
                        if (mid[size_t(s)].area <= 0) return false;
                        return Jellied(j.StartAdd(p, int(mid[size_t(s)].x), int(mid[size_t(s)].y)), j);
                    }
                    if (n == 3 && X(w[1], x) && Y(w[2], y)) return Jellied(j.StartAdd(p, x, y), j);
                    return false;
                }
                if (c == "remove" && n == 2) { Jelly j = NewJelly(); return Sector(w[1], s) && Jellied(j.StartRemove(p, s), j); }
                if (c == "grow" && n == 3)
                {
                    double by;
                    if (!Sector(w[1], s) || !Number(w[2], 1, by) || by <= 0) return false;
                    // (a factor, 1.5, or a share, 150%: the same)
                    Jelly j = NewJelly();
                    return Jellied(j.StartGrow(p, s, by), j);
                }
                if (c == "even" && n == 1) { Jelly j = NewJelly(); return Jellied(j.StartEven(p), j); }
                if (c == "shake" && n <= 2)
                {
                    uint32_t seed = NextRandom(random);
                    if (n == 2) { if (!Int(w[1], s)) return false; seed = uint32_t(s); }
                    Jelly j = NewJelly();
                    j.keep = 0;
                    return Jellied(j.StartShake(p, seed), j);
                }
                if (c == "split" && n == 2) return Sector(w[1], s) && Split(p, stroke, s) != 0;
                if (c == "merge" && n == 3) return Sector(w[1], s) && Sector(w[2], t) && Merge(p, stroke, s, t);
                // (round 484) a sector's whole outline moved: "move 5 10% -4%" (or earth pixels)
                if (c == "move" && n == 4)
                {
                    double ddx, ddy;    // (the deltas unclamped: they may be negative)
                    if (!Sector(w[1], s) || !Number(w[2], p.w, ddx) || !Number(w[3], p.h, ddy)) return false;
                    return MoveSector(p, stroke, s, int(std::lround(ddx)), int(std::lround(ddy)));
                }
                if (c == "renumber" && n == 1) { Renumber(p, stroke); return true; }
                if ((c == "lock" || c == "unlock") && n == 2) { if (!Sector(w[1], s)) return false; p.locked[size_t(s)] = c == "lock"; return true; }
                if (c == "brush" && n == 5) { if (!Int(w[1], s) || s < 0 || s > MostSectors || !X(w[2], x) || !Y(w[3], y) || !Int(w[4], r)) return false; Dab(p, stroke, x, y, std::max(0, r), s); return true; }
                if (c == "sea" && n == 4) { if (!X(w[1], x) || !Y(w[2], y) || !Int(w[3], r)) return false; Dab(p, stroke, x, y, std::max(0, r), 0); return true; }
                if (c == "line" && n == 7)
                {
                    if (!Int(w[1], s) || s < 0 || s > MostSectors || !X(w[2], x) || !Y(w[3], y) || !X(w[4], x1) || !Y(w[5], y1) || !Int(w[6], r)) return false;
                    Dab(p, stroke, x, y, std::max(0, r), s);
                    Line(p, stroke, x, y, x1, y1, std::max(0, r), s, false);
                    return true;
                }
                if (c == "border" && n == 6)
                {
                    // from a sector's inside to a point: that sector's border pulled along
                    if (!X(w[1], x) || !Y(w[2], y) || !X(w[3], x1) || !Y(w[4], y1) || !Int(w[5], r)) return false;
                    const int v = p.At(x, y);
                    if (!v) return false;
                    BorderDab(p, stroke, x, y, std::max(0, r), v);
                    Line(p, stroke, x, y, x1, y1, std::max(0, r), v, true);
                    return true;
                }
                if ((c == "smooth" || c == "roughen" || c == "coast") && n == 4)
                {
                    if (!X(w[1], x) || !Y(w[2], y) || !Int(w[3], r)) return false;
                    if (c == "smooth") Smooth(p, stroke, x, y, std::max(0, r));
                    else if (c == "roughen") Roughen(p, stroke, x, y, std::max(0, r), int(NextRandom(random) % 997u));
                    else RaggedDab(p, stroke, x, y, std::max(0, r), 0, false);
                    return true;
                }
                if (c == "mirror" && n <= 2) return Mirror(p, stroke, n == 2 && (w[1] == "vertical" || w[1] == "down"));
                if (c == "fill" && n == 4) { if (!X(w[1], x) || !Y(w[2], y) || !Int(w[3], s) || s < 0 || s > MostSectors) return false; Flood(p, stroke, x, y, s); return true; }
                if (c == "place" && n == 3) return X(w[1], x) && Y(w[2], y) && PlugIn(p, stroke, x, y) != 0;
                if (c == "home" && n == 3)
                {
                    const int side = w[1] == "human" || w[1] == "humans" ? 0 : w[1] == "martian" || w[1] == "martians" ? 1 : -1;
                    if (side < 0 || !Sector(w[2], s)) return false;
                    PlaceHome(p, stroke, side, s);
                    return true;
                }
                return false;
            }
        };
    }

    ScriptResult RunScript(Picture& p, const std::string& text, uint32_t seed)
    {
        ScriptResult result;
        Runner run{ p, result.stroke, seed ? seed : 1 };
        std::istringstream in(text);
        std::string line;
        int number = 0;
        while (std::getline(in, line))
        {
            number++;
            if (const size_t hash = line.find('#'); hash != std::string::npos) line.erase(hash);
            std::istringstream words(Lower(line));
            std::vector<std::string> w;
            for (std::string word; words >> word;) w.push_back(word);
            if (w.empty()) continue;
            if (p.w <= 0 || p.h <= 0 || !run.Do(w)) result.bad.push_back(number);
            else result.run++;
        }
        return result;
    }

    const char* ScriptWords()
    {
        return
            "# a line a tool; # starts a note; X and Y are earth pixels or shares (40%); S a sector or 'random'\n"
            "add X Y            a new sector the others' size dropped in, the others wobbling to make room\n"
            "add random         the same at a random place on the land\n"
            "add at S           the same at a sector's middle\n"
            "remove S           a sector taken out, the others filling its place\n"
            "grow S F           a sector grown or shrunk (1.5 or 150%), the others round it\n"
            "even               every sector the same size\n"
            "shake [N]          the borders made afresh, every size kept\n"
            "keep P             Keep shape for what follows, 0-100 (50 to start)\n"
            "split S            a sector cut in two across its longest way\n"
            "merge A B          sector A joined to B\n"
            "renumber           numbered again in rows from the top left\n"
            "lock S / unlock S  a sector the jelly and the sector tools leave alone\n"
            "brush V X Y R      a disc painted sector V (0 the sea)\n"
            "sea X Y R          a disc of sea\n"
            "line V X Y X2 Y2 R a line of discs\n"
            "border X Y X2 Y2 R the border of the sector at X Y pulled to X2 Y2\n"
            "fill X Y V         the region at X Y filled with V\n"
            "smooth X Y R       the borders in a disc smoothed\n"
            "roughen X Y R      the borders in a disc roughened the generator's way\n"
            "coast X Y R        a disc of sea with a ragged edge\n"
            "mirror [vertical]  the left half copied onto the right, mirrored (or the top onto the bottom)\n"
            "place X Y          a new sector plugged in, the others pushed into a ring\n"
            "home human S       a side's home (human or martian)\n"
            "seed N             the random numbers started again from N\n"
            "repeat N <line>    a line done N times\n";
    }
}
