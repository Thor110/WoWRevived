// (round 378, docs/FRACTALS.md) Fractals as tools: the rulesets of Sieve's fractal dimension (Potentia, the owner's
// Sieve at 0.13.80; its SPECIFICATIONS 12.0t, `sieve-fractal-v1` to `-v6` and `sieve-fractal-chart-v2`), read by
// WoW Engine's own reader and drawn into a field of 0-255 that the generators and editors use: raised as hills,
// cut as water, laid over a coast or a border, stamped with the mouse. The 197 charted ones ship as templates
// (WoWEngine\Fractals, its chart.txt naming them and their sources); a mod adds its own in a Fractals folder.
//
// The families (one ruleset a file, lines ending in a line feed, the first naming the version):
//   v1  `substitution` (symbols 0-9 a-z) or `lsystem ANGLE`; `axiom WORD`; `rule SYMBOL WORD`...
//   v2  `lsystem ANGLE [scale RATIO]`: an angle with a tenth, `"` and `'` the step times or over RATIO
//   v3  `lsystem ANGLE|360/N`, then `scale`, `seed N`, `ignore SYMBOLS`, `define D turn|scale X` lines, `axiom`,
//       `rule [L<]S[>R] WORD` (contexts; several for one symbol, one picked by the seed); a 3D turtle
//       (+ - turn, & ^ pitch, \ / roll, | about, ! swaps the turns, [ ] keep and take back)
//   v4  `ifs` with `map A B C D E F` lines; `escape FORMULA` / `converge FORMULA` with `julia RE IM`, `view X Y SPAN`
//   v5  `elementary RULE [start ROW]`; `life B.../S...` with `start ROW/ROW/...`
//   v6  `attractor` with `x` and `y` FORMULA lines and `from X Y`; `flow STEP` with x, y, z and `from X Y Z`;
//       `aggregate SEED`
// A FORMULA is prefix (Polish) notation over complex numbers: + - * / ^ (two), abs conj cos exp log sin (one),
// z c i x y and numbers. The arithmetic is + - * / and square roots, with sin, cos, exp and log made from them
// (core/DetMath's and here), so a field is the same on every machine and an earth made with one is too.
//
// What is WoW Engine's own, not Sieve's: depth is chosen to fit a budget (Sieve's own drawing is its reference;
// pictures here aren't promised to match it pixel for pixel), where several rules apply the pick is this file's
// splitmix of the seed, the step and the place, and the field is a mask for maps rather than a picture.
#pragma once
#include <array>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace wow::fractal
{
    enum class Family { Substitution, LSystem, Ifs, Escape, Converge, Elementary, Life, Attractor, Flow, Aggregate };

    struct Rule
    {
        char left = 0, symbol = 0, right = 0;   // 0: no context
        std::string word;
    };

    struct Ruleset
    {
        int version = 1;                        // 1-6
        Family family = Family::LSystem;
        // L-systems and substitutions
        double angle = 90, scale = 0;           // scale 0: none
        uint64_t seed = 0;
        std::string ignore;
        std::map<char, double> turns, scales;   // define D turn / scale
        std::string axiom;
        std::vector<Rule> rules;
        // ifs
        std::vector<std::array<double, 6>> maps;
        // escape / converge / attractor / flow: formulas as their tokens
        std::vector<std::string> formula, fx, fy, fz;
        bool julia = false;
        double juliaRe = 0, juliaIm = 0, viewX = 0, viewY = 0, viewSpan = 4;
        double from[3] = { 0, 0, 0 };
        bool hasFrom = false;
        double step = 0.01;                     // a flow's
        // cellular automata
        int elementary = 0;
        uint16_t birth = 0, survive = 0;        // bit n: n neighbours
        std::vector<std::string> start;         // rows of 0 and 1
    };

    // the ruleset in `text`, or nothing (and why, in `error`)
    std::optional<Ruleset> Parse(std::string_view text, std::string* error = nullptr);

    struct Field
    {
        int width = 0, height = 0;
        std::vector<uint8_t> v;                 // 0 nothing, up to 255
        uint8_t At(int x, int y) const { return x < 0 || y < 0 || x >= width || y >= height ? 0 : v[size_t(y) * size_t(width) + size_t(x)]; }
    };

    // the ruleset drawn into a field `width` x `height`, at `depth` (-1: as deep as fits `budget` symbols, points
    // or cells), fitted to it with its shape kept; lines and points 255, an escape's outside by how soon it went
    Field Draw(const Ruleset& r, int width, int height, int depth = -1, size_t budget = 400000);
    // the depth Draw picks at -1
    int AutoDepth(const Ruleset& r, size_t budget = 400000);
    // an L-system's word grown `steps` times (at most `limit` symbols; growing stops before it would pass that)
    std::string Grow(const Ruleset& r, int steps, size_t limit = 2097152);
    // an L-system's lines, as the turtle draws the word (x, y pairs: from, to), seen from Sieve's fixed side when
    // anything pitches or rolls
    std::vector<std::array<double, 4>> Lines(const Ruleset& r, const std::string& word);
    // a field softened (a box blur `radius` wide, as many times as `passes`), so a line becomes a ridge
    Field Soften(const Field& f, int radius, int passes = 2);

    // ---- templates: the charted rulesets by name, from the Fractals folders ----
    struct Template { std::string name, title, source, text; };
    // the templates the game has (the main folder's Fractals, then each mod's, a later one replacing an earlier of
    // the same name), set once as the game starts; the generators look them up by name
    void SetTemplates(std::vector<Template> templates);
    const std::vector<Template>& Templates();
    const Template* Find(std::string_view name);
    // a Fractals folder's templates: every *.fractal, titled and sourced from its chart.txt where it names them
    std::vector<Template> LoadFolder(const std::string& folder);
}
