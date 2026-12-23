// The skirmishes' menus and their way through the game (docs/SKIRMISH.md, update 309). A skirmish is the game's own
// path with its start made from a seed: the player's faction's start file read as a new campaign's would be (never
// saved: no slot), the settings' sector made on it (WarMap::MakeSkirmishBattle), the game's random numbers started
// from the seed, then the battle's briefing, the battle and the debriefing as any battle has them. After the
// debriefing the result replaces the war map, and a line goes in SaveGame\Skirmish.txt.
#include "frontend/FrontEnd.h"
#include "core/Station.h"

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <sstream>

#include <SDL3/SDL_log.h>

#include "core/CivilWar.h"
#include "core/Deployment.h"
#include "core/EngineText.h"
#include "core/FileBytes.h"
#include "core/Random.h"
#include "core/SaveFile.h"
#include "core/SaveGame.h"
#include "core/Skirmish.h"
#include "frontend/Briefing.h"
#include "battlemap/BattleMap.h"
#include "frontend/Menu.h"
#include "frontend/MapPreview.h"
#include "warmap/WarMap.h"
#include "warmap/WarMapData.h"
#include "Version.h"

namespace wow
{
    namespace
    {
        constexpr int CmdMainMenu = 0x90;
        constexpr int CmdBadSave = 0x9009;
        // (update 350, REVIEW-341 item 9) a record's names, each in one table: the typed cheats' (the flag, its
        // word in the `cheats` line) and the battle's end (the command, its word in the `end` line)
        struct Named { int value; const char* word; };
        constexpr Named CheatNames[] = { { 1, "no-fog" }, { 2, "clear-damage" }, { 4, "mat" } };
        constexpr Named EndNames[] = { { 0x900D, "resolve" }, { 0x76, "return" } };
        constexpr int CmdSkirmish = 0x9020;         // the menu (and back to it)
        constexpr int CmdSkirmishOption = 0x9021;   // a row's value stepped on: param the row
        constexpr int CmdSkirmishStart = 0x9022;
        constexpr int CmdSkirmishAgain = 0x9023;    // the result's Again: the same settings, the same seed
        constexpr int CmdSkirmishNew = 0x9024;      // the result's new seed, the same choices
        constexpr int CmdSkirmishReplay = 0x9025;   // the last record played back
        constexpr int CmdSkirmishAnyway = 0x902A;   // (update 330) started past the warning: beyond the original's numbers
        constexpr int CmdMultiverseLoad = 0x9051;   // (round 369) the Load menu of the Multiverse saves (FrontEnd.cpp)
        constexpr int CmdMpHostMenu = 0x9010;       // (round 555) Host Game (Multiplayer.cpp's CmdMpHost)
        constexpr int CmdSkirmishMore = 0x9049;     // (update 355) More choices: the forces' strengths, where the attack comes from
        constexpr int CmdSkirmishUnits = 0x9084;    // (round 478) a side's units page: param side x 10 + faction
        constexpr int CmdSkirmishUnitsReset = 0x9085;   // its "all from the seed again"
        // (round 478) the numbers a type's row steps through: -1 the seed's, then exactly that many
        constexpr int UnitCounts[] = { -1, 1, 2, 3, 4, 5, 6, 8, 10, 12, 15, 20 };
        constexpr int MostAdvisedPerObject = 6;
        constexpr int MenuBackdrop = 0x36F;         // (FrontEnd.cpp's: the menus' backdrop)
        // the faction of a side's force when the settings fix it (side 0 the attackers), else -1
        int ForceFaction(const skirmish::Settings& s, int side)
        {
            if (s.faction < 0 || s.defends < 0) return -1;
            const bool players = (side == 1) == (s.defends == 1);
            if (players) return s.faction;
            return s.civilWar == 1 ? s.faction : 1 - s.faction;
        }
     // (the owner's tests: 5 or 6 to an object ran fine; the original made 1-5)
        constexpr const char* Section = "Skirmish";

        // each row's values in turn (-1 drawn from the seed)
        const std::vector<int>& Steps(int row)
        {
            static const std::vector<int> side = { -1, 0, 1 }, role = { -1, 1, 0 }, three = { -1, 0, 1, 2 }, gens = { -1, 1, 2, 3 },
                per = { 0, 2, 3, 4, 6, 10, 20, 50, 100, 256 }, four = { -1, 0, 1, 2, 3 }, kind = { 0, 1 };
            static std::vector<int> sectors, hours;
            if (sectors.empty())
            {
                sectors.push_back(-1);
                for (int s = 1; s <= warmap::Count(); s++) sectors.push_back(s);
                hours.push_back(-1);
                for (int h = 0; h < 24; h += 3) hours.push_back(h);
            }
            switch (row)
            {
            case 0: return kind;
            case 1: return side;
            case 2: return role;
            case 3: return sectors;
            case 4: return hours;
            case 5: case 6: return three;
            case 7: case 8: return gens;
            case 9: return per;
            case 14: return side;       // (round 450) the enemy: -1 drawn (the other faction), 0 the other, 1 the same
            default: return four;
            }
        }
        int& Field(skirmish::Settings& s, int row)
        {
            static int kind = 0;
            switch (row)
            {
            case 0: kind = int(s.kind); return kind;
            case 1: return s.faction;
            case 2: return s.defends;
            case 3: return s.sector;
            case 4: return s.hour;
            case 5: return s.size;
            case 6: return s.base;
            case 7: return s.generation[0];
            case 8: return s.generation[1];
            case 9: return s.perObject;
            case 14: return s.civilWar;
            default: return s.balance;
            }
        }
        std::vector<int> NeighboursOf(int sector)
        {
            std::vector<int> out;
            if (sector < 1 || sector > warmap::Count()) return out;
            // (update 324, wave 1) only neighbours the attackers can come in from by land: the forces are land units,
            // and 32 of the war map's pairs (sea routes) have no land entry point (0x436050: 0, 0)
            for (const int* n = warmap::Neighbours(sector); *n >= 0; n++)
            {
                if (*n < 1 || *n > warmap::Count()) continue;
                int x = 0, y = 0;
                deploy::EntryPoint(*n, sector, 0, x, y);
                if (x != 0 || y != 0) out.push_back(*n);
            }
            return out;
        }
    }

    skirmish::Settings FrontEnd::SkirmishChoices() const
    {
        skirmish::Settings s;
        const std::string line = ini.GetString(Section, "Choices", "");
        if (auto parsed = skirmish::Parse(line)) s = *parsed;
        s.version = skirmish::Version;
        // (update 310, the review: a seed of 0 is a seed like any other; a fresh one only when the line has none,
        // and the menu keeps it, so the seed shown is the seed played)
        if (line.find("seed=") == std::string::npos) s.seed = skirmish::FreshSeed();
        // (update 355, the owner: stronger invaders by default) a line from before attack= was kept takes the new
        // default; the menu's line always keeps it (Describe's all), so a choice of 100% stays 100%
        if (line.find("attack=") == std::string::npos) s.attack = skirmish::DefaultAttack;
        // (round 478, the owner: builders "should be very uncommon") the same for builders=: the menu's 10%
        if (line.find("builders=") == std::string::npos) s.builders = skirmish::DefaultBuilders;
        // (round 613, the owner: "make battle maps default too") the same for lands=: made battle maps
        if (line.find("lands=") == std::string::npos) s.lands = skirmish::DefaultLands;
        // (round 655, the owner: "Switch the default") the menu's line kept from before procedural maps were the
        // default (its lands= the old default, no mapgen=, which the menu's line has carried since) takes the new
        // one, once: chosen again on the menu, the remixed maps stay
        else if (s.lands == skirmish::OldDefaultLands && line.find("mapgen=") == std::string::npos) s.lands = skirmish::DefaultLands;
        return s;
    }

    std::unique_ptr<MapPreviewMenu> FrontEnd::SkirmishPreviewMenu(int id, const skirmish::Settings& choices)
    {
        auto m = std::make_unique<MapPreviewMenu>(id, res, settings.colours, MenuBackdrop, res.Human() ? 0x2F6 : 0x2F7);
        // (round 558, the owner: "just make it an on by default ... presuming the base wowengine extras have been enabled")
        // on by default with WoW Engine's options on ([Modern] "Modern options", whose switch sets it with the rest)
        const int preview = ModernOn() ? std::clamp(ini.GetInt("Modern", "Map preview", 1), 0, 2) : 0;
        m->on = preview > 0;
        m->beside = preview == 1;       // (round 560, TASKLIST U3: the earth editor's layout; 2 the margin)
        m->dragHomes = ini.GetBool("Modern", "Drag homes on the map", true);     // (round 563)
        m->podsOn = ini.GetBool("Modern", "Pods on made earths", false);        // (round 568: Ctrl and the wheel over the earth)
        m->swapLabel = res.String(enginetext::HmSwap);
        if (!m->on) return m;
        // the colours, as hex (RRGGBB) in [Colours]: the classic green for the Humans and red for the Martians
        auto colour = [&](const char* key, uint32_t fallback) {
            const std::string v = ini.GetString("Colours", key, "");
            char* end = nullptr;
            const unsigned long c = std::strtoul(v.c_str(), &end, 16);
            return v.empty() || !end || *end ? fallback : 0xFF000000u | uint32_t(c & 0xFFFFFFu);
        };
        m->human = colour("Map Humans", m->human);
        m->martian = colour("Map Martians", m->martian);
        m->none = colour("Map no one", m->none);
        // every choice as the game will play it (the seed's draws for those left random), and its earth: a battle's
        // and a war map's the original's, a Multiverse earth made on its own thread as the earth editor's is
        m->settings = skirmish::Resolve(choices, NeighboursOf);
        skirmish::Settings earth = m->settings;
        if (earth.kind == skirmish::Kind::Battle) { earth.kind = skirmish::Kind::WarMap; earth.sectors = 0; }
        earth.leans.clear();        // (round 563: who holds what isn't the earth's shape, so it isn't made again for them)
        earth.opening = 0;
        earth.sectorSeeds.clear();     // (round 648: nor a sector's battle map made again)
        earthWanted = skirmish::Describe(earth);
        PumpEarthPreview();
        m->shown = &earthShown;
        return m;
    }

