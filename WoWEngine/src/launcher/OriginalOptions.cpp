#include "launcher/OriginalOptions.h"

#include "install/Installer.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <map>
#include <numeric>
#include <sstream>

namespace wow::launcher::original
{
    namespace fs = std::filesystem;
    using wow::install::ReadSetting;
    using wow::install::WriteSetting;

    namespace
    {
        // the old launcher's list (Form1.cs supportedResolutions): what the original's menus and war map take
        const int Safe[][2] = { { 640, 480 }, { 800, 600 }, { 1024, 768 }, { 1152, 864 }, { 1280, 768 }, { 1280, 800 },
                                { 1280, 1024 }, { 1360, 768 }, { 1366, 768 }, { 1600, 900 }, { 1600, 1024 }, { 1680, 1050 },
                                { 1920, 1080 } };

        const char* const Difficulties[] = { "Easy", "Medium", "Hard", "Extreme" };

        // the old launcher's presets (Form1.cs comboBox4): damage divisor, aggression, invasion threshold, max units
        struct Preset { const char* divisor; const char* aggression; const char* invasion; const char* units; };
        const Preset Presets[] = { { "400", "0.400000", "200.000000", "15" }, { "500", "0.500000", "150.000000", "15" },
                                   { "600", "0.900000", "100.000000", "25" }, { "700", "1.000000", "90.000000", "30" } };

        // OBJ.ojd's turret build limit, six bytes (Form2.cs)
        const long TurretOffsets[] = { 0x1C623L, 0x1C741L, 0x1C8C7L, 0x1B18BL, 0x1AEBAL, 0x1AFE8L };

        struct Number
        {
            const char* section;
            const char* name;
            const char* label;
            double min, max, step, fallback;
            int decimals;   // 0: whole numbers; 6: the multipliers, as the old launcher wrote them
        };
        // the Advanced page's rows (Form2.cs, its sliders' ranges), then the turrets and Restore
        const Number Numbers[] = {
            { "BattleMap", "Damage reduction divisor", "Damage reduction divisor", 100, 1000, 100, 500, 0 },
            { "Tweak", "Max units in sector", "Max units in a sector", 15, 255, 1, 15, 0 },
            { "Tweak", "Max boats in sector", "Max boats in a sector", 5, 255, 1, 5, 0 },
            { "Research", "Human Open Rate", "Human research open rate", 1, 255, 1, 20, 0 },
            { "Research", "Martian Open Rate", "Martian research open rate", 1, 255, 1, 10, 0 },
            { "Tweak", "Pod Interval (hours)", "Martian pod interval (hours)", 1, 255, 1, 24, 0 },
            { "Tweak", "AI Hours Per Turn", "Computer's hours per turn", 1, 255, 1, 5, 0 },
            { "Tweak", "AI strength table Human multiplier", "Human strength", 0.1, 3.0, 0.05, 1.0, 6 },
            { "Tweak", "AI strength table Martian multiplier", "Martian strength", 0.1, 3.0, 0.05, 2.0, 6 },
        };
        constexpr int NumberCount = int(sizeof Numbers / sizeof Numbers[0]);

        std::string Get(const fs::path& game, const char* section, const char* name, const char* fallback)
        {
            return ReadSetting(game, section, name, fallback);
        }
        bool On(const fs::path& game, const char* section, const char* name, const char* fallback = "0")
        {
            return std::atoi(Get(game, section, name, fallback).c_str()) == 1;
        }
        void Toggle(const fs::path& game, const char* section, const char* name, const char* fallback = "0")
        {
            WriteSetting(game, section, name, On(game, section, name, fallback) ? "0" : "1");
        }

        std::string Show(double v, int decimals)
        {
            char text[32];
            std::snprintf(text, sizeof text, "%.*f", decimals, v);
            return text;
        }

        std::pair<int, int> Parse(std::string text)
        {
            for (char& c : text) if (c == ',' || c == 'x') c = ' ';
            std::istringstream in(text);
            int w = 0, h = 0;
            in >> w >> h;
            return { w, h };
        }

