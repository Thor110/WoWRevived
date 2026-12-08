#include "core/RideCamera.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>

namespace wow::ridecam
{
    namespace
    {
        std::string Trim(std::string_view s)
        {
            size_t a = 0, b = s.size();
            while (a < b && std::isspace(static_cast<unsigned char>(s[a]))) a++;
            while (b > a && std::isspace(static_cast<unsigned char>(s[b - 1]))) b--;
            return std::string(s.substr(a, b - a));
        }

        std::string Lower(std::string s)
        {
            for (char& c : s) c = char(std::tolower(static_cast<unsigned char>(c)));
            return s;
        }

        double Number(const Lines& l, const char* key, double fallback)
        {
            auto it = l.values.find(key);
            if (it == l.values.end()) return fallback;
            char* end = nullptr;
            const double v = std::strtod(it->second.c_str(), &end);
            return end && end != it->second.c_str() && std::isfinite(v) ? v : fallback;
        }

        std::string Num(double v)
        {
            char b[32];
            std::snprintf(b, sizeof b, "%g", std::round(v * 10.0) / 10.0);
            return b;
        }
    }

    std::string Value::Text() const
    {
        if (!isAuto) return Num(amount);
        if (amount == 0) return "auto";
        return std::string("auto") + (amount > 0 ? "+" : "") + Num(amount);
    }

    Value ParseValue(std::string_view text, Value fallback)
    {
        const std::string t = Lower(Trim(text));
        if (t.empty()) return fallback;
        Value v;
        char* end = nullptr;
        if (t.rfind("auto", 0) == 0)
        {
            std::string rest = Trim(std::string_view(t).substr(4));
            v.isAuto = true;
            if (rest.empty()) return v;
            if (rest[0] == '+') rest = Trim(std::string_view(rest).substr(1));
            v.amount = std::strtod(rest.c_str(), &end);
            if (!end || end == rest.c_str() || !std::isfinite(v.amount)) return fallback;
            return v;
        }
        v.isAuto = false;
        v.amount = std::strtod(t.c_str(), &end);
        if (!end || end == t.c_str() || !std::isfinite(v.amount)) return fallback;
        return v;
    }

    File Parse(std::string_view text)
    {
        File file;
        Lines* at = nullptr;
        size_t start = 0;
        while (start < text.size())
        {
            size_t end = text.find('\n', start);
            if (end == std::string_view::npos) end = text.size();
            const std::string line = Trim(text.substr(start, end - start));
            start = end + 1;
            if (line.empty() || line[0] == ';' || line[0] == '#') continue;
            if (line[0] == '[')
            {
                const std::string name = line.substr(1, line.find(']') == std::string::npos ? std::string::npos : line.find(']') - 1);
                at = nullptr;
                if (Lower(Trim(name)) == "default") { at = &file.defaults; continue; }
                // the type: the last number in the name (0x hex, or plain)
                size_t i = name.size();
                while (i > 0 && std::isxdigit(static_cast<unsigned char>(name[i - 1]))) i--;
                const bool hex = i >= 2 && (name[i - 1] == 'x' || name[i - 1] == 'X') && name[i - 2] == '0';
                if (hex)
                {
                    const std::string digits = name.substr(i);
                    if (!digits.empty()) at = &file.types[int(std::strtol(digits.c_str(), nullptr, 16))];
                    continue;
                }
                i = name.size();
                while (i > 0 && std::isdigit(static_cast<unsigned char>(name[i - 1]))) i--;
                if (i < name.size()) at = &file.types[std::atoi(name.c_str() + i)];
                continue;
            }
            if (!at) continue;
            const size_t eq = line.find('=');
            if (eq == std::string::npos) continue;
            std::string value = Trim(std::string_view(line).substr(eq + 1));
            if (const size_t semi = value.find(';'); semi != std::string::npos) value = Trim(std::string_view(value).substr(0, semi));
            at->values[Lower(Trim(std::string_view(line).substr(0, eq)))] = value;
        }
        return file;
    }