    void FrontEnd::KeepSkirmishChoices(const skirmish::Settings& s) { ini.SetString(Section, "Choices", skirmish::Describe(s, true)); }

    std::unique_ptr<Screen> FrontEnd::SkirmishMenu()
    {
        const skirmish::Settings s = SkirmishChoices();
        KeepSkirmishChoices(s);
        auto m = SkirmishPreviewMenu(CmdSkirmish, s);
        auto text = [&](int id) { return res.String(id); };
        auto fill = [&](int id, const std::string& value) { return enginetext::FillText(text(id), value); };
        const std::string random = text(enginetext::SkRandom);
        const bool battle = s.kind == skirmish::Kind::Battle;
        m->AddHeadingText(text(enginetext::Skirmish));
        m->AddButtonText(CmdSkirmishOption, fill(enginetext::SkKind, text(battle ? enginetext::SkBattle : s.Multiverse() ? enginetext::MvKind : enginetext::SkWarMap)), 0);
        // (round 369, docs/MULTIVERSE.md) a Multiverse earth's number of sectors
        // (round 371) the earth: its sectors, and the editor for it and the rest of its shape
        // (round 379, the owner: "it should be clear when you are loading or playing the original warmaps versus the
        // extended warmaps") a made earth's row in red, "Custom:" before it
        if (s.Multiverse())
        {
            m->AddButtonText(0x9054, enginetext::FillText(text(enginetext::EeCustom), enginetext::FillText(text(enginetext::EeRow), s.sectors < 0 ? random : std::to_string(s.sectors))));
            m->WarnLast();
        }
        // (round 384) the original's earth has the editor too: its 30 sectors shown, and a made earth a step away
        else if (s.kind == skirmish::Kind::WarMap)
            m->AddButtonText(0x9054, enginetext::FillText(text(enginetext::EeRow), "30"));
        // (round 450, the owner: "faction martian/human and enemy faction human/martian and role defend or attack as
        // three options ... just Faction : Human etc works better") the player's faction, the enemy's and the role,
        // each its own short row; the enemy of the same faction is a civil war's battle (civil=1)
        const std::string side = s.faction < 0 ? random : text(s.faction == 0 ? enginetext::SkHumans : enginetext::SkMartians);
        m->AddButtonText(CmdSkirmishOption, fill(enginetext::SkFaction, side), 1);
        if (battle)
        {
            std::string enemy = random;
            if (s.civilWar >= 0)
            {
                const bool same = s.civilWar == 1;
                if (s.faction < 0) enemy = text(same ? enginetext::SkOwnFaction : enginetext::SkOtherFaction);
                else enemy = text((s.faction == 0) == same ? enginetext::SkHumans : enginetext::SkMartians);
            }
            m->AddButtonText(CmdSkirmishOption, fill(enginetext::SkEnemy, enemy), 14);
            m->AddButtonText(CmdSkirmishOption, fill(enginetext::SkRoleRow, s.defends < 0 ? random : text(s.defends ? enginetext::SkDefend : enginetext::SkAttack)), 2);
            m->AddButtonText(CmdSkirmishOption, fill(enginetext::SkSector, s.sector < 1 ? random : res.String(warmap::NameText(s.sector))), 3);
        }
        char hour[16];
        std::snprintf(hour, sizeof hour, "%02d:00", s.hour);
        // (round 450) a battle's hour on the More page: the faction, enemy and role rows take its place, the menu fits 640 x 480
        if (!battle) m->AddButtonText(CmdSkirmishOption, fill(enginetext::SkTime, s.hour < 0 ? random : hour), 4);
        static const int Sizes[3] = { enginetext::SkSmall, enginetext::SkMedium, enginetext::SkLarge };
        m->AddButtonText(CmdSkirmishOption, fill(enginetext::SkForces, s.size < 0 ? random : text(Sizes[s.size])), 5);
        if (battle)
        {
            static const int Bases[3] = { enginetext::SkOutpost, enginetext::SkBaseFull, enginetext::SkFortress };
            m->AddButtonText(CmdSkirmishOption, fill(enginetext::SkBase, s.base < 0 ? random : text(Bases[s.base])), 6);
        }
        else
        {
            static const int Balances[4] = { enginetext::SkEven, enginetext::SkAhead, enginetext::SkBehind, enginetext::SkFoothold };
            m->AddButtonText(CmdSkirmishOption, fill(enginetext::SkBalance, s.balance < 0 ? random : text(Balances[s.balance])), 10);
        }
        {
            auto gen = [&](int g) { return g < 1 ? random : std::to_string(g); };
            m->AddButtonText(CmdSkirmishOption, enginetext::FillText(enginetext::FillText(text(enginetext::SkWeapons), gen(s.generation[0])), gen(s.generation[1])), 12);
        }
        // (update 355) the attackers' and defenders' strengths, where the attack comes from and the units to an
        // object on a page of their own (the menu fits 640 x 480); the row says the attack's strength
        m->AddButtonText(CmdSkirmishMore, battle ? fill(enginetext::SkMore, std::to_string(s.attack) + "%") : text(enginetext::SkMoreWarMap));
        m->AddTextEntry(skirmish::Code(s.seed), 16, 0, [this](const std::string& t) {
            if (auto v = skirmish::ParseCode(t)) { skirmish::Settings c = SkirmishChoices(); c.seed = *v; KeepSkirmishChoices(c); }
        });
        m->SetLastTip(text(enginetext::SbTip));
        m->AddButtonText(CmdSkirmishOption, text(enginetext::SkNewSeed), 20);
        // (round 507) the saved seeds here too where the menu has room (Longer menu pages); Ctrl+L in the seed box always
        if (MenuRoom() > 480) m->AddButtonText(0x90A1, enginetext::FillText(text(enginetext::SbSaved), std::to_string(SavedSeeds().size())), 0);
        // (round 555) opened from Host Game: its settings the match's, back to Host Game (no game here)
        if (skirmishForMatch)
        {
            m->AddButtonText(CmdMpHostMenu, text(enginetext::MpUseSkirmish));
            m->AddBottomButton(CmdMpHostMenu, 0x40F);
            m->FocusLast();
            m->SetPrevious(CmdMpHostMenu);
            return m;
        }
        m->AddButtonText(CmdSkirmishStart, text(enginetext::SkStart));
        if (s.Multiverse() && !MultiverseSlots(true).empty()) m->AddButtonText(CmdMultiverseLoad, text(enginetext::MvResume));
        if (!s.Multiverse() && std::filesystem::exists(SaveFolder() / "Skirmish.rec")) m->AddButtonText(CmdSkirmishReplay, text(enginetext::SkLastReplay));
        m->AddBottomButton(CmdMainMenu, 0x530);
        m->FocusLast();
        m->SetPrevious(CmdMainMenu);
        return m;
    }

