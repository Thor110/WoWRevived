// (round 369, the owner: "procedurally generating different earths from the multiverse in essence"; docs/MULTIVERSE.md)
// A Multiverse game's earth made active: its geography for the war map (warmap::SetGeography), its pictures painted
// with the game's own colours in place of the British Isles' (the map, its sector map, the mini-map, the mini-map's
// sectors and their highlights, CHI), and its sectors' names in place of TEXT.ojd's. Its saves: GameSave\Multiverse.nnn,
// the settings line beside each (.multiverse), and the README.txt that says what each save folder is for.
#include "frontend/FrontEnd.h"

#include <cctype>
#include <algorithm>
#include <array>
#include <cmath>
#include <fstream>

#include <SDL3/SDL_log.h>

#include "core/Bmp.h"
#include "core/Campaign.h"
#include <cstdlib>
#include "core/FileBytes.h"
#include "core/ProcMap.h"
#include "core/SaveGame.h"
#include "warmap/SkirmishStart.h"
#include "warmap/Generate.h"
#include "warmap/EarthPaint.h"
#include "warmap/WarMapData.h"

namespace wow
{
    namespace
    {
        constexpr int MapGType = warmap::MapGType, SectorMapGType = warmap::SectorMapGType;
        constexpr int MiniGType = warmap::MiniMapGType, MiniHiGType = warmap::MiniMapHighlightGType, MiniSectorGType = warmap::MiniSectorGType;
        constexpr int ChiGType = 0x84;
        constexpr int MiniW = 100, MiniH = 170;

        double Luminance(uint32_t c) { return 0.299 * ((c >> 16) & 0xFF) + 0.587 * ((c >> 8) & 0xFF) + 0.114 * (c & 0xFF); }

        // the colours a part of the original's map is painted with (its land, or its sea), darkest first: its `most`
        // commonest (so a few odd colours, the coasts' and the towns', don't band it)
        std::vector<uint8_t> Ramp(const IndexedImage& map, const IndexedImage& sectors, bool land, const uint32_t* colours, size_t most)
        {
            std::array<uint64_t, 256> count{};
            uint64_t total = 0;
            const size_t n = std::min(map.pixels.size(), sectors.pixels.size());
            for (size_t i = 0; i < n; i++)
            {
                const int v = sectors.pixels[i];
                if (land ? (v >= 1 && v <= 30) : v == 0) { count[map.pixels[i]]++; total++; }
            }
            std::vector<uint8_t> ramp;
            for (int i = 0; i < 256; i++) if (total && count[size_t(i)] * 500 >= total) ramp.push_back(uint8_t(i));
            std::stable_sort(ramp.begin(), ramp.end(), [&](uint8_t a, uint8_t b) { return count[a] > count[b]; });
            if (ramp.size() > most) ramp.resize(most);
            if (ramp.empty()) for (int i = 1; i < 256; i++) ramp.push_back(uint8_t(i));
            std::stable_sort(ramp.begin(), ramp.end(), [&](uint8_t a, uint8_t b) { return Luminance(colours[a]) < Luminance(colours[b]); });
            return ramp;
        }

        uint8_t Pick(const std::vector<uint8_t>& ramp, double t)
        {
            const int i = std::clamp(int(t * double(ramp.size())), 0, int(ramp.size()) - 1);
            return ramp[size_t(i)];
        }

        double Grain(int x, int y)
        {
            uint32_t h = uint32_t(x) * 374761393u + uint32_t(y) * 668265263u;
            h = (h ^ (h >> 13)) * 1274126177u;
            return double((h ^ (h >> 16)) & 0xFFFF) / 65535.0 * 2.0 - 1.0;
        }

        // smooth noise from Grain's lattice every 48 pixels, -1 to 1 (for the patches' seams)
        double Smooth(int x, int y, int salt)
        {
            const int gx = x / 48, gy = y / 48;
            const double fx = (x % 48) / 48.0, fy = (y % 48) / 48.0;
            const double sx = fx * fx * (3 - 2 * fx), sy = fy * fy * (3 - 2 * fy);
            const double a = Grain(gx + salt, gy), b = Grain(gx + 1 + salt, gy), c = Grain(gx + salt, gy + 1), d = Grain(gx + 1 + salt, gy + 1);
            return (a + (b - a) * sx) + ((c + (d - c) * sx) - (a + (b - a) * sx)) * sy;
        }

