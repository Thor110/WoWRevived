// Skirmishes (docs/SKIRMISH.md, update 309): one seed and a block of settings decide a whole battle or a whole war
// map. Every setting is either fixed by the player or drawn from the seed, each from a stream of its own keyed by
// its name, so a setting added later never changes what an old seed draws for the others. This file has no
// dependencies on the maps: it only resolves the settings and turns seeds into codes and back. What the settings
// make (the sector's objects, the research, the hour) is the war map's (warmap/Skirmish.cpp), through the game's
// own systems, so a skirmish is a state the original's war map could have reached.
#pragma once
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <algorithm>
#include <vector>

namespace wow::skirmish
{
    constexpr int Version = 3;       // the settings' layout and the draws' order; a record names it
    // (round 369, docs/MULTIVERSE.md) v3: kind=multiverse and sectors=, a war map on an earth made from the seed;
    // only a Multiverse line is written v3, every other is written as before (v1 or v2)
    // (update 355) v2 adds attack= and garrison=; a line with both at the v1 values is still written v1, so
    // every older line, record and seed reads and plays as it did
    constexpr int OldAttack = 100, OldGarrison = 60;   // v1's: the attackers the size's budget, the garrison 60% of it
    constexpr int DefaultAttack = 200;                 // the menu's from update 355 (the owner: stronger invaders)
    // (round 478, the owner: "try to avoid builder units in the invading forces, they can still spawn if pushed that
    // way but should be very uncommon") the share of a battle's drawn builder types kept: 100 every one (as before,
    // what a line without builders= plays), the menu's 10
    constexpr int OldBuilders = 100, DefaultBuilders = 10;
    // (round 613, the owner: "make battle maps default too") the menus' battle maps: made from the seed with new
    // villages (lands=4); a line without lands= still means the original's maps, so every older seed plays as it did.
    // (round 655, the owner: "Switch the default") procedural (lands=5, matching the war map), the remixed 4 a choice
    constexpr int DefaultLands = 5, OldDefaultLands = 4;
    // (round 640) the most lands= can be: 5 procedural (docs/PROCEDURAL-MAPS.md)
    constexpr int MaxLands = 5, ProceduralLands = 5;

    enum class Kind : int { Battle = 0, WarMap = 1 };
    // (round 369) a Multiverse earth's sectors; (round 492, V034-PLAN.md 1.10) up to the engine's 50 (warmap::
    // SectorCapacity), the original's 30 still the most a seed draws by itself (so every seed's earth stays as it was)
    constexpr int MinSectors = 2, MaxSectors = 50, OriginalMostSectors = 30;

