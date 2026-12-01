// (round 389, the owner: "note its possible dimension from min to max as a scale of its state space which can be
// displayed as n possible games") the earths' and maps' state space counted: each dimension's number of values within
// the original game's limits (what its executable and its file formats take) and within WoW Engine's own (its
// settings' ranges and the variables that hold them today), as powers of ten, and the whole as their sum.
// docs/STATESPACE.md "The earths' space" says what each is; `wowdump --statespace` prints it.
#pragma once
#include <cmath>
#include <string>
#include <vector>

namespace wow::statespace
{
    struct Row
    {
        std::string name;
        double original = 0;    // log10 of the count within the original's limits (0: one way only)
        double engine = 0;      // log10 of the count within WoW Engine's
        std::string note;
    };

    inline double Log(double n) { return n > 1 ? std::log10(n) : 0.0; }

    // sectors: the most WoW Engine holds today (the war map's sector map is a byte, values past 31 its border lines,
    // so 30; 999 when it's widened); the bigger the more each sector's edits add
    inline std::vector<Row> Rows(int engineSectors = 30)
    {
        const double seed = 64 * std::log10(2.0);                  // a 64-bit seed
        const double size = Log(4096 - 600 + 1);                   // width or height, 600-4096
        std::vector<Row> rows;
        rows.push_back({ "Earth: its seed", 0, seed, "the original has one earth, the British Isles" });
        rows.push_back({ "Earth: its sectors", 0, Log(engineSectors - 2 + 1), "2 to 30 today (a byte's sector map); 999 when widened" });
        rows.push_back({ "Earth: its size", 0, 2 * size, "the original's 1498 x 2544 only" });
        rows.push_back({ "Earth: land, islands, roughness, the land's pull", 0, Log(71) + Log(101) + Log(100) + Log(101), "" });
        rows.push_back({ "Earth: a fractal over it", 0, Log(198 * 100 * 3), "197 templates and none, its power, its use" });
        const double perPoint = Log(4096.0 * 4096.0) + Log(376) + Log(2);
        rows.push_back({ "Earth: hand edits, each sector", 0, perPoint * engineSectors, "a moved middle, a pull (25-400%), cut or kept" });
        rows.push_back({ "Battle maps: made from the seed", seed, seed, "packed for the original: 30 maps from one 64-bit seed" });
        // a battle map edited by hand: each vertex's height (256) on the original's largest map (301 x 301)
        rows.push_back({ "Battle maps: edited by hand, one map", 301.0 * 301.0 * Log(256), 301.0 * 301.0 * Log(256), "each vertex's height, 0-255, on a 301 x 301 map" });
        rows.push_back({ "Saves: a group's size", Log(5), Log(256), "the original made 1-5 (8 a hex edit's most known to play); the format holds 256" });
        rows.push_back({ "Skirmish: one battle's settings", Log(2.4e8), Log(2.4e8), "STATESPACE.md \"The possibility space\"" });
        return rows;
    }

    inline void Totals(const std::vector<Row>& rows, double& original, double& engine)
    {
        original = engine = 0;
        for (const Row& r : rows) { original += r.original; engine += r.engine; }
    }
}