        constexpr int PaddedWidth = 1921, PaddedHeight = 1081;     // (round 614) the war map's pictures at least this
        std::map<std::pair<int, int>, IndexedImage> Paint(Resources& res, const warmap::Geography& g, int look, const warmap::ReliefLook& reliefLook = {})
        {
            std::map<std::pair<int, int>, IndexedImage> out;
            const int W = g.width, H = g.height;     // (round 371: an earth's own canvas)
            const IndexedImage* om = res.GetFrame(MapGType);
            const IndexedImage* os = res.GetFrame(SectorMapGType);
            const ShadeTable* shade = res.ShadeFor(MapGType);
            std::vector<uint8_t> landRamp, seaRamp;
            if (om && os && shade)
            {
                landRamp = Ramp(*om, *os, true, shade->Level(warmap::NormalLevel), 14);
                seaRamp = Ramp(*om, *os, false, shade->Level(warmap::NormalLevel), 4);
            }
            if (landRamp.empty()) for (int i = 1; i < 256; i++) landRamp.push_back(uint8_t(i));
            const bool layered = look == 1;
            if (seaRamp.empty()) seaRamp = landRamp;
            uint8_t highlight = 255;
            if (const IndexedImage* f = res.GetFrame(MiniSectorGType, 1))
                for (uint8_t p : f->pixels) if (p) { highlight = p; break; }

            // the map: (round 369, the owner: "look better with patterns") the side's own map's ground copied in
            // patches, its land onto the earth's land and its sea onto the sea: each block of the earth takes a block
            // of the original that is all land (or all sea), chosen by the earth's line, and the seams between blocks
            // wander by a few pixels, so the fields, hills, rocks and waves are the game's own (a Martian's red rock,
            // a Human's fields). Where the original's pixel isn't its land (a lake, a coast), the colours of its
            // land lit by the relief, as before
            IndexedImage map{ W, H, std::vector<uint8_t>(size_t(W) * H) };
            auto relief = [&](int x, int y) { x = std::clamp(x, 0, W - 1); y = std::clamp(y, 0, H - 1); return double(g.relief[size_t(y) * W + size_t(x)]); };
            constexpr int Block = 192;
            // the sea's own colours (its commonest), so a block of "sea" isn't Ireland or France, which the
            // original's sector map leaves as sea too
            std::array<bool, 256> seaColour{};
            if (om && os)
            {
                std::array<uint64_t, 256> count{};
                uint64_t total = 0;
                for (size_t i = 0; i < std::min(om->pixels.size(), os->pixels.size()); i++)
                    if (os->pixels[i] == 0) { count[om->pixels[i]]++; total++; }
                std::vector<int> order(256);
                for (int i = 0; i < 256; i++) order[size_t(i)] = i;
                std::stable_sort(order.begin(), order.end(), [&](int a, int b) { return count[size_t(a)] > count[size_t(b)]; });
                uint64_t covered = 0;
                for (int i : order) { if (covered * 100 >= total * 80) break; seaColour[size_t(i)] = true; covered += count[size_t(i)]; }
            }
            std::vector<std::pair<int, int>> landBlocks, seaBlocks;
            if (om && os && om->width == os->width && om->height == os->height)
                for (int by = 0; by + Block <= os->height; by += Block / 4)
                    for (int bx = 0; bx + Block <= os->width; bx += Block / 4)
                    {
                        int landHits = 0, seaHits = 0, n = 0;
                        for (int sy = 0; sy < Block; sy += 8)
                            for (int sx = 0; sx < Block; sx += 8, n++)
                            {
                                const int v = os->pixels[size_t(by + sy) * size_t(os->width) + size_t(bx + sx)];
                                if (v >= 1) landHits++;     // (a border line is land in the picture)
                                else if (v == 0 && seaColour[om->pixels[size_t(by + sy) * size_t(om->width) + size_t(bx + sx)]]) seaHits++;
                            }
                        if (landHits == n) landBlocks.push_back({ bx, by });
                        if (seaHits == n) seaBlocks.push_back({ bx, by });
                    }
            // the land's blocks in order of their darkness (the original's hills and mountains are its darker, more
            // broken ground), so the earth's high ground takes hill country and its lowland the plains
            if (om && shade)
            {
                const uint32_t* c = shade->Level(warmap::NormalLevel);
                auto bright = [&](std::pair<int, int> b) {
                    double sum = 0;
                    for (int sy = 0; sy < Block; sy += 6)
                        for (int sx = 0; sx < Block; sx += 6) sum += Luminance(c[om->pixels[size_t(b.second + sy) * size_t(om->width) + size_t(b.first + sx)]]);
                    return sum;
                };
                std::vector<std::pair<double, std::pair<int, int>>> ranked;
                for (const auto& b : landBlocks) ranked.push_back({ -bright(b), b });
                std::stable_sort(ranked.begin(), ranked.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
                landBlocks.clear();
                for (const auto& r : ranked) landBlocks.push_back(r.second);      // (brightest first: the low ground)
            }
            uint64_t earthHash = 1469598103934665603ull;
            for (char c : g.line) earthHash = (earthHash ^ uint8_t(c)) * 1099511628211ull;
            auto pickBlock = [&](const std::vector<std::pair<int, int>>& from, int bx, int by, uint64_t salt, bool land) {
                uint64_t h = earthHash ^ salt ^ (uint64_t(uint32_t(bx)) << 32) ^ uint64_t(uint32_t(by)) * 0x9E3779B97F4A7C15ull;
                h ^= h >> 31; h *= 0xBF58476D1CE4E5B9ull; h ^= h >> 29;
                if (!land) return from[size_t(h % from.size())];
                // by the block's height: a band of the ordered blocks about its place, one of them by the hash
                const double t = relief(bx * Block + Block / 2, by * Block + Block / 2) / 255.0;
                const double n = double(from.size());
                const int centre = int(std::clamp(t * 1.4, 0.0, 1.0) * (n - 1)), band = std::max(1, int(n * 0.12));
                const int at = std::clamp(centre - band / 2 + int(h % uint64_t(band)), 0, int(n) - 1);
                return from[size_t(at)];
            };
            for (int y = 0; y < H; y++)
                for (int x = 0; x < W; x++)
                {
                    const size_t i = size_t(y) * W + size_t(x);
                    const bool land = g.labels[i] != 0;
                    if (layered)
                    {
                        // (round 379, the owner: "simpler layered map and colour rules") the land in bands by its
                        // height, each band a step along the side's own land colours, lit from the north west, a
                        // darker line where one band meets the next; the sea in three bands by its depth
                        const double grain = Grain(x, y);
                        if (!land)
                        {
                            const int band = std::min(2, int(std::min(relief(x, y), 89.0) / 30.0));
                            map.pixels[i] = Pick(seaRamp, 0.8 - band * 0.22 + grain * 0.02);
                            continue;
                        }
                        // the earth's own borders, dark (the sector map's lines, 32 and up)
                        if (g.sectorMap[i] > g.borderBase) { map.pixels[i] = Pick(landRamp, 0.02); continue; }
                        constexpr int Bands = 6;
                        auto bandAt = [&](int xx, int yy) { return std::min(Bands - 1, int(relief(xx, yy) * Bands / 256.0)); };
                        const int band = bandAt(x, y);
                        const bool edge = bandAt(x + 2, y) != band || bandAt(x, y + 2) != band;
                        const double light = (relief(x - 3, y - 3) - relief(x + 3, y + 3)) * 0.004;
                        map.pixels[i] = Pick(landRamp, std::clamp(0.3 + band * 0.12 + light + grain * 0.03 - (edge ? 0.12 : 0.0), 0.0, 1.0));
                        continue;
                    }
                    const std::vector<std::pair<int, int>>& blocks = land ? landBlocks : seaBlocks;
                    if (!blocks.empty())
                    {
                        // the seams wander: the block a pixel takes from is found a few pixels off, by its grain
                        const int jx = x + int(Smooth(x, y, 911) * 28.0), jy = y + int(Smooth(x, y, 377) * 28.0);
                        const int bx = std::max(0, jx) / Block, by = std::max(0, jy) / Block;
                        const auto [sx, sy] = pickBlock(blocks, bx, by, land ? 0x1A4Dull : 0x5EAull, land);
                        const int ox = sx + std::clamp(x - bx * Block, 0, Block - 1), oy = sy + std::clamp(y - by * Block, 0, Block - 1);
                        const size_t o = size_t(oy) * size_t(om->width) + size_t(ox);
                        const int v = os->pixels[o];
                        if (land ? v >= 1 : v == 0 && seaColour[om->pixels[o]]) { map.pixels[i] = om->pixels[o]; continue; }
                    }
                    const double grain = Grain(x, y);
                    if (!land)
                    {
                        const double depth = std::min(relief(x, y), 90.0) / 90.0;
                        map.pixels[i] = Pick(seaRamp, 0.85 - depth * 0.6 + grain * 0.04);
                    }
                    else
                    {
                        const double r = relief(x, y);
                        const double slope = (relief(x + 2, y) - relief(x - 2, y)) + (relief(x, y + 2) - relief(x, y - 2));
                        map.pixels[i] = Pick(landRamp, 0.5 - slope * 0.006 + (r / 255.0 - 0.4) * 0.3 + grain * 0.07);
                    }
                }
            // (round 524, V034-PLAN.md 3.1a) look 2: the picture painted from the earth's relief in one piece
            // (warmap/EarthPaint), the side's own measured colours shaded by the hills, the sea by its depth
            if (look == 2 && om && os && shade)
            {
                auto colours = warmap::MeasureColours(*om, *os, shade->Level(warmap::NormalLevel));
                // (round 526, 3.3a) the side's colours file, the player's or a mod's, over the measured
                if (!reliefLook.coloursText.empty())
                    if (const std::string why = warmap::ApplyColoursText(colours, reliefLook.coloursText); !why.empty())
                        SDL_Log("Earth: the colours file: %s", why.c_str());
                map.pixels = warmap::PaintRelief(g, colours, reliefLook);
            }
            out[{ MapGType, 0 }] = std::move(map);
            out[{ SectorMapGType, 0 }] = IndexedImage{ W, H, g.sectorMap };

            // the mini-map, a fifteenth of the map: its picture with the borders and coasts drawn darkest, and its
            // sector map (the sectors only)
            IndexedImage mini{ MiniW, MiniH, std::vector<uint8_t>(size_t(MiniW) * MiniH) };
            IndexedImage miniHi{ MiniW, MiniH, std::vector<uint8_t>(size_t(MiniW) * MiniH) };
            const IndexedImage& big = out[{ MapGType, 0 }];
            for (int y = 0; y < MiniH; y++)
                for (int x = 0; x < MiniW; x++)
                {
                    // (round 371) the whole earth in the box, its shape kept; around it, open sea
                    const int sx = int((x - g.miniX + 0.5) * g.miniScale), sy = int((y - g.miniY + 0.5) * g.miniScale);
                    const size_t to = size_t(y) * MiniW + size_t(x);
                    if (sx < 0 || sy < 0 || sx >= W || sy >= H) { mini.pixels[to] = Pick(seaRamp, 0.6); miniHi.pixels[to] = 0; continue; }
                    const size_t from = size_t(sy) * W + size_t(sx);
                    mini.pixels[to] = big.pixels[from];
                    miniHi.pixels[to] = g.labels[from];
                }
            for (int y = 0; y < MiniH; y++)
                for (int x = 0; x < MiniW; x++)
                {
                    const size_t i = size_t(y) * MiniW + size_t(x);
                    const int l = miniHi.pixels[i];
                    if (!l) continue;
                    const bool edge = (x + 1 < MiniW && miniHi.pixels[i + 1] != l) || (y + 1 < MiniH && miniHi.pixels[i + MiniW] != l);
                    if (edge) mini.pixels[i] = landRamp.front();
                }
            // each sector's highlight on the mini-map (HSECTOR.SPR's frames): its outline, the rest clear
            for (int s = 0; s <= std::max(warmap::SectorCount, g.count); s++)     // (round 492: an earth of more, each its own)
            {
                IndexedImage f{ MiniW, MiniH, std::vector<uint8_t>(size_t(MiniW) * MiniH, 0) };
                if (s >= 1 && s <= g.count)
                    for (int y = 0; y < MiniH; y++)
                        for (int x = 0; x < MiniW; x++)
                        {
                            const size_t i = size_t(y) * MiniW + size_t(x);
                            if (miniHi.pixels[i] != s) continue;
                            const bool edge = x == 0 || y == 0 || x + 1 == MiniW || y + 1 == MiniH || miniHi.pixels[i - 1] != s ||
                                              miniHi.pixels[i + 1] != s || miniHi.pixels[i - MiniW] != s || miniHi.pixels[i + MiniW] != s;
                            if (edge) f.pixels[i] = highlight;
                        }
                out[{ MiniSectorGType, s }] = std::move(f);
            }
            out[{ MiniGType, 0 }] = std::move(mini);
            out[{ MiniHiGType, 0 }] = std::move(miniHi);

            // CHI.SPR: the sector at a cell's corner where a 32 x 32 counter from it lies wholly in that sector
            IndexedImage chi{ W, H, std::vector<uint8_t>(size_t(W) * H, 0) };
            auto value = [&](int x, int y) { return x < W && y < H ? int(g.sectorMap[size_t(y) * W + size_t(x)]) : 0; };
            for (int y = 0; y < H; y++)
                for (int x = 0; x < W; x++)
                {
                    const int s = value(x + 16, y + 16);
                    if (s < 1 || s > g.count) continue;
                    if (value(x + 2, y + 2) == s && value(x + 30, y + 2) == s && value(x + 2, y + 30) == s && value(x + 30, y + 30) == s)
                        chi.pixels[size_t(y) * W + size_t(x)] = uint8_t(s);
                }
            out[{ ChiGType, 0 }] = std::move(chi);
            // (round 614, the owner: "make sure the background of the warmap is always 1081 wide to ensure we can smoothly
            // scroll around the warmap at full resolution in both the original and the new engines") the pictures at
            // least WoWRevived's extended size, 1921 wide (a 1920 view and one to scroll) and 1081 high, the earth at
            // the top left as the extended pictures keep the original, open sea added right and below: so sectors,
            // counters and saves need no shifting, and a dumped mod's pictures suit the original with WoWRevived too
            auto pad = [](IndexedImage& im, bool sea) {
                const int w = std::max(im.width, PaddedWidth), h = std::max(im.height, PaddedHeight);
                if (w == im.width && h == im.height) return;
                uint8_t fill = 0;
                if (sea && im.width > 0 && im.height > 0)
                {
                    // the commonest pixel of its right and bottom edges (the open sea at the earth's edge)
                    std::array<int, 256> n{};
                    for (int y = 0; y < im.height; y++) n[im.pixels[size_t(y) * size_t(im.width) + size_t(im.width - 1)]]++;
                    for (int x = 0; x < im.width; x++) n[im.pixels[size_t(im.height - 1) * size_t(im.width) + size_t(x)]]++;
                    fill = uint8_t(std::max_element(n.begin(), n.end()) - n.begin());
                }
                std::vector<uint8_t> px(size_t(w) * size_t(h), fill);
                for (int y = 0; y < im.height; y++)
                    std::copy_n(im.pixels.begin() + std::ptrdiff_t(size_t(y) * size_t(im.width)), im.width, px.begin() + std::ptrdiff_t(size_t(y) * size_t(w)));
                im = IndexedImage{ w, h, std::move(px) };
            };
            pad(out[{ MapGType, 0 }], true);
            pad(out[{ SectorMapGType, 0 }], false);     // (0 the sea, as the weather reads it)
            pad(out[{ ChiGType, 0 }], false);
            return out;
        }

        constexpr const char* GameSaveReadme =
            "WoW Engine - the GameSave folder\r\n"
            "================================\r\n"
            "\r\n"
            "Saves that only WoW Engine loads: the original game, and WoWRevived, can't play them. Today that's the\r\n"
            "Multiverse games (Multiverse.001 on): a war map on an earth made from a seed, whose settings line is kept\r\n"
            "beside each save (Multiverse.001.multiverse), so the same earth is made again when the save is loaded.\r\n"
            "\r\n"
            "The saves the original game reads are in SaveGame, beside this folder (its README.txt says which).\r\n"
            "Copy a save together with the files of the same name beside it.\r\n";

        constexpr const char* SaveGameReadme =
            "WoW Engine - the SaveGame folder\r\n"
            "================================\r\n"
            "\r\n"
            "The original game's saves: Human.001-005 and Martian.001-005 (and more, from WoW Engine's further pages)\r\n"
            "load in the original game, in WoWRevived and in WoW Engine alike.\r\n"
            "\r\n"
            "WoW Engine also keeps here, under names the original never reads, saves it alone plays: the civil wars\r\n"
            "(HumanCW.nnn, MartianCW.nnn), the custom campaigns (Custom.nnn) and network matches (Network.nnn). Files\r\n"
            "beside a save with its name and more (.rules, .colours, .bridges, .campaign) are WoW Engine's notes on it;\r\n"
            "the original ignores them.\r\n"
            "\r\n"
            "Saves only WoW Engine loads, of its newer modes (the Multiverse), are in GameSave beside this folder.\r\n";
    }