    // (update 355, the owner: more control over a skirmish, stronger invaders) the forces' strengths, where the
    // attackers come from, and the units to an object
    std::unique_ptr<Screen> FrontEnd::SkirmishMoreMenu()
    {
        const skirmish::Settings s = SkirmishChoices();
        auto m = SkirmishPreviewMenu(CmdSkirmishMore, s);
        auto text = [&](int id) { return res.String(id); };
        auto fill = [&](int id, const std::string& value) { return enginetext::FillText(text(id), value); };
        m->AddHeadingText(text(enginetext::SkMoreHeading));
        if (s.kind == skirmish::Kind::Battle)
        {
            char hour[16];
            std::snprintf(hour, sizeof hour, "%02d:00", s.hour);
            m->AddButtonText(CmdSkirmishOption, fill(enginetext::SkTime, s.hour < 0 ? text(enginetext::SkRandom) : hour), 4);
            m->AddButtonText(CmdSkirmishOption, fill(enginetext::SkAttackStrength, std::to_string(s.attack) + "%"), 30);
            m->AddButtonText(CmdSkirmishOption, fill(enginetext::SkDefenders, std::to_string(s.garrison) + "%"), 31);
            const std::string from = s.sector < 1 ? text(enginetext::SkFromAnySector) : s.from < 1 ? text(enginetext::SkRandom)
                                                   : res.String(warmap::NameText(s.from));
            if (s.sector >= 1) m->AddButtonText(CmdSkirmishOption, fill(enginetext::SkAttackFrom, from), 32);
            else m->AddTextBlock(m->WrapBlock(fill(enginetext::SkAttackFrom, from)));
            // (round 478, the owner: "each unit type should just have a toggle on or off and the amount of them as
            // well, a full loadout potential for the invading or defending forces ... but not a requirement") each
            // side's units, a page each, opened on the side's own faction when the settings fix it
            for (int side = 0; side < 2; side++)
            {
                const size_t n = skirmish::UnitChoices(side ? s.defendUnits : s.attackUnits).size();
                const std::string what = n ? enginetext::FillText(text(enginetext::SuChosen), std::to_string(n)) : text(enginetext::SuAllDrawn);
                const int f = ForceFaction(s, side);
                m->AddButtonText(CmdSkirmishUnits, fill(side ? enginetext::SuDefenders : enginetext::SuAttackers, what), side * 10 + std::max(0, f));
                m->SetLastTip(text(enginetext::SuAbout));
            }
            // (round 554, V034-PLAN.md 5.1-5.2) the sides on the battle map, attacking or a base each, and their teams (1
            // the player's side): one row stepping through the layouts (sides=, bases=, teams= in the line)
            m->AddButtonText(CmdSkirmishOption, fill(enginetext::SkSidesRow, SkirmishSidesText(s)), 37);
            // (round 556, V034-PLAN.md 5.3) the computer sides: one computer player for all, or each its own (bots=own)
            // (shown with more than two sides, where it matters; at 640 x 480 it takes the strengths note's room)
            if (s.sides > 2 || s.bots)
            {
                m->AddButtonText(CmdSkirmishOption, fill(enginetext::SkBotsRow, text(s.bots ? enginetext::SkBotsOwn : enginetext::SkBotsShared)), 38);
                m->SetLastTip(text(enginetext::SkBotsTip));
            }
            m->AddButtonText(CmdSkirmishOption, fill(enginetext::SuBuilders, std::to_string(s.builders) + "%"), 33);
            m->SetLastTip(text(enginetext::SuBuildersTip));
            // (round 574, V034-PLAN.md 5.10, carry=) the attackers' land units aboard their own carriers: off, Flying
            // Machines, Ironclads or both, each at the Carrying menu's load
            const int carry = (s.carryFliers ? 1 : 0) + (s.carryBoats ? 2 : 0);
            static const int CarryText[4] = { enginetext::MoOff, enginetext::CsFliers, enginetext::CsBoats, enginetext::CsBoth };
            m->AddButtonText(CmdSkirmishOption, fill(enginetext::CsRow, text(CarryText[carry])), 42);
            m->SetLastTip(text(enginetext::CsTip));
        }
        else
        {
            // (round 509, V034-PLAN.md 2.13) the sectors no one holds at the start: as the balance gives (as before),
            // none, a share, or all but the two homes
            const std::string n = s.neutral < 0 ? text(enginetext::NeAsBalance) : s.neutral == 0 ? text(enginetext::NeNone)
                                : s.neutral >= 100 ? text(enginetext::NeAll) : std::to_string(s.neutral) + "%";
            m->AddButtonText(CmdSkirmishOption, fill(enginetext::NeNeutral, n), 34);
            m->SetLastTip(text(enginetext::NeTip));
            // (round 588, TASKLIST S5) the game's own pods (pods=, podhours=): as the settings, or a count and interval
            m->AddButtonText(CmdSkirmishOption, fill(enginetext::SpRow, s.pods < 0 ? text(enginetext::SpSetting) : std::to_string(s.pods)), 43);
            m->SetLastTip(text(enginetext::SpTip));
            m->AddButtonText(CmdSkirmishOption, fill(enginetext::SpHours, s.podHours < 1 ? text(enginetext::SpSetting) : std::to_string(s.podHours)), 44);
            m->SetLastTip(text(enginetext::SpTip));
            // (round 562, V034-PLAN.md 5.5) the battle the game opens on before the war map (opening=); a sector typed in
            // the seed line shows by its name
            const std::string op = s.opening == 0 ? text(enginetext::OpNone) : s.opening == -1 ? text(enginetext::OpHome)
                                 : s.opening == -2 ? text(enginetext::OpFront) : res.String(warmap::NameText(s.opening));
            m->AddButtonText(CmdSkirmishOption, fill(enginetext::OpRow, op), 39);
            m->SetLastTip(text(enginetext::OpTip));
            // (round 563) the homes dragged on the earth beside the menu, or not
            m->AddButtonText(CmdSkirmishOption, fill(enginetext::HmDragRow, text(ini.GetBool("Modern", "Drag homes on the map", true) ? enginetext::MoOn : enginetext::MoOff)), 40);
            m->SetLastTip(text(enginetext::HmDragTip));
            m->AddButtonText(CmdSkirmishOption, fill(enginetext::HmIslandRow, text(ini.GetBool("Modern", "Homes on islands", false) ? enginetext::MoOn : enginetext::MoOff)), 41);
            m->SetLastTip(text(enginetext::HmIslandTip));
            // (round 511, V034-PLAN.md 2.17) the original's earth with its homes moved (a made earth's are the earth
            // editor's): each side's home, any sector, the original's own named so
            if (!s.Multiverse())
                for (int side = 0; side < 2; side++)
                {
                    const int own = side ? s.martianHome : s.humanHome, original = side ? 3 : 30;
                    const std::string name = res.String(warmap::NameText(own ? own : original));
                    m->AddButtonText(CmdSkirmishOption, fill(side ? enginetext::HmMartians : enginetext::HmHumans, own && own != original ? name : fill(enginetext::HmOriginal, name)), 35 + side);
                    m->SetLastTip(text(enginetext::HmTip));
                }
        }
        m->AddButtonText(CmdSkirmishOption, fill(enginetext::SkPerObject, s.perObject <= 0 ? text(enginetext::SkTypesOwn) : std::to_string(s.perObject)), 9);
        // (round 574: with the Attackers carried row a battle's page is full at 640 x 480 without it; the rows' tips
        // say the same)
        if (s.kind != skirmish::Kind::Battle || MenuRoom() > 480)
            m->AddTextBlock(m->WrapBlock(text(s.kind == skirmish::Kind::Battle ? enginetext::SkMoreAbout : enginetext::SkMoreAboutWarMap)));
        // (round 507, V034-PLAN.md 2.6) any seed the game has kept, loaded with all its choices: a row here where the
        // page has room (a battle's is full at 640 x 480); Ctrl+L in the seed box always
        if (s.kind != skirmish::Kind::Battle || MenuRoom() > 480)
            m->AddButtonText(0x90A1, enginetext::FillText(text(enginetext::SbSaved), std::to_string(SavedSeeds().size())), 0);
        if (s.Multiverse()) m->AddTextBlock(m->WrapBlock(text(enginetext::MvAbout)));
        m->AddBottomButton(CmdSkirmish, 0x40F);
        m->SetPrevious(CmdSkirmish);
        return m;
    }

    const std::map<int, ObjOjd::UnitData>& FrontEnd::SkirmishUnitData()
    {
        if (skirmishUnitData.empty())
            if (auto obj = files.Resolve("OBJ.ojd"))
                try { skirmishUnitData = ObjOjd::LoadUnits(ReadFileBytes(*obj)); station::ApplyType(skirmishUnitData); ApplyUnitEdits(skirmishUnitData, false); }
                catch (const std::exception& e) { SDL_Log("OBJ.ojd units: %s", e.what()); }
        return skirmishUnitData;
    }

    namespace
    {
        // (round 478) a units page: each type's tick and number kept together (the number set ticks it; unticked
        // puts the number back to the seed's), and the side's list written after every change
        class SkirmishUnitsPage : public Menu
        {
        public:
            using Menu::Menu;
            struct Row { int base = 0; size_t tick = 0, number = 0; };
            std::vector<Row> rows;
            std::function<void(int, int)> save;              // a type's choice: -1 the seed's, 0 never, N exactly
            std::function<std::string(int)> label;           // the number's row for a choice
            std::map<int, int> now;                          // each type's choice as shown
        protected:
            void Changed(size_t index) override
            {
                Menu::Changed(index);
                for (const Row& r : rows)
                {
                    int& c = now[r.base];
                    if (r.tick == index) c = buttons[r.tick].value ? -1 : 0;
                    else if (r.number == index)
                    {
                        // the number: from the seed, 1, 2 ... 20, round again; a number set ticks the type
                        int next = UnitCounts[0];
                        for (size_t k = 0; k + 1 < std::size(UnitCounts); k++) if (UnitCounts[k] == c) next = UnitCounts[k + 1];
                        if (c == UnitCounts[std::size(UnitCounts) - 1] || c == 0) next = c == 0 ? 1 : -1;
                        c = next;
                    }
                    else continue;
                    buttons[r.tick].value = c != 0;
                    buttons[r.number].value = c > 0;
                    buttons[r.number].text = "  " + label(c);
                    if (save) save(r.base, c);
                }
            }
        };
    }