        // ddraw.ini (cnc-ddraw's) [ddraw] width / height: the larger resolutions, which the original can't set itself
        std::string DdrawGet(const fs::path& game, const std::string& key)
        {
            std::ifstream in(game / "ddraw.ini");
            std::string line, section;
            while (std::getline(in, line))
            {
                if (!line.empty() && line.back() == '\r') line.pop_back();
                if (!line.empty() && line[0] == '[') { section = line; continue; }
                if (section != "[ddraw]") continue;
                const size_t eq = line.find('=');
                if (eq == std::string::npos) continue;
                std::string k = line.substr(0, eq);
                while (!k.empty() && k.back() == ' ') k.pop_back();
                if (k == key)
                {
                    std::string v = line.substr(eq + 1);
                    while (!v.empty() && v.front() == ' ') v.erase(v.begin());
                    return v;
                }
            }
            return {};
        }

        void DdrawSet(const fs::path& game, const std::string& key, const std::string& value)
        {
            std::vector<std::string> lines;
            {
                std::ifstream in(game / "ddraw.ini");
                std::string line;
                while (std::getline(in, line)) { if (!line.empty() && line.back() == '\r') line.pop_back(); lines.push_back(line); }
            }
            std::string section;
            int sectionEnd = -1;
            bool done = false;
            for (size_t i = 0; i < lines.size() && !done; i++)
            {
                const std::string& line = lines[i];
                if (!line.empty() && line[0] == '[') { section = line; continue; }
                if (section != "[ddraw]") continue;
                sectionEnd = int(i);
                const size_t eq = line.find('=');
                if (eq == std::string::npos) continue;
                std::string k = line.substr(0, eq);
                while (!k.empty() && k.back() == ' ') k.pop_back();
                if (k == key) { lines[i] = key + "=" + value; done = true; }
            }
            if (!done)
            {
                if (sectionEnd < 0)
                {
                    auto at = std::find(lines.begin(), lines.end(), std::string("[ddraw]"));
                    if (at == lines.end()) { lines.push_back("[ddraw]"); sectionEnd = int(lines.size()) - 1; }
                    else sectionEnd = int(at - lines.begin());
                }
                lines.insert(lines.begin() + sectionEnd + 1, key + "=" + value);
            }
            std::ofstream out(game / "ddraw.ini", std::ios::binary | std::ios::trunc);
            for (const std::string& l : lines) out << l << "\r\n";
        }

        // the resolution the original runs at: ddraw.ini's when it has one (a larger one), else [Screen] "Size"
        std::string Current(const fs::path& game)
        {
            const std::string w = DdrawGet(game, "width"), h = DdrawGet(game, "height");
            if (!w.empty() && w != "0" && !h.empty() && h != "0") return w + "x" + h;
            const auto [sw, sh] = Parse(Get(game, "Screen", "Size", "640,480"));
            return std::to_string(sw) + "x" + std::to_string(sh);
        }

        // a larger resolution's base (Form1.cs): the closest of the old list with the same shape, else the closest width
        std::pair<int, int> Base(int w, int h)
        {
            const int g = std::gcd(w, h);
            long best = -1;
            std::pair<int, int> chosen{ 1920, 1080 };
            for (const auto& s : Safe)
            {
                const int sg = std::gcd(s[0], s[1]);
                const bool same = s[0] / sg == w / g && s[1] / sg == h / g;
                const long d = std::labs(long(s[0]) - w) + (same ? 0 : 100000);
                if (best < 0 || d < best) { best = d; chosen = { s[0], s[1] }; }
            }
            return chosen;
        }