    // (round 379) whether a Multiverse earth is painted in layers by height for this side ([Modern] "Layered war map,
    // Humans" / "... Martians"; the Martians' on by default, as their blocks of red rock came out muddy)
    // (round 525, 3.1b) how the relief look is painted: [Modern] "Rivers on made earths" (0 none)
    warmap::ReliefLook FrontEnd::ReliefLookOf(const std::string& line) const
    {
        warmap::ReliefLook look;
        std::optional<skirmish::Settings> parsed = skirmish::Parse(line);
        if (parsed) look.tints = warmap::ParseTints(parsed->tint);     // (round 527)
        // (round 529, 3.2b) the Human map's grid (a line every so many degrees, 0 none), its folds and paper rows
        if (res.Human())
        {
            const int step = std::clamp(ini.GetInt("Modern", "Human map grid", 0), 0, 10);
            look.grid = step > 0;
            look.gridLook.step = step;
            look.gridLook.folds = std::clamp(ini.GetInt("Modern", "Human map grid folds", 100), 0, 400) / 100.0;
            look.gridLook.seed = parsed ? uint32_t(parsed->seed ^ (parsed->seed >> 32)) : 0;
            look.paperRows = ini.GetBool("Modern", "Human map paper rows", false);
        }
        else
        {
            // (round 531, 3.2c) the Martian map's weather (percent of the original's; 0 none)
            look.weather = std::clamp(ini.GetInt("Modern", "Martian map weather", 0), 0, 200) / 100.0;
            look.weatherSeed = parsed ? uint32_t(parsed->seed ^ (parsed->seed >> 32)) : 0;
        }
        look.riverArea = std::clamp(ini.GetInt("Modern", "Rivers on made earths", 0), 0, 1000000);
        // (round 644, docs/PROCEDURAL-MAPS.md phase 2) an earth whose procedural battle maps carry its rivers (lands=5,
        // landmatch=1, mapgen=5 or later) shows those rivers, unless the setting asks for others
        if (parsed && parsed->lands == skirmish::ProceduralLands && parsed->landMatch && look.riverArea == 0 &&
            (parsed->mapGen ? parsed->mapGen : procmap::Version) >= 5)
        {
            look.riverArea = -1;
            look.capitalRiver = (parsed->mapGen ? parsed->mapGen : procmap::Version) >= 12;      // (round 656)
        }
        // (round 645) its towns and roads, (round 646) its land cover and (round 647) its railways, whatever the rivers'
        // setting (the battle maps lay them all the same)
        if (parsed && parsed->lands == skirmish::ProceduralLands && parsed->landMatch)
        {
            const int version = parsed->mapGen ? parsed->mapGen : procmap::Version;
            look.towns = version >= 6;
            look.cover = version >= 7;
            if (version >= 8) { look.railPercent = parsed->rails; look.railSeed = parsed->seed; }
        }
        // (round 526, 3.3a) the look's own settings, in hundredths, and the side's colours file
        look.light = std::clamp(ini.GetInt("Modern", "Relief light", 100), 0, 300) / 100.0;
        look.heightTint = std::clamp(ini.GetInt("Modern", "Relief height colours", 100), 0, 300) / 100.0;
        look.dither = std::clamp(ini.GetInt("Modern", "Relief dither", 100), 0, 300) / 100.0;
        look.shallows = std::clamp(ini.GetInt("Modern", "Relief shallows", 90), 1, 255);
        if (auto path = files.Resolve(std::string("Multiverse\\Colours\\") + (res.Human() ? "Humans" : "Martians") + ".txt"))
            look.coloursText = ReadFileText(*path);
        return look;
    }