    // -1 in any of these: drawn from the seed
    struct Settings
    {
        int version = Version;
        uint64_t seed = 0;
        Kind kind = Kind::Battle;
        int faction = -1;         // the player's faction: 0 Humans, 1 Martians
        int civilWar = -1;        // 1: the other side is the player's faction too
        int defends = -1;         // (battle) 1: the player holds the base, 0: the player attacks it
        int sector = -1;          // (battle) 1-30
        int from = -1;            // (battle) the neighbour the attackers come from (drawn among the sector's)
        int hour = -1;            // 0-23
        int size = -1;            // 0 small, 1 medium, 2 large: the forces' budget
        int base = -1;            // (battle) 0 outpost, 1 base, 2 fortress: how much of the sector's site plan stands
        int generation[2] = { -1, -1 };  // each side's weapons, 1-3 (index 0 the player's side)
        int perObject = 0;        // battle units to each unit object: 0 the type's own, else 1-256 (as edited saves have)
        int balance = -1;         // (war map) 0 even, 1 the player ahead, 2 the player behind, 3 a foothold
        // (round 552, V034-PLAN.md 5.1) (battle) the sides on the battle map, 2-4: past 2 the computer's forces dealt
        // out among sides 1-3, each its own colour and each the others' enemy as well as the player's
        int sides = 2;
        // (round 553) each side's team, a digit a side (side 0 the player's first): "0101" two against two; sides on
        // one team are allies. Empty: each side its own. The player's and the first computer side always apart
        std::string teams;
        // (round 554, V034-PLAN.md 5.2) (battle) 0, or 2-4 bases on the battle map: every side a base and its army, side 0
        // the player's (the sides at least as many)
        int bases = 0;
        // (round 556, V034-PLAN.md 5.3) (battle) 1: each computer side its own computer player (bots=own), going for
        // the other teams' bases; 0, as before, one computer player for all of them
        int bots = 0;
        // (round 509, V034-PLAN.md 2.13, the owner: "the original game has some sectors start neutral ... it just isn't
        // a part of the generation or seed system and should be, allowing for full neutral sectors vs minimum players")
        // a war map's sectors no one holds at the start, percent of those that aren't a home: 0 none (each goes to the
        // side it leans to), 100 every one but the two homes (the players' minimum); -1, as before, the balance's own
        // (a sector held under 0.15 either way is no one's). Never drawn from the seed, so every line plays as it did
        int neutral = -1;
        // (round 588, TASKLIST S5) a war map's pods: how many come in all (0-999) and every how many hours (1-720); -1,
        // as before, the player's own ([Tweak] "Pods" and "Pod Interval (hours)", a mod's or a campaign's). Never drawn
        int pods = -1, podHours = -1;
        // (update 355, the owner: the invaders stronger, more to choose) never drawn from the seed
        int attack = OldAttack;     // (battle) the attackers' budget, percent of the size's (25-1000)
        int garrison = OldGarrison; // (battle) the defenders' units, percent of the size's budget (0-1000)
        // (round 369, docs/MULTIVERSE.md) a war map on an earth made from the seed: 0 the original's (the British
        // Isles), else its number of sectors, MinSectors-MaxSectors (-1: drawn). Only with kind WarMap ("multiverse")
        int sectors = 0;
        // (round 371) the earth's shape, each 0 for its default (written only when set): the canvas in pixels
        // (600-4096; 1498 x 2544 the default), the land's share in percent (10-80; 42), how broken into islands
        // (0-100; 0 one land mass), the coasts' and borders' roughness (1-100; 50)
        int width = 0, height = 0, land = 0, islands = 0, rough = 0;
        // (round 372, docs/MULTIVERSE.md "Battle maps") 1: each sector's battle map made from the seed (experimental),
        // 0: the original's it borrows; (round 534, V034-PLAN.md 3.4) 2: made, with the borrowed map's own scenery kept
        // wherever the new ground lets it stand (landmaker::KeepScenery)
        int lands = 0;
        // (round 570, V034-PLAN.md 5.5 / 5.9, "super larger battlemaps") a made battle map's size, percent of its
        // borrowed map's (mapgrow=, 100-200; 100 as before): every made map that much larger, or with mapscale=1 only
        // the sectors whose map is smaller than their share, as far as their share (up to this). Made maps only (lands=1-4)
        int mapGrow = 100;
        // (round 640, docs/PROCEDURAL-MAPS.md, the owner: "fully procedural battlemaps ... procedural would be default")
        // lands=5: each battle map made wholly from the seed (core/ProcMap), nothing of the original's kept but its
        // size, entry points and sites. landmatch= (war map, a made earth; 1 the default): its hills, coast and sea
        // taken from the war map's own earth under the sector, so the two look alike; 0 from the seed alone.
        // mapgen= the generator's version the line was made with (procmap::Version; 0 not given: the current one)
        int landMatch = 1;
        int mapGen = 0;
        // (round 648, docs/PROCEDURAL-MAPS.md phase 13: "Make this sector again" with a sub-seed) sectorseed=N:S,...: a
        // procedural sector's battle map made from sub-seed S (1-999) of its own seed, so one sector's map can be made
        // again without touching the earth or the other sectors; empty (the default) every sector its own seed
        std::string sectorSeeds;
        // (round 611, TASKLIST A6f, the owner: "generated railways will become a part of the seed") (war map, a made earth)
        // rails=N: N percent of the links between two land sectors carry a railway (railways::Linked), laid on both
        // sectors' battle maps toward each other; 0 (the default) none, so every line plays as it did
        int rails = 0;
        // (round 574, V034-PLAN.md 5.10) (battle) carry=F:B: the attackers' land groups start the battle aboard their own
        // Flying Machines (F battle units each) and Ironclads (B each); 0 that carrier carries nothing. Off (0:0) as before
        int carryFliers = 0, carryBoats = 0;
        std::string moves;      // (round 374) the earth editor's moved points ("3:640:1200,..."; warmap::ParseMoves)
        // (round 378, docs/FRACTALS.md) a fractal template laid over the earth (its name; empty none), how strongly
        // (1-100; 0 the default, 50) and for what (0 raises land, 1 cuts sea, 2 bends the borders)
        std::string fractal;
        int fractalPower = 0, fractalUse = 0;
        std::string cut;        // (round 379, the war map editor) the points cut ("3,7")
        std::string grow;       // (round 382) sectors grown or shrunk ("3:150,7:60"; warmap::ParseGrow)
        int landPull = 0;       // (round 383) the land's height setting each sector's pull, 0-100
        // (round 561, V034-PLAN.md 5.6, the owner: "vector points ... and becomes part of the seed as always") (battle) the
        // roads and railways drawn on its battle map, each path "kind:curves:width:sx0:sy0:sx1:sy1:x:y:x:y..." (the
        // stretch of the map's own it's laid from, then its points, in the ground picture), paths joined by commas
        std::string roads;
        // (round 562, V034-PLAN.md 5.5, the owner: "the ability to use a battle map as the starting level or entry point
        // to a game rather than the warmap, then return to the warmap") (war map) the battle the game opens on, before
        // the war map: 0 none (as before), -1 the player's home attacked (opening=home), -2 the front, the player
        // attacking the other side's sector nearest its own (opening=front), 1-50 that sector (held by the player:
        // attacked; else attacked by the player). Its battle made as a battle skirmish's (base=, size, the seed)
        int opening = 0;
        // (round 563, the owner: "adjust strength from neutral 0 to 100% green or -100% red ... on the main menu") (war map)
        // sectors' leans set by hand, "sector:percent,..." (100 the Humans' firmly, -100 the Martians', 0 no one's; under
        // 16 either way no one's), over the balance's draw; the homes keep theirs. Empty: as before
        std::string leans;
        // (round 569, V034-PLAN.md 5.7, "the homes' own strength") each home's garrison in percent of the usual, the
        // Humans' then the Martians' (homestrength=H:M, 25-300; 100 as before): its forces scaled, under 60 a base, not a
        // fortress, under 35 an outpost
        int homeStrength[2] = { 100, 100 };
        std::string tint;       // (round 527, V034-PLAN.md 3.3b) the colour brush's circles ("x:y:r:RRGGBB,..."; warmap::ParseTints)
        std::string paint;      // (round 404) the sea and land brush's circles ("x:y:r:land,..."; warmap::ParsePaints)
        int shape = 0;          // (round 393) 1: the land and sectors taken from the original's war map (shape=original)
        std::string edges;      // (round 390) borders' own roughness ("3:7:90,2:5:0"; warmap::ParseEdges)
        std::string realAt;     // (round 532) a real earth's middle, "lon:lat" in degrees (east and north positive)
        // (round 567, V034-PLAN.md 5.9) 1: the borrowed battle maps dealt by size, each sector a map in proportion to its
        // size on the war map (mapscale=1); 0: dealt as before
        int mapScale = 0;
        int realScale = 0;      // (round 532) a real earth's scale, percent of the original's (0: 100)
        std::string real;       // (round 530, V034-PLAN 3.5) a real earth: its heights file's name (Multiverse\Real\<name>.asc)
        std::string drawn;      // (round 451) an earth drawn by hand: its picture's name (Multiverse\Drawn\<name>.png)
        // (round 453, the owner: "the HQ or home base can be anywhere, you should be able to place it ... per sector")
        // each side's home sector put by hand (homes=H:M, the Humans' first); 0: the generator's choice
        int humanHome = 0, martianHome = 0;
        // (round 478, a battle's) builders=: the percent of drawn builder types kept (0-100; OldBuilders as before).
        // attackunits= / defendunits=: each unit type's choice for that side's force, "type:count,..." by the type's
        // first generation (the seed's draws upgrade it): 0 never, 1-99 exactly that many objects (counters); a type
        // not named is drawn from the seed as before. A list may name both factions' types: each side takes its own
        int builders = OldBuilders;
        std::string attackUnits, defendUnits;
        bool OldForces() const { return attack == OldAttack && garrison == OldGarrison; }
        bool Multiverse() const { return kind == Kind::WarMap && sectors != 0; }
    };