        // the old launcher's resolution change (Form1.cs comboBox2): the game's sizes, the build list's place, the
        // sound borders, ddraw.ini (the files are moved as the original starts, FilesForOriginal)
        void SetResolution(const fs::path& game, int w, int h)
        {
            const bool larger = w > 1920 || h > 1080;
            const auto [bw, bh] = larger ? Base(w, h) : std::pair<int, int>{ w, h };
            const std::string size = std::to_string(bw) + "," + std::to_string(bh);
            WriteSetting(game, "Screen", "Size", size);
            WriteSetting(game, "Screen", "Support screen size", size);
            WriteSetting(game, "BuildList", "Top", std::to_string((h - 340) / 2));
            const std::string reused = "-" + std::to_string(bw) + ",-" + std::to_string(bh - 80);
            WriteSetting(game, "Sound", "Inner Ambient border", reused);
            WriteSetting(game, "Sound", "Inner border", "-" + std::to_string(bw / 2) + ",-" + std::to_string(bh / 2 - 40));
            WriteSetting(game, "Sound", "Outer Ambient border", "-" + std::to_string(bw + 320) + ",-" + std::to_string(bh + 120));
            WriteSetting(game, "Sound", "Outer border", reused);
            std::error_code ec;
            if (larger || fs::exists(game / "ddraw.ini", ec))
            {
                DdrawSet(game, "width", larger ? std::to_string(w) : "0");
                DdrawSet(game, "height", larger ? std::to_string(h) : "0");
            }
        }

        int DifficultyIndex(const fs::path& game)
        {
            const std::string d = Get(game, "Main", "Difficulty", "Medium");
            for (int i = 0; i < 4; i++) if (d == Difficulties[i]) return i;
            return d == "Custom" ? 4 : 1;
        }

        void SetDifficulty(const fs::path& game, int i)
        {
            WriteSetting(game, "Main", "Difficulty", Difficulties[i]);
            WriteSetting(game, "BattleMap", "Damage reduction divisor", Presets[i].divisor);
            WriteSetting(game, "Tweak", "AI Aggression Value", Presets[i].aggression);
            WriteSetting(game, "Tweak", "AI Invasion Threshold PC", Presets[i].invasion);
            WriteSetting(game, "Tweak", "Max units in sector", Presets[i].units);
            // (the presets put the Advanced page's other values back to their defaults too)
            WriteSetting(game, "Research", "Human Open Rate", "20");
            WriteSetting(game, "Research", "Martian Open Rate", "10");
            WriteSetting(game, "Tweak", "Pod Interval (hours)", "24");
            WriteSetting(game, "Tweak", "AI Hours Per Turn", "5");
            WriteSetting(game, "Tweak", "Max boats in sector", "5");
        }

        fs::path Extra(const fs::path& game, const fs::path& launcherDir, const fs::path& folder)
        {
            std::error_code ec;
            for (const fs::path& p : { launcherDir / "dat" / folder, game / "dat" / folder, game / "DAT" / folder })
                if (fs::is_directory(p, ec)) return p;
            return {};
        }

        fs::path FindIn(const fs::path& dir, const std::string& name)
        {
            std::error_code ec;
            if (dir.empty()) return {};
            for (const auto& f : fs::directory_iterator(dir, ec))
            {
                const std::string n = f.path().filename().string();
                if (n.size() == name.size() && std::equal(n.begin(), n.end(), name.begin(), [](char a, char b) {
                        return std::tolower(static_cast<unsigned char>(a)) == std::tolower(static_cast<unsigned char>(b)); }))
                    return f.path();
            }
            return {};
        }
    }

    std::vector<std::string> Resolutions(const std::vector<std::pair<int, int>>& displayModes)
    {
        std::vector<std::string> out;
        auto has = [&](int w, int h) {
            return displayModes.empty() || std::any_of(displayModes.begin(), displayModes.end(), [&](const auto& m) { return m.first == w && m.second == h; });
        };
        for (const auto& s : Safe)
            if ((s[0] == 640 && s[1] == 480) || has(s[0], s[1])) out.push_back(std::to_string(s[0]) + "x" + std::to_string(s[1]));
        std::vector<std::pair<int, int>> larger;
        for (const auto& m : displayModes)
            if ((m.first > 1920 || m.second > 1080) && std::find(larger.begin(), larger.end(), m) == larger.end()) larger.push_back(m);
        std::sort(larger.begin(), larger.end());
        for (const auto& m : larger) out.push_back(std::to_string(m.first) + "x" + std::to_string(m.second));
        return out;
    }