    // (round 524) 2: painted from the relief in one piece (warmap/EarthPaint, V034-PLAN.md 3.1a)
    int FrontEnd::LayeredLook() const
    {
        return std::clamp(res.Human() ? ini.GetInt("Modern", "Layered war map, Humans", 2) : ini.GetInt("Modern", "Layered war map, Martians", 2), 0, 2);
    }

    // (round 379, the war map editor) the earth painted as the war map shows it, the side's own way, as colours
    std::vector<uint32_t> FrontEnd::PaintedEarth(const warmap::Geography& g, const std::string& line)
    {
        std::vector<uint32_t> out;
        ActivateEarth(std::nullopt);         // (the game's own pictures, to paint with)
        res.LoadShadeGroup(warmap::PaletteGroup);
        if (const ShadeTable* shade = res.ShadeFor(MapGType))
        {
            auto pictures = Paint(res, g, LayeredLook(), ReliefLookOf(line.empty() ? g.line : line));
            const IndexedImage& m = pictures[{ MapGType, 0 }];
            const uint32_t* pal = shade->Level(warmap::NormalLevel);
            out.resize(m.pixels.size());
            for (size_t i = 0; i < out.size(); i++) out[i] = 0xFF000000u | pal[m.pixels[i]];
        }
        loadedGroup = -1;
        return out;
    }