    std::unique_ptr<Screen> FrontEnd::SkirmishUnitsMenu(int param)
    {
        const skirmish::Settings s = SkirmishChoices();
        const int side = std::clamp((param / 10) % 10, 0, 1), faction = std::clamp(param % 10, 0, 1);
        const auto& units = SkirmishUnitData();
        auto text = [&](int id) { return res.String(id); };
        auto m = std::make_unique<SkirmishUnitsPage>(CmdSkirmishUnits, res, settings.colours, MenuBackdrop, res.Human() ? 0x2F6 : 0x2F7, 2);
        m->AddHeadingText(enginetext::FillText(text(side ? enginetext::SuDefenders : enginetext::SuAttackers), text(faction == 0 ? enginetext::SkHumans : enginetext::SkMartians)));
        // the names at the side's generation when it's fixed (the player's side's gen is the first)
        const bool players = ForceFaction(s, side) >= 0 && (side == 1) == (s.defends == 1);
        const int g = ForceFaction(s, side) < 0 ? 1 : std::clamp(s.generation[players ? 0 : 1], 1, 3);
        const std::map<int, int> chosen = skirmish::UnitChoices(side ? s.defendUnits : s.attackUnits);
        const std::vector<int> kinds = WarMap::SkirmishKinds(units, faction);
        auto name = [&](int base) {
            const int t = WarMap::SkirmishUpgrade(units, base, g);
            auto u = units.find(t);
            std::string n = u != units.end() && u->second.nameText ? res.String(u->second.nameText) : std::to_string(t);
            // (the weapons row sets the generation: "Mark I " and " - 1st Gen" left off, so a name fits its column)
            for (const char* tag : { "Mark III ", "Mark II ", "Mark I " }) if (n.rfind(tag, 0) == 0) { n.erase(0, std::strlen(tag)); break; }
            if (const size_t dash = n.find(" - "); dash != std::string::npos && n.find("Gen", dash) != std::string::npos) n.erase(dash);
            return n;
        };
        // each type's tick on the left and its number beside it on the right, a page of them at a time (as many as
        // the view's height takes: 640 x 480 holds six)
        const int per = std::max(3, PageRows(6, "Skirmish units"));
        const int pages = std::max(1, int((kinds.size() + size_t(per) - 1) / size_t(per)));
        const int page = std::clamp(param / 100, 0, pages - 1);
        const std::string number = text(enginetext::SuNumber), seed = text(enginetext::SuDrawn), never = text(enginetext::SuNever);
        m->label = [number, seed, never](int c) { return enginetext::FillText(number, c < 0 ? seed : c == 0 ? never : std::to_string(c)); };
        std::vector<int> shown;
        for (size_t i = size_t(page * per); i < kinds.size() && i < size_t((page + 1) * per); i++) shown.push_back(kinds[i]);
        for (int base : shown)
        {
            auto c = chosen.find(base);
            m->now[base] = c == chosen.end() ? -1 : c->second;
            m->rows.push_back({ base, m->ButtonCount(), 0 });
            m->AddEventCheckText(name(base), m->now[base] != 0, [](Button&) {});
            m->SetLastTip(text(enginetext::SuCheckTip));
            if (WarMap::SkirmishBuilder(units, base)) m->WarnLast();
        }
        // the numbers beside them: ticked when exactly that many, crossed when the seed's
        m->NextColumn();
        for (auto& r : m->rows)
        {
            r.number = m->ButtonCount();
            m->AddEventCheckText(m->label(m->now[r.base]), m->now[r.base] > 0, [](Button&) {});
            m->SetLastTip(text(enginetext::SuNumberTip));
        }
        m->EndColumns();
        m->save = [this, side](int base, int choice) {
            skirmish::Settings c = SkirmishChoices();
            std::map<int, int> list = skirmish::UnitChoices(side ? c.defendUnits : c.attackUnits);
            if (choice < 0) list.erase(base); else list[base] = choice;
            (side ? c.defendUnits : c.attackUnits) = skirmish::UnitChoicesText(list);
            KeepSkirmishChoices(c);
        };
        if (pages > 1) m->AddButtonText(CmdSkirmishUnits, res.String(enginetext::EdMoreTypes), side * 10 + faction + 100 * ((page + 1) % pages));
        m->AddButtonText(CmdSkirmishUnitsReset, text(enginetext::SuReset), side * 10 + faction);
        m->AddButtonText(CmdSkirmishUnits, enginetext::FillText(text(enginetext::SuShow), text(faction == 0 ? enginetext::SkMartians : enginetext::SkHumans)), side * 10 + (1 - faction));
        m->AddBottomButton(CmdSkirmishMore, 0x40F);
        m->SetPrevious(CmdSkirmishMore);
        return m;
    }