    int TurretLimit(const fs::path& game)
    {
        std::ifstream in(game / "OBJ.ojd", std::ios::binary);
        if (!in) return 0;
        in.seekg(TurretOffsets[0]);
        const int c = in.get();
        return c == EOF ? 0 : c;
    }

    bool SetTurretLimit(const fs::path& game, int limit)
    {
        std::vector<char> bytes;
        {
            std::ifstream in(game / "OBJ.ojd", std::ios::binary);
            if (!in) return false;
            bytes.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
        }
        for (long o : TurretOffsets)
        {
            if (size_t(o) >= bytes.size()) return false;
            bytes[size_t(o)] = char(limit);
        }
        // (written beside it and renamed over it: a copy that shares the file elsewhere is left as it was)
        const fs::path temp = game / "OBJ.ojd.new";
        {
            std::ofstream out(temp, std::ios::binary | std::ios::trunc);
            out.write(bytes.data(), std::streamsize(bytes.size()));
            if (!out) return false;
        }
        std::error_code ec;
        fs::rename(temp, game / "OBJ.ojd", ec);
        if (ec) { fs::remove(temp, ec); return false; }
        return true;
    }

    std::vector<Row> Rows(const fs::path& game, Page page, const std::vector<std::string>& resolutions, const fs::path& tools,
                          const fs::path& manual)
    {
        std::vector<Row> rows;
        auto onOff = [](bool on) { return std::string(on ? "on" : "off"); };
        if (page == Page::Advanced)
        {
            for (const Number& n : Numbers)
            {
                const double v = std::atof(Get(game, n.section, n.name, Show(n.fallback, n.decimals).c_str()).c_str());
                rows.push_back({ std::string(n.label) + ": " + Show(v, n.decimals == 0 ? 0 : 2) });
            }
            const int turrets = TurretLimit(game);
            rows.push_back({ "Turret build limit (OBJ.ojd): " + (turrets ? std::to_string(turrets) : std::string("not found")), turrets != 0 });
            rows.push_back({ "Restore the defaults (Medium)" });
            return rows;
        }
        const std::string now = Current(game);
        const auto [w, h] = Parse(now);
        std::string res = "Resolution: " + std::to_string(w) + " x " + std::to_string(h);
        if (w > 1920 || h > 1080) res += " (through ddraw.ini)";
        rows.push_back({ res, !resolutions.empty() });
        std::error_code ec;
        const bool ddraw = fs::exists(game / "ddraw.dll", ec) || fs::exists(game / "ddraw-off.dll", ec);
        rows.push_back({ ddraw ? "Full screen (ddraw.dll): " + onOff(fs::exists(game / "ddraw.dll", ec))
                               : std::string("Full screen (no ddraw.dll in the game's folder)"), ddraw });
        const int d = DifficultyIndex(game);
        rows.push_back({ std::string("Difficulty: ") + (d == 4 ? "Custom" : Difficulties[d]) });
        rows.push_back({ "Advanced settings (a Custom difficulty)..." });
        rows.push_back({ "Fog of war on the battle map: " + onOff(On(game, "BattleMap", "EnableFogOfWar", "1")) });
        rows.push_back({ "Enemy units seen on the war map: " + onOff(On(game, "Debug", "Enemy Visible")) });
        rows.push_back({ "Music while the game is out of focus: " + onOff(On(game, "Sound\\Volume", "CD-Focus")) });
        rows.push_back({ "Enhanced assets: " + onOff(On(game, "Modern", "Enhanced assets")) });
        rows.push_back({ "Larger minimaps (the battle map's, twice the size): " + onOff(On(game, "Launcher", "Larger minimaps")) });
        rows.push_back({ "Restore the defaults (Medium, fog on, enemies hidden)" });
        rows.push_back({ tools.empty() ? std::string("Tools: WoWViewer (not in the game's folder)") : std::string("Tools: WoWViewer"), !tools.empty() });
        rows.push_back({ manual.empty() ? std::string("Instructions: the manual (not installed)") : std::string("Instructions: the manual"), !manual.empty() });
        return rows;
    }

