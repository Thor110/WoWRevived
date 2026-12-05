// (round 389, the owner: "note its possible dimension from min to max as a scale of its state space which can be
// displayed as n possible games") the earths' and maps' state space counted: each dimension's number of values within
// the original game's limits (what its executable and its file formats take) and within WoW Engine's own (its
// settings' ranges and the variables that hold them today), as powers of ten, and the whole as their sum.
// docs/STATESPACE.md "The earths' space" says what each is; `wowdump --statespace` prints it.
// (round 397) each count kept as exact factors (a base to a power), so the whole can be written out digit by digit
// (`wowdump --statespace-factors`, tools/statespace_chart.py: docs/statespace/) and drawn as a chart.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "core/SettingsTable.h"

namespace wow::statespace
{
    using Factors = std::vector<std::pair<uint64_t, uint64_t>>;     // each base to its power, multiplied together

    struct Row
    {
        std::string name;
        double original = 0;    // log10 of the count within the original's limits (0: one way only)
        double engine = 0;      // log10 of the count within WoW Engine's
        std::string note;
        Factors originalFactors, engineFactors;     // the exact counts
    };

    inline double Log(double n) { return n > 1 ? std::log10(n) : 0.0; }
    inline double LogOf(const Factors& f)
    {
        double l = 0;
        for (const auto& [base, power] : f) l += double(power) * Log(double(base));
        return l;
    }

    // sectors: the most WoW Engine holds today (the war map's sector map is a byte, values past 31 its border lines,
    // so 30; 999 when it's widened); the bigger the more each sector's edits add
    // (round 568, the owner: "counting every setting vs not counting settings can be an option / toggle, off by
    // default, just keep the base game setups, but another cycle to that toggle would be the amount of game setups,
    // amount of playthrough combinations which would be an absurd absurd number") counting: 0 the base game's setups
    // (as before), 1 WoW Engine's options as well, 2 every playthrough as well ([WoW Engine] "Data analysis counts")
    inline std::vector<Row> Rows(int engineSectors = 30, int counting = 0)
    {
        const uint64_t sectors = uint64_t(std::max(2, engineSectors));
        const Factors seed{ { 2, 64 } };                            // a 64-bit seed
        const Factors none{};                                       // one way only
        std::vector<Row> rows;
        auto add = [&](std::string name, Factors o, Factors e, std::string note) {
            Row r{ std::move(name), LogOf(o), LogOf(e), std::move(note), std::move(o), std::move(e) };
            rows.push_back(std::move(r));
        };
        add("Earth: its seed", none, seed, "the original has one earth, the British Isles");
        add("Earth: its sectors", none, { { sectors - 1, 1 } }, "2 to 30 today (a byte's sector map); 999 when widened");
        add("Earth: its size", none, { { 4096 - 600 + 1, 2 } }, "the original's 1498 x 2544 only");
        add("Earth: land, islands, roughness, the land's pull", none, { { 71, 1 }, { 101, 1 }, { 100, 1 }, { 101, 1 } }, "");
        add("Earth: a fractal over it", none, { { 198 * 100 * 3, 1 } }, "197 templates and none, its power, its use");
        // each sector's hand edits: a moved middle (4096 x 4096), a pull (25-400%, 376 values), cut or kept
        add("Earth: hand edits, each sector", none, { { 4096ull * 4096ull * 376ull * 2ull, sectors } }, "a moved middle, a pull (25-400%), cut or kept");
        add("Battle maps: made from the seed", seed, seed, "packed for the original: 30 maps from one 64-bit seed");
        // a battle map edited by hand: each vertex's height (256) on the original's largest map (301 x 301)
        add("Battle maps: edited by hand, one map", { { 256, 301 * 301 } }, { { 256, 301 * 301 } }, "each vertex's height, 0-255, on a 301 x 301 map");
        add("Saves: a group's size", { { 5, 1 } }, { { 256, 1 } }, "the original made 1-5 (8 a hex edit's most known to play); the format holds 256");
        // STATESPACE.md "The possibility space": faction 2, defends 2, sector 30, from about 4, hour 24, size and base
        // 3 x 3, each side's weapons 3 x 3, units to an object 257: 239,811,840
        const Factors skirmish{ { 2, 2 }, { 30, 1 }, { 4, 1 }, { 24, 1 }, { 3, 4 }, { 257, 1 } };
        add("Skirmish: one battle's settings", skirmish, skirmish, "STATESPACE.md \"The possibility space\"");
        // (round 437, the owner: "figure out the max limits of the pods in the original game as per the file format")
        // the Martians' pods: the original's 8 in all are fixed in its code (0x41A330's "fewer than 8" test); a .000
        // save's u32 count says how many have come, so 0-8 and 9 ways to stand; its interval the [Tweak] setting both
        // read (1-720 hours counted). WoW Engine's: [Tweak] "Pods" 0-999 (a custom campaign's or mod's "pod count")
        add("Rules: the Martians' pods", { { 9, 1 }, { 720, 1 } }, { { 1000, 1 }, { 720, 1 } },
            "the original's 8 fixed in its code, a save's count 0-8 come; WoW Engine's 0-999; one every 1-720 hours");
        // (round 568, the owner: "each and every boolean option, mod or ability crossover, toggle or anything is like
        // another 2 to the multiplication") WoW Engine's own options, each a dimension of its own: every [Modern] setting
        // whose default is 0 or 1 (the settings table, core/SettingsTable.h), 2 ways for an on/off, more where its
        // description names further choices ("2: ...", up to 9); the original has none of them
        if (counting >= 1)
        {
            Factors options;
            int count = 0;
            for (const auto& s : settingstable::Settings)
            {
                const std::string_view section = s.section, example = s.example;
                if (section != "Modern" || (example != "0" && example != "1")) continue;
                const std::string_view d = s.description;
                uint64_t ways = 2;
                for (int k = 9; k >= 2; k--)
                    if (d.find(std::to_string(k) + ":") != std::string_view::npos) { ways = uint64_t(k) + 1; break; }
                auto it = std::find_if(options.begin(), options.end(), [&](const auto& f) { return f.first == ways; });
                if (it == options.end()) options.push_back({ ways, 1 }); else it->second++;
                count++;
            }
            std::sort(options.begin(), options.end());
            add("Options: WoW Engine's own, each on or off (" + std::to_string(count) + ")", none, options,
                "each [Modern] option doubles the count, more where it has more choices; the original has none");
        }
        // (round 568) every playthrough: each counter's war map order hour after hour through a campaign's year (8,760
        // hours), up to 100 counters a side; each order to stay or go to a neighbour: the original's sectors have up to
        // 6 neighbours (7 ways), WoW Engine's up to 16 (17 ways). Battles' own orders are left out, so it's a floor
        if (counting >= 2)
            add("Playthroughs: every war map order, hour by hour", { { 7, 200ull * 8760ull } }, { { 17, 200ull * 8760ull } },
                "200 counters each told to stay or move every hour for a year; battles not counted");
        return rows;
    }

    inline void Totals(const std::vector<Row>& rows, double& original, double& engine)
    {
        original = engine = 0;
        for (const Row& r : rows) { original += r.original; engine += r.engine; }
    }
}