    bool FrontEnd::SkirmishCommand(const Command& command)
    {
        switch (command.id)
        {
        case CmdSkirmish:
            colourPreview = false;
            skirmishActive.reset();
            skirmishReplay.reset();
            skirmishCampaign.reset();
            warMap.reset();
            ShowMenu(SkirmishMenu(), skirmishForMatch ? CmdMpHostMenu : CmdMainMenu);
            return true;
        case MapPreviewMenu::CmdLean:
        {
            // (round 563) a sector's lean set by the wheel on the earth beside the menu (leans=)
            skirmish::Settings s = SkirmishChoices();
            if (s.kind == skirmish::Kind::Battle) return true;
            if (command.param == -1)        // (the bar: every sector at once)
            {
                s.leans = MapPreviewMenu::barLeans;
                SDL_Log("Skirmish: every sector leaned (leans=%s)", s.leans.c_str());
            }
            else
            {
                const int sector = command.param / 1000, v = command.param % 1000 - 100;
                if (sector < 1) return true;
                std::map<int, int> leans = skirmish::ParseLeans(s.leans);
                leans[sector] = std::clamp(v, -100, 100);
                s.leans = skirmish::LeansText(leans);
                SDL_Log("Skirmish: sector %d leaned %d%% (leans=%s)", sector, v, s.leans.c_str());
            }
            KeepSkirmishChoices(s);
            if (screen && screen->Id() == CmdSkirmishMore) ShowMenu(SkirmishMoreMenu(), CmdSkirmish);
            else ShowMenu(SkirmishMenu(), skirmishForMatch ? CmdMpHostMenu : CmdMainMenu);
            return true;
        }
        case MapPreviewMenu::CmdSectorSeed:
        {
            // (round 648, docs/PROCEDURAL-MAPS.md phase 13: "Make this sector again" with a sub-seed) a procedural sector's
            // battle map made from another sub-seed (sectorseed=); a double click on it then shows the new map
            skirmish::Settings s = SkirmishChoices();
            const int sector = command.param / 1000, sub = command.param % 1000;
            if (!s.Multiverse() || s.lands != skirmish::ProceduralLands || sector < 1 || sector > skirmish::MaxSectors) return true;
            std::map<int, int> subs = skirmish::ParseSectorSeeds(s.sectorSeeds);
            if (sub > 0) subs[sector] = sub; else subs.erase(sector);
            s.sectorSeeds = skirmish::SectorSeedsText(subs);
            SDL_Log("Skirmish: sector %d's battle map sub-seed %d (sectorseed=%s)", sector, sub, s.sectorSeeds.c_str());
            KeepSkirmishChoices(s);
            if (screen && screen->Id() == CmdSkirmishMore) ShowMenu(SkirmishMoreMenu(), CmdSkirmish);
            else ShowMenu(SkirmishMenu(), skirmishForMatch ? CmdMpHostMenu : CmdMainMenu);
            return true;
        }
        case MapPreviewMenu::CmdPreviewSet:
        {
            // (round 568, V034-PLAN.md 5.7) a choice stepped by the wheel on the earth beside the menu
            skirmish::Settings s = SkirmishChoices();
            if (s.kind == skirmish::Kind::Battle) return true;
            const int field = command.param / 1000, v = command.param % 1000 - 100;
            const int faction = std::clamp(s.faction, 0, 1);
            switch (field)
            {
            case 1: s.neutral = std::clamp(v, 0, 100); break;
            case 2: s.balance = std::clamp(v, 0, 3); break;
            case 3: s.generation[faction == 0 ? 0 : 1] = std::clamp(v, 1, 3); break;
            case 4: s.generation[faction == 1 ? 0 : 1] = std::clamp(v, 1, 3); break;
            case 5: s.hour = std::clamp(v, 0, 23); break;
            case 6: ini.SetBool("Modern", "Pods on made earths", v != 0); break;
            case 7: case 8: s.homeStrength[field - 7] = std::clamp(v, 25, 300); break;     // (round 569) a home's strength
            default: return true;
            }
            SDL_Log("Skirmish: the earth's wheel set %d to %d", field, v);
            KeepSkirmishChoices(s);
            if (screen && screen->Id() == CmdSkirmishMore) ShowMenu(SkirmishMoreMenu(), CmdSkirmish);
            else ShowMenu(SkirmishMenu(), skirmishForMatch ? CmdMpHostMenu : CmdMainMenu);
            return true;
        }
        case MapPreviewMenu::CmdSectorEditor:
        {
            // (round 565, V034-PLAN.md 5.7, the owner: "can double click through to a full screen battlemap editor
            // really easy from double clicking onto sectors"; "this way it goes back to and or comes from the main menu
            // warmap mini preview") the menu's earth started for the editor, the sector's battle map opened in it, and
            // Return to Warmap brings the menu back
            const int sector = command.param;
            skirmish::Settings s = SkirmishChoices();
            if (s.kind == skirmish::Kind::Battle || sector < 1 || sector > skirmish::MaxSectors) return true;
            previewReturn = screen ? screen->Id() : CmdSkirmish;
            previewInBattle = false;
            KeepSkirmishChoices(s);
            skirmishReplay.reset();
            warMap.reset();
            StartSkirmish(s);
            editorStartSeed = s.seed ? s.seed : 1;
            editorStartSector = sector;
            SDL_Log("Skirmish: sector %d's battle map from the menu's earth", sector);
            Execute({ 0x90BF, 0 });     // (FrontEnd.cpp's CmdAutoSlot: no slot to choose)
            return true;
        }
        case MapPreviewMenu::CmdHome:
        {
            // (round 563, the owner: "move either factions hq with a drag around in the sectors of the warmaps minimap ...
            // try to generate parliament in southampton or grampian mountains") a home dropped on a sector; on the other
            // side's home, the two swap. Kept as homes= (the original's earth moved, a made earth made again with it)
            skirmish::Settings s = SkirmishChoices();
            const bool swap = command.param == MapPreviewMenu::SwapHomes;     // (the button under the earth)
            const bool martian = !swap && command.param / 100 == 1;
            int to = swap ? 0 : command.param % 100;
            if (s.kind == skirmish::Kind::Battle || (!swap && (to < 1 || to > skirmish::MaxSectors))) return true;
            const warmap::Geography* g = earthShown.get();
            int human = s.humanHome ? s.humanHome : g ? g->humanHome : 30, mars = s.martianHome ? s.martianHome : g ? g->martianHome : 3;
            if (s.Multiverse() && g) { human = g->humanHome; mars = g->martianHome; }
            int& own = martian ? mars : human;
            int& other = martian ? human : mars;
            if (swap) to = other;
            // (round 563) not onto a sector the sea cuts off from the largest land, unless [Modern] "Homes on islands"
            if (to != other && !ini.GetBool("Modern", "Homes on islands", false))
            {
                const std::vector<bool> mainland = warmap::Mainland(g ? *g : warmap::OriginalGeography());
                if (to < int(mainland.size()) && !mainland[size_t(to)])
                {
                    SDL_Log("Skirmish: a home can't go on sector %d, cut off by the sea ([Modern] \"Homes on islands\" 0)", to);
                    return true;
                }
            }
            if (to == other) std::swap(own, other);
            else own = to;
            s.humanHome = human; s.martianHome = mars;
            // the original's own homes written as 0, so a line moved back reads as the original's
            if (!s.Multiverse()) { if (s.humanHome == 30) s.humanHome = 0; if (s.martianHome == 3) s.martianHome = 0; }
            SDL_Log("Skirmish: %s (homes=%d:%d)", swap ? "the homes swapped" : martian ? "the Martians' home dragged" : "the Humans' home dragged", s.humanHome, s.martianHome);
            KeepSkirmishChoices(s);
            if (screen && screen->Id() == CmdSkirmishMore) ShowMenu(SkirmishMoreMenu(), CmdSkirmish);
            else ShowMenu(SkirmishMenu(), skirmishForMatch ? CmdMpHostMenu : CmdMainMenu);
            return true;
        }
        case CmdSkirmishOption:
        {
            skirmish::Settings s = SkirmishChoices();
            // (the shared rows: the side with the role, and both sides' weapons, each stepping through their pairs)
            static const int Weapons[10][2] = { { -1, -1 }, { 1, 1 }, { 2, 2 }, { 3, 3 }, { 1, 2 }, { 2, 1 }, { 1, 3 }, { 3, 1 }, { 2, 3 }, { 3, 2 } };
            auto step = [](const int (*pairs)[2], int count, int& a, int& b) {
                int at = 0;
                for (int i = 0; i < count; i++) if (pairs[i][0] == a && pairs[i][1] == b) at = i;
                at = (at + 1) % count;
                a = pairs[at][0];
                b = pairs[at][1];
            };
            static const int Attacks[] = { 100, 150, 200, 300, 400 }, Garrisons[] = { 0, 30, 60, 100, 150 };
            auto cycle = [](const int* values, int count, int& v) {
                int at = -1;
                for (int i = 0; i < count; i++) if (values[i] == v) at = i;
                v = values[(at + 1) % count];
            };
            if (command.param == 43 || command.param == 44)
            {
                // (round 588) the game's own pods: as the settings (-1), then a count or an interval
                static const int Pods[] = { -1, 0, 4, 8, 16, 30, 60 }, Hours[] = { -1, 6, 12, 24, 48, 96 };
                if (command.param == 43) cycle(Pods, int(std::size(Pods)), s.pods);
                else cycle(Hours, int(std::size(Hours)), s.podHours);
                KeepSkirmishChoices(s);
                ShowMenu(SkirmishMoreMenu(), CmdSkirmish);
                return true;
            }
            if (command.param == 38)
            {
                s.bots = s.bots ? 0 : 1;
                KeepSkirmishChoices(s);
                ShowMenu(SkirmishMoreMenu(), CmdSkirmish);
                return true;
            }
            if (command.param == 37)
            {
                // (round 554) the layouts: sides, bases (0 the original's one), teams
                struct Layout { int sides, bases; const char* teams; };
                static const Layout Layouts[] = { { 2, 0, "" }, { 3, 0, "" }, { 3, 0, "010" }, { 4, 0, "" }, { 4, 0, "0101" },
                                                  { 2, 2, "" }, { 3, 3, "" }, { 3, 3, "010" }, { 3, 3, "011" }, { 4, 4, "" },
                                                  { 4, 4, "0101" }, { 4, 4, "0111" } };
                size_t at = std::size(Layouts) - 1;
                for (size_t i = 0; i < std::size(Layouts); i++)
                    if (Layouts[i].sides == s.sides && Layouts[i].bases == s.bases && s.teams == Layouts[i].teams) at = i;
                const Layout& l = Layouts[(at + 1) % std::size(Layouts)];
                s.sides = l.sides; s.bases = l.bases; s.teams = l.teams;
                KeepSkirmishChoices(s);
                ShowMenu(SkirmishMoreMenu(), CmdSkirmish);
                return true;
            }
            if (command.param == 42)
            {
                // (round 574) off, Flying Machines, Ironclads, both: each at the Carrying menu's load
                const int carry = ((s.carryFliers ? 1 : 0) + (s.carryBoats ? 2 : 0) + 1) % 4;
                s.carryFliers = carry & 1 ? std::clamp(ini.GetInt("Modern", "Flying machine load", 1), 1, 5) : 0;
                s.carryBoats = carry & 2 ? std::clamp(ini.GetInt("Modern", "Boat load", 2), 1, 5) : 0;
                KeepSkirmishChoices(s);
                ShowMenu(SkirmishMoreMenu(), CmdSkirmish);
                return true;
            }
            if (command.param == 41)
            {
                ini.SetBool("Modern", "Homes on islands", !ini.GetBool("Modern", "Homes on islands", false));
                ShowMenu(SkirmishMoreMenu(), CmdSkirmish);
                return true;
            }
            if (command.param == 40)
            {
                ini.SetBool("Modern", "Drag homes on the map", !ini.GetBool("Modern", "Drag homes on the map", true));
                ShowMenu(SkirmishMoreMenu(), CmdSkirmish);
                return true;
            }
            if (command.param == 39)
            {
                // (round 562) none, home, the front, then none again (a sector's number only from the seed line)
                s.opening = s.opening == 0 ? -1 : s.opening == -1 ? -2 : 0;
                KeepSkirmishChoices(s);
                ShowMenu(SkirmishMoreMenu(), CmdSkirmish);
                return true;
            }
            if (command.param == 35 || command.param == 36)
            {
                // (round 511) a home stepped to the next sector, past the other side's (0 again after the last: the original's)
                const bool martian = command.param == 36;
                int& own = martian ? s.martianHome : s.humanHome;
                const int other = martian ? (s.humanHome ? s.humanHome : 30) : (s.martianHome ? s.martianHome : 3), original = martian ? 3 : 30;
                int next = own ? own : original;
                do next = next % warmap::SectorCount + 1; while (next == other);
                own = next == original ? 0 : next;
                KeepSkirmishChoices(s);
                ShowMenu(SkirmishMoreMenu(), CmdSkirmish);
                return true;
            }
            if (command.param >= 30 && command.param <= 34)
            {
                // (update 355) the More choices page's rows
                static const int Builders[] = { 0, 5, 10, 25, 50, 100 };     // (round 478)
                static const int Neutrals[] = { -1, 0, 10, 25, 50, 75, 100 };  // (round 509)
                if (command.param == 34) cycle(Neutrals, int(std::size(Neutrals)), s.neutral);
                else if (command.param == 33) cycle(Builders, int(std::size(Builders)), s.builders);
                else if (command.param == 30) cycle(Attacks, 5, s.attack);
                else if (command.param == 31) cycle(Garrisons, 5, s.garrison);
                else
                {
                    const std::vector<int> n = NeighboursOf(s.sector);
                    auto at = std::find(n.begin(), n.end(), s.from);
                    s.from = n.empty() ? -1 : at == n.end() ? n.front() : at + 1 == n.end() ? -1 : *(at + 1);
                }
                KeepSkirmishChoices(s);
                ShowMenu(SkirmishMoreMenu(), CmdSkirmish);
                return true;
            }
            static const int SectorSteps[] = { -1, 2, 3, 4, 5, 6, 8, 10, 12, 16, 20, 24, 30 };
            if (command.param == 20) s.seed = skirmish::FreshSeed();
            // (round 369) the kinds: a battle, a random campaign, a Multiverse earth; and the earth's sectors
            else if (command.param == 0)
            {
                if (s.kind == skirmish::Kind::Battle) { s.kind = skirmish::Kind::WarMap; s.sectors = 0; }
                else if (!s.Multiverse()) s.sectors = -1;
                else { s.kind = skirmish::Kind::Battle; s.sectors = 0; }
            }
            else if (command.param == 13) cycle(SectorSteps, int(std::size(SectorSteps)), s.sectors);
            else if (command.param == 12) step(Weapons, 10, s.generation[0], s.generation[1]);
            else
            {
                const std::vector<int>& steps = Steps(command.param);
                int value = Field(s, command.param);
                auto at = std::find(steps.begin(), steps.end(), value);
                value = at == steps.end() || at + 1 == steps.end() ? steps.front() : *(at + 1);
                if (command.param == 0) s.kind = skirmish::Kind(value);
                else Field(s, command.param) = value;
                if (command.param == 3) s.from = -1;    // (update 355: a new sector, its attack from any neighbour)
            }
            KeepSkirmishChoices(s);
            // (round 450: a battle's hour is on the More page too)
            if (command.param == 9 || (command.param == 4 && s.kind == skirmish::Kind::Battle)) ShowMenu(SkirmishMoreMenu(), CmdSkirmish);
            else ShowMenu(SkirmishMenu(), skirmishForMatch ? CmdMpHostMenu : CmdMainMenu);
            return true;
        }
        case CmdSkirmishMore:
            ShowMenu(SkirmishMoreMenu(), CmdSkirmish);
            return true;
        case CmdSkirmishUnits:
            ShowMenu(SkirmishUnitsMenu(command.param), CmdSkirmishMore);
            return true;
        case CmdSkirmishUnitsReset:
        {
            // (round 478) the page's faction's types back to the seed's, the other faction's kept
            skirmish::Settings c = SkirmishChoices();
            const int side = std::clamp((command.param / 10) % 10, 0, 1), faction = std::clamp(command.param % 10, 0, 1);
            std::map<int, int> list = skirmish::UnitChoices(side ? c.defendUnits : c.attackUnits);
            for (int base : WarMap::SkirmishKinds(SkirmishUnitData(), faction)) list.erase(base);
            (side ? c.defendUnits : c.attackUnits) = skirmish::UnitChoicesText(list);
            KeepSkirmishChoices(c);
            ShowMenu(SkirmishUnitsMenu(command.param), CmdSkirmishMore);
            return true;
        }
        case CmdSkirmishNew:
        {
            chainAt = -1;       // (round 508: a game of the player's own ends a chain; Again keeps it)
            skirmish::Settings s = SkirmishChoices();
            s.seed = skirmish::FreshSeed();
            KeepSkirmishChoices(s);
            StartSkirmish(s);
            return true;
        }
        case CmdSkirmishStart:
            chainAt = -1;
            // (update 330, the owner) past the original's numbers only through a warning, the original's the advised
            if (SkirmishChoices().perObject > MostAdvisedPerObject)
            {
                auto m = NewMenu(CmdSkirmishAnyway);
                m->AddHeadingText(res.String(enginetext::Skirmish));     // (update 331: the heading every menu has)
                m->AddTextBlock(m->WrapBlock(res.String(enginetext::SkBeyondOriginal)));
                m->AddButtonText(CmdSkirmishAnyway, res.String(enginetext::SkPlayAnyway));
                m->AddBottomButton(CmdSkirmish, 0x40F);
                m->FocusLast();
                Show(std::move(m));
                return true;
            }
            [[fallthrough]];
        case CmdSkirmishAnyway:
            skirmishReplay.reset();
            StartSkirmish(SkirmishChoices());
            return true;
        case CmdSkirmishAgain:
            // the last skirmish played (a replay's own settings too), its seed and all
            skirmishReplay.reset();
            StartSkirmish(skirmishLast ? *skirmishLast : SkirmishChoices());
            return true;
        case CmdSkirmishReplay:
        {
            skirmish::Settings s;
            BattleMap::Record r;
            skirmishReplaySums.clear();
            const bool read = ReadSkirmishRecord(s, r, &skirmishReplaySums, &skirmishReplayEndTick, &skirmishReplayEndCommand);
            if (read && s.kind != skirmish::Kind::Battle) recordRefusal = 8;   // (a record is of a battle; a campaign is its save)
            if (!read || recordRefusal)
            {
                // (update 344, MODES.md lock-down 6: every refusal says why) on screen, not only in the log
                static const int Reasons[9] = { 0, enginetext::RcUnreadable, enginetext::RcNewer, enginetext::RcCheat, enginetext::RcTicks,
                                                enginetext::RcStart, enginetext::RcOtherGame, enginetext::RcUnreadable, enginetext::RcNotBattle };
                auto m = NewMenu(CmdBadSave);
                m->AddHeadingText(res.String(enginetext::RcHeading));
                m->AddTextBlock(m->WrapBlock(res.String(Reasons[std::clamp(recordRefusal, 1, 8)])));
                m->AddBottomButton(CmdSkirmish, 0x40F);
                Show(std::move(m));
                return true;
            }
            skirmishReplay = std::move(r);
            const skirmish::Settings keep = SkirmishChoices();
            StartSkirmish(s);
            KeepSkirmishChoices(keep);      // (the menu's own choices stay as they were; Again plays the replay's)
            return true;
        }
        default:
            return false;
        }
    }