    Action Step(const fs::path& game, Page page, int row, int dir, bool big, const std::vector<std::string>& resolutions)
    {
        if (page == Page::Advanced)
        {
            if (row < NumberCount)
            {
                const Number& n = Numbers[row];
                const double v = std::atof(Get(game, n.section, n.name, Show(n.fallback, n.decimals).c_str()).c_str());
                const double next = std::clamp(v + dir * n.step * (big ? 10 : 1), n.min, n.max);
                WriteSetting(game, n.section, n.name, Show(std::round(next / n.step) * n.step, n.decimals));
                WriteSetting(game, "Main", "Difficulty", "Custom");     // (as the old Advanced page did)
            }
            else if (row == NumberCount)
            {
                const int t = TurretLimit(game);
                if (t && SetTurretLimit(game, std::clamp(t + dir * (big ? 10 : 1), 12, 50)) && TurretLimit(game) != 12)
                    WriteSetting(game, "Main", "Difficulty", "Custom");
            }
            else if (row == NumberCount + 1) Restore(game);
            return Action::None;
        }
        switch (row)
        {
        case 0:
        {
            if (resolutions.empty()) break;
            const auto [w, h] = Parse(Current(game));
            const std::string now = std::to_string(w) + "x" + std::to_string(h);
            auto at = std::find(resolutions.begin(), resolutions.end(), now);
            int i = at == resolutions.end() ? (dir > 0 ? -1 : 0) : int(at - resolutions.begin());
            i = (i + dir + int(resolutions.size())) % int(resolutions.size());
            const auto [nw, nh] = Parse(resolutions[size_t(i)]);
            SetResolution(game, nw, nh);
            break;
        }
        case 1:
        {
            // the old launcher's full screen: cnc-ddraw's ddraw.dll in use or set aside as ddraw-off.dll
            std::error_code ec;
            const bool on = fs::exists(game / "ddraw.dll", ec);
            const fs::path from = game / (on ? "ddraw.dll" : "ddraw-off.dll"), to = game / (on ? "ddraw-off.dll" : "ddraw.dll");
            if (!fs::exists(from, ec) || fs::exists(to, ec)) break;
            fs::rename(from, to, ec);
            if (!ec) WriteSetting(game, "Main", "Full Screen", on ? "0" : "1");
            break;
        }
        case 2:
        {
            const int d = DifficultyIndex(game);
            const int next = d == 4 ? (dir > 0 ? 0 : 3) : (d + dir + 4) % 4;
            SetDifficulty(game, next);
            break;
        }
        case 3: return Action::OpenAdvanced;
        case 4: Toggle(game, "BattleMap", "EnableFogOfWar", "1"); break;
        case 5: Toggle(game, "Debug", "Enemy Visible"); break;
        case 6: Toggle(game, "Sound\\Volume", "CD-Focus"); break;
        case 7: Toggle(game, "Modern", "Enhanced assets"); break;
        case 8: Toggle(game, "Launcher", "Larger minimaps"); break;
        case 9: Restore(game); break;
        case 10: return Action::OpenTools;
        case 11: return Action::OpenManual;
        default: break;
        }
        return Action::None;
    }

    void Restore(const fs::path& game)
    {
        WriteSetting(game, "BattleMap", "Damage reduction divisor", "500");
        WriteSetting(game, "Tweak", "Max units in sector", "15");
        WriteSetting(game, "Tweak", "Max boats in sector", "5");
        WriteSetting(game, "Research", "Human Open Rate", "20");
        WriteSetting(game, "Research", "Martian Open Rate", "10");
        WriteSetting(game, "Tweak", "Pod Interval (hours)", "24");
        WriteSetting(game, "Tweak", "AI Hours Per Turn", "5");
        WriteSetting(game, "Main", "Difficulty", "Medium");
        WriteSetting(game, "BattleMap", "EnableFogOfWar", "1");
        WriteSetting(game, "Debug", "Enemy Visible", "0");
        WriteSetting(game, "Tweak", "AI Aggression Value", "0.500000");
        WriteSetting(game, "Tweak", "AI Invasion Threshold PC", "150.000000");
        WriteSetting(game, "Tweak", "AI strength table Human multiplier", "1.000000");
        WriteSetting(game, "Tweak", "AI strength table Martian multiplier", "2.000000");
        if (const int t = TurretLimit(game); t && t != 12) SetTurretLimit(game, 12);
    }