    bool FrontEnd::MoveOriginalHomes(int human, int martian)
    {
        auto g = warmap::OriginalWithHomes(human ? human : 30, martian ? martian : 3);
        if (!g) return false;
        warmap::SetGeography(g);
        activeEarthLine = g->line;      // (so the next game on the original's earth puts it back: ActivateEarth)
        SDL_Log("The original's earth with its homes moved: the Humans' %d, the Martians' %d", g->humanHome, g->martianHome);
        return true;
    }

    void FrontEnd::ActivateEarth(const std::optional<skirmish::Settings>& s)
    {
        KeepOriginalShape();    // (round 393: while the original's pictures are still the ones in use)
        if (!s || !s->Multiverse())
        {
            if (activeEarthLine.empty()) return;
            warmap::SetGeography(nullptr);
            res.SetGenerated({});
            res.ClearGeneratedFiles();
            res.SetStringOverrides({});
            activeEarthLine.clear();
            SDL_Log("Multiverse: the original's earth again");
            return;
        }
        const std::string line = skirmish::Describe(*s);
        if (line == activeEarthLine) return;
        const auto started = SDL_GetTicks();
        res.SetGenerated({});       // (the original's pictures, to take the colours from)
        res.ClearGeneratedFiles();  // (another earth's battle maps)
        std::shared_ptr<warmap::Geography> g = warmap::GenerateEarth(warmap::EarthOf(*s));
        g->line = line;
        res.LoadShadeGroup(warmap::PaletteGroup);
        auto pictures = Paint(res, *g, LayeredLook(), ReliefLookOf(line));
        loadedGroup = -1;           // (the screen's own group loaded again as it's next drawn)
        std::map<int, std::string> names;
        for (int sector = 1; sector <= g->count; sector++) names[warmap::NameText(sector)] = g->names[size_t(sector)];
        // (a developer's look: WOWENGINE_EARTH_PNG names a file the painted map is written to, in its colours)
        if (const char* png = std::getenv("WOWENGINE_EARTH_PNG"); png && *png)
            if (const ShadeTable* shade = res.ShadeFor(warmap::MapGType))
            {
                const IndexedImage& m = pictures[{ warmap::MapGType, 0 }];
                WriteIndexedPng(png, m.pixels.data(), m.width, m.height, shade->Level(warmap::NormalLevel), false);
            }
        res.SetGenerated(std::move(pictures));
        res.SetStringOverrides(std::move(names));
        warmap::SetGeography(g);
        activeEarthLine = line;
        SDL_Log("Multiverse: %d sectors made from %s in %u ms; homes %d (Humans) and %d (Martians)", g->count, skirmish::Code(s->seed).c_str(),
                unsigned(SDL_GetTicks() - started), g->humanHome, g->martianHome);
    }