    Seat File::For(int type) const
    {
        Lines l = defaults;
        if (auto it = types.find(type); it != types.end())
            for (const auto& [k, v] : it->second.values) l.values[k] = v;
        Seat s;
        if (auto it = l.values.find("height"); it != l.values.end()) s.height = ParseValue(it->second, s.height);
        if (auto it = l.values.find("forward"); it != l.values.end()) s.forward = ParseValue(it->second, s.forward);
        s.side = Number(l, "side", 0);
        s.pitch = std::clamp(Number(l, "pitch", 0), -80.0, 80.0);
        s.behind = std::max(0.0, Number(l, "behind", 0));
        s.above = std::max(0.0, Number(l, "above", 0));
        s.model = Number(l, "model", 0) != 0;
        return s;
    }

    // the topmost part: the points within the top seventh of its height (at least 4 units); the eye at the front of
    // them (the farthest forward, a little ahead) and at their middle height
    bool FromModel(const std::vector<Point>& points, double& forward, double& height)
    {
        if (points.empty()) return false;
        double top = -1e300;
        for (const Point& p : points) top = std::max(top, p.up);
        if (top <= 0) return false;
        const double band = top - std::max(4.0, top / 7.0);
        double front = -1e300, sum = 0;
        int n = 0;
        for (const Point& p : points)
        {
            if (p.up < band) continue;
            front = std::max(front, p.forward);
            sum += p.up;
            n++;
        }
        if (!n) return false;
        forward = front + 2.0;
        height = sum / n;
        return true;
    }

    std::string Section(int type, std::string_view name, const Seat& seat, double foundForward, double foundHeight, bool fromModel)
    {
        char id[16];
        std::snprintf(id, sizeof id, "0x%X", unsigned(type));
        std::string clean(name);
        for (char& c : clean) if (c == '[' || c == ']' || c == '\n' || c == ';') c = ' ';
        std::string out = "\n[" + Trim(clean) + (clean.empty() ? "" : " ") + id + "]\n";
        out += fromModel ? "; auto found, from its model: forward " + Num(foundForward) + ", height " + Num(foundHeight) + "\n"
                         : "; auto found (no model: its picture's top): forward " + Num(foundForward) + ", height " + Num(foundHeight) + "\n";
        out += "Height = " + seat.height.Text() + "\n";
        out += "Forward = " + seat.forward.Text() + "\n";
        out += "Side = " + Num(seat.side) + "\n";
        out += "Pitch = " + Num(seat.pitch) + "\n";
        out += std::string("Model = ") + (seat.model ? "1" : "0") + "\n";
        out += "Behind = " + Num(seat.behind) + "\n";
        out += "Above = " + Num(seat.above) + "\n";
        return out;
    }

    std::string Header()
    {
        return "; RideCameras.ini: where the camera sits when a unit is ridden in the 3D view (README section 15 \"Ride cameras\").\n"
               "; Read again whenever it changes, while you ride: edit it, save, and the camera moves.\n"
               "; [Default] is every unit type's; a type's own section (the 0x number is the type) takes only what it names over it.\n"
               ";   Height = auto      the eye over the ground: auto (from the model), auto+6 or auto-4 (auto moved), or a number\n"
               ";   Forward = auto     along the way the unit faces (+ ahead, - behind its middle): auto, auto+N, or a number\n"
               ";   Side = 0           across it (+ to its right)\n"
               ";   Pitch = 0          degrees, + looking up, - down (-80 to 80)\n"
               ";   Model = 0          1: the ridden unit's model drawn round the camera; 0: not\n"
               ";   Behind = 0         third person (V): how far behind it (0: by its size)\n"
               ";   Above = 0          third person: how far above its eye (0: by how far behind)\n"
               "; auto: the front of the model's topmost part (a tripod's head, a tank's turret top), the eye just ahead of it.\n"
               "; A type's section is written the first time it is ridden, with what auto found. While riding: Ctrl+Up / Down\n"
               "; forward, Ctrl+PageUp / PageDown height, Ctrl+Left / Right side, Ctrl+Home / End pitch (Shift: bigger steps),\n"
               "; Ctrl+M the model, Ctrl+Backspace back to auto; each writes the type's section here.\n"
               "; A mod's own RideCameras.ini (in its folder) is used in place of this one while the mod is on, read only.\n"
               "\n[Default]\nHeight = auto\nForward = auto\nSide = 0\nPitch = 0\nModel = 0\nBehind = 0\nAbove = 0\n";
    }
}
