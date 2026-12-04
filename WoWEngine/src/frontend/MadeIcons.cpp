// (round 512, V034-PLAN.md 2.20) Icons made where the game's files have none (core/MadeIcon.h): for each side, a hidden
// battle made as the Colours page's model battle is (sector 12 at noon), each type without a Build List picture of its
// own set down in it, cut out, laid over the side's empty icon frame and written to Icons/Made as a PNG, with a sheet of
// them all. Run by --make-icons; drawn with [Modern] "Made icons" on.
#include "frontend/FrontEnd.h"
#include "frontend/Canvas.h"
#include "battlemap/BattleMap.h"
#include "core/Bmp.h"
#include "core/EngineText.h"
#include "core/MadeIcon.h"
#include "core/Skirmish.h"
#include "warmap/WarMap.h"
#include "warmap/WarMapData.h"

#include <SDL3/SDL_log.h>

#include <algorithm>
#include <filesystem>
#include <system_error>
#include <vector>

namespace wow
{
    int FrontEnd::MakeIcons(const std::filesystem::path& to)
    {
        const std::filesystem::path folder = to.empty() ? files.Root() / "Icons" / "Made" : to;
        std::error_code ec;
        std::filesystem::create_directories(folder, ec);
        if (!std::filesystem::is_directory(folder, ec)) { SDL_Log("Made icons: can't make %s", folder.string().c_str()); return 0; }
        const bool human = res.Human();
        constexpr int Cut = 320;            // (the largest scenery, the big houses and halls, is about 250 across)
        int written = 0;
        for (int f = 0; f < 2; f++)
        {
            SwitchSide(f == 0);
            campaign = Campaign::Regular;
            customCampaign = false;
            StartWarMap(f == 0 ? "Human.000" : "Martian.000", res.String(enginetext::CoColours));
            WarMap* map = ActiveWarMap();
            if (!map) { SDL_Log("Made icons: no war map to draw from"); continue; }
            skirmish::Settings s;
            s.kind = skirmish::Kind::Battle;
            s.seed = 1;
            s.faction = f;
            s.defends = 1;
            s.sector = 12;
            s.from = 15;
            s.hour = 12;
            s.size = 0;
            s.base = 2;
            s.generation[0] = s.generation[1] = 1;
            s.attack = 25;
            s.garrison = 0;
            if (!map->MakeSkirmishBattle(s)) { SDL_Log("Made icons: the battle couldn't be made"); continue; }
            map->SetEditor(true, true);
            std::unique_ptr<BattleMap> bm = BuildBattleMap();
            map->SetEditor(false, false);
            if (!bm) { SDL_Log("Made icons: the battle map couldn't be built"); continue; }
            bm->SetHues(0, 0, 150);
            // the side's empty frame, its backing alone, in the war map's colours (where the Build List is drawn)
            std::vector<uint32_t> backing(size_t(icons::Size) * icons::Size, 0xFF000000u);
            {
                res.LoadShadeGroup(warmap::PaletteGroup);
                Canvas c(backing.data(), icons::Size, icons::Size, res);
                c.DrawSprite(0x78, icons::EmptyFrame, 0, 0);
            }
            const std::string stem = res.BuildListStem();
            std::vector<std::vector<uint32_t>> made;
            int skipped = 0;
            for (const auto& [type, u] : map->Units())
            {
                if (type == 1 || u.counterFrame != 0) continue;                    // (its own picture)
                if (type == 59 || (type >= 445 && type <= 447)) continue;         // (the bridges: a pair of ends)
                const GType* g = res.FindGType(u.field28);
                if (!g || (g->gclass != 0 && g->gclass != 1)) continue;          // (nothing to draw)
                std::vector<uint32_t> cut;
                if (!bm->CutOutScenery(type, Cut, Cut, cut)) { skipped++; continue; }
                std::vector<uint32_t> icon = icons::Compose(cut, Cut, Cut, backing);
                WritePng(folder / icons::FileName(stem, type), icon.data(), icons::Size, icons::Size);
                made.push_back(std::move(icon));
                written++;
            }
            // a sheet of them all, 16 a row
            if (!made.empty())
            {
                const int across = 16, rows = int((made.size() + across - 1) / across);
                const int sw = across * (icons::Size + 2), sh = rows * (icons::Size + 2);
                std::vector<uint32_t> sheet(size_t(sw) * size_t(sh), 0xFF202020u);
                for (size_t i = 0; i < made.size(); i++)
                {
                    const int ox = int(i % across) * (icons::Size + 2) + 1, oy = int(i / across) * (icons::Size + 2) + 1;
                    for (int y = 0; y < icons::Size; y++)
                        for (int x = 0; x < icons::Size; x++)
                            sheet[size_t(oy + y) * size_t(sw) + size_t(ox + x)] = made[i][size_t(y) * icons::Size + size_t(x)];
                }
                WritePng(folder / (stem + "_sheet.png"), sheet.data(), sw, sh);
            }
            SDL_Log("Made icons: %d for the %s side's Build List (%s), %d with nothing to show", int(made.size()),
                    f == 0 ? "Human" : "Martian", stem.c_str(), skipped);
        }
        warMap.reset();
        skirmishActive.reset();
        SwitchSide(human);
        res.SetMadeIcons(!res.MadeIconsOn());
        res.SetMadeIcons(!res.MadeIconsOn());      // (forgets what was looked for)
        return written;
    }
}