    void FrontEnd::StartSkirmish(const skirmish::Settings& choices)
    {
        KeepSkirmishChoices(choices);       // (its seed kept: Again plays the same one)
        const skirmish::Settings s = skirmish::Resolve(choices, NeighboursOf);
        skirmishLast = choices;
        SDL_Log("Skirmish: starting %s", skirmish::Describe(s).c_str());
        if (s.kind == skirmish::Kind::WarMap) { StartSkirmishCampaign(s); return; }
        if ((s.faction == 0) != res.Human()) SwitchSide(s.faction == 0);
        skirmishActive.reset();
        // (update 337, a developer's: WOWENGINE_SKIRMISH_START names another start file, a civil war's or a custom
        // campaign's, to build the battle from: for checking how its battles look; docs/TESTING.md "Retreat arrows")
        const char* startOverride = std::getenv("WOWENGINE_SKIRMISH_START");
        std::string start = startOverride && *startOverride ? startOverride : res.Human() ? "Human.000" : "Martian.000";
        // (round 450) an enemy of the player's own faction: the battle made on a civil war's start of that faction
        // (core/CivilWar.h, the draft layout), written beside the saves for the war map to start from
        if (s.civilWar == 1 && !(startOverride && *startOverride))
            if (auto base = files.Resolve(start))
                try
                {
                    const Campaign kind = res.Human() ? Campaign::HumanCivilWar : Campaign::MartianCivilWar;
                    // the layout from dat\CivilWar.txt when there is one, as a new civil war's (FrontEnd::NewCampaignFile)
                    CivilWarLayout layout = CivilWarLayout::Default(kind);
                    if (auto txt = files.Resolve("dat\\CivilWar.txt"))
                    {
                        std::vector<std::string> warnings;
                        layout = CivilWarLayout::Parse(ReadFileText(*txt), kind, warnings);
                    }
                    SaveFile made = MakeCivilWarStart(SaveFile::Parse(ReadFileBytes(*base)), kind, layout);
                    std::error_code ec;
                    std::filesystem::create_directories(SaveFolder(), ec);
                    const std::vector<uint8_t> bytes = made.Write();
                    std::ofstream out(SaveFolder() / "Skirmish.civil", std::ios::binary);
                    out.write(reinterpret_cast<const char*>(bytes.data()), std::streamsize(bytes.size()));
                    out.close();
                    start = "SaveGame\\Skirmish.civil";
                    SDL_Log("Skirmish: a civil war's battle, the %s on both sides", res.Human() ? "Humans" : "Martians");
                }
                catch (const std::exception& e) { SDL_Log("Skirmish: the civil war's start couldn't be made (%s)", e.what()); }
        StartWarMap(start, res.String(enginetext::Skirmish));
        WarMap* map = ActiveWarMap();
        if (!map || !map->MakeSkirmishBattle(s))
        {
            warMap.reset();
            auto m = NewMenu(CmdBadSave);
            m->AddHeadingText(res.String(enginetext::SkCouldNot));
            m->AddBottomButton(CmdSkirmish, 0x40F);
            Show(std::move(m));
            return;
        }
        skirmishActive = s;
        skirmishStarted = std::chrono::steady_clock::now();
        // the battle's random numbers from the seed (the game's srand and its table), so the same seed is the same
        // battle wherever it's played
        random::StartMatch(skirmish::GameSeed(s.seed));
        // (update 328, the owner: the music stopped as the battle began) into the briefing as a campaign's battle goes:
        // the war map's sounds and music stopped and its music step left behind, or its timer (set as the war map
        // was made, 5 seconds) went on running under the battle and its step stopped the battle's track
        BriefingTransition();
        Execute({ Briefing::Id, 0 });
    }

    // After the debriefing: who holds the sector now, against which side the player was
    void FrontEnd::ShowSkirmishResult()
    {
        // (round 363) the colours' preview battle: no history, no record, back to the Colours menu
        if (colourPreview)
        {
            colourPreview = false;
            skirmishActive.reset();
            skirmishReplay.reset();
            warMap.reset();
            ShowMenu(ColourPicker(0x90), 0x90);
            return;
        }
        const skirmish::Settings s = *skirmishActive;
        WarMap* map = ActiveWarMap();
        // (round 572) a demo taken over on the other side: the war map's view went with it (so Mine is that side's), the
        // defending and attacking the other way round
        const bool other = demoTaken == 1;
        demoTaken = -1;
        demoLines.clear();
        const bool mine = map && map->Mine(s.sector);
        const bool defends = s.defends != other;
        const bool won = mine;      // (defending, the base held; attacking, it taken)
        const int line = defends ? (mine ? enginetext::SkHeld : enginetext::SkFell) : (mine ? enginetext::SkTook : enginetext::SkRepelled);
        const std::string text = enginetext::FillText(res.String(line), res.String(warmap::NameText(s.sector)));
        // the history: one line a skirmish (docs/SKIRMISH.md "The history"); a replay isn't one
        if (!skirmishReplay)
        {
            const auto seconds = std::chrono::duration_cast<std::chrono::seconds>(std::chrono::steady_clock::now() - skirmishStarted).count();
            const std::time_t now = std::time(nullptr);
            char date[32] = {};
            std::strftime(date, sizeof date, "%Y-%m-%d %H:%M", std::localtime(&now));
            std::error_code ec;
            const std::filesystem::path folder = SaveFolder();
            std::filesystem::create_directories(folder, ec);
            std::ofstream out(folder / "Skirmish.txt", std::ios::app | std::ios::binary);
            out << date << "  " << skirmish::Describe(s) << "  result=" << (won ? "won" : "lost") << " seconds=" << seconds
                << " rules=" << RulesFingerprint() << "\r\n";
        }
        SDL_Log("Skirmish: %s (%s)", won ? "won" : "lost", text.c_str());
        const bool replayed = skirmishReplay.has_value();
        if (!replayed) WriteSkirmishRecord(s);
        skirmishReplay.reset();
        auto m = NewMenu(CmdSkirmish);
        m->AddHeadingText(res.String(won ? enginetext::SkVictory : enginetext::SkDefeat));
        m->AddTextBlock(m->WrapBlock(text + "\n" + res.String(enginetext::SkSeed) + " " + skirmish::Code(s.seed)));
        AddEarthLine(*m);       // (round 409, TASKLIST Q9) Original or Custom, with its counts
        // (round 508, V034-PLAN.md 2.6) a seed chain going: this game's result kept, then its next game, or the tally
        // once it's done; any game played (not a replay) can be added to My chain.txt
        bool chainNext = false;
        size_t nextRow = 0;
        if (chainAt >= 0 && size_t(chainAt) < chainResults.size() && !replayed)
        {
            chainResults[size_t(chainAt)] = won ? 1 : 0;
            if (size_t(chainAt) + 1 < chainLines.size())
            {
                nextRow = m->ButtonCount();
                m->AddButtonText(0x90A5, enginetext::FillText(res.String(enginetext::ScNext), std::to_string(chainAt + 2) + "/" + std::to_string(chainLines.size())));
                chainNext = true;
            }
            else
            {
                const auto wins = std::count(chainResults.begin(), chainResults.end(), 1);
                m->AddTextBlock(m->WrapBlock(enginetext::FillText(res.String(enginetext::ScDone), std::to_string(wins) + "/" + std::to_string(chainResults.size()))));
                chainAt = -1;
            }
        }
        m->AddButtonText(CmdSkirmishAgain, res.String(enginetext::SkAgain));
        m->AddButtonText(CmdSkirmishNew, res.String(enginetext::SkNewBattle));
        m->AddButtonText(CmdSkirmishReplay, res.String(enginetext::SkReplay));
        if (!replayed) m->AddButtonText(0x90A6, res.String(enginetext::ScAdd));
        m->AddBottomButton(CmdSkirmish, 0x40F);
        m->FocusLast();
        if (chainNext) m->FocusAt(nextRow);     // (Enter goes on with the chain)
        skirmishActive.reset();
        warMap.reset();
        Show(std::move(m));
    }
}