    // (round 371, docs/MULTIVERSE.md) an earth's seed line, written to Multiverse\Seeds\<code>.txt in the main folder:
    // to keep, share, or put in a mod (the earth editor's Seed file row reads them back, a mod's too)
    bool FrontEnd::DumpEarthSeed(const skirmish::Settings& s, std::string& where)
    {
        const std::filesystem::path folder = files.Root() / "Multiverse" / "Seeds";
        std::error_code ec;
        std::filesystem::create_directories(folder, ec);
        const std::filesystem::path file = folder / (skirmish::Code(s.seed) + ".txt");
        const std::string line = skirmish::Describe(s) + "\r\n";
        where = file.string();
        if (!WriteSaveFile(file, std::vector<uint8_t>(line.begin(), line.end()))) { where = "can't write " + where; return false; }
        SDL_Log("Multiverse: the seed written to %s", where.c_str());
        return true;
    }

    // (round 371, the owner: "dump it as a mod and it would dump all the textures too") an earth as a mod in the Mods
    // folder: its mod.txt, its seed file (Multiverse\Seeds, so the earth editor finds it when the mod is on), and its
    // pictures as the side sees them and by sector (Multiverse\earth-*.png), to look at or paint over. The game's
    // own textures are the reskin dump's (Colours, See them on their models), too large to copy into every mod.
    bool FrontEnd::DumpEarthMod(const skirmish::Settings& s, std::string& where)
    {
        namespace fs = std::filesystem;
        const std::string code = skirmish::Code(s.seed), line = skirmish::Describe(s);
        const fs::path mod = files.Root() / "Mods" / ("Multiverse " + code);
        std::error_code ec;
        fs::create_directories(mod / "Multiverse" / "Seeds", ec);
        where = mod.string();
        {
            std::ofstream out(mod / "mod.txt", std::ios::binary);
            out << "name = Multiverse " << code << "\r\nabout = " << line << "\r\n";
            if (!out) { where = "can't write " + where; return false; }
        }
        {
            std::ofstream out(mod / "Multiverse" / "Seeds" / (code + ".txt"), std::ios::binary);
            out << line << "\r\n";
        }
        // (round 451) a drawn earth's picture goes with it, so the mod's earth is made the same anywhere
        if (!s.drawn.empty())
            if (auto drawing = files.Resolve("Multiverse\\Drawn\\" + s.drawn + ".png"))
            {
                fs::create_directories(mod / "Multiverse" / "Drawn", ec);
                fs::copy_file(*drawing, mod / "Multiverse" / "Drawn" / (s.drawn + ".png"), fs::copy_options::overwrite_existing, ec);
            }
        {
            std::ofstream out(mod / "README.txt", std::ios::binary);
            out << "WoW Engine - an earth of the Multiverse, as a mod\r\n=================================================\r\n\r\n"
                   "Written by the earth editor (Skirmish, Experimental: Multiverse, Earth). The earth is its seed line:\r\n\r\n    "
                << line << "\r\n\r\n"
                   "Multiverse\\Seeds\\" << code << ".txt holds it; with this mod on (Game Options, Mods) the earth editor's Seed file\r\n"
                   "row offers it. Multiverse\\earth-*.png are its war map as the Humans and the Martians see it, and its sectors:\r\n"
                   "to look at, or to paint over. The game's own textures, to reskin it, are the reskin dump's (Game Options,\r\n"
                   "Colours, See them on their models, Dump the game for reskinning; README-MODS.txt).\r\n";
        }
        // the earth, made here (the one the editor shows when it's this one), painted with each side's own map
        std::shared_ptr<const warmap::Geography> g = earthShownLine == line ? earthShown : nullptr;
        if (!g) { skirmish::Settings t = s; if (t.sectors < 0) t.sectors = 12; g = warmap::GenerateEarth(warmap::EarthOf(t)); }
        ActivateEarth(std::nullopt);         // (the game's own pictures, to paint with)
        res.LoadShadeGroup(warmap::PaletteGroup);
        if (const ShadeTable* shade = res.ShadeFor(MapGType))
        {
            auto pictures = Paint(res, *g, LayeredLook(), ReliefLookOf(line));
            const IndexedImage& m = pictures[{ MapGType, 0 }];
            WriteIndexedPng(mod / "Multiverse" / (res.Human() ? "earth-humans.png" : "earth-martians.png"), m.pixels.data(), m.width, m.height,
                            shade->Level(warmap::NormalLevel), false);
        }
        loadedGroup = -1;
        {
            std::vector<uint32_t> px(g->sectorMap.size());
            for (size_t i = 0; i < px.size(); i++)
            {
                const int v = g->sectorMap[i], l = g->labels[i];
                const uint32_t h = uint32_t(l) * 2654435761u;
                px[i] = v == 0 ? 0xFF0A1E46u : v > 31 ? 0xFF1A1A1Au
                                 : 0xFF000000u | ((((h >> 8) & 0x7F) + 80) << 16) | ((((h >> 16) & 0x7F) + 80) << 8) | (((h >> 24) & 0x7F) + 80);
            }
            WritePng(mod / "Multiverse" / "earth-sectors.png", px.data(), g->width, g->height);
        }
        SDL_Log("Multiverse: the earth written as a mod to %s", where.c_str());
        return true;
    }