    // (round 563) leans= read ("7:100,12:-50": each sector 1-MaxSectors, its percent -100 to 100; the last of a sector
    // kept) and written back in the sectors' order
    std::map<int, int> ParseLeans(const std::string& text);
    std::string LeansText(const std::map<int, int>& leans);
    // (round 648) sectorseed= read ("4:2,7:15": each sector 1-MaxSectors, its sub-seed 1-999; 0 or out of range left
    // out, the last of a sector kept) and written back in the sectors' order; a sector's sub-seed (0 none), and the
    // seed its procedural map is made from: the sector's own seed as before with 0, else a new one mixed from both
    std::map<int, int> ParseSectorSeeds(const std::string& text);
    std::string SectorSeedsText(const std::map<int, int>& seeds);
    int SectorSubSeed(const Settings& s, int sector);
    uint64_t WithSubSeed(uint64_t sectorSeed, int sub);

    // The seed's stream for one setting: splitmix64 over the seed and the name's FNV-1a hash
    class Stream
    {
    public:
        Stream(uint64_t seed, const char* name);
        uint64_t Next();
        int Below(int n);                      // 0 to n-1
        int Between(int lo, int hi) { return lo + Below(hi - lo + 1); }
    private:
        uint64_t state;
    };

    // Every -1 drawn, in the documented order (SKIRMISH.md "The draws"); `neighbours` gives a sector's neighbours
    template <class Neighbours> Settings Resolve(Settings s, Neighbours neighbours);