    void ApplyDifficultyForSide(const fs::path& game, bool human)
    {
        // (Form1.cs button1 / button2: the side played made stronger on the easier settings, weaker on the harder)
        static const char* const HumanGame[4][2] = { { "1.200000", "1.800000" }, { "1.000000", "2.000000" }, { "0.900000", "2.100000" }, { "0.800000", "2.200000" } };
        static const char* const MartianGame[4][2] = { { "0.800000", "2.200000" }, { "1.000000", "2.000000" }, { "1.100000", "1.900000" }, { "1.200000", "1.800000" } };
        const int d = DifficultyIndex(game);
        if (d == 4) return;
        const auto& m = human ? HumanGame[d] : MartianGame[d];
        if (Get(game, "Tweak", "AI strength table Human multiplier", "") != m[0]) WriteSetting(game, "Tweak", "AI strength table Human multiplier", m[0]);
        if (Get(game, "Tweak", "AI strength table Martian multiplier", "") != m[1]) WriteSetting(game, "Tweak", "AI strength table Martian multiplier", m[1]);
    }

    std::vector<Put> FilesForOriginal(const fs::path& game, const fs::path& launcherDir)
    {
        std::map<std::string, Put> byName;   // (the DAT name, in capitals: one file each)
        auto add = [&](const fs::path& dir, const std::string& name, const std::string& as) {
            const fs::path f = FindIn(dir, name);
            if (f.empty()) return;
            std::string key = as;
            for (char& c : key) c = char(std::toupper(static_cast<unsigned char>(c)));
            byName[key] = { dir, f.filename().string(), as };
        };
        // the resolution's: the screen backgrounds (round 420) and the war map (the old launcher's TEMP files at 1600,
        // 1680 and 1920 wide, its own MWM below them; mmini.spr always, as WoWRevived's DAT had it)
        const auto [w, h] = Parse(Get(game, "Screen", "Size", "640,480"));
        if (!(w == 640 && h == 480))
        {
            const fs::path sized = Extra(game, launcherDir, fs::path("extra") / (std::to_string(w) + "x" + std::to_string(h)));
            for (const char* name : { "humanbd.spr", "martbd.spr", "legal1.spr", "legal2.spr" }) add(sized, name, name);
        }
        const fs::path warmap = Extra(game, launcherDir, "warmap");
        if (w == 1600 || w == 1680 || w == 1920)
            for (const char* name : { "HWM.SPR", "HWMHI.SPR", "MWM.SPR", "MWMHI.SPR" }) add(warmap, std::string("TEMP-") + name, name);
        else add(warmap, "MWM.SPR", "MWM.SPR");
        add(warmap, "mmini.spr", "mmini.spr");
        // (round 623) Enhanced Assets, the original's copy of [Modern] "Enhanced assets": dat\extra\HD into DAT
        if (On(game, "Modern", "Enhanced assets"))
        {
            const fs::path hd = Extra(game, launcherDir, fs::path("extra") / "HD");
            std::error_code ec;
            if (!hd.empty())
                for (const auto& f : fs::directory_iterator(hd, ec))
                    if (f.is_regular_file(ec)) add(hd, f.path().filename().string(), f.path().filename().string());
        }
        // (round 622) Larger minimaps: the 24 pixel counters, over the enhanced ones
        if (On(game, "Launcher", "Larger minimaps"))
        {
            const fs::path units = Extra(game, launcherDir, fs::path("extra") / "UNITS");
            for (const char* name : { "hu-cnt24.spr", "MA-CNT24.SPR" }) add(units, name, name);
        }
        std::vector<Put> out;
        for (auto& [k, p] : byName) out.push_back(std::move(p));
        return out;
    }
}
