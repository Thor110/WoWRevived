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
    inline std::vector<Row> Rows(int engineSectors = 30)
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
        return rows;
    }

    inline void Totals(const std::vector<Row>& rows, double& original, double& engine)
    {
        original = engine = 0;
        for (const Row& r : rows) { original += r.original; engine += r.engine; }
    }
}