    std::vector<int> FrontEnd::MultiverseSlots(bool mine) const
    {
        std::vector<int> slots;
        auto folder = files.Resolve("GameSave");
        if (!folder) return slots;
        const std::string prefix = "multiverse.";
        std::error_code ec;
        for (const auto& entry : std::filesystem::directory_iterator(*folder, ec))
        {
            std::string name = entry.path().filename().string();
            for (char& c : name) c = char(std::tolower(static_cast<unsigned char>(c)));
            if (name.size() != prefix.size() + 3 || name.compare(0, prefix.size(), prefix) != 0) continue;
            if (!std::all_of(name.begin() + long(prefix.size()), name.end(), [](char c) { return c >= '0' && c <= '9'; })) continue;
            const int slot = std::atoi(name.c_str() + prefix.size());
            if (slot < SaveSlot::First || slot > SaveSlot::Max || std::find(slots.begin(), slots.end(), slot) != slots.end()) continue;
            if (mine)
            {
                auto word = SaveSlot::CampaignWord(files, SaveSlot::MultiversePath(slot));
                if (!word) continue;
                if (!(*word & CampaignFlags::Martian) != res.Human()) continue;
            }
            slots.push_back(slot);
        }
        std::sort(slots.begin(), slots.end());
        return slots;
    }

    void FrontEnd::WriteSaveFolderReadmes() const
    {
        for (auto [folder, text] : { std::pair{ "GameSave", GameSaveReadme }, std::pair{ "SaveGame", SaveGameReadme } })
        {
            std::filesystem::path dir = files.Root() / folder;
            if (auto existing = files.Resolve(folder)) dir = *existing;
            std::error_code ec;
            std::filesystem::create_directories(dir, ec);
            const std::filesystem::path readme = dir / "README.txt";
            if (std::filesystem::exists(readme, ec)) continue;
            std::ofstream out(readme, std::ios::binary);
            out << text;
        }
    }
}
