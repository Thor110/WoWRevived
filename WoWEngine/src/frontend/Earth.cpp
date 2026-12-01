// (round 369, the owner: "procedurally generating different earths from the multiverse in essence"; docs/MULTIVERSE.md)
// A Multiverse game's earth made active: its geography for the war map (warmap::SetGeography), its pictures painted
// with the game's own colours in place of the British Isles' (the map, its sector map, the mini-map, the mini-map's
// sectors and their highlights, CHI), and its sectors' names in place of TEXT.ojd's. Its saves: GameSave\Multiverse.nnn,
// the settings line beside each (.multiverse), and the README.txt that says what each save folder is for.
#include "frontend/FrontEnd.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <fstream>

#include <SDL3/SDL_log.h>

#include "core/Bmp.h"
#include "core/Campaign.h"
#include <cstdlib>
#include "core/FileBytes.h"
#include "core/SaveGame.h"
#include "warmap/Generate.h"
#include "warmap/WarMapData.h"

namespace wow
{
    namespace
    {
        constexpr int MapGType = warmap::MapGType, SectorMapGType = warmap::SectorMapGType;
        constexpr int MiniGType = warmap::MiniMapGType, MiniHiGType = warmap::MiniMapHighlightGType, MiniSectorGType = warmap::MiniSectorGType;
        constexpr int ChiGType = 0x84;
        constexpr int MiniW = 100, MiniH = 170, MiniScale = 15;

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

        std::map<std::pair<int, int>, IndexedImage> Paint(Resources& res, const warmap::Geography& g)
        {
            std::map<std::pair<int, int>, IndexedImage> out;
            const int W = warmap::MapWidth, H = warmap::MapHeight;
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
            if (seaRamp.empty()) seaRamp = landRamp;
            uint8_t highlight = 255;
            if (const IndexedImage* f = res.GetFrame(MiniSectorGType, 1))
                for (uint8_t p : f->pixels) if (p) { highlight = p; break; }

            // the map: the land lit from the north-west by its relief, the sea darker as it deepens
            IndexedImage map{ W, H, std::vector<uint8_t>(size_t(W) * H) };
            auto relief = [&](int x, int y) { x = std::clamp(x, 0, W - 1); y = std::clamp(y, 0, H - 1); return double(g.relief[size_t(y) * W + size_t(x)]); };
            for (int y = 0; y < H; y++)
                for (int x = 0; x < W; x++)
                {
                    const size_t i = size_t(y) * W + size_t(x);
                    const double grain = Grain(x, y);
                    if (g.labels[i] == 0)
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
                    const int sx = std::min(W - 1, x * MiniScale + MiniScale / 2), sy = std::min(H - 1, y * MiniScale + MiniScale / 2);
                    const size_t from = size_t(sy) * W + size_t(sx), to = size_t(y) * MiniW + size_t(x);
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
            for (int s = 0; s <= warmap::SectorCount; s++)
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

    void FrontEnd::ActivateEarth(const std::optional<skirmish::Settings>& s)
    {
        if (!s || !s->Multiverse())
        {
            if (activeEarthLine.empty()) return;
            warmap::SetGeography(nullptr);
            res.SetGenerated({});
            res.SetStringOverrides({});
            activeEarthLine.clear();
            SDL_Log("Multiverse: the original's earth again");
            return;
        }
        const std::string line = skirmish::Describe(*s);
        if (line == activeEarthLine) return;
        const auto started = SDL_GetTicks();
        res.SetGenerated({});       // (the original's pictures, to take the colours from)
        std::shared_ptr<warmap::Geography> g = warmap::GenerateEarth(s->seed, s->sectors);
        g->line = line;
        res.LoadShadeGroup(warmap::PaletteGroup);
        auto pictures = Paint(res, *g);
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