namespace wow
{
    // A random campaign goes the way a new campaign does (Start New Campaign: the slot to replace, its name, the
    // intro), its sectors made from the seed once its war map is up (FrontEnd.cpp, 0x8A)
    // (round 555, SKIRMISH.md "Network skirmishes") the Skirmish menu's settings made in a network match's slot as a
    // single player's are (a random campaign: its sectors from the seed; a battle: its sector with its forces, bases
    // and sides, the battle to come), saved there for the match to send as its start. The side switched to the
    // settings' faction first; a battle against the player's own faction on a civil war's start of it
    // (round 554, 555) the sides in words, as the Skirmish menu's Sides row and the Host Game menu show them: how many,
    // a base each, and who's with whom ("1+3 v 2+4"; each against each without teams)
    std::string FrontEnd::SkirmishSidesText(const skirmish::Settings& s) const
    {
        auto text = [&](int id) { return res.String(id); };
        auto fill = [&](int id, const std::string& value) { return enginetext::FillText(text(id), value); };
        std::string value = std::to_string(s.sides);
        if (s.bases >= 2) value = fill(enginetext::SkBaseEach, value);
        if (s.sides > 2)
        {
            std::string groups;
            std::string seen;
            const std::string& t = s.teams;
            for (int i = 0; i < s.sides; i++)
            {
                const char team = i < int(t.size()) ? t[size_t(i)] : char('4' + i);
                if (seen.find(team) != std::string::npos) continue;
                seen += team;
                std::string g;
                for (int j = i; j < s.sides; j++)
                    if ((j < int(t.size()) ? t[size_t(j)] : char('4' + j)) == team) g += (g.empty() ? "" : "+") + std::to_string(j + 1);
                groups += (groups.empty() ? "" : " v ") + g;
            }
            value += ", " + (t.empty() ? text(enginetext::SkEachAgainst) : groups);
        }
        if (s.bots && s.kind == skirmish::Kind::Battle) value = fill(enginetext::SkBotsEach, value);     // (round 556)
        return value;
    }

    bool FrontEnd::MakeMatchSkirmish(int slot, skirmish::Settings& made)
    {
        const skirmish::Settings s = skirmish::Resolve(SkirmishChoices(), NeighboursOf);
        if ((s.faction == 0) != res.Human()) SwitchSide(s.faction == 0);
        const bool battle = s.kind == skirmish::Kind::Battle;
        customCampaign = false;
        civilOtherSide = false;
        campaign = battle && s.civilWar == 1 ? CivilWarHere() : Campaign::Regular;
        if (!battle) skirmishCampaign = s;      // (its earth: MultiverseGame() for the new campaign's file)
        std::string name = res.String(battle ? enginetext::Skirmish : s.Multiverse() ? enginetext::MvName : enginetext::SkWarMap) + " " + skirmish::Code(s.seed);
        if (name.size() > SaveSlot::NameLength) name.resize(SaveSlot::NameLength);
        bool ok = NewCampaignFile(slot, name);
        if (ok)
        {
            StartWarMap(SlotGamePath(slot), name, slot);
            WarMap* map = ActiveWarMap();
            const bool moved = !battle && !s.Multiverse() && MoveOriginalHomes(s.humanHome, s.martianHome);
            ok = map && (battle ? map->MakeSkirmishBattle(s) : map->MakeSkirmishCampaign(s));
            if (ok)
            {
                if (moved)
                {
                    const std::string homes = std::to_string(warmap::Geo().humanHome) + ":" + std::to_string(warmap::Geo().martianHome) + "\r\n";
                    WriteSaveFile(SlotFile(slot).string() + ".homes", std::vector<uint8_t>(homes.begin(), homes.end()));
                }
                SaveCampaign();
            }
        }
        skirmishCampaign.reset();
        made = s;
        SDL_Log("Network skirmish: %s %s in slot %d", ok ? "made" : "couldn't be made:", skirmish::Describe(s).c_str(), slot);
        return ok;
    }

    // (round 562, V034-PLAN.md 5.5, the owner: "the ability to use a battle map as the starting level or entry point to a
    // game rather than the warmap, then return to the warmap") the war map game's opening battle: home (-1) the
    // player's home attacked from a neighbour (the other side's if one is); front (-2) one of the other side's sectors
    // beside the player's, drawn from the seed, attacked from the player's own; a sector's number, attacked if it's the
    // player's, else attacked by the player. The sector made as a battle skirmish's (WarMap::MakeSkirmishBattle: its
    // base, the forces from the seed's size), then the briefing and the battle; its end hands on to the war map as any
    // campaign battle's does
    // (round 565, V034-PLAN.md 5.7) the Skirmish menu (or its More choices) shown again
    void FrontEnd::BackToSkirmishMenu(int menu)
    {
        if (menu == CmdSkirmishMore) ShowMenu(SkirmishMoreMenu(), CmdSkirmish);
        else ShowMenu(SkirmishMenu(), skirmishForMatch ? CmdMpHostMenu : CmdMainMenu);
    }

    bool FrontEnd::OpenWithBattle(WarMap& map, const skirmish::Settings& s, int opening)
    {
        auto neighbours = [](int sector) { std::vector<int> n; for (const int* p = warmap::Neighbours(sector); *p >= 0; p++) if (*p >= 1) n.push_back(*p); return n; };
        skirmish::Stream draw(s.seed, "opening");
        int sector = 0, from = 0, defends = 1;
        auto pickFrom = [&](bool theirs) {
            const std::vector<int> n = neighbours(sector);
            for (int x : n) if (theirs ? map.Theirs(x) : map.Mine(x)) return x;
            return n.empty() ? 0 : n[0];
        };
        if (opening == -2)
        {
            std::vector<int> front;
            for (int x = 1; x <= warmap::Count(); x++)
                if (map.Theirs(x)) for (int y : neighbours(x)) if (map.Mine(y)) { front.push_back(x); break; }
            if (!front.empty()) { sector = front[size_t(draw.Below(int(front.size())))]; defends = 0; from = pickFrom(false); }
            else opening = -1;
        }
        if (opening == -1) { sector = map.PlayerHome(); defends = 1; from = pickFrom(true); }
        if (opening >= 1)
        {
            sector = std::min(opening, warmap::Count());
            defends = map.Theirs(sector) ? 0 : 1;
            from = pickFrom(defends == 1);
        }
        if (sector < 1 || from < 1)
        {
            SDL_Log("Opening battle: no sector for it (opening=%d), the war map at once", opening);
            return false;
        }
        skirmish::Settings b = s;
        b.kind = skirmish::Kind::Battle;
        b.sectors = 0;
        b.sector = sector;
        b.from = from;
        b.defends = defends;
        if (b.base < 0) b.base = 1;
        if (b.size < 0) b.size = 1;
        if (!map.MakeSkirmishBattle(b))
        {
            SDL_Log("Opening battle: sector %d couldn't be made, the war map at once", sector);
            return false;
        }
        SDL_Log("Opening battle: sector %d, the player %s, from sector %d", sector, defends ? "defending" : "attacking", from);
        BriefingTransition();
        Execute({ Briefing::Id, 0 });
        return true;
    }

    void FrontEnd::StartSkirmishCampaign(const skirmish::Settings& s)
    {
        editorStartSeed = 0;    // (round 453: the editors' Ctrl+F3 sets it again once this returns)
        if ((s.faction == 0) != res.Human()) SwitchSide(s.faction == 0);
        skirmishCampaign = s;
        campaignName = res.String(s.Multiverse() ? enginetext::MvName : enginetext::SkWarMap) + " " + skirmish::Code(s.seed);
        if (campaignName.size() > SaveSlot::NameLength) campaignName.resize(SaveSlot::NameLength);
        Execute({ 0x8138, 0 });     // Start New Campaign
    }
}