    // The seed as a code of 13 characters in four groups (Crockford's base 32: no I, L, O or U), and back
    std::string Code(uint64_t seed);
    std::optional<uint64_t> ParseCode(const std::string& text);
    // A new seed from the clock and a counter (the player's Random)
    uint64_t FreshSeed();
    // The game's random numbers for the skirmish (srand), from the seed
    uint32_t GameSeed(uint64_t seed);

    // The settings as one line of text ("v1 seed=... kind=battle faction=0 ..."), for the record and the history,
    // and back
    // (update 355) `all`: attack= and garrison= written even at their v1 values (the menu's own line keeps them)
    std::string Describe(const Settings& s, bool all = false);
    // (round 478) attackunits= / defendunits= read and written: type to its count (0 never), in type order
    std::map<int, int> UnitChoices(const std::string& text);
    std::string UnitChoicesText(const std::map<int, int>& choices);
    constexpr int MostOfAType = 99;
    std::optional<Settings> Parse(const std::string& line);

    // ---- the draws ----
    template <class Neighbours> Settings Resolve(Settings s, Neighbours neighbours)
    {
        const uint64_t k = s.seed;
        if (s.faction < 0) s.faction = Stream(k, "faction").Below(2);
        // (round 450) the enemy of the player's own faction only when asked for (civil=1); left to the seed, the other
        // faction, as every seed before played it
        if (s.civilWar < 0 || s.kind != Kind::Battle) s.civilWar = 0;   // (a battle's only: the war map kinds start the regular campaign)
        if (s.defends < 0) s.defends = Stream(k, "defends").Below(2);
        if (s.sector < 0) s.sector = Stream(k, "sector").Between(1, 30);
        // (update 324, wave 1) a fixed neighbour that isn't one (a line kept from another sector) is drawn again
        if (s.from >= 0)
        {
            const std::vector<int> n = neighbours(s.sector);
            if (std::find(n.begin(), n.end(), s.from) == n.end()) s.from = -1;
        }
        if (s.from < 0)
        {
            const std::vector<int> n = neighbours(s.sector);
            s.from = n.empty() ? 0 : n[size_t(Stream(k, "from").Below(int(n.size())))];
        }
        if (s.hour < 0) s.hour = Stream(k, "hour").Below(24);
        if (s.size < 0) s.size = Stream(k, "size").Below(3);
        if (s.base < 0) s.base = Stream(k, "base").Below(3);
        if (s.generation[0] < 0) s.generation[0] = Stream(k, "gen0").Between(1, 3);
        if (s.generation[1] < 0) s.generation[1] = Stream(k, "gen1").Between(1, 3);
        if (s.balance < 0) s.balance = Stream(k, "balance").Below(4);
        if (s.kind == Kind::WarMap && s.sectors < 0) s.sectors = Stream(k, "sectors").Between(MinSectors, OriginalMostSectors);
        if (s.perObject < 0 || s.perObject > 256) s.perObject = 0;
        return s;
    }
}