namespace wow
{
    // The record (docs/SKIRMISH.md "Records", Game Hooks v1): text, so it can be read, compared and kept. Its header
    // (game-record, game, update, hooks, rules, tick-hz, start, settings, cheats when any), "---", then the orders a
    // line each (the tick it was carried out on, the command's code, who gave it, its six arguments, "|", its ids),
    // the checksums ("=tick sum") and its end. The one before is kept as Skirmish.previous.rec, as the logs are.
    bool FrontEnd::WriteSkirmishRecord(const skirmish::Settings& s) const
    {
        const std::filesystem::path folder = SaveFolder();
        std::error_code ec;
        std::filesystem::create_directories(folder, ec);
        const std::filesystem::path file = folder / "Skirmish.rec", previous = folder / "Skirmish.previous.rec";
        if (std::filesystem::exists(file)) std::filesystem::rename(file, previous, ec);
        std::ofstream out(file, std::ios::binary);
        if (!out) return false;
        // (update 310) Game Hooks v1 (docs/HOOKS.md): the header, the settings, then the orders and the checksums in
        // tick order, and the end
        out << "game-record 1\r\ngame wowengine " << WOWENGINE_VERSION << "\r\nupdate " << WOWENGINE_UPDATE << "\r\nhooks 1\r\nrules " << RulesFingerprint()
            << "\r\ndata " << RecordData()     // (round 491) the data it was played with, the editors' saved changes among it
            << "\r\ntick-hz 30\r\nstart seed\r\nsettings " << skirmish::Describe(s) << "\r\n";
        if (skirmishBothAi) out << "ai both\r\n";     // (round 572: a demo battle taken over, begun with the computer on both sides)
        // (update 335) the typed cheats it was played with, when any: a replay plays with the same
        if (skirmishCheats)
        {
            out << "cheats";
            for (const Named& c : CheatNames) if (skirmishCheats & c.value) out << " " << c.word;
            out << "\r\n";
        }
        out << "---\r\n";
        size_t o = 0, c = 0;
        int last = 0;
        char hex[24];
        while (o < skirmishRecord.size() || c < skirmishSums.size())
        {
            const bool order = o < skirmishRecord.size() && (c >= skirmishSums.size() || skirmishRecord[o].first <= skirmishSums[c].first);
            if (order)
            {
                const auto& [tick, cmd] = skirmishRecord[o++];
                out << tick << ' ' << cmd.code << ' ' << int(cmd.player);
                for (int32_t a : cmd.args) out << ' ' << a;
                out << " |";
                for (int32_t id : cmd.ids) out << ' ' << id;
                out << "\r\n";
                last = std::max(last, tick);
            }
            else
            {
                std::snprintf(hex, sizeof hex, "%016llX", static_cast<unsigned long long>(skirmishSums[c].second));
                out << '=' << skirmishSums[c].first << ' ' << hex << "\r\n";
                last = std::max(last, skirmishSums[c].first);
                c++;
            }
        }
        // how it ended: Auto Resolve or Return at that tick (a replay leaves the same way), else the battle decided
        if (skirmishEndTick >= 0) last = std::max(last, skirmishEndTick);
        out << "end " << last;
        for (const Named& e : EndNames) if (skirmishEndCommand == e.value) out << " " << e.word;
        out << "\r\n";
        SDL_Log("Skirmish: the record written (%zu orders, %zu checksums)", skirmishRecord.size(), skirmishSums.size());
        return bool(out);
    }

    // Both forms: Game Hooks v1 ("game-record 1") and update 309's ("WoWEngine skirmish record 1": the settings on its
    // second line, no checksums)
    bool FrontEnd::ReadSkirmishRecord(skirmish::Settings& s, BattleMap::Record& r, BattleMap::Sums* sums, int* endTick, int* endCommand) const
    {
        recordRefusal = 0;
        // (update 344, MODES.md lock-down 6) why a record is refused, for the menu to say as well as the log
        auto refuse = [this](int why) { recordRefusal = why; return false; };
        if (endTick) *endTick = -1;
        if (endCommand) *endCommand = 0;
        std::ifstream in(replayFile.empty() ? SaveFolder() / "Skirmish.rec" : replayFile, std::ios::binary);
        std::string line;
        auto next = [&]() {
            if (!std::getline(in, line)) return false;
            while (!line.empty() && (line.back() == '\r' || line.back() == '\n')) line.pop_back();
            return true;
        };
        if (!next()) return refuse(1);
        std::optional<skirmish::Settings> parsed;
        bool separated = false;
        replayRules.clear();
        replayData.clear();
        replayBothAi = false;
        skirmishReplayCheats = 0;
        if (line.rfind("game-record", 0) == 0)
        {
            // (update 326, wave 1: the first line's own number, which the loop below never sees)
            if (std::atoi(line.c_str() + 11) > 1)
            {
                SDL_Log("Skirmish: the record is of format %s, newer than this build's 1: not played", line.c_str() + 12);
                return refuse(2);
            }
            // (update 316, HOOKS.md "Version manifests") a record this build can't hold is refused, and the log says why
            while (next())
            {
                if (line == "---") { separated = true; break; }
                if (line.rfind("settings ", 0) == 0) parsed = skirmish::Parse(line.substr(9));
                else if (line.rfind("rules ", 0) == 0) replayRules = line.substr(6);
                else if (line.rfind("data ", 0) == 0) replayData = line.substr(5);     // (round 491)
                else if (line == "ai both") replayBothAi = true;                        // (round 572)
                else if (line.rfind("cheats", 0) == 0)
                {
                    std::istringstream words(line.substr(6));
                    for (std::string w; words >> w;)
                    {
                        int flag = 0;
                        for (const Named& c : CheatNames) if (w == c.word) flag = c.value;
                        if (flag) skirmishReplayCheats |= flag;
                        else { SDL_Log("Skirmish: the record's cheat \"%s\" isn't one this build knows: not played", w.c_str()); return refuse(3); }
                    }
                }
                else if (line.rfind("tick-hz ", 0) == 0 && std::atoi(line.c_str() + 8) != 30)
                {
                    SDL_Log("Skirmish: the record is at %s ticks a second, not this build's 30: not played", line.c_str() + 8);
                    return refuse(4);
                }
                else if (line.rfind("start ", 0) == 0 && line != "start seed")
                {
                    SDL_Log("Skirmish: the record starts from %s, which this build can't make: not played", line.c_str() + 6);
                    return refuse(5);
                }
                else if (line.rfind("game-record ", 0) == 0 && std::atoi(line.c_str() + 12) > 1)
                {
                    SDL_Log("Skirmish: the record is of format %s, newer than this build's 1: not played", line.c_str() + 12);
                    return refuse(2);
                }
                else if (line.rfind("hooks ", 0) == 0 && std::atoi(line.c_str() + 6) > 1)
                {
                    SDL_Log("Skirmish: the record is of hooks version %s, newer than this build's 1: not played", line.c_str() + 6);
                    return refuse(2);
                }
                else if (line.rfind("game ", 0) == 0 && line.rfind("game wowengine", 0) != 0)
                {
                    SDL_Log("Skirmish: the record is another game's (%s): not played", line.c_str() + 5);
                    return refuse(6);
                }
            }
        }
        else if (line.rfind("WoWEngine skirmish record", 0) == 0)
        {
            if (next()) parsed = skirmish::Parse(line);
            next();     // the engine
            separated = true;
            SDL_Log("Skirmish: an update 309 record (no checksums, groups by number): it may not play back the same");
        }
        if (!parsed) return refuse(1);
        if (!separated) { SDL_Log("Skirmish: the record has no \"---\" line after its header: not played"); return refuse(7); }
        // (update 326, wave 1) a record made under other rules may well play differently: said, and kept for --verify
        if (ReplayDataDiffers())
            SDL_Log("Skirmish: the record was made with data %s, this game's is %s (OBJ.ojd, AI.ojd or the mods changed): it may play differently",
                    replayData.c_str(), RecordData().c_str());
        if (!replayRules.empty() && replayRules != RulesFingerprint())
            SDL_Log("Skirmish: the record was made under rules %s, this game's are %s: it may play differently", replayRules.c_str(), RulesFingerprint().c_str());
        s = *parsed;
        r.clear();
        while (next())
        {
            if (line.empty()) continue;
            if (line.rfind("end", 0) == 0)
            {
                int tick = -1;
                char how[16] = {};
                const int n = std::sscanf(line.c_str() + 3, "%d %15s", &tick, how);
                if (n == 2 && endTick && endCommand)
                {
                    *endTick = tick;
                    *endCommand = 0;
                    for (const Named& e : EndNames) if (std::string(how) == e.word) *endCommand = e.value;
                }
                continue;
            }
            // (update 326, wave 1) a line that can't be read refuses the record, rather than playing something else
            auto bad = [&](const char* why) { SDL_Log("Skirmish: the record's line \"%s\" %s: not played", line.c_str(), why); return false; };
            if (line[0] == '=')
            {
                int tick = 0;
                char hex[32] = {};
                if (std::sscanf(line.c_str() + 1, "%d %31s", &tick, hex) != 2) return bad("isn't a checksum");
                char* end = nullptr;
                const unsigned long long sum = std::strtoull(hex, &end, 16);
                if (!end || *end != 0 || end == hex) return bad("has a checksum that isn't hexadecimal");
                if (sums && !sums->empty() && tick <= sums->back().first) return bad("is out of tick order");
                if (sums) sums->push_back({ tick, sum });
                continue;
            }
            std::istringstream words(line);
            int tick = 0, code = 0, player = 0;
            game::Command c;
            if (!(words >> tick >> code >> player)) return bad("isn't an order");
            c.code = uint16_t(code);
            c.player = uint8_t(player);
            for (int32_t& a : c.args) words >> a;
            std::string bar;
            words >> bar;
            if (!words || bar != "|") return bad("has arguments that aren't numbers");
            for (int32_t id; words >> id;) c.ids.push_back(id);
            if (!words.eof()) return bad("has ids that aren't numbers");
            if (!r.empty() && tick < r.back().first) return bad("is out of tick order");
            r.push_back({ tick, std::move(c) });
        }
        return true;
    }
}

namespace wow
{
    FrontEnd::ArenaStatus FrontEnd::Arena() const
    {
        ArenaStatus a;
        for (Screen* sc : { battleMap.get(), screen.get() })
            if (sc && sc->Id() == BattleMap::Id)
            {
                const auto* b = static_cast<const BattleMap*>(sc);
                a.inBattle = true;
                a.decided = b->Decided();
                a.tick = b->Tick();
                b->SideCounts(a.counts);
                for (int side = 0; side < 2; side++)
                    if (a.counts[side] && a.counts[side] <= 3) a.few += (a.few.empty() ? "" : " ") + std::string(side ? "computer:" : "player:") + b->SideUnits(side == 0);
            }
        return a;
    }
    std::string FrontEnd::LastSkirmishLine() const
    {
        return skirmishActive ? skirmish::Describe(*skirmishActive) : skirmishLast ? skirmish::Describe(*skirmishLast) : std::string("-");
    }
}
