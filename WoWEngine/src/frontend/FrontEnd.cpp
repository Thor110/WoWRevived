#include "frontend/FrontEnd.h"
#include "core/Station.h"
#include "core/StateSpace.h"
#include "core/FileBytes.h"
#include "core/Wav.h"
#include "core/EngineText.h"

#include "core/AiTable.h"
#include "core/Crumb.h"
#include "core/Random.h"
#include "frontend/MovieScreen.h"
#include "frontend/Splash.h"
#include "frontend/PanelLayer.h"
#include "frontend/Menu.h"
#include "core/SaveGame.h"
#include "core/CivilWar.h"
#include "frontend/ResearchScreen.h"
#include "warmap/EarthPaint.h"
#include "warmap/WarMap.h"
#include "battlemap/BattleMap.h"
#include "core/ObjOjd.h"

#include <cctype>
#include <fstream>
#include <iterator>
#include <map>

#include <SDL3/SDL.h>

#include "warmap/Generate.h"
#include "core/LandMaker.h"
#include "core/Package.h"
#include "core/ProcMap.h"
#include "core/Railways.h"
#include "core/Fractal.h"
#include "core/SettingsTable.h"
#include "frontend/MapPreview.h"
#include "core/InputNames.h"
#include "core/Seasons.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <ctime>

namespace wow
{
    namespace
    {
        // Command ids sent by the front-end buttons
        constexpr int CmdMainMenu = 0x90;
        constexpr int CmdOptions = 0x8E;
        constexpr int CmdQuitMenu = 0x80B6;
        constexpr int CmdQuitGame = 0x70;
        constexpr int CmdLoadGame = 0x6F;
        constexpr int CmdNewCampaign = 0x8138;
        constexpr int CmdAutoSlot = 0x90BF;     // (round 565) a new campaign's slot taken without asking
        constexpr int CmdSinglePlayer = 0xA0;     // "Single Player Campaign" (network version's main menu)
        constexpr int CmdNetwork = 0xA4;          // "Network Campaign" / "Join Network Campaign": service providers
        constexpr int CmdNetworkHost = 0x9F;      // Human games host ...
        constexpr int CmdJoinNetwork = 0xA6;      // ... Martian games join
        constexpr int CmdNewNetworkGame = 0xA1;   // "Start New Network Game": waiting for the other player
        constexpr int CmdLoadNetworkGame = 0xA2;  // "Load Network Campaign"
        constexpr int CmdStartNetworkGame = 0xA5; // a session picked (also 0xAB)
        constexpr int CmdWaitingForPlayer = 0xAC;
        constexpr int CmdInsertCd = 0x8133;       // param: the command to send once the right disc is in
        constexpr int CmdInsertCdProceed = 0x8024;
        constexpr int CmdReplaceCampaign = 0x8140; // also "no campaign in that slot": on to naming it
        constexpr int CmdEditCampaign = 0x8139;   // "Begin Campaign"
        constexpr int CmdIntro = 0x8037;          // plays INTRO, then 0x8A
        constexpr int CmdRageLogo = 0x8036;       // plays RAGELOGO, then 0x8038 (start-up, after the disc check)
        constexpr int CmdTitle = 0x8038;          // plays TITLE, then the main menu
        constexpr int CmdStartCampaign = 0x8A;    // the war map
        constexpr int CmdGameOver = 0x80FE;       // the war map's end (lParam the ending, 0x4212A0)
        constexpr int CmdWarMapMenu = 0x80B5;     // the war map's Escape menu
        constexpr int CmdSoundControl = 0x3ED;
        constexpr int CmdDisplaySettings = 0x3EF;
        constexpr int CmdCriticalEvents = 0x8117;
        constexpr int CmdModernOptions = 0x9001;  // the engine's own menu (no such command in the game)
        constexpr int CmdModernGameplay = 0x9004; // the engine's own: Modern Options' rules of play (update 246)
        constexpr int CmdComputerPlayer = 0x9034; // the computer player's menu, from Modern Gameplay (update 342)
        constexpr int CmdModernDefaults = 0x9035; // Modern Gameplay's rows to their defaults (update 342)
        constexpr int CmdDifficulty = 0x9036;     // the difficulty's menu, from Modern Gameplay (update 345)
        constexpr int CmdPodCount = 0x9079, CmdPodInterval = 0x907A;   // (round 437) the pods' rows on Modern Gameplay
        constexpr int CmdPodSector = 0x9081, CmdPodLoad = 0x9082;      // (round 475) where they land, what they carry
        constexpr int CmdMapBuildings = 0x90C5;                        // (round 581, V034-PLAN.md 5.13) The map's buildings
        constexpr int CmdBuildableScenery = 0x90C6;                    // (round 583) its Buildable scenery pages (param: the page)
        constexpr int CmdCarrying = 0x90BD;                            // (round 564, V034-PLAN.md 5.10) the Carrying menu
        constexpr int CmdPodsMenu = 0x90C1, CmdPodResearchHours = 0x90C2, CmdCarryResearchHours = 0x90C3; // (round 577)
        constexpr int CmdOriginalOptions = 0x90C9, CmdOriginalReset = 0x90CA;   // (round 629) Original Options and its reset
        constexpr int CmdPodRequests = 0x9083;                         // (round 476) a pod asked for in play
        constexpr int CmdCustomCampaigns = 0x9005;  // the engine's own (update 246): the Custom Campaigns menu
        constexpr int CmdCustomStart = 0x9006;      // the same: start the custom campaign param (its place in the list)
        constexpr int CmdCustomLoad = 0x9007;       // the same: the Load menu of the custom saves
        constexpr int CmdMultiverseLoad = 0x9051;   // (round 369) the Load menu of the Multiverse saves (GameSave)
        constexpr int CmdSkirmishMenu = 0x9020;     // (Skirmish.cpp's CmdSkirmish: back to its menu)
        constexpr int CmdCustomPage = 0x9008;       // the same: the Custom Campaigns menu's page, param +1 or -1
        constexpr int CmdBadSave = 0x9009;          // the engine's own (update 248): a save that can't be read
        constexpr int CmdCivilSide = 0x900A;        // the engine's own (update 261): a civil war's side chosen, param 1 the second
        constexpr int CmdCustomIntro = 0x900B;      // the engine's own (update 264): a new custom campaign's intro movie
        constexpr int CmdCustomBriefing = 0x900C;   // the same: its briefing, param 0 the first page, +1 / -1 a page on or back
        constexpr int CmdAutoResolve = 0x900D;      // the engine's own (update 270): Battle Options' Auto Resolve Battle
        constexpr int CmdMultiplayer = 0x900E;      // the engine's own (update 279): the Multiplayer menu
        constexpr int CmdMultiplayerPart = 0x900F;  // the same: one of its entries, param 0 host, 1 join, 2 load
        constexpr int CmdNewCivilWar = 0x9003;    // the engine's own: Start New Campaign for the side's civil war
        constexpr int CmdSlotPage = 0x9002;       // the engine's own: the Load / Save menu's page, param +1 or -1
        constexpr int CmdSaveMenu = 0x6E;
        constexpr int CmdLoadSlot = 0x80B3;  // + slot: load that save (starts the campaign)
        constexpr int CmdSaveSlot = 0x8142;  // + slot: save the campaign there

        constexpr const char* SoundSection = "Sound\\Volume";

        // The screen modes Display Settings offers: WoWRevived's list (WoWLauncher's supportedResolutions), which
        // goes up to 1920 x 1080 because the extended war map background is only that big. Bigger displays get the
        // picture scaled up. (The original's own table at 0x4B8CA0 is 512 x 384 to 1280 x 1024.)
        struct Mode { int w, h; };
        constexpr Mode Modes[] = {
            { 640, 480 }, { 800, 600 }, { 1024, 768 }, { 1152, 864 }, { 1280, 768 }, { 1280, 800 }, { 1280, 1024 },
            { 1360, 768 }, { 1366, 768 }, { 1600, 900 }, { 1600, 1024 }, { 1680, 1050 }, { 1920, 1080 },
        };

        // The critical event options, in menu order: TEXT.ojd string, [Event] setting, default (0x41E160...)
        struct EventOption { int text; const char* name; bool on; };
        constexpr EventOption Events[] = {
            { 0x413, "Construction Completed", false }, { 0x414, "Unit Manufactured", false },
            { 0x415, "Command Centre Built", false },   { 0x416, "Constructor Idle", true },
            { 0x417, "Facility Idle", true },           { 0x418, "Unit Arrived At Destination", false },
            { 0x419, "Travel Interrupted", true },      { 0x41A, "Research Completed", true },
            { 0x41B, "Resource Warning", false },       { 0x41C, "Resource Alert", true },
        };

        std::string Format(const std::string& text, const char* format, int a, int b = 0)
        {
            char buffer[160];
            std::snprintf(buffer, sizeof(buffer), format, text.c_str(), a, b);
            return buffer;
        }

        // The menus' "Fullscreen View" (0x4061B0): GType 0x36F (humanbd.spr or martbd.spr) with palette group
        // 0x2F6 (F6) in Human games or 0x2F7 (F7) in Martian games.
        constexpr int MenuBackdrop = 0x36F;
    }

    FrontEnd::FrontEnd(Resources& r, FrontEndSettings s, Settings& i, const GameFiles& f)
        : res(r), settings(s), ini(i), files(f), sound(f, r.Human())
    {
        live = this;
        ApplyVolumes();
        // (round 378, docs/FRACTALS.md) the fractal templates: the engine's Fractals (beside the program, or the
        // source folder's in a build run), then the main folder's and each mod's, one of a name replacing the last
        {
            std::map<std::string, fractal::Template> byName;
            std::vector<std::filesystem::path> places(files.Overlays().rbegin(), files.Overlays().rend());
            places.push_back(files.Root());
            for (const auto& place : places)
                if (auto folder = GameFiles::ResolveIn(place, "Fractals"))
                    for (fractal::Template& t : fractal::LoadFolder(folder->string())) byName[t.name] = std::move(t);
            std::vector<fractal::Template> all;
            for (auto& [name, t] : byName) all.push_back(std::move(t));
            SDL_Log("Fractal templates: %zu", all.size());
            fractal::SetTemplates(std::move(all));
        }
        // start-up (WGame::Start 0x402A30): with "Skip" ([Main], byte_4D1361) set, straight to Start New Campaign;
        // otherwise 0x74, the legal splash screens, then the disc check, RAGELOGO, TITLE and the main menu
        if (ini.GetBool("Main", "Skip", false)) Execute({ CmdNewCampaign, 0 });
        else Show(std::make_unique<SplashScreen>(res, Command{ CmdInsertCd, CmdRageLogo }));
    }

    void FrontEnd::ApplyVolumes()
    {
        // [Sound\Volume], 0-1 (the settings at 0x4CA858-0x4CA870, one per sound type, and Master over them all)
        // MODERN FIX: Master is over the music too (the last line). The game's Master doesn't reach the CD.
        static const char* const Types[6] = { "Ambient", "Engine", "Explosions", "Weapons", "Special", "Speech" };
        float types[6];
        for (int t = 0; t < 6; t++) types[t] = ini.GetFloat(SoundSection, Types[t], 1.0f);
        float master = ini.GetFloat(SoundSection, "Master", 1.0f);
        sound.SetVolumes(master, types);
        sound.SetMinimumAudible(ini.GetFloat("Sound", "Minimum Audible Volume", 0.05f));   // 0x4646C0
        sound.SetSearchLibrariesFirst(ini.GetBool("Sound", "Search Libraries First", false));   // 0x465EB0 (update 247)
        sound.SetDebugText(ini.GetBool("Debug", "Dave", false));                          // the developers' flag (docs/ODDITIES.md)
        // the four borders (the settings' text is "%d,%d,%d,%d", 0x411C7C; numbers left out keep the default, so
        // WoWRevived's launcher, which writes the left and top only, leaves the right and bottom as they were)
        auto border = [&](const char* name, Sound::Border b) {
            const std::string text = ini.GetString("Sound", name, "");
            std::sscanf(text.c_str(), "%d,%d,%d,%d", &b.left, &b.top, &b.right, &b.bottom);
            return b;
        };
        Sound::Border inner = border("Inner border", { -320, -200, 320, 200 }), outer = border("Outer border", { -640, -400, 640, 400 });
        Sound::Border innerAmbient = border("Inner Ambient border", { -640, -400, 640, 400 });
        Sound::Border outerAmbient = border("Outer Ambient border", { -960, -600, 960, 600 });
        // 0x464B10 (at the start and on each change of the screen's size): on a screen that isn't 640 wide the
        // inner borders' left and the outer borders' right are multiplied by its width / 640, and the same for
        // the tops and bottoms by its height / 480. Only those sides: the others stay as set (docs/ODDITIES.md).
        int vw = 640, vh = 480;
        for (const Mode& mode : Modes) if (mode.w == sizedW && mode.h == sizedH) { vw = mode.w; vh = mode.h; }
        // (round 405, TASKLIST Q1, ODDITIES.md "sound borders") [Modern] "Sound borders scaled": all four sides scaled,
        // so a sound off to the right of a wide screen is heard as one to the left is; off, the original's two
        const bool allSides = ini.GetBool("Modern", "Sound borders scaled", false);
        if (vw != 640)
        {
            const double f = double(vw) / 640;
            inner.left = int(inner.left * f); outer.right = int(outer.right * f);
            innerAmbient.left = int(innerAmbient.left * f); outerAmbient.right = int(outerAmbient.right * f);
            if (allSides)
            {
                inner.right = int(inner.right * f); outer.left = int(outer.left * f);
                innerAmbient.right = int(innerAmbient.right * f); outerAmbient.left = int(outerAmbient.left * f);
            }
        }
        if (vh != 480)
        {
            const double f = double(vh) / 480;
            inner.top = int(inner.top * f); outer.bottom = int(outer.bottom * f);
            innerAmbient.top = int(innerAmbient.top * f); outerAmbient.bottom = int(outerAmbient.bottom * f);
            if (allSides)
            {
                inner.bottom = int(inner.bottom * f); outer.top = int(outer.top * f);
                innerAmbient.bottom = int(innerAmbient.bottom * f); outerAmbient.top = int(outerAmbient.top * f);
            }
        }
        sound.SetBorders(inner, outer, innerAmbient, outerAmbient);
        // MODERN (update 268, the owner): and under its own [Sound\Volume] "CD Music", Sound Control's slider; the
        // game had no control of the CD's volume
        music.SetVolume(master * std::clamp(ini.GetFloat(SoundSection, "CD Music", 1.0f), 0.0f, 1.0f));
    }

    void FrontEnd::StartAmbient(bool restart)
    {
        // The main menu (0x405ED0) and Game Options (0x406130) start the menu sound only when it isn't playing (the
        // handle released once it has played to its end, 0x464E20), fading it in over 60 ticks; while it plays,
        // going from menu to menu leaves it be.
        if (!restart && sound.Active(ambient)) return;
        sound.Stop(ambient);
        ambient = sound.Play(0x18C);
        sound.FadeIn(ambient, 60);
    }

    void FrontEnd::Show(std::unique_ptr<Screen> next)
    {
        int from = screen ? screen->Id() : 0;
        SDL_Log("Screen 0x%X", next->Id());
        // Leaving the CD Player stops its music. The original doesn't (its CD player has no destructor of its own,
        // so the disc played on until something else used the drive); [WoW Engine] "CD Player Music Continues"
        // = 1 keeps that.
        if (from == CdPlayer::Id && next->Id() != CdPlayer::Id && !ini.GetBool("WoW Engine", "CD Player Music Continues", false))
            music.Stop();
        if (from == CmdSoundControl && (pendingAmbient >= 0 || pendingSpeech >= 0))
        {
            if (pendingAmbient >= 0) ini.SetFloat(SoundSection, "Ambient", pendingAmbient);
            if (pendingSpeech >= 0) ini.SetFloat(SoundSection, "Speech", pendingSpeech);
            pendingAmbient = pendingSpeech = -1.0f;
            ApplyVolumes();
        }
        // a tip belongs to the screen it was asked of
        tip.reset();
        hoverOwner = -2;
        // (round 600, the owner: "none of them return to page 1 after being exited, they all should"; "it always keeps
        // the stored page, even when transitioning between two different menus") a menu's page is kept only while it's
        // made again (a setting changed on page 2) and for its way back from a menu it opened; a menu gone into opens
        // on page 1, and one left by its way back forgets its page
        if (next->Id() != from)
        {
            if (screen && screen->Previous() == next->Id()) menuFilePage.erase(from);
            else menuFilePage.erase(next->Id());
        }
        screen = std::move(next);
        if (auto* menu = dynamic_cast<Menu*>(screen.get())) LayOutMenu(*menu);   // (round 559, WoWEngine.ini)
        sound.SetMenuDuck(screen->Id() == CmdWarMapMenu || screen->Id() == BattleMap::MenuCommand);
        delayed.reset();
        overlay = 0;
        fadeIn = 0;
        // a Fullscreen View fades in from black (0x406310 sends 0x811D). (0x409713's +0x94 is the menu's style, not
        // the view's no-fade byte, so Display Settings fades in as the rest do.)
        if (Fades(*screen)) { fadeIn = 2; overlay = 2; }
        // the "not rebuilt" placeholder returns to the menu it was opened from
        if (!screen->Previous() && screen->Id() != CmdMainMenu)
            screen->SetPrevious(from == CmdOptions || from == CmdLoadGame || from == CmdSaveMenu ? from : CmdMainMenu);
        if (screen->PaletteGroup() != loadedGroup)
        {
            res.LoadShadeGroup(screen->PaletteGroup());
            loadedGroup = screen->PaletteGroup();
        }
        screen->LoadExtraShades();
    }

    // The menu a menu's "Previous Menu" goes back to: the one it was opened from, kept when it's opened again on
    // the way back from one of its own (Options from Sound Control, say), so going back never loops between them.
    int FrontEnd::BackTo(int menu, int current)
    {
        if (screen && screen->Previous() == menu)
        {
            auto kept = menuParents.find(menu);
            if (kept != menuParents.end()) return kept->second;
        }
        menuParents[menu] = current;
        return current;
    }

    void FrontEnd::ShowMenu(std::unique_ptr<Screen> menu, int back)
    {
        menu->SetPrevious(back);
        Show(std::move(menu));
    }

    std::unique_ptr<Menu> FrontEnd::NewMenu(int id)
    {
        return std::make_unique<Menu>(id, res, settings.colours, MenuBackdrop, res.Human() ? 0x2F6 : 0x2F7);
    }

    bool FrontEnd::AnySaveGame() const
    {
        // the same check as the main menu's and load menu's constructors (MODERN: a civil war's saves count too)
        return HighestSave() >= SaveSlot::First || !SavedSlots(true).empty();
    }

    // MODERN ([Modern] "More save slots", on unless turned off): the slots the menus reach. Off, the game's five.
    int FrontEnd::LastSlot() const { return ini.GetBool("Modern", "More save slots", true) ? SaveSlot::Max : SaveSlot::Last; }

    // the slots with a save in them, lowest first, by the SaveGame folder's files
    std::vector<int> FrontEnd::SavedSlots(bool civilWar) const
    {
        std::vector<int> slots;
        auto folder = files.Resolve("SaveGame");
        if (!folder) return slots;
        const std::string side = std::string(res.Human() ? "human" : "martian") + (civilWar ? "cw." : ".");
        std::error_code ec;
        for (const auto& entry : std::filesystem::directory_iterator(*folder, ec))
        {
            std::string name = entry.path().filename().string();
            for (char& c : name) c = char(std::tolower(static_cast<unsigned char>(c)));
            if (name.size() != side.size() + 3 || name.compare(0, side.size(), side) != 0) continue;
            if (!std::all_of(name.begin() + long(side.size()), name.end(), [](char c) { return c >= '0' && c <= '9'; })) continue;
            const int slot = std::atoi(name.c_str() + side.size());
            if (slot >= SaveSlot::First && slot <= LastSlot() && std::find(slots.begin(), slots.end(), slot) == slots.end()) slots.push_back(slot);
        }
        std::sort(slots.begin(), slots.end());
        return slots;
    }

    int FrontEnd::HighestSave() const
    {
        const std::vector<int> slots = SavedSlots();
        return slots.empty() ? 0 : slots.back();
    }

    // MODERN: the slots a menu lists, which it shows five to a page. The pages go by what there is, not by the
    // slots' numbers, so a save dropped in as .999 is on the page after the last save before it, not 199 pages on.
    //   Load: the slots with saves.
    //   Save: the game's five (empty or not), then the slots past them with saves, then one empty slot, the
    //         lowest free one past the five, so there is always room for one more campaign.
    std::vector<int> FrontEnd::MenuSlots(bool load) const
    {
        // MODERN: Load lists the regular saves and then the civil war's (their numbers + CivilSlot); Save lists the
        // kind of campaign being started or played
        if (load && customLoad)
        {
            std::vector<int> all;
            for (int slot : CustomSlots(true)) all.push_back(slot + CustomSlot);
            return SortLoadSlots(std::move(all));
        }
        if (load && multiverseLoad)
        {
            std::vector<int> all;
            for (int slot : MultiverseSlots(true)) all.push_back(slot + MultiverseSlot);
            return SortLoadSlots(std::move(all));
        }
        // (round 369) a Multiverse game's: this faction's saves in GameSave, then the lowest number free
        if (!load && MultiverseGame())
        {
            std::vector<int> slots = MultiverseSlots(true);
            const std::vector<int> taken = MultiverseSlots(false);
            for (int slot = SaveSlot::First; slot <= LastSlot(); slot++)
                if (!std::binary_search(taken.begin(), taken.end(), slot)) { slots.push_back(slot); break; }
            std::sort(slots.begin(), slots.end());
            return slots;
        }
        if (load)
        {
            std::vector<int> all = SavedSlots();
            for (int slot : SavedSlots(true)) all.push_back(slot + CivilSlot);
            return SortLoadSlots(std::move(all));
        }
        // MODERN (update 246): a custom campaign's: this faction's saves, then the lowest number no custom save of
        // either faction has (the other faction's are never offered to be replaced)
        if (customCampaign)
        {
            std::vector<int> slots = CustomSlots(true);
            const std::vector<int> taken = CustomSlots(false);
            for (int slot = SaveSlot::First; slot <= LastSlot(); slot++)
                if (!std::binary_search(taken.begin(), taken.end(), slot)) { slots.push_back(slot); break; }
            std::sort(slots.begin(), slots.end());
            return slots;
        }
        const std::vector<int> saved = SavedSlots(IsCivilWar(campaign));
        std::vector<int> slots;
        for (int slot = SaveSlot::First; slot <= SaveSlot::Last; slot++) slots.push_back(slot);
        for (int slot : saved) if (slot > SaveSlot::Last) slots.push_back(slot);
        for (int slot = SaveSlot::Last + 1; slot <= LastSlot(); slot++)
            if (!std::binary_search(saved.begin(), saved.end(), slot)) { slots.push_back(slot); break; }
        std::sort(slots.begin(), slots.end());
        return slots;
    }

    // (round 518, V034-PLAN.md 2.15) [Modern] "Sort saves": 0 by slot (the game's order), 1 the newest game date first,
    // 2 by campaign (the regular campaign, the civil war, each custom campaign by its file, each made earth) and the
    // newest first within each. A save that can't be read keeps its place at the end.
    std::vector<int> FrontEnd::SortLoadSlots(std::vector<int> slots) const
    {
        const int mode = ini.GetInt("Modern", "Sort saves", 0);
        if (mode != 1 && mode != 2) return slots;
        struct Key { std::string campaign; uint64_t date = 0; bool read = false; };
        std::map<int, Key> keys;
        for (int slot : slots)
        {
            std::string path;
            Key k;
            if (slot >= MultiverseSlot) { path = SaveSlot::MultiversePath(slot - MultiverseSlot); k.campaign = "3"; }
            else if (slot >= CustomSlot)
            {
                path = SaveSlot::CustomPath(slot - CustomSlot);
                k.campaign = "2";
                if (auto link = files.Resolve(path + ".campaign")) k.campaign += ReadFileText(*link);
            }
            else { path = SaveSlot::GamePath(res.Human(), slot % CivilSlot, slot >= CivilSlot); k.campaign = slot >= CivilSlot ? "1" : "0"; }
            if (auto file = files.Resolve(path))
            {
                std::vector<uint8_t> data = ReadFileBytes(*file);
                const bool tagged = data.size() >= EngineSaveHeader && std::memcmp(data.data(), EngineSaveTag, 4) == 0;
                try
                {
                    const SaveInfo info = SaveInfo::Read(std::span<const uint8_t>(data).subspan(tagged ? EngineSaveHeader : 0));
                    k.date = uint64_t(info.Year()) << 32 | uint64_t(info.Month()) << 24 | uint64_t(info.Day()) << 16 |
                             uint64_t(info.Hour()) << 8 | uint64_t(info.Minute());
                    k.read = true;
                }
                catch (...) {}
            }
            keys[slot] = k;
        }
        std::stable_sort(slots.begin(), slots.end(), [&](int a, int b) {
            const Key &x = keys[a], &y = keys[b];
            if (x.read != y.read) return x.read;
            if (mode == 2 && x.campaign != y.campaign) return x.campaign < y.campaign;
            return x.date > y.date;
        });
        return slots;
    }

    // "Next Saves" when there is a page after this one, "Previous Saves" after the first
    void FrontEnd::AddSlotPageButtons(Menu& m, size_t listed)
    {
        if (size_t(slotPage + 1) * PageRows(SaveSlot::PerPage, "Saves") < listed) m.AddButtonText(CmdSlotPage, res.String(enginetext::NextSaves), 1);
        if (slotPage > 0) m.AddButtonText(CmdSlotPage, res.String(enginetext::PreviousSaves), -1);
    }

    std::unique_ptr<Screen> FrontEnd::LoadGame(int previous)
    {
        auto m = std::make_unique<Menu>(CmdLoadGame, res, settings.colours, MenuBackdrop, res.Human() ? 0x2F6 : 0x2F7, 2);
        if (customLoad) m->AddHeadingText(res.String(enginetext::ResumeCustom));   // (MODERN, update 246)
        else if (multiverseLoad) m->AddHeadingText(res.String(enginetext::MvResume));   // (round 369)
        else m->AddHeading(AnySaveGame() ? 0x406 : 0x434); // "Resume Campaign" or "No Saved Campaigns"
        // (MODERN: a page of five; with no more than five saves it is the game's menu as it was)
        const std::vector<int> slots = MenuSlots(true);
        slotPage = std::clamp(slotPage, 0, slots.empty() ? 0 : int(slots.size() - 1) / PageRows(SaveSlot::PerPage, "Saves"));
        for (size_t i = size_t(slotPage) * PageRows(SaveSlot::PerPage, "Saves"); i < slots.size() && i < size_t(slotPage + 1) * PageRows(SaveSlot::PerPage, "Saves"); i++)
        {
            // MODERN: a civil war's name shown with "(Human Civil War)" or "(Martian Civil War)" after it
            if (slots[i] >= MultiverseSlot)
            {
                // (round 409, TASKLIST Q9) a made earth's game: "Custom:" before it, in red, as on the Skirmish menu
                if (auto name = SaveSlot::NameAt(files, SaveSlot::MultiversePath(slots[i] - MultiverseSlot)))
                {
                    m->AddButtonText(CmdLoadSlot, enginetext::FillText(res.String(enginetext::EeCustom), *name), slots[i]);
                    m->WarnLast();
                }
                continue;
            }
            if (slots[i] >= CustomSlot)
            {
                if (auto name = SaveSlot::NameAt(files, SaveSlot::CustomPath(slots[i] - CustomSlot))) m->AddButtonText(CmdLoadSlot, *name, slots[i]);
                continue;
            }
            const bool civil = slots[i] >= CivilSlot;
            if (auto name = SaveSlot::Name(files, res.Human(), slots[i] % CivilSlot, civil))
                m->AddButtonText(CmdLoadSlot, civil ? *name + " " + res.String(res.Human() ? enginetext::HumanCivilWarTag : enginetext::MartianCivilWarTag) : *name, slots[i]);
        }
        AddSlotPageButtons(*m, slots.size());
        m->AddBottomButton(previous, previous == CmdMainMenu ? 0x530 : 0x40F);
        m->FocusLast();                               // 0x42EBE0 on the bottom button
        return m;
    }

    std::unique_ptr<Screen> FrontEnd::SaveGame(int previous)
    {
        auto m = std::make_unique<Menu>(CmdSaveMenu, res, settings.colours, MenuBackdrop, res.Human() ? 0x2F6 : 0x2F7, 2);
        m->AddHeading(0x52D);
        const std::vector<int> slots = MenuSlots(false);
        slotPage = std::clamp(slotPage, 0, int(slots.size() - 1) / PageRows(SaveSlot::PerPage, "Saves"));
        for (size_t i = size_t(slotPage) * PageRows(SaveSlot::PerPage, "Saves"); i < slots.size() && i < size_t(slotPage + 1) * PageRows(SaveSlot::PerPage, "Saves"); i++)
        {
            auto name = SaveSlot::NameAt(files, SlotGamePath(slots[i]));
            m->AddButtonText(CmdSaveSlot, name ? *name : res.String(0x408), slots[i]); // "Empty"
        }
        AddSlotPageButtons(*m, slots.size());
        m->AddBottomButton(previous, previous == CmdMainMenu ? 0x530 : 0x40F);
        return m;
    }

    // MODERN (update 246, docs/CUSTOM.md): the custom campaigns this faction can play: every *.txt in the main
    // folder's Campaigns (update 247; dat\Campaigns before), then in the engine's own Campaigns beside the program or
    // in the source folder (the places its loose dat comes from, so none with --no-loose; a name the game's folder
    // has hides it), read now, those without a kind or of the other faction left out, in the order of their names
    std::vector<CustomCampaign> FrontEnd::FindCustomCampaigns(bool anyFaction) const
    {
        std::vector<CustomCampaign> found;
        std::vector<std::string> seen;
        std::vector<std::filesystem::path> folders;
        for (const std::filesystem::path& place : [&] { std::vector<std::filesystem::path> p{ files.Root() }; for (const auto& o : files.Overlays()) p.push_back(o); return p; }())
        {
            auto folder = GameFiles::ResolveIn(place, "Campaigns");
            std::error_code ec;
            if (!folder || !std::filesystem::is_directory(*folder, ec)) continue;
            bool same = false;
            for (const auto& f : folders) if (std::filesystem::equivalent(f, *folder, ec)) same = true;
            if (!same) folders.push_back(*folder);
        }
        for (const std::filesystem::path& folder : folders)
        {
            std::error_code ec;
            std::vector<std::filesystem::path> texts;
            for (const auto& entry : std::filesystem::directory_iterator(folder, ec))
            {
                std::string lower = entry.path().filename().string();
                for (char& c : lower) c = char(std::tolower(static_cast<unsigned char>(c)));
                // (update 264: a campaign's briefing, <name>.briefing.txt, isn't a campaign of its own)
                const bool briefing = lower.size() > 13 && lower.compare(lower.size() - 13, 13, ".briefing.txt") == 0;
                if (entry.is_regular_file(ec) && lower.size() > 4 && lower.compare(lower.size() - 4, 4, ".txt") == 0 && !briefing &&
                    std::find(seen.begin(), seen.end(), lower) == seen.end())
                {
                    seen.push_back(lower);
                    texts.push_back(entry.path());
                }
            }
            for (const std::filesystem::path& path : texts)
            {
                const std::string body = ReadFileText(path);
                std::vector<std::string> warnings;
                bool ok = false;
                CustomCampaign c = CustomCampaign::Parse(body, path.filename().string(), warnings, ok);
                c.folder = folder;
                for (const std::string& w : warnings) SDL_Log("Custom campaign %s: %s", path.filename().string().c_str(), w.c_str());
                if (ok && (anyFaction || c.human == res.Human())) found.push_back(std::move(c));
            }
        }
        std::sort(found.begin(), found.end(), [](const CustomCampaign& a, const CustomCampaign& b) { return a.name < b.name; });
        return found;
    }

    std::vector<int> FrontEnd::CustomSlots(bool mine, int faction) const
    {
        std::vector<int> slots;
        auto folder = files.Resolve("SaveGame");
        if (!folder) return slots;
        const std::string prefix = "custom.";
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
                // (the faction from the tag's campaign word: a civil war's its own, else the Martian flag)
                auto word = SaveSlot::CampaignWord(files, SaveSlot::CustomPath(slot));
                bool human = res.Human();
                if (word)
                {
                    const Campaign kind = Campaign(*word & CampaignFlags::KindMask);
                    human = IsCivilWar(kind) ? kind == Campaign::HumanCivilWar : !(*word & CampaignFlags::Martian);
                }
                else
                {
                    // (update 264) a save without the engine's tag (the original game's or a save editor's, named
                    // Custom.nnn): its faction from its objects; one that can't be read or told isn't listed
                    const std::vector<uint8_t> data = ReadFileBytes(entry.path());
                    std::optional<bool> guess;
                    try { guess = PlayerHumanIn(SaveFile::Parse(data)); }
                    catch (const std::exception&) {}
                    if (!guess) continue;
                    human = *guess;
                }
                if (human != (faction < 0 ? res.Human() : faction == 1)) continue;
            }
            slots.push_back(slot);
        }
        std::sort(slots.begin(), slots.end());
        return slots;
    }

    // MODERN (update 246): Custom Campaigns, from the main menu: "Resume Custom Campaign" when there are custom
    // saves of this faction, then the definitions five to a page, each starting a new campaign of it (the slots and
    // the name as for any new campaign)
    std::unique_ptr<Screen> FrontEnd::CustomCampaignsMenu(int previous)
    {
        auto m = std::make_unique<Menu>(CmdCustomCampaigns, res, settings.colours, MenuBackdrop, res.Human() ? 0x2F6 : 0x2F7, 2);
        m->AddHeadingText(res.String(customList.empty() ? enginetext::NoCustomCampaigns : enginetext::CustomCampaigns));
        if (!CustomSlots(true).empty()) m->AddButtonText(CmdCustomLoad, res.String(enginetext::ResumeCustom));
        customPage = std::clamp(customPage, 0, customList.empty() ? 0 : int(customList.size() - 1) / PageRows(SaveSlot::PerPage, "Campaigns"));
        for (size_t i = size_t(customPage) * PageRows(SaveSlot::PerPage, "Campaigns"); i < customList.size() && i < size_t(customPage + 1) * PageRows(SaveSlot::PerPage, "Campaigns"); i++)
            m->AddButtonText(CmdCustomStart, customList[i].name, int(i));
        if (size_t(customPage + 1) * PageRows(SaveSlot::PerPage, "Campaigns") < customList.size()) m->AddButtonText(CmdCustomPage, res.String(enginetext::NextCampaigns), 1);
        if (customPage > 0) m->AddButtonText(CmdCustomPage, res.String(enginetext::PreviousCampaigns), -1);
        m->AddBottomButton(previous, previous == CmdMainMenu ? 0x530 : 0x40F);
        m->FocusLast();
        return m;
    }

    // MODERN (update 261): a civil war's two sides, the first the one it was before there was a choice (its home
    // the Grampian Mountains for the Humans, London for the Martians), each with a tip saying where it starts
    std::unique_ptr<Screen> FrontEnd::ChooseSideMenu(int previous)
    {
        auto m = std::make_unique<Menu>(CmdNewCivilWar, res, settings.colours, MenuBackdrop, res.Human() ? 0x2F6 : 0x2F7, 2);
        m->AddHeadingText(res.String(enginetext::ChooseSide));
        const bool martian = campaign == Campaign::MartianCivilWar;
        const int first = martian ? enginetext::MartianResistance : enginetext::HumanRebels;
        const int second = martian ? enginetext::MartianImperialists : enginetext::HumanLoyalists;
        m->AddButtonText(CmdCivilSide, res.String(first), 0);
        m->SetLastTip(res.String(first + enginetext::TipOffset));
        m->AddButtonText(CmdCivilSide, res.String(second), 1);
        m->SetLastTip(res.String(second + enginetext::TipOffset));
        m->AddBottomButton(previous, previous == CmdMainMenu ? 0x530 : 0x40F);
        m->FocusLast();
        return m;
    }

    // MODERN (update 264, the owner): a custom campaign's briefing, over the main menu's background as its menus are
    // (the game's own briefing screen doesn't suit it): the campaign's name, a page of its text, the pages either side
    // and Begin Campaign; Escape begins it too
    std::unique_ptr<Screen> FrontEnd::BriefingMenu()
    {
        auto m = std::make_unique<Menu>(CmdCustomBriefing, res, settings.colours, MenuBackdrop, res.Human() ? 0x2F6 : 0x2F7, 2);
        m->AddHeadingText(customChosen.name);
        if (size_t(briefingPage) < briefingPages.size()) m->AddTextBlock(briefingPages[size_t(briefingPage)]);
        if (size_t(briefingPage + 1) < briefingPages.size()) m->AddButtonText(CmdCustomBriefing, res.String(enginetext::NextPage), 1);
        if (briefingPage > 0) m->AddButtonText(CmdCustomBriefing, res.String(enginetext::PreviousPage), -1);
        // (on the bottom button's rounded plate, as the menus end, update 274, the owner)
        m->AddBottomButtonText(CmdStartCampaign, res.String(enginetext::BeginCampaign));
        m->FocusLast();
        m->Centre();
        m->SetPrevious(CmdStartCampaign);
        return m;
    }

    std::unique_ptr<Screen> FrontEnd::MainMenu()
    {
        auto m = NewMenu(CmdMainMenu);
        StartAmbient(false);
        m->AddHeading(0x3FB);
        if (settings.networkEnabled)
        {
            m->AddButton(CmdSinglePlayer, 0x3FE);
            m->AddButton(CmdNetwork, res.Human() ? 0x3FF : 0x400);
        }
        else
        {
            if (AnySaveGame()) m->AddButton(CmdLoadGame, 0x406);
            m->AddButton(CmdNewCampaign, 0x40C);
            // (round 387) with WoW Engine's options off, the original's main menu and nothing else
            if (ModernOn())
            {
            // MODERN (docs/MODERN.md "The civil wars"): the side's civil war, under Start New Campaign
            m->AddButtonText(CmdNewCivilWar, res.String(res.Human() ? enginetext::HumanCivilWar : enginetext::MartianCivilWar));
            // MODERN (update 246, docs/CUSTOM.md): the custom campaigns, under the civil war
            m->AddButtonText(CmdCustomCampaigns, res.String(enginetext::CustomCampaigns));
            // (update 309, the owner: docs/SKIRMISH.md) the skirmishes, under Custom Campaigns
            m->AddButtonText(0x9020, res.String(enginetext::Skirmish));
            // (update 279, the owner: under Custom Campaigns; docs/NETWORK.md)
            m->AddButtonText(CmdMultiplayer, res.String(enginetext::gametext::NetworkCampaign));
            }
        }
        m->AddButton(CmdOptions, 0x401);
        m->AddButton(CdPlayer::Id, 0x402);
        m->AddBottomButton(CmdQuitMenu, 0x403);
        return m;
    }

    std::unique_ptr<Screen> FrontEnd::GameOptions(int previous)
    {
        auto m = NewMenu(CmdOptions);
        StartAmbient(false);
        m->AddHeading(0x401);
        m->AddButton(0x3EF, 0x410);   // Display Settings
        m->AddButton(0x3ED, 0x411);   // Sound Control
        m->AddButton(0x8117, 0x412);  // Critical event options
        // (round 387, the owner) WoW Engine's options off: the original's options and one button to turn them on
        if (!ModernOn())
        {
            m->AddButtonText(CmdModernMaster, res.String(enginetext::MoMasterTurnOn), 1);
            m->AddButton(0x80CA, 0x534);  // Credits
            m->AddBottomButton(previous, previous == CmdMainMenu ? 0x530 : 0x40F);
            return m;
        }
        m->AddButtonText(CmdModernOptions, res.String(enginetext::ModernOptions));   // the engine's own (docs/MODERN.md), above the credits
        m->AddButtonText(CmdModernGameplay, res.String(enginetext::ModernGameplay)); // the same (update 246)
        m->AddButtonText(CmdColourPicker, res.String(enginetext::CoColours));         // (update 332, the colour picker)
        m->AddButtonText(0x9037, res.String(enginetext::KyMenu));                      // (update 350, the Keys screen, Keys.cpp)
        if (!InGame() && !netMatch) m->AddButtonText(0x904F, res.String(enginetext::MoMenu));   // (round 366, Mods.cpp)
        if (!InGame() && !netMatch) m->AddButtonText(0x9052, res.String(enginetext::PrMenu));   // (round 369, Presets.cpp)
        // (round 402, the owner: "a nondescript thing") it opens the state space viewer; (round 568, the owner: "it should
        // be words not numbers for the graphs button, data analysis or something like that, something that applies to
        // both factions and general UI") named in words, the engine's own text for both sides
        if (!InGame() && !netMatch) m->AddButtonText(0x9073, res.String(enginetext::SsButton), 0);
        // (update 310, docs/SKIRMISH.md "The editor") under the options, never in the way: from a single-player game's
        // own Options, the editor on or off and who plays the other side; from the main menu's, the save editor.
        // Not in a network match (a save of one opens here once it isn't being played).
        AddEditorRows(*m);
        m->AddButton(0x80CA, 0x534);  // Credits
        m->AddBottomButton(previous, previous == CmdMainMenu ? 0x530 : 0x40F);
        return m;
    }

    // A menu opened from the war map's or the battle map's own menu is drawn over that map, as that menu is
    // (backdrop 0 and the map's palette group: the war map's, or 0x2F0); from the front end, on the menu backdrop.
    // (round 614, the owner: "meny menus such as "Carrying" show the main menu background when being accessed from
    // the battlemap, probably the warmap as well") and so is every menu further in, a menu's menu, while a battle
    // map or war map is held underneath it: the map held, not only the menu it came from, says which
    void FrontEnd::MenuLook(int previous, int& background, int& group) const
    {
        if (previous == BattleMap::MenuCommand || battleMap) { background = 0; group = 0x2F0; return; }
        if (previous == CmdWarMapMenu || warMap) { background = 0; group = warmap::PaletteGroup; return; }
        background = MenuBackdrop;
        group = res.Human() ? 0x2F6 : 0x2F7;
    }

    std::unique_ptr<Menu> FrontEnd::MenuOver(int id, int previous, int style)
    {
        int background = 0, group = 0;
        MenuLook(previous, background, group);
        return std::make_unique<Menu>(id, res, settings.colours, background, group, style);
    }

    std::unique_ptr<Screen> FrontEnd::QuitGame(int previous)
    {
        // from the main menu on its own backdrop; from the war map's menu ("Save & Exit Game") over the map, as that
        // menu is (backdrop 0, the war map's palette group)
        auto m = previous == CmdWarMapMenu ? std::make_unique<Menu>(CmdQuitGame, res, settings.colours, 0, warmap::PaletteGroup)
                                           : NewMenu(CmdQuitGame);
        m->AddHeading(previous == CmdMainMenu ? 0x403 : 0x404);
        m->AddButton(CmdQuitGame, 0x445);
        m->AddBottomButton(previous, previous == CmdMainMenu ? 0x530 : 0x446);
        m->FocusLast();                               // 0x42EBE0 on the bottom button
        return m;
    }

    std::unique_ptr<Screen> FrontEnd::SoundControl(int previous)
    {
        auto m = MenuOver(CmdSoundControl, previous, 0);
        m->AddHeading(0x411);
        // the menu works in tenths (0x4B8A7C-0x4B8A84); the settings hold 0-1 like the game's. Master applies at
        // once (the 0x812B timer, 0x4644A0); Ambient (sound type 0) and Speech (type 5) when the menu closes
        // (0x4059A0, 0x464490)
        // MODERN FIX: every slider's value is saved (Master as it moves, Ambient and Speech as the menu closes, in
        // Show). The game's sliders change the volumes for the session and never write the settings (0x4059A0
        // applies them; nothing calls the settings' save), so they are back at the next start.
        auto volume = [&](int textId, const char* name, float* pending) {
            int tenths = int(std::lround(std::clamp(ini.GetFloat(SoundSection, name, 1.0f), 0.0f, 1.0f) * 10));
            std::string text = res.String(textId);
            m->AddSlider(tenths, 10, [text](int v) { return Format(text, "%s - %d%%", v * 10); },
                [this, name, pending](Button& b) {
                    if (pending) { *pending = float(b.value) / 10.0f; return; }
                    ini.SetFloat(SoundSection, name, float(b.value) / 10.0f);
                    ApplyVolumes();
                });
        };
        pendingAmbient = pendingSpeech = -1.0f;
        volume(0x43E, "Master", nullptr);
        volume(enginetext::CdMusicVolume, "CD Music", nullptr);    // MODERN (update 268): at once, as Master
        volume(0x43F, "Ambient", &pendingAmbient);
        volume(0x440, "Speech", &pendingSpeech);
        // MODERN FIX: the in-game music check box acts at once. Off, the track stops; either way the music step of
        // the map behind the menu is brought forward, so the war map's ambient sound, or a track, starts within a
        // tick. The game only saves the setting: its music steps read it when they next come round (the war map's
        // every ten seconds or at a track's end), and a battle map's stop coming once the setting is off (0x4862B0).
        m->AddCheck(0x441, ini.GetBool(SoundSection, "CD", true), [this](Button& b) {
            ini.SetBool(SoundSection, "CD", b.value != 0);
            if (!b.value) { music.Stop(); ResetCdPosition(); }
            if (battleMap || inBattle) battleMusicTimer = 1;
            else if (ActiveWarMap()) musicTimer = 1;
        });
        // (round 616, the owner: "the music still cancels in both the battlemap and warmap when closing the pause
        // menu") a track playing plays on as the maps' menus close; off, the step runs as the original's does
        if (ModernOn())
            m->AddCheck(enginetext::SnMusicOn, ini.GetBool("WoW Engine", "Music plays on past the menus", true),
                [this](Button& b) { ini.SetBool("WoW Engine", "Music plays on past the menus", b.value != 0); }, enginetext::SnMusicOnTip);
        m->AddBottomButton(previous, previous == CmdMainMenu ? 0x530 : 0x40F);
        m->FocusLast();                               // 0x42EBE0 on the bottom button
        return m;
    }

    std::unique_ptr<Screen> FrontEnd::DisplaySettings(int previous)
    {
        auto m = MenuOver(CmdDisplaySettings, previous, 1);
        m->AddHeading(0x410);

        // MODERN FIX: the size is used at once (the game's slider only takes effect at the next start). The sizes
        // are the ones WoWRevived has menu backgrounds for; the menus take it now, the maps' views next.
        std::vector<Mode> modes;
        SDL_DisplayID display = SDL_GetPrimaryDisplay();
        const SDL_DisplayMode* desktop = display ? SDL_GetDesktopDisplayMode(display) : nullptr;
        for (const Mode& mode : Modes)
            if (!desktop || (mode.w <= desktop->w && mode.h <= desktop->h)) modes.push_back(mode);
        if (modes.empty()) modes.push_back({ 640, 480 });
        std::string size = ini.GetString("Screen", "Size", "640,480");
        int w = std::atoi(size.c_str()), h = 0;
        if (auto comma = size.find(','); comma != std::string::npos) h = std::atoi(size.c_str() + comma + 1);
        int current = 0;
        for (size_t i = 0; i < modes.size(); i++) if (modes[i].w == w && modes[i].h == h) current = int(i);
        std::string resolution = res.String(0x449);
        m->AddSlider(current, int(modes.size()) - 1,
            [resolution, modes](int v) { return Format(resolution, "%s: %d * %d", modes[size_t(v)].w, modes[size_t(v)].h); },
            [this, modes](Button& b) {
                const Mode& mode = modes[size_t(b.value)];
                ini.SetString("Screen", "Size", std::to_string(mode.w) + "," + std::to_string(mode.h));
            });

        // MODERN FIX: the 8 bit / 16 bit colour radios and the "Show lights" check box aren't offered, as in WoWRevived
        // (8 bit colour doesn't work on a modern system and the engine has one depth; with the lights off the game
        // crashes when Infiltrate makes its light). [Modern] "Original Display Settings" = 1 puts them back.
        const bool original = ini.GetBool("Modern", "Original Display Settings", false);
        bool eightBit = ini.GetInt("Screen", "BPP", 16) == 8;
        // the radios' tool tips are their labels; the options' are 0x453-0x456 (0x4098D5-0x4099A4)
        if (original)
        {
            m->AddRadio(0x447, 0x8110, eightBit, [this](Button& b) { if (b.value) ini.SetInt("Screen", "BPP", 8); }, 0x447);
            m->AddRadio(0x448, 0x8110, !eightBit, [this](Button& b) { if (b.value) ini.SetInt("Screen", "BPP", 16); }, 0x448);
        }

        auto option = [&](int textId, const char* name, int tooltip) {
            m->AddCheck(textId, ini.GetBool("Options", name, true), [this, name](Button& b) { ini.SetBool("Options", name, b.value != 0); }, tooltip);
        };
        if (original) option(0x44D, "Show lights", 0x453);
        option(0x450, "Show Smoke & particles", 0x456);
        option(0x44F, "Show gouraud shading", 0x455);
        option(0x44E, "Show vehicle shadows", 0x454);

        // [Screen] "Scroll Speed" (default 40) shows as (speed - 10) / 10
        int scroll = std::clamp((ini.GetInt("Screen", "Scroll Speed", 40) - 10) / 10, 0, 10);
        std::string scrollText = res.String(0x451);
        m->AddSlider(scroll, 10, [scrollText](int v) { return Format(scrollText, "%s: %d", v); },
            [this](Button& b) { ini.SetInt("Screen", "Scroll Speed", b.value * 10 + 10); });
        // (round 629, a player's notes; the owner: "3 are worthwhile additional options") [Modern] "Lock mouse" and
        // "Smooth key scrolling", beside the scrolling they help
        {
            const std::string lock = res.String(enginetext::LmRow);
            const std::string locks[3] = { res.String(enginetext::DsOff), res.String(enginetext::LmMaps), res.String(enginetext::LmAlways) };
            m->AddSlider(std::clamp(ini.GetInt("Modern", "Lock mouse", 0), 0, 2), 2,
                [lock, locks](int v) { return enginetext::FillText(lock, locks[std::clamp(v, 0, 2)]); },
                [this](Button& b) { ini.SetInt("Modern", "Lock mouse", b.value); });
            m->WidenLast();
            m->SetLastTip(res.String(enginetext::LmTip));
            const std::string smooth = res.String(enginetext::SkRow);
            m->AddSlider(ini.GetBool("Modern", "Smooth key scrolling", false) ? 1 : 0, 1,
                [this, smooth](int v) { return enginetext::FillText(smooth, res.String(v ? enginetext::DsOn : enginetext::DsOff)); },
                [this](Button& b) { ini.SetBool("Modern", "Smooth key scrolling", b.value != 0); });
            m->WidenLast();
            m->SetLastTip(res.String(enginetext::SkTip));
        }
        // (round 555, the owner: every option "easily accessible and customisable through the menus") round 551's
        // three for watching battles: [Modern] "Watch in 3D", "Replay clock" and "Hide the HUD"
        {
            const std::string watch = res.String(enginetext::DsWatch3D);
            m->AddSlider(std::clamp(ini.GetInt("Modern", "Watch in 3D", 0), 0, 3), 3,
                [this, watch](int v) { return enginetext::FillText(watch, res.String(enginetext::DsWatchNever + v)); },
                [this](Button& b) { ini.SetInt("Modern", "Watch in 3D", b.value); });
            m->WidenLast();
            m->SetLastTip(res.String(enginetext::DsWatchTip));
            const std::string clock = res.String(enginetext::DsReplayClock);
            m->AddSlider(ini.GetBool("Modern", "Replay clock", true) ? 1 : 0, 1,
                [this, clock](int v) { return enginetext::FillText(clock, res.String(v ? enginetext::DsOn : enginetext::DsOff)); },
                [this](Button& b) { ini.SetBool("Modern", "Replay clock", b.value != 0); });
            m->WidenLast();
            m->SetLastTip(res.String(enginetext::DsClockTip));
            const std::string hide = res.String(enginetext::DsHideHud);
            static const int HideNames[3] = { enginetext::DsWatchNever, enginetext::DsHideReplays, enginetext::DsHideAll };
            m->AddSlider(std::clamp(ini.GetInt("Modern", "Hide the HUD", 0), 0, 2), 2,
                [this, hide](int v) { return enginetext::FillText(hide, res.String(HideNames[std::clamp(v, 0, 2)])); },
                [this](Button& b) { ini.SetInt("Modern", "Hide the HUD", b.value); });
            m->WidenLast();
            m->SetLastTip(res.String(enginetext::DsHideTip));
            // (round 587, V034-PLAN.md 4.6) [Modern] "Ride cameras": RideCameras.ini's camera for each unit type ridden
            const std::string cams = res.String(enginetext::RcRow);
            m->AddSlider(ini.GetBool("Modern", "Ride cameras", true) ? 1 : 0, 1,
                [this, cams](int v) { return enginetext::FillText(cams, res.String(v ? enginetext::DsOn : enginetext::DsOff)); },
                [this](Button& b) { ini.SetBool("Modern", "Ride cameras", b.value != 0); });
            m->WidenLast();
            m->SetLastTip(res.String(enginetext::RcTip));
            // (round 571, V034-PLAN.md 5.5) [Modern] "Group icons": each group's own (0), by type when crowded (1) or always (2)
            const std::string icons = res.String(enginetext::GiRow);
            static const int IconNames[3] = { enginetext::DsOff, enginetext::GiCrowded, enginetext::GiAlways };
            m->AddSlider(std::clamp(ini.GetInt("Modern", "Group icons", 0), 0, 2), 2,
                [this, icons](int v) { return enginetext::FillText(icons, res.String(IconNames[std::clamp(v, 0, 2)])); },
                [this](Button& b) { ini.SetInt("Modern", "Group icons", b.value); });
            m->WidenLast();
            m->SetLastTip(res.String(enginetext::GiTip));
            // (round 594, TASKLIST H1) [Modern] "Health boxes a row": 0 the original's one row, else 1 to 10 a row
            const std::string boxes = res.String(enginetext::HbRow);
            m->AddSlider(std::clamp(ini.GetInt("Modern", "Health boxes a row", 5), 0, 10), 10,
                [this, boxes](int v) { return enginetext::FillText(boxes, v ? std::to_string(v) : res.String(enginetext::HbOriginal)); },
                [this](Button& b) { ini.SetInt("Modern", "Health boxes a row", b.value); });
            m->WidenLast();
            m->SetLastTip(res.String(enginetext::HbTip));
            // (round 572) [Modern] "Pause key": any battle held and let go on
            const std::string pauseText = res.String(enginetext::PkRow);
            m->AddSlider(ini.GetBool("Modern", "Pause key", true) ? 1 : 0, 1,
                [this, pauseText](int v) { return enginetext::FillText(pauseText, res.String(v ? enginetext::DsOn : enginetext::DsOff)); },
                [this](Button& b) { ini.SetBool("Modern", "Pause key", b.value != 0); });
            m->WidenLast();
            m->SetLastTip(res.String(enginetext::PkTip));

            // (round 560, TASKLIST U3) [Modern] "Map preview": the Skirmish menus' earth beside the menu, in its margin, or none
            const std::string preview = res.String(enginetext::MpRow);
            const std::string previews[3] = { res.String(enginetext::DsOff), res.String(enginetext::MpBeside), res.String(enginetext::MpMargin) };
            m->AddSlider(std::clamp(ini.GetInt("Modern", "Map preview", 1), 0, 2), 2,
                [preview, previews](int v) { return enginetext::FillText(preview, previews[std::clamp(v, 0, 2)]); },
                [this](Button& b) { ini.SetInt("Modern", "Map preview", b.value); });
            m->WidenLast();
            m->SetLastTip(res.String(enginetext::MpTip));
            // (round 560, V034-PLAN.md 5.4 V5) the demo battles' own menu (frontend/DemoMenu.cpp)
            m->AddButtonText(0x90B9, res.String(enginetext::DmMenu));
            m->SetLastPlate(0x38, 0x39);     // (the owner: "regular backing like the normal buttons": an item's plate and glass, not the bottom button's corners)
        }

        m->AddBottomButton(previous, previous == CmdMainMenu ? 0x530 : 0x40F);
        m->FocusLast();                               // 0x42EBE0 on the bottom button
        return m;
    }

    // The engine's own menu: the switches for what the original doesn't have. Each is a setting in WoWRevived.ini
    // ([Modern] or [WoW Engine]) and can be set there as well. Laid out as the critical event menu is, in two
    // columns.
    std::unique_ptr<Screen> FrontEnd::ModernOptions(int previous)
    {
        // The rows' captions and tool tips are the engine's strings (core/EngineText.h: TEXT.ojd ids 1401 on, a row's
        // tip its id + 20), in this order. "Music playback", "Enhanced assets" and their tips are WoWRevived's
        // launcher's.
        struct Option { const char* section; const char* name; bool on; int text; };
        static const Option Options[] = {
            { "Modern", "Upgraded buildings in battle", true, enginetext::UpgradedBuildings },   // (also in Modern Gameplay)
            { "Modern", "Sticky popup menus", false, enginetext::StickyPopups },
            { "Modern", "War map status strip", false, enginetext::StatusStrip },
            { "Modern", "Selection keys", true, enginetext::SelectionKeys },
            { "Modern", "More save slots", true, enginetext::MoreSaves },
            { "Modern", "Battle zoom", true, enginetext::BattleZoom },
            { "Modern", "Enhanced assets", false, enginetext::EnhancedAssets },
            { "Modern", "Original Display Settings", false, enginetext::OriginalDisplay },
            { "WoW Engine", "Windowed", false, enginetext::Windowed },
            { "WoW Engine", "Stretch", false, enginetext::Stretch },
            { "WoW Engine", "System Cursor", false, enginetext::SystemPointer },
            { "Sound\\Volume", "CD-Focus", false, enginetext::MusicPlayback },
            { "Modern", "Menu fade", false, enginetext::MenuFade },
            { "Modern", "Discord rich presence", true, enginetext::DiscordPresence },
        };
        auto m = MenuOver(CmdModernOptions, previous, 2);
        m->AddHeadingText(res.String(enginetext::ModernOptions));
        for (size_t i = 0; i < std::size(Options); i++)
        {
            if (i == 8) m->NextColumn();
            const Option& o = Options[i];
            const int text = o.text;
            m->AddEventCheckText(res.String(text), ini.GetBool(o.section, o.name, o.on), [this, o](Button& b) {
                ini.SetBool(o.section, o.name, b.value != 0);
                ApplyModernOptions();
            });
            m->SetLastTip(res.String(text + enginetext::TipOffset));
        }
        // (the two columns are kept the same length, eight rows each: a shorter one leaves a hole in the underlay)
        // the game's playback recordings (core/Playback.h), which the retail game never switches on
        m->AddEventCheckText(res.String(enginetext::RecordInput), recordWanted, [this](Button& b) { recordWanted = b.value != 0; });
        m->SetLastTip(res.String(enginetext::RecordInput + enginetext::TipOffset));
        m->AddEventCheckText(res.String(enginetext::PlayRecording), playWanted, [this](Button& b) { playWanted = b.value != 0; });
        m->SetLastTip(res.String(enginetext::PlayRecording + enginetext::TipOffset));
        // the HUD scale ([Modern] "HUD scale", a percentage): the battle's panels from half size to three times,
        // a quarter a step; taken at once (BattleView)
        m->EndColumns();
        const std::string hud = res.String(enginetext::HudScale);
        m->AddSlider((std::clamp(ini.GetInt("Modern", "HUD scale", 100), 50, 300) - 50) / 25, 10,
            [hud](int v) { return hud + ": " + std::to_string(50 + v * 25) + "%"; },
            [this](Button& b) { ini.SetInt("Modern", "HUD scale", 50 + b.value * 25); });
        m->WidenLast();
        m->SetLastTip(res.String(enginetext::HudScale + enginetext::TipOffset));
        // (round 502, V034-PLAN.md 2.9) where the panels sit: the original's, mirrored, flipped, or both
        {
            const std::string layout = res.String(enginetext::HudLayout);
            m->AddSlider(std::clamp(ini.GetInt("Modern", "HUD layout", 0), 0, 3), 3,
                [this, layout](int v) { return layout + ": " + res.String(enginetext::HudOriginal + v); },
                [this](Button& b) { ini.SetInt("Modern", "HUD layout", b.value); });
            m->WidenLast();
            m->SetLastTip(res.String(enginetext::HudLayoutTip));
        }
        // MODERN (update 231): the menus' size, a quarter a step from 100% up to the largest the view size takes
        // (update 233; 225% at 1920 x 1080, the largest size; 100% at 640 x 480, where the slider can't move)
        const std::string scale = res.String(enginetext::MenuScale);
        int vw = 640, vh = 480;
        ViewSize(vw, vh);
        const int scaleSteps = std::max(0, (std::min(vw * 100 / 640, vh * 100 / 480) - 100) / 25);
        m->AddSlider((std::clamp(ini.GetInt("Modern", "Menu scale", 100), 100, 300) - 100) / 25, scaleSteps,
            [scale](int v) { return scale + ": " + std::to_string(100 + v * 25) + "%"; },
            [this](Button& b) { ini.SetInt("Modern", "Menu scale", 100 + b.value * 25); });
        m->WidenLast();
        m->SetLastTip(res.String(enginetext::MenuScale + enginetext::TipOffset));
        // (round 504, V034-PLAN.md 2.9) where the menus' rows sit: the original's, mirrored, flipped, or both
        {
            const std::string layout = res.String(enginetext::MenuLayout);
            m->AddSlider(std::clamp(ini.GetInt("Modern", "Menu layout", 0), 0, 3), 3,
                [this, layout](int v) { return layout + ": " + res.String(enginetext::HudOriginal + v); },
                [this](Button& b) { ini.SetInt("Modern", "Menu layout", b.value); });
            m->WidenLast();
            m->SetLastTip(res.String(enginetext::MenuLayoutTip));
        }
        // (round 602) menus split into pages only when the screen needs it
        m->AddCheck(enginetext::PgNeededRow, ini.GetBool("Menu pages", "Only when needed", true),
                    [this](Button& b) { ini.SetBool("Menu pages", "Only when needed", b.value != 0); });
        m->WidenLast();     // (round 614, the owner: "the same wide one as the option above it")
        m->SetLastTip(res.String(enginetext::PgNeededTip));
        m->AddBottomButton(previous, previous == CmdMainMenu ? 0x530 : 0x40F);
        m->FocusLast();
        return m;
    }

    // (round 581, V034-PLAN.md 5.13, the owner: "can regular buildings and things like pods be destroyed if you attack them
    // long enough ... destroyable and stored in the saves") The map's buildings: the bridges' two rows (from Modern
    // Gameplay, updates 246 and 249) and the battle maps' own scenery, kept fallen and rebuilt
    std::unique_ptr<Screen> FrontEnd::MapBuildingsMenu(int previous)
    {
        auto m = MenuOver(CmdMapBuildings, previous, 1);
        m->AddHeadingText(res.String(enginetext::MbMenu));
        struct Row { const char* section; const char* name; bool on; int text, tip; };
        const Row rows[] = {
            { "Modern", "Bridge control", false, enginetext::BridgesFireBack, enginetext::BridgesFireBack + enginetext::TipOffset },
            { "Modern", "Bridges stay broken", false, enginetext::BridgesStayBroken, enginetext::BridgesStayBroken + enginetext::TipOffset },
            { "Modern", "Scenery stays destroyed", false, enginetext::MbScenery, enginetext::MbSceneryTip },
            { "Modern", "Rebuild the sector's buildings", false, enginetext::MbRebuild, enginetext::MbRebuildTip },
            { "Event", "Scenery Rebuilt", false, enginetext::MbEvent, enginetext::MbEventTip },     // (round 582)
            { "Modern", "Build the map's own buildings", false, enginetext::MbBuild, enginetext::MbBuildTip },    // (round 583)
            { "Modern", "Railway stations", true, enginetext::MbStations, enginetext::MbStationsTip },          // (round 606)
            { "Modern", "Stations on every railway", false, enginetext::MbRuleStations, enginetext::MbRuleStationsTip },    // (round 611)
            { "Modern", "Level made railways", true, enginetext::MbLevelRails, enginetext::MbLevelRailsTip },           // (round 614)
            { "Modern", "Station production", false, enginetext::MbStationWork, enginetext::MbStationWorkTip },   // (round 608)
            { "Modern", "Reinforcements by rail", false, enginetext::MbRail, enginetext::MbRailTip },
            { "Modern", "Matter Transfer Station", true, enginetext::MbMts, enginetext::MbMtsTip },         // (round 610)
            { "Modern", "Matter transfer", false, enginetext::MbPool, enginetext::MbPoolTip },               // (round 611)
            { "Modern", "Organisation", false, enginetext::MbOrganise, enginetext::MbOrganiseTip },
        };
        for (const Row& o : rows)
        {
            const bool on = std::string(o.name) == "Bridge control" ? BridgeControl() : ini.GetBool(o.section, o.name, o.on);
            m->AddCheck(0, on, [this, o](Button& b) {
                ini.SetBool(o.section, o.name, b.value != 0);
                ApplyModernOptions();
            });
            m->SetLastText("  " + res.String(o.text));
            m->SetLastTip(res.String(o.tip));
        }
        // (round 583) which of the scenery the Build Lists offer, a [Mods] switch each
        m->AddButtonText(CmdBuildableScenery, res.String(enginetext::MbList), 0);
        m->SetLastTip(res.String(enginetext::MbListTip));
        m->SetLastPlate(0x38, 0x39);
        m->AddBottomButton(previous, 0x40F);
        m->FocusLast();
        return m;
    }

    // (round 608, the owner: "both bonuses as options") each sector's railway stations as its battle map sets them
    // out (the game's own maps' four; none with "Railway stations" off, on a made land or in a network match, as
    // the battle has none there) and the two bonuses, [Modern] "Station production" and "Reinforcements by rail"
    void FrontEnd::StationOptions(WarMap& map) const
    {
        const bool on = !netMatch && ini.GetBool("Modern", "Railway stations", true) && !(playingEarth && playingEarth->lands);
        std::vector<int> defaults(size_t(warmap::Count()) + 1, 0);
        if (on)
            for (int s = 1; s <= warmap::Count(); s++) defaults[size_t(s)] = station::SectorStationCount(warmap::LandOf(s));
        map.SetStationDefaults(std::move(defaults));
        map.SetStationBonuses(on && ini.GetBool("Modern", "Station production", false), on && ini.GetBool("Modern", "Reinforcements by rail", false));
        // (round 610) the Matter Transfer Station, a rule both machines share in a network match (MatchRulesText)
        map.SetMatterTransfer(ini.GetBool("Modern", "Matter Transfer Station", true));
        // (round 611) its two bonuses, also the host's for both in a network match
        const bool mts = ini.GetBool("Modern", "Matter Transfer Station", true);
        map.SetMatterBonuses(mts && ini.GetBool("Modern", "Matter transfer", false), mts && ini.GetBool("Modern", "Organisation", false));
    }

    // (round 583) [Mods] "Buildable scenery off": the scenery types the Build Lists leave out, a "|" apart
    std::vector<int> FrontEnd::SceneryOff() const
    {
        std::vector<int> out;
        const std::string line = ini.GetString("Mods", "Buildable scenery off", "");
        size_t at = 0;
        while (at <= line.size())
        {
            const size_t bar = std::min(line.find('|', at), line.size());
            if (bar > at) if (const int t = std::atoi(line.substr(at, bar - at).c_str()); t > 0) out.push_back(t);
            at = bar + 1;
        }
        return out;
    }

    // (round 583, V034-PLAN.md 5.13: "people could turn off and on through boolean extra layer settings for mods to see
    // what obj, ojd or buildings can be built") every scenery type the Build Lists can offer, a switch each, in pages
    // of two columns; the war map's table in a game (a mod's records with it), OBJ.ojd's otherwise
    std::unique_ptr<Screen> FrontEnd::BuildableSceneryMenu(int page)
    {
        const WarMap* map = ActiveWarMap();
        const std::map<int, ObjOjd::UnitData>& units = map ? map->Units() : SkirmishUnitData();
        if (buildableScenery.empty()) buildableScenery = WarMap::MapOwnSceneryTypes(units, res);
        const std::vector<int>& types = buildableScenery;
        constexpr int PerPage = 8;
        const int pages = std::max(1, int((types.size() + PerPage - 1) / PerPage));
        page = std::clamp(page, 0, pages - 1);
        auto m = MenuOver(CmdBuildableScenery, CmdMapBuildings, 1);
        m->AddHeadingText(res.String(enginetext::MbList));
        const std::vector<int> off = SceneryOff();
        for (size_t i = size_t(page) * PerPage, n = 0; i < types.size() && n < PerPage; i++, n++)
        {
            const int type = types[i];
            auto u = units.find(type);
            // its object name without the OTYPE_ ("OTYPE_HouseTwo": HouseTwo), its number after
            std::string label = std::to_string(type);
            if (u != units.end())
            {
                std::string name = u->second.objectName;
                if (name.rfind("OTYPE_", 0) == 0) name = name.substr(6);
                if (u->second.nameText) name = res.String(u->second.nameText);
                if (!name.empty()) label = name + " (" + label + ")";
            }
            const bool on = std::find(off.begin(), off.end(), type) == off.end();
            m->AddCheck(0, on, [this, type](Button& b) {
                std::vector<int> now = SceneryOff();
                now.erase(std::remove(now.begin(), now.end(), type), now.end());
                if (!b.value) now.push_back(type);
                std::sort(now.begin(), now.end());
                std::string line;
                for (int t : now) line += (line.empty() ? "" : "|") + std::to_string(t);
                ini.SetString("Mods", "Buildable scenery off", line);
                ApplyModernOptions();
            });
            m->SetLastText("  " + label);
            m->SetLastTip(res.String(enginetext::MbListTip));
        }
        if (pages > 1)
        {
            m->AddButtonText(CmdBuildableScenery, enginetext::FillText(enginetext::FillText(res.String(enginetext::RsMore), std::to_string(page + 1), "%1"),
                                                                       std::to_string(pages), "%2"), (page + 1) % pages);
            m->SetLastPlate(0x38, 0x39);
        }
        m->AddBottomButton(CmdMapBuildings, 0x40F);
        m->FocusLast();
        return m;
    }

    // [Modern] "Bridge control" (update 249), or the key it had before, "Bridges fire back" (246), when it isn't set
    bool FrontEnd::BridgeControl() const
    {
        return ini.GetBool("Modern", "Bridge control", ini.GetBool("Modern", "Bridges fire back", false));
    }

    // MODERN (update 345, PLAN I37: one base difficulty) [Modern] "Difficulty", -2 to 2, 0 the original's: the
    // computer's side's three Enemy modifiers ([Tweak], the original's own difficulty knobs: its units' armour, its
    // manufacture and its research) each times 0.7, 0.85, 1, 1.15 or 1.3. Part of the rules (MatchRulesText, when
    // not 0); none in a network match, where both sides are players.
    int FrontEnd::Difficulty() const
    {
        return netMatch ? 0 : std::clamp(ini.GetInt("Modern", "Difficulty", 0), -2, 2);
    }

    namespace
    {
        // (round 609, a player: their network campaign with their brother, "the balancing is quite off and martians
        // can steamroll through the humans") a match's Sides (game::MatchOptions::sides) on one of the [Tweak]
        // modifier sets: from 1, the Enemy figures the Friend ones (the computer player's help gone), then the
        // faction with the edge built and researched faster (lowerFaster: these modifiers are times) or armoured more
        template <class M> void MatchSides(M& m, int sides, bool lowerFaster)
        {
            if (sides < 1) return;
            m.humanEnemy = m.humanFriend;
            m.martianEnemy = m.martianFriend;
            const game::SideEdge e = game::EdgeOf(sides);
            if (e.faction < 0 || e.amount <= 0) return;
            const float k = float(lowerFaster ? 1.0 / (1.0 + e.amount) : 1.0 + e.amount);
            if (e.faction == 0) { m.humanFriend *= k; m.humanEnemy *= k; }
            else { m.martianFriend *= k; m.martianEnemy *= k; }
        }
    }

    float FrontEnd::DifficultyFactor() const
    {
        static constexpr float Factors[5] = { 0.7f, 0.85f, 1.0f, 1.15f, 1.3f };
        return Factors[Difficulty() + 2];
    }

    // MODERN (update 246): the rules of play the engine can change, in a menu of their own (docs/MODERN.md
    // "Modern Gameplay"), opened from Game Options and the war map's menu, under Modern Options; laid out as
    // Display Settings' boxes are. "Upgraded buildings in battle" is in Modern Options too.
    namespace
    {
        struct ModernOption { const char* name; bool on; int text; int tip = 0; };    // (tip 0: text + TipOffset)
        const ModernOption GameplayRows[] = {
            { "Upgraded buildings in battle", true, enginetext::UpgradedBuildings },
            { "Unlimited building", false, enginetext::UnlimitedBuilding },
            { "Building from the war map", false, enginetext::WarMapBuilding }, // (update 294)
            { "Enemy bases outlast their HQ", false, enginetext::KeepBuildings }, // (update 266)
            { "Skip briefings", false, enginetext::SkipBriefings },              // (update 266)
            { "Losing the capital ends the game", true, enginetext::HomeEnds, enginetext::HomeEndsTip },   // (round 654)
        };
    }

    std::unique_ptr<Screen> FrontEnd::ModernGameplay(int previous)
    {
        auto m = MenuOver(CmdModernGameplay, previous, 1);
        m->AddHeadingText(res.String(enginetext::ModernGameplay));
        for (const ModernOption& o : GameplayRows)
        {
            const bool on = std::string(o.name) == "Bridge control" ? BridgeControl() : ini.GetBool("Modern", o.name, o.on);
            m->AddCheck(0, on, [this, o](Button& b) {
                ini.SetBool("Modern", o.name, b.value != 0);
                ApplyModernOptions();
            });
            m->SetLastText("  " + res.String(o.text));    // (two spaces before, as the game's own boxes' captions)
            m->SetLastTip(res.String(o.tip ? o.tip : o.text + enginetext::TipOffset));
        }
        // (round 595, TASKLIST B1) [Modern] "Battle order": contested sectors fought in the order the editor set
        m->AddCheck(0, ini.GetBool("Modern", "Battle order", true), [this](Button& b) {
            ini.SetBool("Modern", "Battle order", b.value != 0);
            ApplyModernOptions();
        });
        m->SetLastText("  " + res.String(enginetext::BqCheck));
        m->SetLastTip(res.String(enginetext::BqCheckTip));
        // (update 342) the computer player's own menu, so this one stays its size at every resolution
        // (update 345, PLAN I37) the one base difficulty, first, so it's easy to find
        m->AddButtonText(CmdDifficulty, enginetext::FillText(res.String(enginetext::DfSlider), DifficultyName(Difficulty())));
        m->SetLastPlate(0x38, 0x39);
        m->AddButtonText(CmdComputerPlayer, res.String(enginetext::AiMenu));
        m->SetLastPlate(0x38, 0x39);
        // (round 564, V034-PLAN.md 5.10) the carriers' own menu
        m->AddButtonText(CmdCarrying, res.String(enginetext::CaMenu));
        m->SetLastPlate(0x38, 0x39);
        m->SetLastTip(res.String(enginetext::CaTip));
        // (round 581, V034-PLAN.md 5.13) the bridges' two rows and the map's own buildings', a menu of their own
        m->AddButtonText(CmdMapBuildings, res.String(enginetext::MbMenu));
        m->SetLastPlate(0x38, 0x39);
        m->SetLastTip(res.String(enginetext::MbTip));
        // (round 577) the pods' rows and the research's, in a menu of their own so this one fits 640 x 480 (the
        // menu standard: with the pods' five rows it had run off the screen's foot since round 476)
        m->AddButtonText(CmdPodsMenu, res.String(enginetext::PqMenu));
        m->SetLastPlate(0x38, 0x39);
        m->SetLastTip(res.String(enginetext::PqTip));
        // (update 342, the owner: "a reset to default settings button") every row here and the computer player
        // back to their defaults (the settings table's); the first of a series of presets (PLAN I51)
        // (round 629, the owner: "perhaps we add and expose an Original Options under Modern Gameplay that reveals some
        // of the useful original registry settings that are now .ini settings")
        m->AddButtonText(CmdOriginalOptions, res.String(enginetext::OoMenu));
        m->SetLastPlate(0x38, 0x39);
        m->SetLastTip(res.String(enginetext::OoTip));
        m->AddButtonText(CmdModernDefaults, res.String(enginetext::DefaultSettings));
        m->SetLastPlate(0x38, 0x39);
        m->AddBottomButton(previous, previous == CmdMainMenu ? 0x530 : 0x40F);
        m->FocusLast();
        return m;
    }

    // (round 577) Pods and research: the Martians' pods (before a game, as on Modern Gameplay since round 437), the
    // two kinds of the engine's own research's hours (before a game: a war map takes them as it starts), and the
    // research screen in pages (any time)
    std::unique_ptr<Screen> FrontEnd::PodsMenu(int previous)
    {
        auto m = MenuOver(CmdPodsMenu, previous, 1);
        m->AddHeadingText(res.String(enginetext::PqMenu));
        // (round 437) the Martians' pods, [Tweak] "Pods" and "Pod Interval (hours)", each row a step to the next value;
        // before a game only (a war map takes them as it starts) and not in a match (the host's rules carry them)
        if (!InGame() && !netMatch)
        {
            m->AddButtonText(CmdPodCount, enginetext::FillText(res.String(enginetext::PdCount), std::to_string(std::clamp(ini.GetInt("Tweak", "Pods", 8), 0, 999))));
            m->SetLastPlate(0x38, 0x39);
            m->SetLastTip(res.String(enginetext::PdCountTip));
            m->AddButtonText(CmdPodInterval, enginetext::FillText(res.String(enginetext::PdInterval), std::to_string(std::clamp(ini.GetInt("Tweak", "Pod Interval (hours)", 24), 1, 720))));
            m->SetLastPlate(0x38, 0x39);
            m->SetLastTip(res.String(enginetext::PdIntervalTip));
            // (round 475, V034-PLAN.md 2.23) the landing sector and the load, drawn as the original or chosen
            const int sector = std::clamp(ini.GetInt("Tweak", "Pod sector", 0), 0, warmap::SectorCount);
            m->AddButtonText(CmdPodSector, enginetext::FillText(res.String(enginetext::PdSector), sector ? enginetext::FillText(res.String(enginetext::PdSectorN), std::to_string(sector)) : res.String(enginetext::PdDrawn)));
            m->SetLastPlate(0x38, 0x39);
            m->SetLastTip(res.String(enginetext::PdSectorTip));
            static const int LoadText[] = { enginetext::PdDrawn, enginetext::PdLoadScout, enginetext::PdLoadHandling, enginetext::PdLoadDigging, enginetext::PdLoadHandling };
            m->AddButtonText(CmdPodLoad, enginetext::FillText(res.String(enginetext::PdLoad), res.String(LoadText[std::clamp(ini.GetInt("Tweak", "Pod load", 0), 0, 4)])));
            m->SetLastPlate(0x38, 0x39);
            m->SetLastTip(res.String(enginetext::PdLoadTip));
            // (round 476) a pod asked for in play, from a Build List
            m->AddButtonText(CmdPodRequests, enginetext::FillText(res.String(enginetext::PdRequests),
                res.String(std::clamp(ini.GetInt("Modern", "Pod requests", 0), 0, 2) == 2 ? enginetext::PdReqResearch
                           : std::clamp(ini.GetInt("Modern", "Pod requests", 0), 0, 2) == 1 ? enginetext::PdReqBuild : enginetext::PdReqOff)));
            m->SetLastPlate(0x38, 0x39);
            m->SetLastTip(res.String(enginetext::PdRequestsTip));
            // [Tweak] "Pod research hours" and "Carrying research hours", each a step to the next value
            m->AddButtonText(CmdPodResearchHours, enginetext::FillText(res.String(enginetext::PqPodHours),
                std::to_string(std::clamp(ini.GetInt("Tweak", "Pod research hours", 240), 1, 2000))));
            m->SetLastPlate(0x38, 0x39);
            m->SetLastTip(res.String(enginetext::PqPodHoursTip));
            m->AddButtonText(CmdCarryResearchHours, enginetext::FillText(res.String(enginetext::PqCarryHours),
                std::to_string(std::clamp(ini.GetInt("Tweak", "Carrying research hours", 48), 1, 2000))));
            m->SetLastPlate(0x38, 0x39);
            m->SetLastTip(res.String(enginetext::PqCarryHoursTip));
        }
        // (round 577, V034-PLAN.md 5.10) [Modern] "Research in pages"
        const std::string pagesText = res.String(enginetext::RsRow);
        m->AddSlider(ini.GetBool("Modern", "Research in pages", true) ? 1 : 0, 1,
            [this, pagesText](int v) { return enginetext::FillText(pagesText, res.String(v ? enginetext::DsOn : enginetext::DsOff)); },
            [this](Button& b) { ini.SetBool("Modern", "Research in pages", b.value != 0); });
        m->WidenLast();
        m->SetLastTip(res.String(enginetext::RsTip));
        // (round 610) [Modern] "Research done lines": Research::DoneText's fallback for the placeholder lines
        const std::string doneText = res.String(enginetext::RdRow);
        m->AddSlider(ini.GetBool("Modern", "Research done lines", true) ? 1 : 0, 1,
            [this, doneText](int v) { return enginetext::FillText(doneText, res.String(v ? enginetext::DsOn : enginetext::DsOff)); },
            [this](Button& b) { ini.SetBool("Modern", "Research done lines", b.value != 0); });
        m->WidenLast();
        m->SetLastTip(res.String(enginetext::RdTip));
        m->AddBottomButton(previous, 0x40F);
        m->FocusLast();
        return m;
    }

    // (round 629, the owner: "perhaps we add and expose an Original Options under Modern Gameplay that reveals some of
    // the useful original registry settings that are now .ini settings", after a player's note on building nearer the
    // edges) Original Options: some of the original's registry values, kept in [Tweak] and [Screen], each a slider
    // over a range round its value; the [Tweak] ones are the game's rules, so not in a network game (the host's
    // rules carry them). The original's values are the defaults (core/SettingsTable.h).
    namespace
    {
        struct OriginalRow { const char* section; const char* name; double from, step; int steps; double fallback; int text, tip; bool rules; };
        const OriginalRow OriginalRows[] = {
            { "Tweak", "No-build border width (vertices)", 0, 1, 32, 16, enginetext::OoBorder, enginetext::OoBorderTip, true },
            { "Tweak", "Max Slope For Building On", 1, 1, 15, 6, enginetext::OoSlope, enginetext::OoSlopeTip, true },
            { "Tweak", "Max units in sector", 5, 1, 45, 15, enginetext::OoUnits, enginetext::OoUnitsTip, true },
            { "Tweak", "Max boats in sector", 1, 1, 19, 5, enginetext::OoBoats, enginetext::OoBoatsTip, true },
            { "Tweak", "VisRadMul", 0.5, 0.25, 10, 1.5, enginetext::OoVision, enginetext::OoVisionTip, true },
            { "Tweak", "Quick Cancel Timeout", 1, 1, 29, 5, enginetext::OoQuick, enginetext::OoQuickTip, false },
            { "Screen", "Scroll Border", 0, 2, 32, 4, enginetext::OoEdge, enginetext::OoEdgeTip, false },
        };
        bool Whole(const OriginalRow& r) { return r.step == std::floor(r.step) && r.from == std::floor(r.from); }
        std::string OriginalValue(const OriginalRow& r, double v)
        {
            if (Whole(r)) return std::to_string(int(std::lround(v)));
            char text[16];
            std::snprintf(text, sizeof text, "%g", v);
            return text;
        }
    }

    // the settings taken by a war map already up as they change (the battle's are taken as each battle starts)
    void FrontEnd::ApplyOriginalOptions()
    {
        Screen::scrollBorder = std::max(0, ini.GetInt("Screen", "Scroll Border", 4));
        if (WarMap* map = ActiveWarMap())
        {
            map->SetSectorLimits(ini.GetInt("Tweak", "Max units in sector", 15), ini.GetInt("Tweak", "Max boats in sector", 5));
            map->SetQuickCancelTimeout(ini.GetInt("Tweak", "Quick Cancel Timeout", 5));
        }
    }

    std::unique_ptr<Screen> FrontEnd::OriginalOptionsMenu(int previous)
    {
        auto m = MenuOver(CmdOriginalOptions, previous, 1);
        m->AddHeadingText(res.String(enginetext::OoMenu));
        const bool network = networkGame || netMatch;
        for (const OriginalRow& r : OriginalRows)
        {
            if (r.rules && network) continue;
            const double now = Whole(r) ? double(ini.GetInt(r.section, r.name, int(r.fallback))) : double(ini.GetFloat(r.section, r.name, float(r.fallback)));
            const int at = std::clamp(int(std::lround((now - r.from) / r.step)), 0, r.steps);
            const std::string text = res.String(r.text);
            m->AddSlider(at, r.steps,
                [r, text](int v) { return enginetext::FillText(text, OriginalValue(r, r.from + r.step * v)); },
                [this, r](Button& b) {
                    const double v = r.from + r.step * b.value;
                    if (Whole(r)) ini.SetInt(r.section, r.name, int(std::lround(v)));
                    else ini.SetFloat(r.section, r.name, float(v));
                    ApplyOriginalOptions();
                });
            m->WidenLast();
            m->SetLastTip(res.String(r.tip));
        }
        m->AddButtonText(CmdOriginalReset, res.String(enginetext::OoReset));
        m->SetLastPlate(0x38, 0x39);
        m->SetLastTip(res.String(enginetext::OoResetTip));
        m->AddBottomButton(previous, 0x40F);
        m->FocusLast();
        return m;
    }

    // (round 564, V034-PLAN.md 5.10, warmap/Carrying.h) the carriers' rules from the settings; off in a network match
    // (both machines' routes have to agree, and the host's rules don't carry these yet)
    warmap::CarryRules FrontEnd::Carriers() const
    {
        warmap::CarryRules r;
        if (networkGame || netMatch) return r;
        r.fliers = ini.GetBool("Modern", "Flying machines carry", false);
        r.flierLoad = std::clamp(ini.GetInt("Modern", "Flying machine load", 1), 1, 5);
        r.boats = ini.GetBool("Modern", "Boats carry", false);
        r.boatLoad = std::clamp(ini.GetInt("Modern", "Boat load", 2), 1, 5);
        // (round 575) the Observation Balloon, and a mod's own carriers ([Modern] "Carriers", warmap::ParseCarriers)
        r.balloons = ini.GetBool("Modern", "Balloons carry", false);
        r.balloonLoad = std::clamp(ini.GetInt("Modern", "Balloon load", 1), 1, 5);
        r.extra = warmap::ParseCarriers(ini.GetString("Modern", "Carriers", ""));
        r.research = ini.GetBool("Modern", "Carrying research", false);     // (round 576)
        return r;
    }

    // (round 564, the owner: "the default would be martian flying machines carry 1 unit each and human boats carry 2
    // units, land units") the Carrying menu: each kind of carrier on or off and how many battle units each carries
    std::unique_ptr<Screen> FrontEnd::CarryingMenu(int previous)
    {
        auto m = MenuOver(CmdCarrying, previous, 1);
        m->AddHeadingText(res.String(enginetext::CaMenu));
        auto apply = [this] { if (WarMap* map = ActiveWarMap()) map->SetCarrying(Carriers()); };
        auto load = [&](int textId, const char* key, int def) {
            const std::string text = res.String(textId);
            m->AddSlider(std::clamp(ini.GetInt("Modern", key, def), 1, 5) - 1, 4,
                         [text](int x) { return enginetext::FillText(text, std::to_string(x + 1)); },
                         [this, key, apply](Button& b) { ini.SetInt("Modern", key, b.value + 1); apply(); });
        };
        // (round 575) the descriptions as the rows' tips; as text under the rows too where the menu has room (at
        // 640 x 480 the rows fill it)
        m->AddCheck(enginetext::CaFliers, ini.GetBool("Modern", "Flying machines carry", false),
                    [this, apply](Button& b) { ini.SetBool("Modern", "Flying machines carry", b.value != 0); apply(); });
        m->SetLastTip(res.String(enginetext::CaHelp));
        load(enginetext::CaFlierLoad, "Flying machine load", 1);
        m->AddCheck(enginetext::CaBoats, ini.GetBool("Modern", "Boats carry", false),
                    [this, apply](Button& b) { ini.SetBool("Modern", "Boats carry", b.value != 0); apply(); });
        m->SetLastTip(res.String(enginetext::CaHelp));
        load(enginetext::CaBoatLoad, "Boat load", 2);
        // (round 575) the Humans' Observation Balloon, off by default
        m->AddCheck(enginetext::CaBalloons, ini.GetBool("Modern", "Balloons carry", false),
                    [this, apply](Button& b) { ini.SetBool("Modern", "Balloons carry", b.value != 0); apply(); });
        m->SetLastTip(res.String(enginetext::CaTable));
        load(enginetext::CaBalloonLoad, "Balloon load", 1);
        // (round 573) in battle: riding aboard, and holding fire loaded
        // (round 580) one row for two settings, so the menu keeps its size: off, aboard as an icon, aboard as a model
        // ([Modern] "Carried in battle" and "Riders drawn")
        {
            const std::string row = res.String(enginetext::CuBattleRow);
            const std::string looks[3] = { res.String(enginetext::DsOff), res.String(enginetext::CuRidersIcon), res.String(enginetext::CuRidersModel) };
            const int now = !ini.GetBool("Modern", "Carried in battle", true) ? 0 : ini.GetBool("Modern", "Riders drawn", true) ? 2 : 1;
            m->AddSlider(now, 2, [row, looks](int v) { return enginetext::FillText(row, looks[std::clamp(v, 0, 2)]); },
                [this](Button& b) {
                    ini.SetBool("Modern", "Carried in battle", b.value != 0);
                    if (b.value) ini.SetBool("Modern", "Riders drawn", b.value == 2);
                });
            m->WidenLast();
        }
        m->SetLastTip(res.String(enginetext::CuHelp));
        m->AddCheck(enginetext::CuHold, ini.GetBool("Modern", "Loaded carriers hold fire", true),
                    [this](Button& b) { ini.SetBool("Modern", "Loaded carriers hold fire", b.value != 0); });
        m->SetLastTip(res.String(enginetext::CuHelp));
        // (round 576) carrying only once researched (from a new game or a save loaded: the research is set up then)
        m->AddCheck(enginetext::CrRow, ini.GetBool("Modern", "Carrying research", false),
                    [this](Button& b) { ini.SetBool("Modern", "Carrying research", b.value != 0); });
        m->SetLastTip(res.String(enginetext::CrTip));
        if (MenuRoom() > 480)
            for (int t : { enginetext::CaHelp, enginetext::CuHelp, enginetext::CaTable }) m->AddTextBlock(m->WrapBlock(res.String(t)));
        m->AddBottomButton(previous, 0x40F);
        m->FocusLast();
        return m;
    }

    // MODERN (update 342, the owner: "the original as bottom of the ai scale and slider ... and all the modern variants
    // after that and it should be a toggle and slider option ... under a category or sub category as all menus have
    // to fit"): the original's computer player a toggle, and the depth a slider whose bottom is the original's. Both
    // are one setting, [Modern] "Computer player depth": the toggle on is 0; off goes back to the depth last chosen.
    namespace
    {
        // the toggle and the slider kept one setting: the toggle on puts the slider at the bottom, the original's;
        // off, back to the depth last chosen; the slider at the bottom ticks the toggle
        class ComputerPlayerMenu : public Menu
        {
        public:
            using Menu::Menu;
            size_t toggle = 0, slider = 0;
            int* last = nullptr;
        protected:
            void Changed(size_t index) override
            {
                Menu::Changed(index);
                if (index == toggle && slider < buttons.size())
                {
                    buttons[slider].value = buttons[toggle].value ? 0 : std::clamp(last ? *last : 5, 1, 10);
                    Menu::Changed(slider);
                }
                else if (index == slider && toggle < buttons.size()) buttons[toggle].value = buttons[slider].value == 0;
            }
        };
    }

    std::unique_ptr<Screen> FrontEnd::ComputerPlayer(int previous)
    {
        int background = 0, group = 0;
        MenuLook(previous, background, group);
        auto m = std::make_unique<ComputerPlayerMenu>(CmdComputerPlayer, res, settings.colours, background, group, 0);
        m->AddHeadingText(res.String(enginetext::AiMenu));
        m->AddTextBlock(m->WrapBlock(res.String(enginetext::AiAbout)));
        const int depth = std::clamp(ini.GetInt("Modern", "Computer player depth", 0), 0, 10);
        if (depth > 0) lastAiDepth = depth;
        m->last = &lastAiDepth;
        m->toggle = m->ButtonCount();
        m->AddCheck(0, depth == 0, [](Button&) {});     // (the slider below stores it)
        m->SetLastText(res.String(enginetext::AiOriginal));
        const std::string format = res.String(enginetext::AiDepth), original = res.String(enginetext::AiDepthOriginal);
        m->slider = m->ButtonCount();
        m->AddSlider(depth, 10, [format, original](int v) { return enginetext::FillText(format, v == 0 ? original : std::to_string(v)); },
            [this](Button& b) {
                ini.SetInt("Modern", "Computer player depth", b.value);
                if (b.value > 0) lastAiDepth = b.value;
            });
        m->WidenLast();
        // (round 560, V034-PLAN.md 5.4 Q2) [Modern] "Side swap": off, H switching only whose side you order, or the full
        // swap, the computer taking the side left
        const std::string swap = res.String(enginetext::SsRow);
        const std::string swaps[3] = { res.String(enginetext::DsOff), res.String(enginetext::SsOrders), res.String(enginetext::SsFull) };
        m->AddSlider(std::clamp(ini.GetInt("Modern", "Side swap", 0), 0, 2), 2,
            [swap, swaps](int v) { return enginetext::FillText(swap, swaps[std::clamp(v, 0, 2)]); },
            [this](Button& b) {
                ini.SetInt("Modern", "Side swap", b.value);
                if (WarMap* map = ActiveWarMap(); map && map->SideSwap()) map->SetSideSwap(b.value > 0, b.value >= 2);
            });
        m->WidenLast();
        m->SetLastTip(res.String(enginetext::SsTip));
        m->AddBottomButton(previous, 0x40F);
        m->FocusLast();
        return m;
    }

    std::string FrontEnd::DifficultyName(int d) const
    {
        static const int Names[5] = { enginetext::DfEasiest, enginetext::DfEasy, enginetext::DfOriginal, enginetext::DfHard, enginetext::DfHardest };
        return res.String(Names[std::clamp(d, -2, 2) + 2]);
    }

    // MODERN (update 345, PLAN I37): the one base difficulty, a slider from the easiest to the hardest with the
    // original's in the middle ([Modern] "Difficulty", FrontEnd::DifficultyFactor)
    std::unique_ptr<Screen> FrontEnd::DifficultyMenu(int previous)
    {
        int background = 0, group = 0;
        MenuLook(previous, background, group);
        auto m = std::make_unique<Menu>(CmdDifficulty, res, settings.colours, background, group, 0);
        m->AddHeadingText(res.String(enginetext::DfMenu));
        m->AddTextBlock(m->WrapBlock(res.String(enginetext::DfAbout)));
        const std::string format = res.String(enginetext::DfSlider);
        m->AddSlider(std::clamp(ini.GetInt("Modern", "Difficulty", 0), -2, 2) + 2, 4,
            [this, format](int v) { return enginetext::FillText(format, DifficultyName(v - 2)); },
            [this](Button& b) { ini.SetInt("Modern", "Difficulty", b.value - 2); });
        m->WidenLast();
        m->AddBottomButton(previous, 0x40F);
        m->FocusLast();
        return m;
    }

    // the switches that act at once (the window's are taken by the main loop)
    void FrontEnd::ApplyModernOptions()
    {
        // MODERN: Enhanced assets taken at once, the menu behind and the maps redrawn with the other sprites (until
        // update 231 it waited for the next start)
        res.SetEnhancedAssets(ini.GetBool("Modern", "Enhanced assets", false));
        warmap::TwelveOClock() = ini.GetBool("Modern", "12 o'clock", false);    // (round 398)
        if (WarMap* map = ActiveWarMap())
        {
            map->SetStickyPopup(ini.GetBool("Modern", "Sticky popup menus", false));
            map->SetUpgradedInBattle(ini.GetBool("Modern", "Upgraded buildings in battle", true));
            map->SetStatusStrip(ini.GetBool("Modern", "War map status strip", false));
            map->SetUnlimitedBuilding(ini.GetBool("Modern", "Unlimited building", false));
            map->SetHomeEndsGame(ini.GetBool("Modern", "Losing the capital ends the game", true));     // (round 654)
            map->SetBuiltGroup(networkGame ? 0 : ini.GetInt("Modern", "Units to a built group", 0));   // (round 406)
            map->SetCarrying(Carriers());     // (round 564)
            map->SetBridgesStayBroken(ini.GetBool("Modern", "Bridges stay broken", false));
            map->SetSceneryStaysDestroyed(!netMatch && ini.GetBool("Modern", "Scenery stays destroyed", false));    // (round 581)
            map->SetSceneryRebuilds(ini.GetBool("Modern", "Rebuild the sector's buildings", false));
            StationOptions(*map);     // (round 608)
            map->SetBuildScenery(!netMatch && ini.GetBool("Modern", "Build the map's own buildings", false), SceneryOff());     // (round 583)
            map->SetWarMapBuilding(ini.GetBool("Modern", "Building from the war map", false));
            map->SetBattleOrder(netMatch || ini.GetBool("Modern", "Battle order", true)); map->SetHealthRow(std::clamp(ini.GetInt("Modern", "Health boxes a row", 5), 0, 10)); map->SetEditorBuildLists(ini.GetBool("Editor", "Build lists in the editor", false)); map->SetOtherSideIcons(std::clamp(ini.GetInt("Editor", "Other side's icons", 0), 0, 2)); map->SetBuildListTips(std::clamp(ini.GetInt("Modern", "Build List tips", 1), 0, 2)); res.SetMadeIcons(ini.GetBool("Modern", "Made icons", false)); map->SetSceneryInLists(ini.GetBool("Editor", "Scenery in the Build Lists", false)); map->SetBothSidesLists(std::clamp(ini.GetInt("Modern", "Both sides' Build Lists", 0), 0, 2));
        }
    }

    std::unique_ptr<Screen> FrontEnd::CriticalEvents(int previous)
    {
        auto m = MenuOver(CmdCriticalEvents, previous, 2);
        m->AddHeading(0x412);
        for (size_t i = 0; i < std::size(Events); i++)
        {
            if (i == 5) m->NextColumn();
            const EventOption& e = Events[i];
            m->AddEventCheck(e.text, ini.GetBool("Event", e.name, e.on), [this, e](Button& b) { ini.SetBool("Event", e.name, b.value != 0); });
        }
        m->AddBottomButton(previous, previous == CmdMainMenu ? 0x530 : 0x40F);
        m->FocusLast();                               // 0x42EBE0 on the bottom button
        return m;
    }

    std::unique_ptr<Screen> FrontEnd::SinglePlayer(int previous)
    {
        auto m = NewMenu(CmdSinglePlayer);
        m->AddHeading(0x40B);                          // "Single Player Options"
        m->AddButton(CmdInsertCd, 0x40C, CmdIntro);    // "Start New Campaign": straight to the intro, via the disc check
        m->FocusLast();
        m->AddButton(CmdLoadGame, 0x406);              // "Resume Campaign"
        m->AddButtonText(0x9020, res.String(enginetext::Skirmish));   // (update 309) the skirmishes
        m->AddButton(CmdOptions, 0x401);
        m->AddBottomButton(previous, previous == CmdMainMenu ? 0x530 : 0x40F);
        return m;
    }

    bool FrontEnd::CorrectCdInserted() const
    {
        // The game (0x408B70) looks for Human.cd or Martian.cd, whichever side is being played, in the root of the
        // CD drive. The engine runs from the copy WoWLauncher made of both discs, music included, so the disc is
        // never needed: the check always passes and the Insert CD menu goes straight on.
        return true;
    }

    std::unique_ptr<Screen> FrontEnd::InsertCd(int next)
    {
        auto m = NewMenu(CmdInsertCd);
        m->AddHeading(0x531);                          // "Please Insert Human CD"
        m->AddButton(CmdInsertCdProceed, 0x469);       // "Proceed"
        m->AddBottomButton(CmdMainMenu, 0x530);        // "Return to Main Menu"
        m->FocusLast();
        insertCdNext = next;
        m->SetPrevious(CmdMainMenu);
        return m;
    }

    std::unique_ptr<Screen> FrontEnd::ReplaceCampaign(int previous)
    {
        // the game builds this with the Quit Game class (id 0x70, "Quit Game" in its debug name)
        auto m = NewMenu(CmdQuitGame);
        m->AddHeading(0x532);                          // "Replace Existing Campaign?"
        m->AddButton(CmdReplaceCampaign, 0x469);       // "Proceed"
        m->AddBottomButton(previous, previous == CmdMainMenu ? 0x530 : 0x446); // "Cancel"
        m->FocusLast();
        return m;
    }

    std::unique_ptr<Screen> FrontEnd::EditCampaign(int previous)
    {
        auto m = std::make_unique<Menu>(CmdEditCampaign, res, settings.colours, MenuBackdrop, res.Human() ? 0x2F6 : 0x2F7, 2);
        m->AddHeading(0x52E);                          // "Enter name of Campaign"
        m->AddTextEntry(campaignName, int(SaveSlot::NameLength), CmdEditCampaign, [this](const std::string& text) { campaignName = text; });
        m->FocusLast();
        m->AddButton(CmdEditCampaign, 0x52F);          // "Begin Campaign"
        m->SetLastTip(res.String(enginetext::CnNameFirst));    // (round 615: a blank name isn't taken)
        m->AddBottomButton(previous, previous == CmdMainMenu ? 0x530 : 0x40F);
        return m;
    }

    std::unique_ptr<Screen> FrontEnd::ServiceProvider(int previous, int next)
    {
        auto m = std::make_unique<Menu>(CmdNetwork, res, settings.colours, MenuBackdrop, res.Human() ? 0x2F6 : 0x2F7, 2);
        m->AddHeading(0x430);                          // "Select Service Provider"
        // The game lists DirectPlay's service providers (DirectPlayEnumerateA, up to 10), one button each, and
        // picking one opens the next menu (next: 0x9F to host in Human games, 0xA6 to join in Martian ones).
        // The engine has no network play yet, so there are none to list.
        (void)next;
        m->AddGap(0x1A - 0x0A);                        // 0x4B8DFC - 0x4B8DF8
        m->AddBottomButton(previous, previous == CmdMainMenu ? 0x530 : 0x40F);
        return m;
    }

    std::unique_ptr<Screen> FrontEnd::NetworkHost(int previous)
    {
        auto m = NewMenu(CmdNetworkHost);
        m->AddHeading(0x3FF);                          // "Network Campaign"
        m->AddButton(CmdNewNetworkGame, 0x40D);        // "Start New Network Game"
        m->FocusLast();
        m->AddButton(CmdLoadNetworkGame, 0x40E);       // "Load Network Campaign"
        m->AddButton(CmdOptions, 0x401);
        m->AddBottomButton(previous, previous == CmdMainMenu ? 0x530 : 0x40F);
        return m;
    }

    std::unique_ptr<Screen> FrontEnd::WaitingForPlayer(int previous)
    {
        auto m = NewMenu(CmdWaitingForPlayer);
        m->AddHeading(0x433);                          // "Waiting for Player..."
        m->AddBottomButton(previous, previous == CmdMainMenu ? 0x530 : 0x40F);
        m->FocusLast();
        return m;
    }

    std::unique_ptr<Screen> FrontEnd::NetworkSessions(int previous)
    {
        auto m = std::make_unique<Menu>(CmdJoinNetwork, res, settings.colours, MenuBackdrop, res.Human() ? 0x2F6 : 0x2F7, 2);
        // The game rebuilds this every 30 ticks (0x4073D0, 0x407260) from the sessions DirectPlay finds: heading
        // 0x431 "Select Network Campaign" over a button per session (up to 10), or 0x432 "Waiting for Network
        // Campaign..." while there are none. With no network play yet there never are.
        m->AddHeading(0x432);
        m->AddGap(0x1A - 0x0A);
        m->AddBottomButton(previous, 0x40F);
        m->FocusLast();
        return m;
    }

    std::string FrontEnd::SlotGamePath(int slot) const
    {
        if (netMatch || editingNetwork) return SaveSlot::NetworkPath(slot);     // (update 282: a network match's; 310: one in the editor)
        if (MultiverseGame()) return SaveSlot::MultiversePath(slot);     // (round 369)
        return customCampaign ? SaveSlot::CustomPath(slot) : SaveSlot::GamePath(res.Human(), slot, IsCivilWar(campaign));
    }

    std::filesystem::path FrontEnd::SlotFile(int slot) const
    {
        const std::string gamePath = SlotGamePath(slot);
        const std::string name = gamePath.substr(gamePath.find_last_of('\\') + 1);
        // the SaveGame folder as it is on disk (any case), else a new one (WinMain makes it, 0x401940); a Multiverse
        // game's GameSave the same way (round 369)
        const std::string where = gamePath.substr(0, gamePath.find_last_of('\\'));
        std::filesystem::path folder = files.Root() / where;
        if (auto existing = files.Resolve(where)) folder = *existing;
        if (auto existing = files.Resolve(where + "\\" + name)) return *existing;
        return folder / name;
    }

    // A save written whole to a file beside it, then put in its place, so a failed write leaves the old one
    bool FrontEnd::OriginalExportWarn(const std::string& what, const std::string& changes, std::string& note)
    {
        // true: warned now (nothing done); false: go ahead (warned of the same before, or nothing changes)
        if (changes.empty()) { originalWarned.clear(); return false; }
        const std::string key = what + "|" + changes;
        if (originalWarned == key) { originalWarned.clear(); return false; }
        originalWarned = key;
        note = enginetext::FillText(res.String(enginetext::ExWarn), changes);
        SDL_Log("For the original: warned (%s): %s", what.c_str(), changes.c_str());
        return true;
    }

    bool FrontEnd::SavesRefused(std::string* note) const
    {
        if (!ReplayPlaying()) return false;
        if (note) *note = res.String(enginetext::RpNoSave);
        SDL_Log("Replay: a save refused while the replay plays");
        return true;
    }

    bool FrontEnd::WriteSaveFile(const std::filesystem::path& path, const std::vector<uint8_t>& data)
    {
        // (round 491) nothing written to the saves while a replay plays: no slot or edited game overwritten by accident
        if (live && live->SavesRefused()) { SDL_Log("Replay: %s not written", path.string().c_str()); return false; }
        std::error_code ec;
        std::filesystem::create_directories(path.parent_path(), ec);
        std::filesystem::path temp = path;
        temp += ".new";
        {
            std::ofstream out(temp, std::ios::binary | std::ios::trunc);
            out.write(reinterpret_cast<const char*>(data.data()), std::streamsize(data.size()));
            out.flush();
            if (!out) { std::filesystem::remove(temp, ec); return false; }
        }
        std::filesystem::rename(temp, path, ec);
        if (ec)
        {
            // some systems won't rename over a file: replace it
            std::filesystem::remove(path, ec);
            std::filesystem::rename(temp, path, ec);
        }
        return !ec;
    }

    bool FrontEnd::NewCampaignFile(int slot, const std::string& name)
    {
        // (MODERN: a custom campaign's start file is in its Campaigns folder when it names one, update 247)
        const bool ownStart = customCampaign && !customChosen.start.empty();
        const std::string startPath = ownStart ? (customChosen.folder / customChosen.start).string() : res.Human() ? "Human.000" : "Martian.000";
        auto start = ownStart ? GameFiles::ResolveIn(customChosen.folder, customChosen.start) : files.Resolve(startPath);
        if (!start) SDL_Log("New campaign: no %s", startPath.c_str());
        else if (ownStart) SDL_Log("Custom campaign's start file: %s", start->string().c_str());
        if (!start || slot < SaveSlot::First || slot > SaveSlot::Max) return false;
        std::vector<uint8_t> data = ReadFileBytes(*start);
        try
        {
            // a new GAME header with the name, then the start file's body as it is (0x44EBB0)
            SaveFile save = SaveFile::Parse(data);
            // MODERN: a civil war's start is made from the side's start file (core/CivilWar.h)
            if (IsCivilWar(campaign) && customCampaign) save = MakeCivilWarStart(save, campaign, customChosen.layout);
            else if (IsCivilWar(campaign))
            {
                // the layout from dat\CivilWar.txt when there is one (the engine's own dat first), else the draft
                CivilWarLayout layout = CivilWarLayout::Default(campaign);
                if (auto path = files.Resolve("dat\\CivilWar.txt"))
                {
                    const std::string body = ReadFileText(*path);
                    std::vector<std::string> warnings;
                    layout = CivilWarLayout::Parse(body, campaign, warnings);
                    SDL_Log("Civil war layout: %s", path->string().c_str());
                    for (const std::string& w : warnings) SDL_Log("  CivilWar.txt %s", w.c_str());
                }
                save = MakeCivilWarStart(save, campaign, layout);
            }
            // (update 261) the second side chosen: the sides change places (a custom civil war has no choice)
            if (IsCivilWar(campaign) && !customCampaign && civilOtherSide) PlayOtherSide(save);
            // MODERN (update 246): a custom campaign's kind and flags, in the engine's tag
            if (customCampaign) { save.campaign = campaign; save.campaignFlags = customChosen.Flags(); }
            // (round 369) a Multiverse game's: tagged, so the original game and older engines never take it for theirs
            if (MultiverseGame()) { save.campaign = Campaign::Regular; save.campaignFlags = CampaignFlags::Multiverse | (res.Human() ? 0u : CampaignFlags::Martian)
                | (ini.GetBool("Modern", "Pods on made earths", false) || LinePods() > 0 ? CampaignFlags::MultiversePods : 0u); }   // (round 437; round 588: pods= over 0 too)
            save.SetName(name);
            data = save.Write();
        }
        catch (const std::exception& e)
        {
            SDL_Log("New campaign: %s: %s", start->string().c_str(), e.what());
            return false;
        }
        std::filesystem::path path = SlotFile(slot);
        {
            // (update 249) a campaign replaced takes its broken bridges with it
            std::error_code ec;
            std::filesystem::remove(path.string() + ".bridges", ec);
            std::filesystem::remove(path.string() + ".colours", ec);   // (update 336: and its colours)
            std::filesystem::remove(path.string() + ".homes", ec);     // (round 511: and its moved homes)
            std::filesystem::remove(path.string() + ".deposits", ec);  // (round 584: and its changed deposits)
            std::filesystem::remove(path.string() + ".pods", ec);      // (round 588: and its own pods)
        }
        if (!WriteSaveFile(path, data)) { SDL_Log("New campaign: can't write %s", path.string().c_str()); return false; }
        {
            // (update 264) a custom campaign's save names its campaign's file beside it (Custom.nnn.campaign), so its
            // own files are found when it's resumed; another campaign in the slot takes it away
            std::error_code ec;
            const std::filesystem::path link = path.string() + ".campaign";
            if (customCampaign) WriteSaveFile(link, std::vector<uint8_t>(customChosen.file.begin(), customChosen.file.end()));
            else std::filesystem::remove(link, ec);
            // (round 369, docs/MULTIVERSE.md) a Multiverse game's settings line beside it (Multiverse.nnn.multiverse):
            // its earth is made from it again whenever it's loaded; and each save folder's README.txt
            if (MultiverseGame())
            {
                const std::string line = skirmish::Describe(skirmishCampaign ? *skirmishCampaign : *playingEarth) + "\r\n";
                WriteSaveFile(path.string() + ".multiverse", std::vector<uint8_t>(line.begin(), line.end()));
                WriteSaveFolderReadmes();
            }
            // (round 588, TASKLIST S5) a random campaign's own pods (pods=, podhours= in its line): "count:hours" beside
            // its save (-1 either: the player's own), read again whenever it's loaded
            if (skirmishCampaign && (skirmishCampaign->pods >= 0 || skirmishCampaign->podHours >= 1))
            {
                const std::string pods = std::to_string(skirmishCampaign->pods) + ":" + std::to_string(skirmishCampaign->podHours) + "\r\n";
                WriteSaveFile(path.string() + ".pods", std::vector<uint8_t>(pods.begin(), pods.end()));
            }
        }
        SDL_Log("New campaign \"%s\" in %s", name.c_str(), path.string().c_str());
        return true;
    }

    void FrontEnd::WriteDepositsFile(const std::string& text)
    {
        if (playingSlot < SaveSlot::First || playingSlot > SaveSlot::Max) return;
        const std::filesystem::path file = SlotFile(playingSlot).string() + ".deposits";
        std::error_code ec;
        if (text.empty()) std::filesystem::remove(file, ec);
        else WriteSaveFile(file, std::vector<uint8_t>(text.begin(), text.end()));
    }

    // (round 637, a player's report of a campaign lost: "come back to it and it's not in my saves folder") the window
    // closed (its close button, Alt+F4, the system shutting down) saves the campaign as Quit does (0x70 -> 0x80B4);
    // it had gone without a save, losing everything since the last battle. Not during a battle: the war map waits
    // for the battle's result there, and the last save (the way into the battle) stands.
    void FrontEnd::SaveOnClose()
    {
        if (inBattle || ReplayPlaying()) return;
        if (!ActiveWarMap()) return;
        SDL_Log("The window closed: the campaign saved as Quit does");
        if (netMatch) EndMatch({}, true);
        SaveCampaign();
    }

    void FrontEnd::SaveCampaign()
    {
        Crumb("saving the campaign");
        WarMap* map = ActiveWarMap();
        // MODERN FIX: the game's save (0x4042D0) writes slot 0 to Human.000 / Martian.000 in the game folder, the
        // files new campaigns start from, so a campaign with no slot saved over them (docs/ODDITIES.md). Here a
        // campaign without a slot from 1 to 5 isn't saved.
        if (!map || playingSlot < SaveSlot::First || playingSlot > SaveSlot::Max) return;
        auto data = map->SaveData();
        if (!data) { SDL_Log("The war map didn't come from a save it can write, so it isn't saved"); return; }
        bool ok = WriteSaveFile(SlotFile(playingSlot), *data);
        SDL_Log(ok ? "Saving game to slot %d" : "Saving game to slot %d failed", playingSlot);
        // (round 637, a player's report: "My games don't appear to be saving, just put an hour into my first "proper"
        // playthrough and come back to it and it's not in my saves folder") a save that can't be written was only in
        // the log: the war map now says so, with the folder, as it happens
        if (!ok) map->Message(enginetext::FillText(res.String(enginetext::SaveFailed), SlotFile(playingSlot).parent_path().string()));
        // (update 310, docs/SKIRMISH.md "The rules fingerprint") the rules it was played with, beside it: the code, then
        // the settings themselves (the save itself stays the original's)
        if (ok)
        {
            const std::string rules = RulesFingerprint() + "\r\n" + MatchRulesText();
            WriteSaveFile(SlotFile(playingSlot).string() + ".rules", std::vector<uint8_t>(rules.begin(), rules.end()));
        }
        // (MODERN, update 249: "Bridges stay broken") the broken bridges in a file of their own beside the save, so
        // the save stays the original's; none, and the file goes
        if (ok) SaveGameColours(SlotFile(playingSlot));      // (update 336: the game's own colours, beside it)
        const std::filesystem::path bridges = SlotFile(playingSlot).string() + ".bridges";
        const std::string text = map->BrokenBridgesText();
        std::error_code ec;
        if (text.empty()) std::filesystem::remove(bridges, ec);
        else WriteSaveFile(bridges, std::vector<uint8_t>(text.begin(), text.end()));
        // (round 581, "Scenery stays destroyed") the fallen scenery the same way, SaveGame\<save>.scenery
        const std::filesystem::path scenery = SlotFile(playingSlot).string() + ".scenery";
        const std::string fallen = map->FallenSceneryText();
        if (fallen.empty()) std::filesystem::remove(scenery, ec);
        else WriteSaveFile(scenery, std::vector<uint8_t>(fallen.begin(), fallen.end()));
        // (round 608) the sectors' railway stations counted after their battles, SaveGame\<save>.stations
        const std::filesystem::path stationsFile = SlotFile(playingSlot).string() + ".stations";
        const std::string stations = map->StationsText();
        if (stations.empty()) std::filesystem::remove(stationsFile, ec);
        else WriteSaveFile(stationsFile, std::vector<uint8_t>(stations.begin(), stations.end()));
        WriteDepositsFile(map->DepositsText());     // (round 584) the deposits the editor changed
    }

    // AI.ojd read for the war map (0x441580): each type's class and strength (times the side's multiplier as the file's
    // read: 0x441625, fild, fmul, ftol), the computer player's sites (the side not being played, 0x518814; MODERN: its
    // faction's, which in a civil war is the player's own) and (update 294) both factions' lists. (Round 490: shared
    // with the AI editor's "Use it in this game now".)
    namespace
    {
        struct AiRead
        {
            std::map<int, int> classes, weights;
            std::map<int, std::vector<WarMap::AiSite>> sites, factionSites[2];
        };
    }
    static AiRead ReadAi(const std::vector<uint8_t>& aiData, float mult, int computerFaction)
    {
        AiRead out;
        AiTable table = AiTable::Load(aiData);
        for (const auto& [id, e] : table.entries)
        {
            out.classes[id] = e.value;
            out.weights[id] = int(int16_t(int(double(e.weight) * double(mult))));
        }
        auto site = [](const AiRule& r) {
            WarMap::AiSite s{ int16_t(r.words[0]), int16_t(r.words[1]), int16_t(r.words[2]), 0, 0 };
            if (r.count == 5) { s.x2 = int16_t(r.words[3]); s.y2 = int16_t(r.words[4]); }
            return s;
        };
        for (const auto& [sector, rules] : table.rules[computerFaction])
            for (const AiRule& r : rules) out.sites[sector].push_back(site(r));
        for (int f = 0; f < 2; f++)
            for (const auto& [sector, rules] : table.rules[f])
                for (const AiRule& r : rules) out.factionSites[f][sector].push_back(site(r));
        return out;
    }

    // the player's faction picks the multiplier, as in the game; in a civil war the computer plays the same faction
    float FrontEnd::AiMultiplier(bool simHuman) const
    {
        return simHuman ? ini.GetFloat("Tweak", "AI strength table Human multiplier", 1.0f)
                        : ini.GetFloat("Tweak", "AI strength table Martian multiplier", 2.0f);
    }

    // (round 613, the owner: "buildings are getting spawned in ocean areas on London") AI.ojd's site plans are the
    // original's 30 sectors' (positions on each one's own battle map); a made earth's sector fights on the map of the
    // original sector it borrows (warmap::LandOf), so it takes that sector's plans, not those of the original sector
    // that happens to share its number (sector 12 of a made earth borrowing London's map had sector 12's plan put into
    // the Thames). Nothing changes on the original earth.
    static void ByLand(std::map<int, std::vector<WarMap::AiSite>>& sites, std::map<int, std::vector<WarMap::AiSite>> (&factionSites)[2], int computerFaction)
    {
        if (!warmap::Geo().generated) return;
        const std::map<int, std::vector<WarMap::AiSite>> original[2] = { factionSites[0], factionSites[1] };
        auto byLand = [](const std::map<int, std::vector<WarMap::AiSite>>& original) {
            std::map<int, std::vector<WarMap::AiSite>> out;
            for (int s = 1; s <= warmap::Count(); s++)
                if (auto it = original.find(warmap::LandOf(s)); it != original.end()) out[s] = it->second;
            return out;
        };
        sites = byLand(sites);
        factionSites[0] = byLand(factionSites[0]);
        factionSites[1] = byLand(factionSites[1]);
        // (round 654, the owner: "making sure the HQs for each faction in the multiverses are rendered uniquely and such
        // that they properly depict both the main bases of London and the Martians ... As they have different setups and
        // pieces that need properly copying and using") a made earth's home takes its capital's own base: London's plan
        // (sector 30's, Parliament first) in the Humans' home, the Grampians' (sector 3's, the Martian Base first) in the
        // Martians', moved so its HQ stands where the borrowed map's own command building stood, each piece kept within
        // the borrowed map's sites spread a quarter wider (the battle's set-up fits each to its ground, WarMap::FitSite;
        // a procedural map is made round them). A home that borrows its capital's own map keeps it as it is.
        for (int f = 0; f < 2; f++)
        {
            const int home = f == 0 ? warmap::Geo().humanHome : warmap::Geo().martianHome, capLand = f == 0 ? 30 : 3;
            if (home < 1 || home > warmap::Count() || warmap::LandOf(home) == capLand) continue;
            auto cap = original[f].find(capLand);
            if (cap == original[f].end() || cap->second.empty()) continue;
            const int land = warmap::LandOf(home);
            int x0 = 1 << 30, y0 = 1 << 30, x1 = -(1 << 30), y1 = -(1 << 30);
            for (int g = 0; g < 2; g++)
                if (auto it = original[g].find(land); it != original[g].end())
                    for (const WarMap::AiSite& a : it->second)
                        if (a.x && a.y) { x0 = std::min<int>(x0, a.x); y0 = std::min<int>(y0, a.y); x1 = std::max<int>(x1, a.x); y1 = std::max<int>(y1, a.y); }
            if (x1 < x0) continue;      // (no sites at all on the borrowed map: nowhere known to be dry)
            const int padX = (x1 - x0) / 8 + 64, padY = (y1 - y0) / 8 + 64;
            x0 = std::max(32, x0 - padX); y0 = std::max(32, y0 - padY); x1 += padX; y1 += padY;
            // where the HQ goes: the borrowed plan's command building, else its first site, else the sites' middle
            const int post = f == 0 ? deploy::HumanHq(land) : deploy::MartianHq(land);
            int ax = (x0 + x1) / 2, ay = (y0 + y1) / 2;
            if (auto it = original[f].find(land); it != original[f].end() && !it->second.empty())
            {
                const WarMap::AiSite* at = &it->second.front();
                for (const WarMap::AiSite& a : it->second) if (a.type == post && a.x && a.y) { at = &a; break; }
                if (at->x && at->y) { ax = at->x; ay = at->y; }
            }
            const int capital = f == 0 ? 278 : 830;
            const WarMap::AiSite* hq = &cap->second.front();
            for (const WarMap::AiSite& a : cap->second) if (a.type == capital) { hq = &a; break; }
            const int dx = ax - hq->x, dy = ay - hq->y;
            std::vector<WarMap::AiSite> plan;
            for (WarMap::AiSite a : cap->second)
            {
                if (!a.x || !a.y) continue;
                a.x = int16_t(std::clamp(a.x + dx, x0, x1)); a.y = int16_t(std::clamp(a.y + dy, y0, y1));
                if (a.type >= 451 && a.type <= 456) { a.x2 = int16_t(std::clamp(a.x2 + dx, x0, x1)); a.y2 = int16_t(std::clamp(a.y2 + dy, y0, y1)); }
                plan.push_back(a);
            }
            SDL_Log("Multiverse: sector %d, the %s' home, takes %s base (%d pieces) round %d,%d on sector %d's map", home,
                    f == 0 ? "Humans" : "Martians", f == 0 ? "London's" : "the Grampians'", int(plan.size()), ax, ay, land);
            factionSites[f][home] = plan;
            if (f == computerFaction) sites[home] = std::move(plan);
        }
    }

    // (round 490, docs/MODERN.md "AI editor") the AI editor's AI.ojd used in the game being edited, as StartWarMap reads
    // the file: the classes, the strengths (with the mods' ai.txt and the AI tables' changes over them) and the sites,
    // and the battle map editor's site markers (I) made again
    bool FrontEnd::ApplyAiOjdToGame(const std::vector<uint8_t>& aiData)
    {
        WarMap* map = ActiveWarMap();
        if (!map) return false;
        const bool simHuman = netMatch ? netMatch->setup.hostHuman != 0 : res.Human();
        AiRead read;
        try { read = ReadAi(aiData, AiMultiplier(simHuman), OtherHuman(map->CampaignKind(), simHuman) ? 0 : 1); }
        catch (const std::exception& e) { SDL_Log("AI editor: %s", e.what()); return false; }
        ByLand(read.sites, read.factionSites, OtherHuman(map->CampaignKind(), simHuman) ? 0 : 1);
        AiEdits values;
        for (const auto& [name, field] : WarMap::AiTweakFields()) values.tweaks[name] = map->Tweaks().*field;
        values.weights = read.weights;
        ApplyAiEdits(values, false);
        aiBase.weights = values.weights;
        ApplyAiEdits(values, true);
        map->SetObjectClasses(std::move(read.classes));
        map->SetAi(map->Tweaks(), std::move(values.weights), std::move(read.sites));
        if (BattleMap* bm = dynamic_cast<BattleMap*>(battleMap ? battleMap.get() : screen && screen->Id() == BattleMap::Id ? screen.get() : nullptr))
        {
            std::vector<BattleMap::Setup::SiteMark> marks;
            for (int f = 0; f < 2; f++)
                if (auto it = read.factionSites[f].find(bm->EditorSector()); it != read.factionSites[f].end())
                    for (const WarMap::AiSite& a : it->second) marks.push_back({ a.type, a.x, a.y, f });
            bm->EditorSetSites(std::move(marks));
        }
        map->SetFactionSites(std::move(read.factionSites[0]), std::move(read.factionSites[1]));
        SDL_Log("AI editor: AI.ojd used in this game");
        return true;
    }

    void FrontEnd::StartWarMap(const std::string& gamePath, const std::string& name, int slot, bool loaded, const std::vector<uint8_t>* bytes)
    {
        lastGamePath = gamePath;    // (update 351: the save editor's edits open it again)
        std::vector<uint8_t> data;
        if (!bytes) { playUndo.clear(); playRedo.clear(); }     // (round 482) a game opened afresh: nothing to step back to
        if (bytes) data = *bytes;
        else if (auto path = files.Resolve(gamePath))
        {
            std::ifstream in(*path, std::ios::binary);
            data.assign(std::istreambuf_iterator<char>(in), {});
        }
        SaveInfo info;
        // MODERN: the kind of campaign from the save itself: a civil war's starts with the engine's tag (core/Campaign.h)
        campaign = Campaign::Regular;
        customCampaign = false;
        if (data.size() >= EngineSaveHeader && std::memcmp(data.data(), EngineSaveTag, 4) == 0)
        {
            const uint32_t word = uint32_t(data[8]) | uint32_t(data[9]) << 8 | uint32_t(data[10]) << 16 | uint32_t(data[11]) << 24;
            campaign = Campaign(word & CampaignFlags::KindMask);
            customCampaign = IsCustom(word);     // (MODERN, update 246: saved to SaveGame\Custom.nnn)
        }
        // (update 264) a Custom.nnn without the tag is a custom campaign all the same, a regular one of this faction
        else if (gamePath.rfind("SaveGame\\Custom.", 0) == 0) customCampaign = true;
        // (round 369, docs/MULTIVERSE.md) a Multiverse game's earth made again from the settings line beside its save,
        // before the war map reads its pictures; any other game is on the original's earth
        {
            const bool tagged = data.size() >= EngineSaveHeader && std::memcmp(data.data(), EngineSaveTag, 4) == 0;
            const uint32_t word = tagged ? uint32_t(data[8]) | uint32_t(data[9]) << 8 | uint32_t(data[10]) << 16 | uint32_t(data[11]) << 24 : 0;
            playingEarth.reset();
            if (IsMultiverse(word))
            {
                std::optional<skirmish::Settings> line;
                if (auto side = files.Resolve(gamePath + ".multiverse")) line = skirmish::Parse(ReadFileText(*side));
                if (line && line->Multiverse()) playingEarth = line;
                else SDL_Log("Multiverse save %s without its settings line (.multiverse): played on the original's earth", gamePath.c_str());
            }
            ActivateEarth(playingEarth);
            // (round 588) the game's own pods, "count:hours" beside its save (a random campaign's pods= and podhours=)
            gamePods = { -1, -1 };
            if (auto side = files.Resolve(gamePath + ".pods"))
            {
                const std::string text = ReadFileText(*side);
                const size_t colon = text.find(':');
                gamePods = { std::atoi(text.c_str()), colon == std::string::npos ? -1 : std::atoi(text.c_str() + colon + 1) };
                SDL_Log("The game's own pods: %d in all, every %d hours (-1: the setting's)", gamePods.first, gamePods.second);
            }
            // (round 511, V034-PLAN.md 2.17) a game on the original's earth with its homes moved: "H:M" beside its save
            if (!playingEarth)
                if (auto side = files.Resolve(gamePath + ".homes"))
                {
                    const std::string text = ReadFileText(*side);
                    const size_t colon = text.find(':');
                    if (colon != std::string::npos) MoveOriginalHomes(std::atoi(text.c_str()), std::atoi(text.c_str() + colon + 1));
                }
        }
        // (update 264) the custom campaign it's of, for its own files: Custom.nnn.campaign beside it names its file
        activeCustom.reset();
        if (customCampaign)
            if (auto link = files.Resolve(gamePath + ".campaign"))
            {
                std::string wanted = ReadFileText(*link);
                while (!wanted.empty() && (wanted.back() == '\n' || wanted.back() == '\r' || wanted.back() == ' ')) wanted.pop_back();
                auto lower = [](std::string s) { for (char& c : s) c = char(std::tolower(static_cast<unsigned char>(c))); return s; };
                // (update 284: either faction's: a network match's other player has the other faction's campaign)
                for (const CustomCampaign& c : FindCustomCampaigns(true))
                    if (lower(c.file) == lower(wanted)) { activeCustom = c; break; }
                SDL_Log(activeCustom ? "Custom campaign's files: %s" : "Custom campaign %s isn't in Campaigns: played without its own files", wanted.c_str());
            }
        LoadGameColours(gamePath);      // (update 336: the campaign file's colours, then the save's own)
        try { info = SaveInfo::Read(data); }
        catch (const std::exception& e)
        {
            SDL_Log("Can't start the war map from %s: %s", gamePath.c_str(), e.what());
            // (update 248: a menu of its own; as NotRebuilt(0x8A) it had the war map's id, which ActiveWarMap took
            // for the war map, and the next update crashed)
            campaign = Campaign::Regular;
            customCampaign = false;
            playingSlot = 0;
            auto m = NewMenu(CmdBadSave);
            m->AddHeadingText(res.String(enginetext::SaveUnreadable));
            m->AddBottomButton(CmdMainMenu, 0x530);
            Show(std::move(m));
            return;
        }
        if (!name.empty()) info.name = name;
        SDL_Log("War map from %s: \"%s\", %d/%d/%d, view %d,%d sector %u", gamePath.c_str(), info.name.c_str(), info.Day(), info.Month(),
            info.Year(), int(info.warMap[0]), int(info.warMap[1]), info.warMap[2]);
        // WWarMapWorld (0x417CD0) fades every sound out over 30 ticks, stops the CD and has the music start 5
        // seconds later (0x4181BF)
        // (round 600) a war map only borrowed (the Colours page's models drawn from it) leaves the sound and music as
        // they are: the owner, "pressing 'see them' on models colours causes the music to stop playing"
        if (borrowingWarMap) warMap.reset();
        else
        {
            sound.FadeOutAll(30);
            ambient = 0;
            warMap.reset();
            StopWarMapSounds();
            music.Stop();
            ResetCdPosition();      // (the war map set up, 0x4182DE / 0x4182E3)
            musicTimer = 5 * 30;
        }
        std::map<int, ObjOjd::UnitData> units;
        std::map<int, ObjOjd::ArrowType> arrows;
        std::map<int, std::array<int, 6>> deposits;
        if (auto obj = files.Resolve("OBJ.ojd"))
        {
            std::vector<uint8_t> objData = ReadFileBytes(*obj);
            try { units = ObjOjd::LoadUnits(objData); }
            catch (const std::exception& e) { SDL_Log("OBJ.ojd units: %s", e.what()); }
            station::ApplyType(units);     // (round 606) the Railway Platform a building that can be drawn
            // (round 486) the mods' units.txt, kept as the panel's 100%, then the battle map editor's changes
            ApplyUnitEdits(units, false);
            unitBase = units;
            if (gamePath == unitEditsPath) ApplyUnitEdits(units, true);
            else unitEdits.clear();         // (another game: the editor's changes were that one's)
            try { arrows = ObjOjd::LoadArrowTypes(objData); }
            catch (const std::exception& e) { SDL_Log("OBJ.ojd arrow types: %s", e.what()); }
            try { researchPages = ObjOjd::LoadResearchPages(objData); }
            catch (const std::exception& e) { SDL_Log("OBJ.ojd research pages: %s", e.what()); }
            try { deposits = ObjOjd::LoadSectorDeposits(objData); }
            catch (const std::exception& e) { SDL_Log("OBJ.ojd sector deposits: %s", e.what()); }
            try { sectorMaps = ObjOjd::LoadSectorMaps(objData); }
            catch (const std::exception& e) { SDL_Log("OBJ.ojd sector maps: %s", e.what()); }
            try
            {
                auto tables = ObjOjd::LoadBattleTables(objData);
                dayTimes = tables.dayTimes;
                wofTypes = tables.six;
                lightTypes = tables.thirteen;
                moveCosts = tables.ten;
                moveSlopes = tables.eleven;
                weaponData = tables.twelve;
            }
            catch (const std::exception& e) { SDL_Log("OBJ.ojd day times: %s", e.what()); }
        }
        // each object type's class (AI.ojd, 0x441580 -> 0x518B14)
        std::map<int, int> classes, weights;
        std::map<int, std::vector<WarMap::AiSite>> sites, factionSites[2];
        if (auto ai = files.Resolve("AI.ojd"))
        {
            // (a network match: the host's faction on both machines, as the simulation's)
            const bool simHuman = netMatch ? netMatch->setup.hostHuman != 0 : res.Human();
            try
            {
                AiRead read = ReadAi(ReadFileBytes(*ai), AiMultiplier(simHuman), OtherHuman(campaign, simHuman) ? 0 : 1);
                classes = std::move(read.classes);
                weights = std::move(read.weights);
                sites = std::move(read.sites);
                factionSites[0] = std::move(read.factionSites[0]);
                factionSites[1] = std::move(read.factionSites[1]);
            }
            catch (const std::exception& e) { SDL_Log("AI.ojd: %s", e.what()); }
        }
        ByLand(sites, factionSites, OtherHuman(campaign, netMatch ? netMatch->setup.hostHuman != 0 : res.Human()) ? 0 : 1);
        // the save read exactly, so it can be written again; failing that, read as before (and not saved)
        std::optional<SaveFile> exact;
        try { exact = SaveFile::Parse(data); }
        catch (const std::exception& e) { SDL_Log("%s can't be read exactly (%s), so the campaign won't be saved", gamePath.c_str(), e.what()); }
        // (update 264) an untagged custom save is saved with the tag from now on (a custom campaign of this faction)
        if (exact && customCampaign && !IsCustom(exact->campaignFlags))
            exact->campaignFlags |= CampaignFlags::Custom | (res.Human() ? 0u : CampaignFlags::Martian);
        std::vector<SaveInfo::WarMapObject> objects = exact ? WarMap::ObjectsOf(*exact) : SaveInfo::WarMapObjects(data);
        std::vector<int> owners = SaveInfo::SectorOwners(data);
        playingSlot = slot;
        ResetCheats();
        auto map = std::make_unique<WarMap>(res, settings.colours, info, std::move(objects), std::move(units), std::move(classes),
            std::move(owners), ini.GetInt("Screen", "Scroll Speed", 40), ini.GetFloat("Tweak", "Clunting Speed", 7.0f));
        map->SetArrowTypes(std::move(arrows));
        map->SetEventOptions([this](const char* name, bool on) { return ini.GetBool("Event", name, on); });
        map->SetStickyPopup(ini.GetBool("Modern", "Sticky popup menus", false));   // a modern option (docs/MODERN.md)
        map->SetUpgradedInBattle(ini.GetBool("Modern", "Upgraded buildings in battle", true));   // MODERN FIX (docs/MODERN.md)
        map->SetDeveloperFlags(Mat(), ini.GetBool("Debug", "Charlie", false), ini.GetBool("Debug", "Edit functionality", false));
        {
            ObjOjd::ArmourModifiers armour;     // the same [Tweak] values the battle map takes (0x4373D0)
            armour.visRadMul = ini.GetFloat("Tweak", "VisRadMul", 1.5f);
            armour.scenery = ini.GetFloat("Tweak", "Scenery Armour Modifier", 1.2f);
            armour.humanFriend = ini.GetFloat("Tweak", "HumanFriend Armour Modifier", 1.8f);
            armour.humanEnemy = ini.GetFloat("Tweak", "HumanEnemy Armour Modifier", 1.8f) * DifficultyFactor();
            armour.martianFriend = ini.GetFloat("Tweak", "MartianFriend Armour Modifier", 1.8f);
            armour.martianEnemy = ini.GetFloat("Tweak", "MartianEnemy Armour Modifier", 1.8f) * DifficultyFactor();
            if (netMatch) MatchSides(armour, netMatch->setup.options.sides, false);      // (round 609)
            map->SetArmour(armour);
        }
        map->SetStatusStrip(ini.GetBool("Modern", "War map status strip", false)); // the same
        map->SetUnlimitedBuilding(ini.GetBool("Modern", "Unlimited building", false)); // the same (update 246)
        map->SetHomeEndsGame(ini.GetBool("Modern", "Losing the capital ends the game", true));     // (round 654)
        map->SetBuiltGroup(networkGame ? 0 : ini.GetInt("Modern", "Units to a built group", 0));   // (round 406)
        map->SetBridgesStayBroken(ini.GetBool("Modern", "Bridges stay broken", false)); // the same (update 249)
        // (round 581, V034-PLAN.md 5.13) the map's own scenery kept fallen, and rebuilt; not in a network match (the
        // other machine has no file of them)
        map->SetSceneryStaysDestroyed(!netMatch && ini.GetBool("Modern", "Scenery stays destroyed", false));
        map->SetSceneryRebuilds(ini.GetBool("Modern", "Rebuild the sector's buildings", false));
        StationOptions(*map);     // (round 608)
        map->SetBuildScenery(!netMatch && ini.GetBool("Modern", "Build the map's own buildings", false), SceneryOff());  // (round 583)
        map->SetWarMapBuilding(ini.GetBool("Modern", "Building from the war map", false)); // (update 294)
        map->SetBattleOrder(netMatch || ini.GetBool("Modern", "Battle order", true)); map->SetHealthRow(std::clamp(ini.GetInt("Modern", "Health boxes a row", 5), 0, 10)); map->SetEditorBuildLists(ini.GetBool("Editor", "Build lists in the editor", false)); map->SetOtherSideIcons(std::clamp(ini.GetInt("Editor", "Other side's icons", 0), 0, 2)); map->SetBuildListTips(std::clamp(ini.GetInt("Modern", "Build List tips", 1), 0, 2)); res.SetMadeIcons(ini.GetBool("Modern", "Made icons", false)); map->SetSceneryInLists(ini.GetBool("Editor", "Scenery in the Build Lists", false)); map->SetBothSidesLists(std::clamp(ini.GetInt("Modern", "Both sides' Build Lists", 0), 0, 2));  // (round 462)
        map->SetSoundLength([this](int id) { return sound.LengthTicks(id); });
        map->SetDeposits(std::move(deposits), ini.GetFloat("Tweak", "Resource Drop Off Rate", 3.0f));
        {
            int pods = 8, hours = 24;                       // (round 437) the campaign's, a mod's or the player's
            PodRules(pods, hours);
            map->SetPodInterval(hours);
            map->SetPodCount(pods);
            WarMap::PodChoice choice;   // (round 475)
            PodChoiceRules(choice.sector, choice.load, choice.units);
            if (choice.sector || choice.load || !choice.units.empty())
                SDL_Log("War map: pods land in sector %d (0 drawn), load %d (0 drawn), %zu chosen units", choice.sector, choice.load, choice.units.size());
            map->SetPodChoice(std::move(choice));
            // (round 476) a pod asked for in play; not in a network game (the match's rules don't carry it yet)
            map->SetPodRequests(networkGame || netMatch ? 0 : std::clamp(ini.GetInt("Modern", "Pod requests", 0), 0, 2),
                                std::clamp(ini.GetInt("Tweak", "Pod request hours", 72), 1, 720),
                                std::clamp(ini.GetInt("Tweak", "Pod research hours", 240), 1, 2000));
            if (pods != 8 || hours != 24) SDL_Log("War map: %d pods, one every %d hours", pods, hours);
        }
        map->SetZoomerSpeed(ini.GetFloat("Tweak", "Warmap Zoomer Speed", 1.5f));
        map->SetClunting(ini.GetInt("Tweak", "WM clunting res", 36), ini.GetInt("Tweak", "WM clunting adj", 4));
        map->SetRouteFormation(ini.GetInt("Tweak", "Route clunting width", 4), ini.GetInt("Tweak", "Route clunting spacing", 4));
        map->SetEconomy(ini.GetFloat("Tweak", "Distance Crippler VX", 0.5f), ini.GetFloat("Tweak", "Distance Crippler VY", 0.5f),
                        ini.GetFloat("Tweak", "Resource Buffer", 30.0f));
        map->SetQuickCancelTimeout(ini.GetInt("Tweak", "Quick Cancel Timeout", 5));
        map->SetGameFrequency(ini.GetInt("Main", "Game Frequency", 30));    // (round 631: the clock, 0x41F640)
        // (round 533, 3.2c) the Martians' map of a made earth painted in relief with weather: the cloud drifts if asked
        if (!res.Human() && !activeEarthLine.empty() && LayeredLook() == 2 && ini.GetBool("Modern", "Martian map weather moving", false))
        {
            const double w = std::clamp(ini.GetInt("Modern", "Martian map weather", 0), 0, 200) / 100.0;
            const std::optional<skirmish::Settings> parsed = skirmish::Parse(activeEarthLine);
            map->SetMovingWeather(w, parsed ? uint32_t(parsed->seed ^ (parsed->seed >> 32)) ^ 0x5BD1E995u : 0x5BD1E995u);
        }
        map->SetResourceStack(ini.GetInt("Tweak", "Res Stack XO", 4), ini.GetInt("Tweak", "Res Stack YO", 16));
        map->SetTextLevels(ini.GetInt("Colours", "Info Page Text", 15), ini.GetInt("Colours", "Messagebox Detail", 21),
                           ini.GetInt("Colours", "Messagebox Command", 22));
        map->SetSectorLimits(ini.GetInt("Tweak", "Max units in sector", 15), ini.GetInt("Tweak", "Max boats in sector", 5));
        map->SetCarrying(Carriers());         // (round 564, V034-PLAN.md 5.10)
        map->SetCarryResearchHours(std::clamp(ini.GetInt("Tweak", "Carrying research hours", 48), 1, 2000));     // (round 576)
        ObjOjd::ManufactureModifiers manufacture;
        manufacture.humanFriend = ini.GetFloat("Tweak", "HumanFriend Manufacture Modifier", 1.0f);
        manufacture.humanEnemy = ini.GetFloat("Tweak", "HumanEnemy Manufacture Modifier", 0.85f) * DifficultyFactor();
        manufacture.martianFriend = ini.GetFloat("Tweak", "MartianFriend Manufacture Modifier", 1.0f);
        manufacture.martianEnemy = ini.GetFloat("Tweak", "MartianEnemy Manufacture Modifier", 0.85f) * DifficultyFactor();
        if (netMatch) MatchSides(manufacture, netMatch->setup.options.sides, true);      // (round 609)
        map->SetManufacture(manufacture);
        map->SetBuildListPlace(ini.GetInt("BuildList", "Left", 0), ini.GetInt("BuildList", "Top", 70));
        WarMap::AiTweaks aiTweaks;
        for (const auto& [name, field] : WarMap::AiTweakFields()) aiTweaks.*field = ini.GetFloat("Tweak", name, aiTweaks.*field);
        // (round 488, docs/MODERN.md "AI tables") the mods' ai.txt, then (this game's, in its editor) the battle map
        // editor's AI tables
        {
            AiEdits values;
            for (const auto& [name, field] : WarMap::AiTweakFields()) values.tweaks[name] = aiTweaks.*field;
            values.weights = weights;
            ApplyAiEdits(values, false);
            aiBase = values;
            if (gamePath != textEditsPath) { textEdits.clear(); ApplyTextEdits(); }    // (round 489) the editor's texts were that game's
        if (gamePath == aiEditsPath) ApplyAiEdits(values, true);
            else aiEdits = {};
            for (const auto& [name, field] : WarMap::AiTweakFields()) aiTweaks.*field = float(values.tweaks[name]);
            weights = values.weights;
        }
        map->SetAi(aiTweaks, std::move(weights), std::move(sites));
        map->SetFactionSites(std::move(factionSites[0]), std::move(factionSites[1]));
        // (update 295) a sector's landscape for a borrowed site's ground, the last one kept (as the battle map loads it)
        map->SetSectorLand([this](int sector) -> const Landscape* {
            if (siteLand && siteLandSector == sector) return &*siteLand;
            siteLand.reset();
            siteLandSector = sector;
            auto name = sectorMaps.find(warmap::LandOf(sector));     // (round 369: a Multiverse sector's borrowed land)
            if (name == sectorMaps.end()) return nullptr;
            std::string base = name->second;
            if (auto dot = base.rfind('.'); dot != std::string::npos) base.resize(dot);
            auto cls = res.LoadFile("maps\\" + base + ".cls");
            auto atm = res.LoadFile("maps\\" + base + ".atm");
            if (!cls || !atm) return nullptr;
            try { siteLand = Landscape::Create(Terrain::Load(*cls, *atm), Landscape::Tweaks{ ini.GetInt("Tweak", "Max Slope For Building On", 6),
                                                                                           ini.GetInt("Tweak", "No-build border width (vertices)", 16) }); }
            catch (const std::exception& e) { SDL_Log("Preset sites: %s's landscape: %s", base.c_str(), e.what()); return nullptr; }
            return &*siteLand;
        });
        if (exact) map->UseSave(std::move(*exact));
        // (MODERN, update 249: "Bridges stay broken") the broken bridges kept beside the save, the save unchanged
        // (a network match: the host's, which came with the match or with the war map sent again)
        if (netMatch) map->ReadBrokenBridges(netMatch->bridges);
        else if (auto kept = files.Resolve(gamePath + ".bridges"))
        {
            std::ifstream in(*kept, std::ios::binary);
            map->ReadBrokenBridges(std::string((std::istreambuf_iterator<char>(in)), {}));
        }
        // (round 581, "Scenery stays destroyed") and the fallen scenery (never a network match's)
        if (netMatch) map->ReadFallenScenery("");
        else if (auto kept = files.Resolve(gamePath + ".scenery"))
        {
            std::ifstream in(*kept, std::ios::binary);
            map->ReadFallenScenery(std::string((std::istreambuf_iterator<char>(in)), {}));
        }
        else map->ReadFallenScenery("");
        // (round 608) and the railway stations counted after battles (never a network match's)
        if (auto kept = netMatch ? std::nullopt : files.Resolve(gamePath + ".stations"))
        {
            std::ifstream in(*kept, std::ios::binary);
            map->ReadStations(std::string((std::istreambuf_iterator<char>(in)), {}));
        }
        else map->ReadStations("");
        // (round 584) the deposits the editor changed (never a network match's: both machines have the land's)
        if (!netMatch)
            if (auto kept = files.Resolve(gamePath + ".deposits"))
            {
                std::ifstream in(*kept, std::ios::binary);
                map->ReadDeposits(std::string((std::istreambuf_iterator<char>(in)), {}));
            }
        ObjOjd::ResearchModifiers modifiers;
        modifiers.humanFriend = ini.GetFloat("Tweak", "HumanFriend Research Modifier", 0.75f);
        modifiers.humanEnemy = ini.GetFloat("Tweak", "HumanEnemy Research Modifier", 0.75f) * DifficultyFactor();
        modifiers.martianFriend = ini.GetFloat("Tweak", "MartianFriend Research Modifier", 0.75f);
        modifiers.martianEnemy = ini.GetFloat("Tweak", "MartianEnemy Research Modifier", 0.75f) * DifficultyFactor();
        if (netMatch) MatchSides(modifiers, netMatch->setup.options.sides, true);        // (round 609)
        // (update 282) a network match: the joining player's view is the other side's; the orders go by the lockstep
        if (netMatch)
        {
            map->SetMatchView(!netMatch->host, netMatch->setup.hostHuman != 0);
            map->SetMatchVotes(netMatch->setup.options.speed == game::SpeedControl::Original);
            map->SetLockstep(true);
            if (netMatch->setup.options.speed == game::SpeedControl::Constant)
                SDL_Log("Match: the clock constant at speed %d (the host's)", netMatch->setup.options.constantSpeed);
        }
        map->StartResearch(modifiers);
        // (round 482, V034-PLAN.md 1.7d) [Modern] "Undo in play": the game before each order kept (the last 50), never
        // in a network match
        if (!netMatch && !networkGame && ini.GetBool("Modern", "Undo in play", false))
            map->undoPoint = [this](std::vector<uint8_t> d, std::vector<std::array<int, 2>> sent) {
                playUndo.push_back({ std::move(d), std::move(sent) });
                if (playUndo.size() > 50) playUndo.erase(playUndo.begin());
                playRedo.clear();
            };
        if (loaded) map->Message(res.String(0x465)); // 0x80B3: "Game Loaded"
        Show(std::move(map));
    }

    void FrontEnd::PlayMovie(const std::string& name, Command next)
    {
        std::string error;
        auto movie = Movie::Open(files, name, res.Human(), error);
        if (!movie)
        {
            SDL_Log("%s: %s", name.c_str(), error.c_str());
            Execute(next);
            return;
        }
        // every sound stops for the movie (0x44DEFE -> 0x465B20)
        sound.FadeOutAll(0);
        ambient = 0;
        // SMACKW32 is driven without SmackVolumePan: the movies' sound ignores [Sound\Volume] Master
        Show(std::make_unique<MovieScreen>(res, std::move(movie), next, 1.0f));
    }

    void FrontEnd::PlayMovieFile(const std::filesystem::path& file, Command next)
    {
        std::string error;
        auto movie = Movie::OpenFile(file, error);
        if (!movie)
        {
            SDL_Log("%s: %s", file.string().c_str(), error.c_str());
            Execute(next);
            return;
        }
        sound.FadeOutAll(0);
        ambient = 0;
        Show(std::make_unique<MovieScreen>(res, std::move(movie), next, 1.0f));
    }

    // 0x419AA2: back to the war map. Every sound fades out over 30 ticks, the ambient sound goes, and the music comes
    // back with 0x8147 30 ticks later (0x41B070); then the view's set-up announces the result (0x808D) and the
    // events waiting go on (0x41E730)
    void FrontEnd::ResumeWarMap()
    {
        // 0x419AA2: back to the war map. Every sound fades out over 30 ticks, the ambient sound goes, and the
        // music comes back with 0x8147 30 ticks later (0x41B070); then the view's set-up announces the result
        // (0x808D) and the events waiting go on (0x41E730)
        if (warMap)
        {
            sound.FadeOutAll(30);
            warAmbient = clockSound = 0;
            clockSpeed = -1;
            inBattle = false;
            musicTimer = 30;
            WarMap* map = static_cast<WarMap*>(warMap.get());
            Show(std::move(warMap));
            map->ReturnFromBattle();
            // the campaign saved in its slot with the battle settled, as the game does on the way back (the
            // owner, update 265: so a crash or a quit loses no battle; *provisional*: where the game writes it
            // isn't traced, 0x4042D0's only caller being 0x80B4)
            SaveCampaign();
        }
    }

    // (round 409, TASKLIST Q9, the owner: "it should be clear when you are loading or playing the original warmaps
    // versus the extended warmaps") the game's earth on a line under the war and battle map menus' headings: a made
    // one's "Custom:" in red, the original's "Original:", each with its sectors, players and computer sides; only
    // with WoW Engine's options on, so the original game's menus are as they were
    void FrontEnd::AddEarthLine(Menu& m)
    {
        if (!ModernOn()) return;
        const bool made = playingEarth.has_value();
        const int sectors = made && playingEarth->sectors > 0 ? playingEarth->sectors : 30;
        const bool match = netMatch && netMatch->playing;
        std::string counts = enginetext::FillText(res.String(enginetext::EarthCounts), std::to_string(sectors));
        counts = enginetext::FillText(counts, match ? "2" : "1");
        // (the editor's hotseat: both sides the player's, no computer)
        const WarMap* wm = ActiveWarMap();
        counts = enginetext::FillText(counts, match || (wm && wm->Hotseat()) ? "0" : "1");
        m.AddTextBlock(m.WrapBlock(enginetext::FillText(res.String(made ? enginetext::EeCustom : enginetext::EarthOriginal), counts)));
        if (made) m.WarnLast();
    }

    std::unique_ptr<Screen> FrontEnd::WarMapMenu()
    {
        // 0x49B980, "Warmap menu": drawn over the map, with the war map's palette group
        if (screen && screen->Id() == WarMap::Id) warMap.reset(static_cast<WarMap*>(screen.release()));
        auto m = std::make_unique<Menu>(CmdWarMapMenu, res, settings.colours, 0, warmap::PaletteGroup);
        m->AddHeading(0x3FC);                          // "Campaign Options"
        AddEarthLine(*m);                              // (round 409) Original or Custom, with its counts
        m->AddButton(Commands::Back, 0x405);           // "Resume Campaign (Escape)"
        m->FocusLast();
        m->AddButton(CmdMainMenu, 0x40A);              // "Return to Main Menu"
        m->AddButton(CmdCriticalEvents, 0x412);
        m->AddButton(CmdSoundControl, 0x411);
        if (ModernOn())     // (round 387: hidden with WoW Engine's options off)
        {
        m->AddButtonText(CmdModernOptions, res.String(enginetext::ModernOptions));   // the engine's own (docs/MODERN.md)
        m->AddButtonText(CmdModernGameplay, res.String(enginetext::ModernGameplay)); // the same (update 246)
        m->AddButtonText(CmdColourPicker, res.String(enginetext::CoColours));         // (update 332, the colour picker)
        // (round 614, the owner: "Keys are also not available as an option while in the battlemap or warmap")
        m->AddButtonText(0x9037, res.String(enginetext::KyMenu), 0);                   // the war map's page first
        }
        AddEditorRows(*m);      // (update 310: the editor, in a single-player game; docs/SKIRMISH.md)
        // (MODERN, update 282) a network match's pause, by its option
        if (netMatch && netMatch->playing && netMatch->setup.options.pause != game::PauseControl::Off && netMatch->match)
            m->AddButtonText(0x901A, res.String(netMatch->match->Paused() ? enginetext::MpResumeMatch : enginetext::MpPauseMatch));
        m->AddBottomButton(CmdQuitMenu, 0x404);        // "Save & Exit Game"
        m->SetPrevious(WarMap::Id);
        return m;
    }

    std::unique_ptr<Screen> FrontEnd::BattleMapMenu()
    {
        // 0x49BD50, "Battlemap menu" (0x80B8 from the battle map's Escape, 0x484FB0): drawn over the battle map with
        // its palette group, sound effects at a quarter and the world paused (+0x44) while it's open. Resume (0x8123)
        // goes back; that's all but Sound Control: no save, no quit.
        // MODERN (update 262, the owner): the war map menu's other option menus too, Critical Event Options and the
        // engine's Modern Options and Modern Gameplay, each over the battle map and back here
        if (screen && screen->Id() == BattleMap::Id) battleMap = std::move(screen);
        auto m = std::make_unique<Menu>(BattleMap::MenuCommand, res, settings.colours, 0, 0x2F0);
        m->AddHeading(0x3FD);                          // "Battle Options"
        AddEarthLine(*m);                              // (round 409)
        m->AddButton(Commands::Back, 0x405);
        m->FocusLast();
        // (in the war map menu's order, update 263, the owner; Sound Control a button like the rest, not the
        // bottom one the game had; the last, Modern Gameplay, on the bottom button's rounded plate instead, so the
        // menu ends as the game's did, update 265, the owner; since 270 the bottom one is Auto Resolve Battle)
        m->AddButton(CmdCriticalEvents, 0x412);
        m->AddButton(CmdSoundControl, 0x411);
        if (ModernOn())     // (round 387: hidden with WoW Engine's options off)
        {
        m->AddButtonText(CmdModernOptions, res.String(enginetext::ModernOptions));
        m->AddButtonText(CmdModernGameplay, res.String(enginetext::ModernGameplay));
        // (round 363, the owner: the colours picked where they're seen) Colours, straight from the battle
        m->AddButtonText(CmdColourPicker, res.String(enginetext::CoColours));
        m->AddButtonText(0x9037, res.String(enginetext::KyMenu), KeysFirstPage(KeysBattle));   // (round 614) Keys, the battle map's page first
        }
        // MODERN (update 270, the owner): Auto Resolve Battle, the rest of the fight settled on the war map (the
        // battle map's losses kept, then the side with more men left takes the sector, WarMap::FightBattle)
        if (netMatch && netMatch->playing && netMatch->setup.options.pause != game::PauseControl::Off && netMatch->match)
            m->AddButtonText(0x901A, res.String(netMatch->match->Paused() ? enginetext::MpResumeMatch : enginetext::MpPauseMatch));
        // (update 299, the playtest) on a paused match's look at a sector there's no battle to resolve: the bottom
        // button takes the player back to the war map, as the popup's Return to Warmap does
        // (round 361, the owner: "if we aren't in combat, auto resolve battle should say leave area ... as auto resolve
        // battle is only for the actual battles"; the popup's Return to Warmap leaves too) a sector looked at with no
        // battle on: Leave area, back to the war map
        const BattleMap* bm = dynamic_cast<const BattleMap*>(battleMap.get());
        if (netMatch && netMatch->visiting) m->AddBottomButtonText(BattleMap::ReturnCommand, res.String(0x47A));
        else if (bm && !bm->BattleOn()) m->AddBottomButtonText(BattleMap::ReturnCommand, res.String(enginetext::BmLeaveArea));
        else m->AddBottomButtonText(CmdAutoResolve, res.String(enginetext::AutoResolve));
        m->SetPrevious(BattleMap::Id);
        return m;
    }

    std::unique_ptr<Screen> FrontEnd::NotRebuilt(int command, int previous)
    {
        auto m = NewMenu(command);
        char text[96];
        std::snprintf(text, sizeof(text), "Not rebuilt yet\n(command 0x%X)", command);
        m->AddHeadingText(text);
        m->AddBottomButton(previous, 0x40F);
        return m;
    }

    void FrontEnd::Execute(const Command& command)
    {
        // the sounds the screen queued with this command (a popup item's click) play now: the command may put the
        // screen aside before its update would have passed them on
        if (screen) for (int id : screen->TakeSounds()) sound.Play(id);
        if (screen && screen->Handle(command)) return;
        // MODERN (update 282): the multiplayer menus' commands (frontend/Multiplayer.cpp)
        if (MatchCommand(command)) return;
        if (SkirmishCommand(command)) return;
        if (EditorCommand(command)) return;
        if (TextColourCommand(command)) return;   // (round 528)
        if (ColourCommand(command)) return;     // (update 332, the colour picker)
        if (ModsCommand(command)) return;       // (round 366, the Mods menu)
        if (PresetsCommand(command)) return;    // (round 369, the Presets menu)
        if (StateSpaceCommand(command)) return; // (round 402, the state space viewer)
        if (MenuFileCommand(command)) return;   // (round 559, WoWEngine.ini's rows)
        if (DemoMenuCommand(command)) return;   // (round 560, the demo battles' menu)
        // (round 387) WoW Engine's options on (param 1) or off (0): off applies the original game's values and hides
        // every new menu entry, leaving one button in Game Options to turn them on again
        if (command.id == CmdModernMaster)
        {
            const bool on = command.param != 0;
            // off: the original game's values; on (round 390): WoW Engine's defaults, then the main menu made again so
            // every new entry shows
            for (const settingstable::Setting& st : settingstable::Settings)
                if (const char* v = settingstable::PresetValue(on ? 1 : 0, st)) ini.SetString(st.section, st.name, v);
            ini.SetBool("Modern", "Modern options", on);
            ApplyModernOptions();
            ApplyColours();
            SDL_Log("WoW Engine's options %s", on ? "on" : "off: the original game only");
            if (on && !InGame()) { topMenu = CmdMainMenu; Show(MainMenu()); }
            else ShowMenu(GameOptions(CmdMainMenu), CmdMainMenu);
            return;
        }
        if (EarthCommand(command)) return;      // (round 371, the earth editor)
        if (KeysCommand(command)) return;       // (update 350, the Keys screen)
        int current = screen ? screen->Id() : CmdMainMenu;
        SDL_Log("Command 0x%X (%d) from screen 0x%X", command.id, command.param, current);
        switch (command.id)
        {
        case CmdMainMenu:
            skirmishForMatch = false;       // (round 555)
            skirmishCampaign.reset();       // (update 309: a random campaign not started after all)
            skirmishActive.reset();
            skirmishReplay.reset();
            // (a network match left: the other player told, the match saved, update 282)
            if (netMatch) EndMatch({}, true);
            // leaving the war map saves the campaign in its slot first (0x41CD50: 0x90 -> 0x80B4)
            SaveCampaign();
            editingNetwork = false;         // (update 310: a multiplayer save opened in the editor, written back)
            topMenu = CmdMainMenu; warMap.reset(); playingSlot = 0; Show(MainMenu()); break;
        case CmdOptions: { int back = BackTo(command.id, current); ShowMenu(GameOptions(back), back); } break;
        case CmdQuitMenu: { int back = BackTo(command.id, current); ShowMenu(QuitGame(back), back); } break;
        case CmdQuitGame: if (netMatch) EndMatch({}, true); SaveCampaign(); quit = true; break; // 0x70 -> 0x80B4 as well
        case CmdSoundControl: { int back = BackTo(command.id, current); ShowMenu(SoundControl(back), back); } break;
        case CmdDisplaySettings: { int back = BackTo(command.id, current); ShowMenu(DisplaySettings(back), back); } break;
        case CmdCriticalEvents: { int back = BackTo(command.id, current); ShowMenu(CriticalEvents(back), back); } break;
        case CmdModernOptions: { int back = BackTo(command.id, current); ShowMenu(ModernOptions(back), back); } break;
        case CmdModernGameplay: { int back = BackTo(command.id, current); ShowMenu(ModernGameplay(back), back); } break;
        case CmdComputerPlayer: { int back = BackTo(command.id, current); ShowMenu(ComputerPlayer(back), back); } break;
        case CmdDifficulty: { int back = BackTo(command.id, current); ShowMenu(DifficultyMenu(back), back); } break;
        case CmdCarrying: { const int back = CmdModernGameplay; ShowMenu(CarryingMenu(back), back); } break;
        case CmdMapBuildings: { const int back = CmdModernGameplay; ShowMenu(MapBuildingsMenu(back), back); } break;    // (round 581)
        case CmdBuildableScenery: ShowMenu(BuildableSceneryMenu(command.param), CmdMapBuildings); break;               // (round 583)
        case CmdPodCount:
        case CmdPodInterval:
        {
            // (round 437) the next of each row's steps, after the last the first; a value set by hand goes to the next above it
            const bool count = command.id == CmdPodCount;
            static const int Counts[] = { 8, 16, 32, 999, 0, 4 }, Hours[] = { 24, 48, 6, 12 };
            const int now = count ? ini.GetInt("Tweak", "Pods", 8) : ini.GetInt("Tweak", "Pod Interval (hours)", 24);
            const int* steps = count ? Counts : Hours;
            const int n = count ? 6 : 4;
            int next = steps[0];
            for (int i = 0; i < n; i++)
                if (steps[i] == now) { next = steps[(i + 1) % n]; break; }
            ini.SetInt("Tweak", count ? "Pods" : "Pod Interval (hours)", next);
            const int back = screen ? screen->Previous() : CmdModernGameplay;
            ShowMenu(PodsMenu(back), back);
        }
        break;
        case CmdPodRequests:
        {
            ini.SetInt("Modern", "Pod requests", (std::clamp(ini.GetInt("Modern", "Pod requests", 0), 0, 2) + 1) % 3);   // (round 477: off, built, researched)
            const int back = screen ? screen->Previous() : CmdModernGameplay;
            ShowMenu(PodsMenu(back), back);
        }
        break;
        case CmdPodSector:
        case CmdPodLoad:
        {
            // (round 475) the next step: the sector drawn, then each of the original's eight pod sectors; the load
            // drawn, then each of the original's three different loads
            const bool sector = command.id == CmdPodSector;
            static const int Sectors[] = { 0, 2, 4, 6, 7, 8, 9, 10, 11 }, Loads[] = { 0, 1, 2, 3 };
            const int now = sector ? ini.GetInt("Tweak", "Pod sector", 0) : ini.GetInt("Tweak", "Pod load", 0);
            const int* steps = sector ? Sectors : Loads;
            const int n = sector ? 9 : 4;
            int next = steps[0];
            for (int i = 0; i < n; i++)
                if (steps[i] == now) { next = steps[(i + 1) % n]; break; }
            ini.SetInt("Tweak", sector ? "Pod sector" : "Pod load", next);
            const int back = screen ? screen->Previous() : CmdModernGameplay;
            ShowMenu(PodsMenu(back), back);
        }
        break;
        case CmdPodResearchHours:
        case CmdCarryResearchHours:
        {
            // (round 577) the research hours' steps, after the last the first; a value set by hand goes to the first
            const bool pod = command.id == CmdPodResearchHours;
            static const int PodSteps[] = { 240, 480, 72, 120 }, CarrySteps[] = { 48, 96, 12, 24 };
            const char* name = pod ? "Pod research hours" : "Carrying research hours";
            const int* steps = pod ? PodSteps : CarrySteps;
            const int now = ini.GetInt("Tweak", name, steps[0]);
            int next = steps[0];
            for (int i = 0; i < 4; i++)
                if (steps[i] == now) { next = steps[(i + 1) % 4]; break; }
            ini.SetInt("Tweak", name, next);
            const int back = screen ? screen->Previous() : CmdModernGameplay;
            ShowMenu(PodsMenu(back), back);
        }
        break;
        case CmdPodsMenu: { const int back = CmdModernGameplay; ShowMenu(PodsMenu(back), back); } break;
        case CmdOriginalOptions: { const int back = CmdModernGameplay; ShowMenu(OriginalOptionsMenu(back), back); } break;
        case CmdOriginalReset:
        {
            const bool network = networkGame || netMatch;
            for (const OriginalRow& r : OriginalRows)
            {
                if (r.rules && network) continue;
                if (Whole(r)) ini.SetInt(r.section, r.name, int(r.fallback));
                else ini.SetFloat(r.section, r.name, float(r.fallback));
            }
            ApplyOriginalOptions();
            const int back = CmdModernGameplay;
            ShowMenu(OriginalOptionsMenu(back), back);
        }
        break;
        case CmdModernDefaults:
        {
            for (const ModernOption& o : GameplayRows) ini.SetBool("Modern", o.name, o.on);
            // (round 581) The map's buildings' rows, the bridges' two among them
            for (const char* key : { "Bridge control", "Bridges stay broken", "Scenery stays destroyed", "Rebuild the sector's buildings",
                                     "Build the map's own buildings" })
                ini.SetBool("Modern", key, false);
            ini.SetBool("Modern", "Railway stations", true);   // (round 606)
            ini.SetBool("Modern", "Matter Transfer Station", true);   // (round 610)
            ini.SetBool("Modern", "Station production", false);         // (round 608)
            ini.SetBool("Modern", "Reinforcements by rail", false);
            ini.SetInt("Modern", "Computer player depth", 0);
            ini.SetInt("Modern", "Difficulty", 0);
            ini.SetInt("Tweak", "Pods", 8);                     // (round 437) the pods' rows too
            ini.SetInt("Tweak", "Pod Interval (hours)", 24);
            ini.SetInt("Tweak", "Pod sector", 0);               // (round 475)
            ini.SetInt("Tweak", "Pod load", 0);
            ini.SetInt("Modern", "Pod requests", 0);            // (round 476)
            ini.SetInt("Tweak", "Pod research hours", 240);     // (round 577)
            ini.SetInt("Tweak", "Carrying research hours", 48);
            ApplyModernOptions();
            const int back = screen ? screen->Previous() : CmdMainMenu;
            ShowMenu(ModernGameplay(back), back);
        }
        break;
        case CmdMultiverseLoad: networkLoad = false; customLoad = false; multiverseLoad = true; slotPage = 0; ShowMenu(LoadGame(CmdSkirmishMenu), CmdSkirmishMenu); break;
        case CmdLoadGame: networkLoad = false; customLoad = false; multiverseLoad = false; slotPage = 0; { int back = BackTo(command.id, current); ShowMenu(LoadGame(back), back); } break;
        case CmdLoadNetworkGame: networkLoad = true; customLoad = false; multiverseLoad = false; slotPage = 0; { int back = BackTo(command.id, current); ShowMenu(LoadGame(back), back); } break;
        case CmdSaveMenu: slotPage = 0; { int back = BackTo(command.id, current); ShowMenu(SaveGame(back), back); } break;
        case CmdSinglePlayer: skirmishCampaign.reset(); topMenu = CmdSinglePlayer; Show(SinglePlayer(CmdMainMenu)); break;
        case CmdNetwork: Show(ServiceProvider(CmdMainMenu, res.Human() ? CmdNetworkHost : CmdJoinNetwork)); break;
        case CmdNetworkHost: topMenu = CmdNetworkHost; Show(NetworkHost(CmdNetwork)); break;
        case CmdNewNetworkGame: Show(WaitingForPlayer(CmdNetworkHost)); break;
        case CmdJoinNetwork: Show(NetworkSessions(CmdNetwork)); break;

        // Start New Campaign (0x404230): pick the save slot it goes in, with the save menu's "Select Campaign to
        // Replace", returning to the menu it was chosen from
        case CmdNewCampaign:
            // (the first page when it is come to afresh; the page it was on when Replace or the name step goes back)
            if (!screen || (screen->Id() != CmdReplaceCampaign && screen->Id() != CmdEditCampaign))
            {
                slotPage = 0;
                // MODERN: which campaign is being started (going back from Replace or the name keeps it)
                campaign = Campaign::Regular;
                customCampaign = false;
            }
            // (MODERN: a civil war's slots go back to its sides, update 261)
            Show(SaveGame(customCampaign ? CmdCustomCampaigns : IsCivilWar(campaign) ? CmdNewCivilWar : topMenu));
            break;
        // MODERN (update 261, the owner): a civil war: Choose Side, then the slot
        case CmdNewCivilWar:
            skirmishCampaign.reset();       // (update 310, the review: not a random campaign's name or sectors)
            campaign = CivilWarHere();
            customCampaign = false;
            ShowMenu(ChooseSideMenu(topMenu), topMenu);
            break;
        case CmdCivilSide:
            civilOtherSide = command.param != 0;
            slotPage = 0;
            Show(SaveGame(CmdNewCivilWar));
            break;
        // MODERN (update 279, docs/NETWORK.md): the multiplayer game's menu
        case CmdMultiplayer:
        {
            auto m = std::make_unique<Menu>(CmdMultiplayer, res, settings.colours, MenuBackdrop, res.Human() ? 0x2F6 : 0x2F7, 2);
            m->AddHeadingText(res.String(enginetext::gametext::NetworkCampaign));
            m->AddButtonText(CmdMultiplayerPart, res.String(enginetext::gametext::StartNetworkGame), 0);
            m->AddButtonText(CmdMultiplayerPart, res.String(enginetext::gametext::JoinNetworkCampaign), 1);
            m->AddButtonText(CmdMultiplayerPart, res.String(enginetext::gametext::LoadNetworkCampaign), 2);
            m->AddBottomButton(CmdMainMenu, 0x530);
            m->FocusLast();
            ShowMenu(std::move(m), CmdMainMenu);
            break;
        }
        // MODERN (update 246, docs/CUSTOM.md): the custom campaigns
        case CmdCustomCampaigns:
            if (!screen || screen->Id() != CmdSaveMenu) customPage = 0;
            customList = FindCustomCampaigns();
            ShowMenu(CustomCampaignsMenu(CmdMainMenu), CmdMainMenu);
            break;
        case CmdCustomPage:
            customPage = std::max(0, customPage + command.param);
            ShowMenu(CustomCampaignsMenu(CmdMainMenu), CmdMainMenu);
            break;
        case CmdCustomStart:
            skirmishCampaign.reset();
            if (command.param < 0 || size_t(command.param) >= customList.size()) break;
            customChosen = customList[size_t(command.param)];
            campaign = customChosen.kind;
            customCampaign = true;
            slotPage = 0;
            SDL_Log("Custom campaign \"%s\" (%s)", customChosen.name.c_str(), customChosen.file.c_str());
            Show(SaveGame(CmdCustomCampaigns));
            break;
        case CmdCustomLoad: customLoad = true; multiverseLoad = false; slotPage = 0; ShowMenu(LoadGame(CmdCustomCampaigns), CmdCustomCampaigns); break;
        // MODERN: the Load or Save menu turned a page (the same menu made again, going back where it went)
        case CmdSlotPage:
            if (screen && (screen->Id() == CmdLoadGame || screen->Id() == CmdSaveMenu))
            {
                const bool load = screen->Id() == CmdLoadGame;
                const int back = screen->Previous();
                slotPage = std::max(0, slotPage + command.param);   // (the menu keeps it to its pages)
                if (load) ShowMenu(LoadGame(back), back);
                else if (back) ShowMenu(SaveGame(back), back);
                else Show(SaveGame(topMenu));
            }
            break;
        case CmdSaveSlot:
            // 0x4043D0: a slot that's in use asks first, an empty one goes straight to naming the campaign
            campaignSlot = command.param;
            if (auto name = SaveSlot::NameAt(files, SlotGamePath(campaignSlot))) { campaignName = *name; Show(ReplaceCampaign(CmdNewCampaign)); }
            else { campaignName.clear(); Execute({ CmdReplaceCampaign, 0 }); }
            // (update 309) a random campaign's name is its seed's, whatever the slot held
            if (skirmishCampaign)
            {
                campaignName = res.String(skirmishCampaign->Multiverse() ? enginetext::MvName : enginetext::SkWarMap) + " " + skirmish::Code(skirmishCampaign->seed);
                if (campaignName.size() > SaveSlot::NameLength) campaignName.resize(SaveSlot::NameLength);
                if (screen && screen->Id() == CmdEditCampaign) Show(EditCampaign(screen->Previous()));
            }
            break;
        case CmdReplaceCampaign: Show(EditCampaign(CmdNewCampaign)); break;
        // (round 565, V034-PLAN.md 5.7) a campaign started for a look in the editor from the Skirmish menu: its slot taken
        // without asking (the one this seed's campaign has, else the first empty), then named as a random campaign is
        case CmdAutoSlot:
        {
            int chosen = 0;
            const std::string wanted = skirmishCampaign ? res.String(skirmishCampaign->Multiverse() ? enginetext::MvName : enginetext::SkWarMap) + " " + skirmish::Code(skirmishCampaign->seed) : std::string();
            for (int slot = SaveSlot::First; slot <= LastSlot() && !chosen; slot++)
                if (auto name = SaveSlot::NameAt(files, SlotGamePath(slot)); name && !wanted.empty() && wanted.rfind(*name, 0) == 0 && !name->empty()) chosen = slot;
            for (int slot = SaveSlot::First; slot <= LastSlot() && !chosen; slot++)
                if (!SaveSlot::NameAt(files, SlotGamePath(slot))) chosen = slot;
            if (!chosen) break;                 // every slot full: the slots shown, to choose one
            SDL_Log("Skirmish: the editor's campaign in slot %d", chosen);
            Execute({ CmdSaveSlot, chosen });
            Execute({ CmdEditCampaign, 0 });
        }
        break;
        case CmdEditCampaign:
            // (round 615, the owner: "I can save a game with no save name, I don't think the original game accepts
            // that ... we may as well ensure the player names their saves") a name of nothing, or only spaces, isn't
            // taken: Begin Campaign (or Enter in the name) does nothing until there's at least one character
            if (campaignName.find_first_not_of(' ') == std::string::npos)
            {
                SDL_Log("Campaign: no name yet, not started");
                break;
            }
            // 0x404660 sets up the new campaign in the slot, then on to the disc check and the intro
            if (!NewCampaignFile(campaignSlot, campaignName)) campaignSlot = 0;
            // (MODERN: a civil war has no intro: the faction's tells of the Martians' coming)
            // (and a custom campaign none: it starts where its start file says, update 246)
            // (update 264: a custom campaign's own intro and briefing, where it has them)
            // (update 309: a random campaign has no story to introduce: straight to its war map, as a civil war)
            Execute({ CmdInsertCd, customCampaign ? CmdCustomIntro : IsCivilWar(campaign) || skirmishCampaign ? CmdStartCampaign : CmdIntro });
            break;
        // MODERN (update 264, the owner): a new custom campaign's intro movie and briefing, each where it has one
        case CmdCustomIntro:
            if (auto movie = customChosen.Movie("intro")) PlayMovieFile(*movie, { CmdCustomBriefing, 0 });
            else Execute({ CmdCustomBriefing, 0 });
            break;
        case CmdCustomBriefing:
            if (command.param == 0)
            {
                briefingPages.clear();
                briefingPage = 0;
                // (update 272, the owner) "Designed by <author>" heads the first page, where the definition names
                // one; with no briefing text the page is that line alone
                std::string credit;
                if (!customChosen.author.empty())
                {
                    std::string format = res.String(enginetext::DesignedBy);
                    if (const size_t at = format.find("%s"); at != std::string::npos) format.replace(at, 2, customChosen.author);
                    credit = format + "\n\n";
                }
                const auto path = customChosen.Briefing();
                if (path || !credit.empty())
                {
                    std::string text;
                    if (path)
                    {
                        std::ifstream in(*path, std::ios::binary);
                        text.assign((std::istreambuf_iterator<char>(in)), {});
                    }
                    // UTF-8 (with any byte past ASCII making a whole character) to the fonts' Latin-1; else as it is
                    bool utf8 = false, valid = true;
                    for (size_t i = 0; i < text.size(); i++)
                    {
                        const unsigned char c = static_cast<unsigned char>(text[i]);
                        if (c < 0x80) continue;
                        if ((c & 0xE0) == 0xC0 && i + 1 < text.size() && (static_cast<unsigned char>(text[i + 1]) & 0xC0) == 0x80) { utf8 = true; i++; }
                        else { valid = false; break; }
                    }
                    if (utf8 && valid) text = enginetext::Latin1(text.c_str());
                    std::erase(text, '\r');
                    text = credit + text;   // (after: the credit is the fonts' Latin-1 already)
                    // wrapped as the menu does, then cut into pages of 14 lines
                    Menu probe(CmdCustomBriefing, res, settings.colours, MenuBackdrop, res.Human() ? 0x2F6 : 0x2F7, 2);
                    const std::string wrapped = probe.WrapBlock(text);
                    std::string page;
                    int lines = 0;
                    size_t start = 0;
                    while (start <= wrapped.size())
                    {
                        size_t end = wrapped.find('\n', start);
                        if (end == std::string::npos) end = wrapped.size();
                        page += (lines ? "\n" : "") + wrapped.substr(start, end - start);
                        if (++lines == 14) { briefingPages.push_back(page); page.clear(); lines = 0; }
                        start = end + 1;
                    }
                    if (lines) briefingPages.push_back(page);
                    while (!briefingPages.empty() && briefingPages.back().find_first_not_of(" \n") == std::string::npos) briefingPages.pop_back();
                }
                if (briefingPages.empty()) { Execute({ CmdStartCampaign, 0 }); break; }
                // (update 270, the owner) its narration, where it has one, read out from the first page at Master x
                // Speech; it goes as the campaign begins
                if (auto path = customChosen.Narration())
                {
                    const std::vector<uint8_t> data = ReadFileBytes(*path);
                    std::string error;
                    if (auto pcm = DecodeAudio(data, 44100, error, 2))
                        narration.Play(*pcm, 44100, 2, ini.GetFloat(SoundSection, "Master", 1.0f) * ini.GetFloat(SoundSection, "Speech", 1.0f));
                    else SDL_Log("Custom campaign narration %s: %s", path->string().c_str(), error.c_str());
                }
            }
            else briefingPage = std::clamp(briefingPage + command.param, 0, int(briefingPages.size()) - 1);
            Show(BriefingMenu());
            break;
        case CmdInsertCd:
            // the war map's own 0x8133 (0x41B210) starts the briefing first
            if (current == WarMap::Id) BriefingTransition();
            // 0x403FA0: with the right disc in, the command goes straight through
            if (CorrectCdInserted()) Execute({ command.param, 0 });
            else Show(InsertCd(command.param));
            break;
        case CmdInsertCdProceed:
            if (CorrectCdInserted()) Execute({ insertCdNext, 0 });
            break;
        // the movies (0x402B80: each plays through 0x42CCF0, with the command to send when it's over)
        case CmdRageLogo: PlayMovie("RAGELOGO", { CmdTitle, 0 }); break;
        case CmdTitle: PlayMovie("TITLE", { CmdMainMenu, 0 }); break;
        case CmdIntro: PlayMovie("INTRO", { CmdStartCampaign, 0 }); break;
        case CmdStartCampaign:
            skirmishActive.reset();
            skirmishReplay.reset();
            editingNetwork = false;
            narration.Stop();       // (update 270: the briefing's narration ends with it)
            // a new campaign plays from its slot, set up from Human.000 or Martian.000 (0x404660); if that
            // couldn't be written, from the start file itself, unsaved
            if (campaignSlot >= SaveSlot::First && files.Resolve(SlotGamePath(campaignSlot)))
                StartWarMap(SlotGamePath(campaignSlot), {}, campaignSlot);
            else
            {
                campaign = Campaign::Regular;   // (MODERN: a civil war needs its slot's file, made from the start file)
                customCampaign = false;         // (and a custom campaign)
                StartWarMap(res.Human() ? "Human.000" : "Martian.000", campaignName);
            }
            // (update 309, docs/SKIRMISH.md) a random campaign: its sectors made from its seed on the new campaign, its
            // game's random numbers from the seed, and saved in its slot at once: from here it's a campaign like any
            if (skirmishCampaign)
            {
                // (round 511, V034-PLAN.md 2.17) the original's earth with its homes moved (homes=), kept beside the save
                const bool moved = !skirmishCampaign->Multiverse() && MoveOriginalHomes(skirmishCampaign->humanHome, skirmishCampaign->martianHome);
                if (WarMap* map = ActiveWarMap(); map && map->MakeSkirmishCampaign(*skirmishCampaign))
                {
                    if (moved && campaignSlot >= SaveSlot::First)
                    {
                        const std::string homes = std::to_string(warmap::Geo().humanHome) + ":" + std::to_string(warmap::Geo().martianHome) + "\r\n";
                        WriteSaveFile(SlotFile(campaignSlot).string() + ".homes", std::vector<uint8_t>(homes.begin(), homes.end()));
                    }
                    random::StartMatch(skirmish::GameSeed(skirmishCampaign->seed));
                    map->Message(res.String(skirmishCampaign->Multiverse() ? enginetext::MvName : enginetext::SkWarMap) + ": " + skirmish::Code(skirmishCampaign->seed));
                    SaveCampaign();
                    // (round 453) started from the editors' Ctrl+F3: opened in the editor, both sides the player's
                    if (editorStartSeed && editorStartSeed == skirmishCampaign->seed)
                    {
                        editUndo.clear(); editUndoLine.clear(); editUndoDeposits.clear();
                        map->SetEditor(true, true);
                        map->Message(res.String(enginetext::EdOpened));
                    }
                    else editorStartSector = 0;
                    editorStartSeed = 0;
                    // (round 562, V034-PLAN.md 5.5) opening=: the game opens on a battle, made as a battle skirmish's in
                    // the sector chosen, and goes on to the war map when it's over. (Round 369, a developer's:
                    // WOWENGINE_MULTIVERSE_BATTLE=<sector> the same, the sector attacked; docs/TESTING.md)
                    int opening = skirmishCampaign->opening;
                    if (const char* battleAt = std::getenv("WOWENGINE_MULTIVERSE_BATTLE"); battleAt && std::atoi(battleAt) >= 1) opening = std::atoi(battleAt);
                    if (opening && OpenWithBattle(*map, *skirmishCampaign, opening)) { skirmishCampaign.reset(); break; }
                }
                skirmishCampaign.reset();
            }
            // (round 562, V034-PLAN.md 5.5) a custom campaign's "opening battle =": fought at once with what its start
            // file has in the sector (a battle map made by hand in the editor as its first level), the war map after
            else if (customCampaign && customChosen.openingBattle)
            {
                if (WarMap* map = ActiveWarMap(); map && map->OpenBattle(customChosen.openingBattle))
                {
                    SDL_Log("Custom campaign: opening on sector %d's battle", customChosen.openingBattle);
                    BriefingTransition();
                    Execute({ Briefing::Id, 0 });
                }
                else SDL_Log("Custom campaign: opening battle %d left out: both sides need something there", customChosen.openingBattle);
            }
            break;
        case CmdLoadSlot:
            skirmishActive.reset();         // (update 310, the review: no skirmish or editor state carried into a loaded game)
            skirmishCampaign.reset();
            skirmishReplay.reset();
            editingNetwork = false;
        {
            // MODERN: a civil war's slot comes as its number + CivilSlot
            // (and a custom campaign's as its number + CustomSlot; StartWarMap takes the kind from the save's tag)
            if (command.param >= MultiverseSlot)      // (round 369)
            {
                StartWarMap(SaveSlot::MultiversePath(command.param - MultiverseSlot), {}, command.param - MultiverseSlot, true);
                break;
            }
            if (command.param >= CustomSlot)
            {
                StartWarMap(SaveSlot::CustomPath(command.param - CustomSlot), {}, command.param - CustomSlot, true);
                break;
            }
            const bool civil = command.param >= CivilSlot;
            campaign = civil ? CivilWarHere() : Campaign::Regular;
            StartWarMap(SaveSlot::GamePath(res.Human(), command.param % CivilSlot, civil), {}, command.param % CivilSlot, true);
            break;
        }
        case CmdWarMapMenu: Show(WarMapMenu()); break;
        case BattleMap::MenuCommand: Show(BattleMapMenu()); break;
        case WarMap::ResearchCommand:
            // 0x7D (0x419A4D): time stops, the war map steps back and the local player's research opens (0x458150)
            if (screen && screen->Id() == WarMap::Id) warMap.reset(screen.release());
            if (WarMap* map = ActiveWarMap(); map && map->LocalResearch())
            {
                ResearchScreen::Colours c;
                c.current = ini.GetInt("Colours", "Research Current", c.current);
                c.normal = ini.GetInt("Colours", "Research Normal", c.normal);
                c.fresh = ini.GetInt("Colours", "Research New", c.fresh);
                c.heading = ini.GetInt("Colours", "Research Heading", c.heading);
                c.proposal = ini.GetInt("Colours", "Research Proposal", c.proposal);
                c.detail = ini.GetInt("Colours", "Research Detail", c.detail);
                c.specification = ini.GetInt("Colours", "Research Specification", c.specification);
                c.enhancement = ini.GetInt("Colours", "Research Enhancement", c.enhancement);
                c.menuItems = settings.colours.items;
                c.glowFirst = settings.colours.glowFirst;
                c.glowLast = settings.colours.glowLast;
                c.paged = ini.GetBool("Modern", "Research in pages", true);      // (round 577)
                c.doneLines = ini.GetBool("Modern", "Research done lines", true);    // (round 610)
                const int rate = res.Human() ? ini.GetInt("Research", "Human Open Rate", 20) : ini.GetInt("Research", "Martian Open Rate", 10);
                // (round 477) WoW Engine's own pages: their names and texts (pictures: ResearchScreen::OwnPicture)
                auto pages = researchPages;
                pages.try_emplace(warmap::PodPage, ObjOjd::ResearchPageInfo{ enginetext::PdPageName, 0, enginetext::PdPageText });
                // (round 576) the carriers' research pages, drawn with the Ironclad's and the Flying Machine's own pictures
                for (bool h : { true, false })
                {
                    const Research& r = *map->LocalResearch();
                    const Research::Item* beside = r.ItemFor(h ? warmap::IroncladBase : warmap::FlyingMachineBase);
                    if (r.Human() != h || !beside || beside->page < 0 || size_t(beside->page) >= r.Pages().size()) continue;
                    const auto own = researchPages.find(r.Pages()[size_t(beside->page)].number);
                    pages.try_emplace(h ? warmap::LanderPage : warmap::HandlingPage,
                                      ObjOjd::ResearchPageInfo{ h ? enginetext::CrLanderPage : enginetext::CrHandlingPage,
                                                                own != researchPages.end() ? own->second.picture : 0,
                                                                h ? enginetext::CrLanderText : enginetext::CrHandlingText });
                }
                auto rs = std::make_unique<ResearchScreen>(res, *map->LocalResearch(), std::move(pages), c, rate);
                if (netMatch && netMatch->playing) rs->SetChoose([map](int item) { map->IssueResearch(item); return true; });
                Show(std::move(rs));
            }
            break;
        case ResearchScreen::CloseCommand:
            // 0xBD: the research closes (0x458380, the cabinet 0x19D) and the war map comes back (0x41A10F)
            if (current == ResearchScreen::Id && warMap)
            {
                if (WarMap* map = ActiveWarMap(); map && map->LocalResearch()) map->LocalResearch()->ShowPage(-1);
                if (screen && screen->Id() == ResearchScreen::Id)
                    if (int id = static_cast<ResearchScreen*>(screen.get())->SpeechId()) sound.FadeOutId(id, 30); // 0x45E4A0
                sound.Play(0x19D);
                Show(std::move(warMap));
            }
            break;
        case CmdStartNetworkGame:
        case 0xAB:
            // (round 416) the original's DirectPlay sessions ([Main] "Enable Network Version") aren't rebuilt: WoW
            // Engine's own matches (direct, LAN or through wowrelay, docs/NETWORK.md) take their place, so a session
            // picked there leads to the Multiplayer menu rather than a dead end
            SDL_Log("Network: the original's DirectPlay sessions aren't rebuilt; the engine's Multiplayer menu instead");
            Execute({ CmdMultiplayer, 0 });
            break;
        case CdPlayer::Id:
            sound.FadeOutAll(60); // 0x407A21: the menu sound makes way for the CD
            Show(std::make_unique<CdPlayer>(res, settings.colours, CmdMainMenu, music, files)); break;
        case Credits::Id:
            // the credits fade out every sound over 60 ticks (0x464AB0) before their own music; the menu sound
            // comes back with the next menu (after the game's end they go back to the main menu, 0x80C9)
            sound.FadeOutAll(60);
            Show(std::make_unique<Credits>(res, command.param ? command.param : current, creditsEasterEgg, sound));
            break;
        case Briefing::Id:
            // 0x8019 (0x41A13C): the Briefing for the battle's sector (0x499930)
            if (WarMap* map = ActiveWarMap())
            {
                if (screen && screen->Id() == WarMap::Id) warMap.reset(screen.release());
                pendingBattle.reset();
                briefingTicks = 0;
                // (MODERN, update 266, "Skip briefings": on to the battle map at once, 0x71; a network match's own
                // option, update 282)
                if (netMatch ? netMatch->setup.options.skipBriefings : (forceSkipBriefings || ini.GetBool("Modern", "Skip briefings", false))) { Execute({ 0x71, 0 }); break; }
                Show(std::make_unique<Briefing>(res, BattleColoursFromIni(), map->Briefing(), ini.GetInt("Briefing", "Delay", 30)));
            }
            break;
        case 0x71:
        case 0x98:
            // 0x41A082: on to the battle map (0x98 flushes the queue first, 0x435600, taking the waiting 0x71 with
            // it). The battle map shows the sector's ground; leaving it (0x97) settles the battle. Without the map's
            // files the battle is settled at once.
            // (MODERN, update 282: in a network match the battle begins once both players are through the briefing)
            if (netMatch && netMatch->playing) { NetStageReady(); break; }
            if (ActiveWarMap() && StartBattleMap()) break;
            [[fallthrough]];
        case BattleMap::ReturnCommand:  // Return to Warmap: 0x76 to the world flushes the queues and sends 0x97
        case BattleMap::EndCommand:
        case CmdAutoResolve:            // (MODERN, update 270: the same, the rest of the fight settled on the war map)
        {
            // (update 341, found by the configuration tests) a replay's progress taken once more as its battle ends:
            // the last checksum is compared on the tick the record's Auto Resolve or Return comes, after the frame's
            // look, so a record ending on a checksum's tick was counted one short and --verify said it differed
            for (Screen* sc : { battleMap.get(), screen.get() })
                if (sc && sc->Id() == BattleMap::Id && static_cast<BattleMap*>(sc)->PlayingBack() && !replayFile.empty())
                {
                    const BattleMap* battle = static_cast<BattleMap*>(sc);
                    replayProgress.firstDifference = battle->FirstDifference();
                    replayProgress.compared = battle->ChecksumsCompared();
                    replayProgress.expected = battle->ChecksumsExpected();
                    replayProgress.lastTick = battle->Tick();
                }
            // (MODERN, update 283) leaving a paused match's look at a sector: straight back, nothing settled
            if (netMatch && netMatch->visiting) { EndVisit(); break; }
            // (MODERN, update 282) in a network match Return to Warmap and Auto Resolve are asked of the other player
            // and carried out on both machines when agreed (param 1); a battle that's decided is left at once
            if (netMatch && netMatch->playing && command.param == 0 && command.id != BattleMap::EndCommand)
            {
                BattleMap* bm = screen && screen->Id() == BattleMap::Id ? static_cast<BattleMap*>(screen.get()) : static_cast<BattleMap*>(battleMap.get());
                if (bm && netMatch->live == 2)
                {
                    if (command.id == BattleMap::ReturnCommand && bm->Decided()) netMatch->pending.push_back(game::Command{ game::BattleReturn, 0, {}, {} });
                    else
                    {
                        const int kind = command.id == CmdAutoResolve ? game::Match::Resolve : game::Match::Return;
                        netMatch->pending.push_back(game::Command{ game::MatchPropose, 0, {}, { kind, 0 } });
                    }
                    if (battleMap && screen.get() != battleMap.get()) { std::unique_ptr<Screen> keep = std::move(battleMap); Show(std::move(keep)); }
                }
                break;
            }
            const bool resolve = command.id == CmdAutoResolve;
            // (update 310) a skirmish's battle left by Auto Resolve or Return: when, for its record
            if (skirmishActive && !skirmishReplay)
                for (Screen* sc : { battleMap.get(), screen.get() })
                    if (auto* bm = dynamic_cast<BattleMap*>(sc))
                    {
                        skirmishEndTick = bm->Tick();
                        skirmishEndCommand = command.id == BattleMap::EndCommand ? 0 : command.id;
                        break;
                    }
            // what the battle map's fight left (the war map objects whose units all went), when there was one
            std::optional<std::vector<int>> lost;
            std::vector<std::pair<int, int>> retreated;
            int controlLevel = 0;
            bool controlByPlayer = false, forfeit = false;
            for (Screen* sc : { battleMap.get(), screen.get() })
                if (auto* bm = dynamic_cast<BattleMap*>(sc))
                {
                    if (bm->Forfeited()) forfeit = true;
                    if (WarMap* map = ActiveWarMap())
                    {
                        map->Encounter(bm->Encountered());
                        // 0x439FE2 -> 0x4050B0: the scorch packed back into the sector's Damage Layer
                        WarMap::DamageLayer& d = map->Damage(map->BattleSector());
                        d.width = bm->ScorchWidth();
                        d.height = bm->ScorchHeight();
                        d.grid = bm->Scorch();
                        // (MODERN, update 249: "Bridges stay broken") and the sector's bridges down now
                        map->SetBrokenBridges(map->BattleSector(), bm->BrokenBridges());
                        map->SetFallenScenery(map->BattleSector(), bm->FallenScenery());    // (round 581)
                        map->SetStations(map->BattleSector(), bm->StationTally());          // (round 608)
                    }
                }
            for (Screen* sc : { battleMap.get(), screen.get() })
                // the losses and retreats whether or not a battle was on (0x428D70 takes each death as it happens)
                if (auto* bm = dynamic_cast<BattleMap*>(sc))
                {
                    lost = bm->LostRefs();
                    // each unit's health goes back with its war map object (the battle objects are the war map
                    // objects' own, so what a battle leaves them with is what the war map and the save have)
                    if (WarMap* map = ActiveWarMap())
                    {
                        for (const BattleMap::UnitHealth& h : bm->UnitHealths())
                        {
                            map->SetUnitHealth(h.ref, h.slot, h.health);
                            if (h.vehicle) map->SetUnitPlace(h.ref, h.slot, h.x, h.y);   // (update 302)
                            if (h.vehicle && h.goal) map->SetUnitGoal(h.ref, h.slot, h.gx, h.gy);   // (round 628)
                        }
                        // then the vehicles destroyed go from their objects (after the healths: the slots are the
                        // objects' as the battle found them)
                        map->RemoveBattleUnits(bm->DeadUnits());
                    }
                    retreated = bm->RetreatedRefs();
                    if (WarMap* map = ActiveWarMap()) map->ClearCameCarried(map->BattleSector());   // (round 573)
                    controlLevel = bm->ControlLevel();
                    controlByPlayer = bm->ControlByPlayer();
                    break;
                }
            Crumb("leaving the battle map: settling the battle on the war map");
            battleMap.reset();
            // 0x97 (0x41A0DC): the battle's end. The battle isn't fought on the battle map yet, so the war map
            // settles it (*provisional*), then the Debriefing (0x49A7B0)
            if (WarMap* map = ActiveWarMap())
            {
                sound.FadeOutAll(30);   // 0x43A13F: leaving the battle map (0x439ED0) every sound fades over 30
                // (*provisional*: the battle's track is stopped here; where the game stops the CD on the way out
                // isn't traced. The war map's music comes back 30 ticks after 0x8017.)
                if (battleMusicTimer >= 0) music.Stop();
                ResetCdPosition();      // (the battle map going, 0x484C67 / 0x484C6C)
                battleMusicTimer = -1;
                briefingSound = 0;
                map->FightBattle(lost ? &*lost : nullptr, lost ? &retreated : nullptr, controlLevel, controlByPlayer, forfeit, resolve);
                // (MODERN, update 283: a network match out of step in a battle: the host's battle settled, then its
                // war map sent to both)
                if (netMatch && netMatch->resyncAfterSettle) { netMatch->resyncAfterSettle = false; NetSendResync(); break; }
                // (MODERN, update 266, "Skip briefings": no Debriefing, straight back to the war map, its 0x99)
                if (netMatch ? netMatch->setup.options.skipBriefings : (forceSkipBriefings || ini.GetBool("Modern", "Skip briefings", false))) { Execute({ 0x99, 0 }); break; }
                auto d = std::make_unique<Debriefing>(res, BattleColoursFromIni(), map->Debriefing(), ini.GetInt("Debriefing", "Delay", 300));
                const int h = sound.Play(d->Sound());   // +0x98, faded in over 60 ticks (0x464E60)
                sound.FadeIn(h, 60);
                Show(std::move(d));
            }
            break;
        }
        case 0x99:
        case 0x8017:
            // (MODERN, update 282: in a network match the war map goes on once both players are through the debriefing)
            if (netMatch && netMatch->playing) { NetStageReady(); break; }
            // (update 309) a battle skirmish's result, in place of the war map
            if (skirmishActive && skirmishActive->kind == skirmish::Kind::Battle) { ShowSkirmishResult(); break; }
            ResumeWarMap();
            break;
        case 0x79:
            // 0x402D31 (WGame 0x79): byte_4D2530 set, the network players shut down (0x449F40, 0x44AB40) and the
            // world cleared (0x435450 on dword_4D2538), then the main menu. *Provisional*: no sender is known (the
            // 0x79s at 0x43E4EA and 0x45A7D3 are a type and a research index); here the campaign's dropped and the
            // main menu shown.
            battleMap.reset();
            warMap.reset();
            inBattle = false;
            playingSlot = 0;
            topMenu = CmdMainMenu;
            Execute({ CmdMainMenu, 0 });
            break;
        case CmdGameOver:
            // 0x80FE (0x402B80): the war map is shut down, then VICTORY for 0x80FA / 0x80FC or DEFEAT for 0x80FB /
            // 0x80FD, then the credits and the main menu
            warMap.reset();
            playingSlot = 0;
            topMenu = CmdMainMenu;
            // MODERN (update 264): a custom campaign won plays its own outro movie, where it has one
            if (activeCustom && (command.param == 0x80FA || command.param == 0x80FC))
                if (auto outro = activeCustom->Movie("outro"))
                {
                    activeCustom.reset();
                    PlayMovieFile(*outro, { Credits::Id, CmdMainMenu });
                    break;
                }
            activeCustom.reset();
            // MODERN (docs/MODERN.md "The civil wars"): the endings are the regular war's (London taken, or the
            // Martians driven from Scotland), so a civil war goes straight to the credits
            if (IsCivilWar(campaign)) { Execute({ Credits::Id, CmdMainMenu }); break; }
            PlayMovie(command.param == 0x80FA || command.param == 0x80FC ? "VICTORY" : "DEFEAT", { Credits::Id, CmdMainMenu });
            break;
        case Commands::Back:
            // on the war map Escape opens its menu, and in that menu it (and Resume Campaign, which sends the same
            // 0x8123) goes back to the map
            if (current == WarMap::Id) { Execute({ CmdWarMapMenu, 0 }); break; }
            // (and the 0x8123 runs the map's music step at once, 0x41A05A / 0x48513B: a track playing is stopped)
            // (round 615, the owner: "the CD music still stops playing when I close the pause menu in the warmap, this
            // is probably the same for the battlemap as well") the step kept only the map's own tracks, so a battle's
            // track still going on the war map, or the CD Player's, stopped as the menu closed. Now closing a menu
            // never stops what's playing: the step comes back as it ends (unless [WoW Engine] "Music plays on past the menus"
            // is off: round 616, as WoW Engine's options off turn "Music holds as the original" on)
            if ((current == CmdWarMapMenu || current == WarMap::ResearchCommand) && warMap)
            {
                Show(std::move(warMap));
                if (!inBattle && !MusicPlaysOn(musicTimer)) MusicStep();
                break;
            }
            if (current == BattleMap::MenuCommand && battleMap)
            {
                Show(std::move(battleMap));
                if (!MusicPlaysOn(battleMusicTimer)) BattleMusicStep();
                break;
            }
            // Escape goes back to the menu this one was opened from; the main menu itself ignores it, and so does
            // the Insert CD menu (0x408AB0)
            if (current != CmdMainMenu && current != CmdInsertCd) Execute({ screen->Previous() ? screen->Previous() : CmdMainMenu, 0 });
            break;
        default: Show(NotRebuilt(command.id, current == CmdOptions ? CmdOptions : CmdMainMenu)); break;
        }
    }

    bool FrontEnd::Fades(const Screen& s) const
    {
        // every front-end screen derives from the Fullscreen View (0x4061B0), the war map menu included; the
        // war map itself and the movie player don't
        // nor the battle map (a WView, 0x484A30); the research view sets the view's +0x94 (0x45E6B8, its only writer),
        // which skips both the fade-in (0x40632E) and the fade-out (0x4065FB)
        // MODERN FIX: no fade unless [Modern] "Menu fade" = 1. The game covers the view with bigBlack (dark red in
        // the Human menus' palette, another colour in the Martians') for a few ticks at every change of menu,
        // which on a modern display reads as a flash of colour between menus (the owner, update 204). Without it
        // a control's command is carried out at once.
        if (!ini.GetBool("Modern", "Menu fade", false)) return false;
        return s.Id() != WarMap::Id && s.Id() != MovieScreen::Id && s.Id() != BattleMap::Id && s.Id() != ResearchScreen::Id;
    }

    void FrontEnd::Dispatch(const Command& command, bool fromControl)
    {
        if (delayed) return; // the view is fading out: it takes no more input
        // (Escape on the main menu or the Insert CD menu does nothing, so there is nothing to fade out for)
        if (command.id == Commands::Back && screen && (screen->Id() == CmdMainMenu || screen->Id() == CmdInsertCd)) return;
        if (fromControl && screen && Fades(*screen))
        {
            delayed = command;
            delayTicks = 0;
            overlay = 0;    // nothing yet: 0x811C(1) arrives one tick on (0x4065E0)
            return;
        }
        Execute(command);
    }

    // (round 400) the demo battle (FrontEnd.h): a battle skirmish from a fresh seed, both sides the computer's
    void FrontEnd::StartDemo()
    {
        if (demo && !demoKept) KeepDemoLine("Demos.txt", 50);     // (round 572: the one before, among the recent)
        demoKept = false;
        demoTaken = -1;
        if (!demo) { demoSaved = SkirmishChoices(); demoSkipBriefings = forceSkipBriefings; demoHuman = res.Human(); }
        // (the owner: "big invading armies ... small defending forces", "defenses should hold as they are and have
        // some turrets": a fortress) as the defaults of [Modern] "Demo battle settings", a line of any skirmish keys
        const std::string keys = ini.GetString("Modern", "Demo battle settings", "size=2 attack=600 garrison=30 base=2");
        skirmish::Settings s = skirmish::Parse("v2 kind=battle " + keys).value_or(skirmish::Settings{});
        s.kind = skirmish::Kind::Battle;
        s.seed = skirmish::FreshSeed();
        // (the owner: "maintain 50/50 on the human martian centric nature", or all one side) [Modern] "Demo battle
        // side": Both (each battle the other side's, in turn), Humans or Martians
        const std::string side = ini.GetString("Modern", "Demo battle side", "Both");
        s.faction = side == "Humans" ? 0 : side == "Martians" ? 1 : int(demoCount % 2);
        demoCount++;
        // (round 560, the owner: "and random procedural battles") no lands= key: each demo's battle map drawn from its
        // seed, the original's or one made from the seed (with its scenery, its towns moved or new villages)
        if (keys.find("lands=") == std::string::npos) s.lands = int(s.seed % 5);
        // (round 572) R: the same battle again, as it was (the computer's on both sides plays the same from the same line)
        if (demoAgain) { s = *demoAgain; demoAgain.reset(); demoCount--; }
        demoHealth = -1; demoQuiet = 0;
        KeepSkirmishChoices(s);
        demo = true;
        arena = true;
        forceSkipBriefings = true;
        idleTicks = demoTicks = 0;
        double o = 0, e = 0;
        statespace::Totals(statespace::Rows(), o, e);
        demoLines = { enginetext::FillText(res.String(enginetext::DmLine1), skirmish::Code(s.seed)),
                      enginetext::FillText(res.String(enginetext::DmLine2), std::to_string(int(e + 0.5))) };
        // (round 401, the owner: "just a random option, non descript ... like an off the wall chart just randomly
        // thrown in there") one battle in three, a line of the state space instead: a dimension, the original's
        // count and WoW Engine's
        if (const auto rows = statespace::Rows(); !rows.empty() && s.seed % 3 == 0)
        {
            const statespace::Row& r = rows[size_t((s.seed / 3) % rows.size())];
            auto power = [](double l) { return l > 0 ? "10^" + std::to_string(int(l + 0.5)) : std::string("1"); };
            demoLines[1] = enginetext::FillText(enginetext::FillText(enginetext::FillText(res.String(enginetext::DmFact), r.name), power(r.original), "%o"), power(r.engine), "%e");
        }
        if (ini.GetBool("Modern", "Demo battle keys", true)) demoLines.push_back(res.String(enginetext::DmKeys));   // (round 572)
        SDL_Log("Demo battle: %s", skirmish::Describe(s).c_str());
        Execute({ 0x902A, 0 });     // (the skirmish started as the command line starts one: its numbers chosen)
    }

    bool FrontEnd::EndDemo()
    {
        idleTicks = 0;
        if (!demo) return false;
        if (!demoKept) KeepDemoLine("Demos.txt", 50);       // (round 572)
        demo = false;
        arena = false;
        forceSkipBriefings = demoSkipBriefings;
        KeepSkirmishChoices(demoSaved);
        demoLines.clear();
        battleMap.reset();
        if (res.Human() != demoHuman) SwitchSide(demoHuman);   // (the menus on the side they were on)
        Execute({ CmdMainMenu, 0 });
        SDL_Log("Demo battle: back to the main menu");
        return true;
    }

    // (round 572) the demo's line (the skirmish as it resolved), dated as Skirmish.txt's lines are, at the end of
    // SaveGame\<file>; Demos.txt keeps its last `most`
    void FrontEnd::KeepDemoLine(const char* file, size_t most)
    {
        if (!skirmishActive) return;
        if (std::string(file) == "Demos.txt") demoKept = true;
        KeepSeedLine(file, most, *skirmishActive);
    }

    void FrontEnd::KeepSeedLine(const char* file, size_t most, const skirmish::Settings& s)
    {
        namespace fs = std::filesystem;
        const fs::path folder = SaveFolder(), path = folder / file;
        std::error_code ec;
        fs::create_directories(folder, ec);
        std::vector<std::string> lines;
        {
            std::ifstream in(path, std::ios::binary);
            for (std::string l; std::getline(in, l);)
            {
                while (!l.empty() && (l.back() == '\r' || l.back() == '\n')) l.pop_back();
                if (!l.empty()) lines.push_back(l);
            }
        }
        const std::time_t now = std::time(nullptr);
        char date[32] = {};
        std::strftime(date, sizeof date, "%Y-%m-%d %H:%M", std::localtime(&now));
        lines.push_back(std::string(date) + "  " + skirmish::Describe(s));
        if (most && lines.size() > most) lines.erase(lines.begin(), lines.end() - std::ptrdiff_t(most));
        std::ofstream out(path, std::ios::binary | std::ios::trunc);
        for (const std::string& l : lines) out << l << "\r\n";
    }

    // (round 578, V034-PLAN.md 5.14, the owner: "replay it quickly or join it with a favourite seeds system") Enter while
    // a skirmish's replay plays: the replay joined from that tick. The record's orders so far stay as the new record's
    // start (with their checksums), the player's orders are taken from the next tick and recorded after them, so the
    // joined game's own record replays the same: the original's part, then the player's. A record with the computer on
    // both sides at that moment (an arena's, a demo's before its take) has the player's side taken, as a demo's Enter.
    bool FrontEnd::ReplayKey(int key)
    {
        if (!screen || screen->Id() != BattleMap::Id || netMatch || demo) return false;
        if (key != int(SDLK_RETURN) && key != int(SDLK_KP_ENTER)) return false;
        auto* b = static_cast<BattleMap*>(screen.get());
        if (!skirmishActive || !skirmishReplay || !b->PlayingBack() || !ini.GetBool("Modern", "Join replays", true)) return false;
        skirmishRecord = b->JoinPlayback();
        skirmishSums.clear();
        for (const auto& sum : skirmishReplaySums) if (sum.first <= b->Tick()) skirmishSums.push_back(sum);
        skirmishEndTick = -1;
        skirmishEndCommand = 0;
        skirmishBothAi = replayBothAi;
        skirmishCheats = skirmishReplayCheats;
        b->RecordTo(&skirmishRecord, &skirmishSums);
        skirmishReplay.reset();         // (a game of its own from here: its history line and record at the result)
        skirmishStarted = std::chrono::steady_clock::now();
        b->SetWatchPaused(false);
        if (b->AiSides() == 3) { game::Command c; c.code = game::BattleTakeSide; c.args[0] = 0; b->Issue(c); }
        char at[16];
        std::snprintf(at, sizeof at, "%d:%02d", b->Tick() / 30 / 60, b->Tick() / 30 % 60);
        demoLines = { enginetext::FillText(res.String(enginetext::RjJoined), at) };
        replayNote = true;
        replayNoteTicks = 0;
        demoTaken = -1;
        demoTakenAt = skirmishRecord.size();
        SDL_Log("Replay: joined at tick %d (%zu of the record's orders kept)", b->Tick(), skirmishRecord.size());
        return true;
    }

    // (round 578, V034-PLAN.md 5.14, "a favourite kept from any battle") F12 ([Keys] "Battle keep favourite") in any
    // battle: a battle skirmish's own seed line (a replay's, a demo's, one being played); any other battle (a
    // campaign's, a war map skirmish's, a Multiverse earth's) as a battle skirmish's line on its sector (the original
    // map it's fought on), with the player's faction, who holds the base, the hour and a fresh seed for the rest. Both
    // at the end of SaveGame\Favourites.txt, which the seed book lists first.
    void FrontEnd::KeepFavourite()
    {
        std::optional<skirmish::Settings> line;
        const std::optional<skirmish::Settings>& own = BattleSkirmish();
        const bool skirmishLine = own && own->kind == skirmish::Kind::Battle;
        if (skirmishLine) line = *own;
        else if (WarMap* map = ActiveWarMap())
        {
            const BriefingInfo b = map->Briefing();
            skirmish::Settings k;
            k.seed = skirmish::FreshSeed();
            k.kind = skirmish::Kind::Battle;
            k.faction = res.Human() ? 0 : 1;
            k.civilWar = IsCivilWar(map->CampaignKind()) ? 1 : 0;
            k.defends = b.heading == 0x499 ? 1 : b.heading == 0x498 ? 0 : -1;
            k.sector = warmap::LandOf(b.sector);
            k.hour = std::clamp(int(b.dateTime[2]), 0, 23);
            if (k.sector >= 1 && k.sector <= 30) line = k;
        }
        if (!line) { SDL_Log("Favourite: this battle can't be kept"); return; }
        KeepSeedLine("Favourites.txt", 0, *line);
        demoLines = { enginetext::FillText(res.String(skirmishLine ? enginetext::DmFavoured : enginetext::RjFavoured), skirmish::Code(line->seed)) };
        replayNote = true;
        replayNoteTicks = 150;
        demoTakenAt = skirmishRecord.size();
        SDL_Log("Favourite: %s", skirmish::Describe(*line).c_str());
    }

    // the key [Keys] "Battle keep favourite" has (F12 unless moved)
    int FrontEnd::BoundFavouriteKey() const
    {
        const std::string name = ini.GetString("Keys", "Battle keep favourite", "");
        const int set = name.empty() ? 0 : input::KeyFromName(name);
        return set ? set : int(SDLK_F12);
    }

    bool FrontEnd::DemoKey(int key)
    {
        if (!screen || screen->Id() != BattleMap::Id || !ini.GetBool("Modern", "Demo battle keys", true)) return false;
        auto* b = static_cast<BattleMap*>(screen.get());
        const bool enter = key == int(SDLK_RETURN) || key == int(SDLK_KP_ENTER);
        auto take = [](int side) { game::Command c; c.code = game::BattleTakeSide; c.args[0] = side; return c; };
        auto sideName = [&](int side) {
            const bool humans = (skirmishActive ? skirmishActive->faction == 0 : res.Human()) != (side == 1);
            return res.String(humans ? enginetext::SkHumans : enginetext::SkMartians);
        };
        if (demo)
        {
            idleTicks = 0;
            if (key == int(SDLK_SPACE))
            {
                b->SetWatchPaused(!b->WatchPaused());
                if (demoLines.size() > 2) demoLines[2] = res.String(b->WatchPaused() ? enginetext::DmPaused : enginetext::DmKeys);
                SDL_Log("Demo battle: %s", b->WatchPaused() ? "paused" : "going on");
                return true;
            }
            if ((key == int(SDLK_F) || key == BoundFavouriteKey()) && skirmishActive)
            {
                KeepDemoLine("Favourites.txt", 0);
                if (demoLines.size() > 2) demoLines[2] = enginetext::FillText(res.String(enginetext::DmFavoured), skirmish::Code(skirmishActive->seed));
                SDL_Log("Demo battle: kept as a favourite");
                return true;
            }
            if (key == int(SDLK_R) && skirmishActive)
            {
                demoAgain = *skirmishActive;
                SDL_Log("Demo battle: again from its start");
                StartDemo();
                return true;
            }
            if (enter)
            {
                // taken over: no longer a demo, the skirmish played on from here (its record goes on, the take in it)
                if (!demoKept) KeepDemoLine("Demos.txt", 50);
                demo = false;
                arena = false;
                forceSkipBriefings = demoSkipBriefings;
                b->SetWatchPaused(false);
                demoTaken = 0;
                demoTakenAt = skirmishRecord.size();
                b->Issue(take(0));
                demoLines = { enginetext::FillText(res.String(enginetext::DmTaken), sideName(0)) };
                SDL_Log("Demo battle: taken over");
                return true;
            }
            return false;
        }
        // Enter again, the other side, until an order of the player's own sets it
        if (demoTaken >= 0 && enter && !demoLines.empty())
        {
            demoTaken ^= 1;
            demoTakenAt = skirmishRecord.size();
            b->Issue(take(demoTaken));
            // the war map's view with it (as Side swap's H, the full swap), so the debriefing and the result are the
            // side played
            if (WarMap* m = ActiveWarMap(); m && m->ViewingOther() != (demoTaken == 1)) { m->SetSideSwap(true, true); m->EditorSwitchSide(); }
            demoLines = { enginetext::FillText(res.String(enginetext::DmTaken), sideName(demoTaken)) };
            SDL_Log("Demo battle: the other side taken");
            return true;
        }
        return false;
    }

    void FrontEnd::Update()
    {
        // (round 616) a screen shown since the mouse last moved has its point from the mouse on the picture now: a
        // menu over the map is centred (or scaled), so the map's point would be elsewhere on it, and back again
        if (screen.get() != mouseScreen)
        {
            mouseScreen = screen.get();
            if (pointerX >= 0 && mouseInside)
            {
                int x = pointerX, y = pointerY;
                ToScreen(x, y);
                mouseX = x;
                mouseY = y;
                if (screen) screen->OnMouseMove(x, y);
            }
        }
        GlideUpdate();      // (round 629: smooth key scrolling)
        if (!macroSteps.empty()) RunMacro();    // (round 585: a macro's keys after its waits)
        if (reskinStep >= 0 && ++reskinWait >= 2) { reskinWait = 0; ReskinStepUpdate(); }   // (round 600: a step once its page is up)
        Menu::layout = DrawSettings().menuLayout;      // (round 504, [Modern] "Menu layout": taken as each menu opens)
        // (round 456, V034-PLAN.md 2.8) the drawing's Ctrl+F4: once the earth is up in the editor, its sector's battle map
        if (editorStartSector && screen && screen->Id() == WarMap::Id)
        {
            if (WarMap* m = ActiveWarMap(); m && m->Editing())
            {
                m->SelectSector(editorStartSector);
                editorStartSector = 0;
                m->ViewSelectedMap();
            }
        }
        // (round 565, V034-PLAN.md 5.7) a sector's battle map opened from the Skirmish menus' earth: once its editor has
        // been reached, Return to Warmap goes back to that menu (the war map put away)
        if (previewReturn && screen)
        {
            if (screen->Id() == BattleMap::Id) previewInBattle = true;
            else if (screen->Id() == WarMap::Id && previewInBattle && !editorStartSector)
            {
                const int back = previewReturn;
                previewReturn = 0;
                previewInBattle = false;
                warMap.reset();
                SDL_Log("Skirmish: back to the menu from the sector's battle map");
                BackToSkirmishMenu(back);
            }
            else if (screen->Id() == CmdMainMenu)
                previewReturn = 0, previewInBattle = false;     // back at the main menu some other way: no return asked for
        }
        // (round 461) Ctrl+F from the battle map editor: the editor asked for once its war map is back
        if (editorAfterBattle && screen && screen->Id() == WarMap::Id)
        {
            const int which = editorAfterBattle;
            editorAfterBattle = 0;
            if (WarMap* m = ActiveWarMap(); m && m->Editing()) GoToEditor(which);
        }
        // (round 400) the demo battle: minutes idle on the main menu start one; between battles (the result, a menu)
        // the next starts after five seconds
        {
            const int minutes = ModernOn() ? std::clamp(ini.GetInt("Modern", "Demo battle after", 3), 0, 600) : 0;
            // (round 572) a taken-over demo: the player's first order of their own sets the side (the note goes, and
            // with the battle left)
            // (round 578) the replay's hint, the joined note and the favourite's: gone with the battle, the first order or
            // their time
            if (replayNote && (demoLines.empty() || !(screen && screen->Id() == BattleMap::Id) || (replayNoteTicks > 0 && --replayNoteTicks == 0)))
                demoLines.clear(), replayNote = false, replayNoteTicks = 0;
            if (demoTaken >= 0 && !demoLines.empty() && !(screen && screen->Id() == BattleMap::Id)) demoLines.clear();
            if ((demoTaken >= 0 || replayNote) && !demoLines.empty())
                for (size_t i = demoTakenAt; i < skirmishRecord.size(); i++)
                    if (skirmishRecord[i].second.code != game::BattleTakeSide) { demoLines.clear(); break; }
            if (demo)
            {
                const bool inBattle = screen && screen->Id() == BattleMap::Id;
                demoTicks = inBattle ? 0 : demoTicks + 1;
                // (round 560, the owner: "the demos should show active battles") [Modern] "Demo battle quiet" seconds
                // with nothing hurt, and the next battle starts
                const int quiet = std::clamp(ini.GetInt("Modern", "Demo battle quiet", 40), 0, 3600);
                if (inBattle && quiet > 0)
                {
                    const long long health = static_cast<BattleMap*>(screen.get())->HealthSum();
                    demoQuiet = health == demoHealth ? demoQuiet + 1 : 0;
                    demoHealth = health;
                    if (demoQuiet > quiet * 30) { SDL_Log("Demo battle: quiet for %d seconds, the next", quiet); StartDemo(); }
                }
                else if (demoTicks > 150) StartDemo();
            }
            // (the owner: on the main menu and any menu on its backdrop or the CD Player's, not an editor's unless
            // [Modern] "Demo battle in editors" is on; never in a game or a match)
            else if (minutes > 0 && screen && !netMatch && !networkGame && !InGame() && !warMap && [&] {
                         const int id = screen->Id();
                         const bool editor = (id >= 0x9026 && id <= 0x902D) || (id >= 0x9040 && id <= 0x9049) || (id >= 0x9054 && id <= 0x9072) || id == 0x907B;
                         if (editor) return ini.GetBool("Modern", "Demo battle in editors", false);
                         return id == CmdMainMenu || id == CdPlayer::Id || screen->Background() == 0x36F;
                     }())
            {
                if (++idleTicks >= minutes * 60 * 30) StartDemo();
            }
            else idleTicks = 0;
        }
        if (earthJob) PumpEarthPreview();       // (round 371: the earth editor's earth, made on its own thread)
        if (packJob) PumpEarthPack();           // (round 376: the earth packed for the original game)
        PaintEarthIfShown();                    // (round 379: the war map editor's picture)
        frames++;                // 0x403749, before the screens' updates
        NetUpdate();             // (MODERN, update 282: a network match's connection and its tick)
        // the sprites made for the view size are the ones read (the setting can change in Display Settings)
        {
            const std::string size = ini.GetString("Screen", "Size", "640,480");
            int w = std::atoi(size.c_str()), h = 0;
            if (auto comma = size.find(','); comma != std::string::npos) h = std::atoi(size.c_str() + comma + 1);
            if (w != sizedW || h != sizedH) { sizedW = w; sizedH = h; res.SetViewSize(w, h); ApplyVolumes(); }
            Screen::scrollBorder = std::max(0, ini.GetInt("Screen", "Scroll Border", 4));    // (update 304)
            Screen::scrollSpeed = std::max(1, ini.GetInt("Screen", "Scroll Speed", 40));     // (round 628: the battle map's too)
        }
        // the battle map's view is the view size too
        if (replayProgress.started && !replayProgress.over)
        {
            bool inBattle = false;
            for (Screen* sc : { battleMap.get(), screen.get() }) if (sc && sc->Id() == BattleMap::Id) inBattle = true;
            if (!inBattle) replayProgress.over = true;      // (the replayed battle has ended)
        }
        for (Screen* sc : { battleMap.get(), screen.get() })
            if (sc && sc->Id() == BattleMap::Id)
            {
                int w = 640, h = 480;
                for (const Mode& mode : Modes) if (mode.w == sizedW && mode.h == sizedH) { w = mode.w; h = mode.h; }
                // (MODERN: the zoom and the HUD scale)
                BattleMap* battle = static_cast<BattleMap*>(sc);
                if (battle->PlayingBack() && !replayFile.empty())
                {
                    replayProgress.started = true;
                    replayProgress.firstDifference = battle->FirstDifference();
                    replayProgress.compared = battle->ChecksumsCompared();
                    replayProgress.expected = battle->ChecksumsExpected();
                    replayProgress.lastTick = battle->Tick();
                }
                int lw = w, lh = h, pw = w, ph = h;
                BattleView(*battle, battleZoom, w, h, lw, lh, pw, ph);
                battle->SetView(w, h, lw, lh, pw, ph);
                battle->SetHudLayout(DrawSettings().hudLayout);     // (round 502, [Modern] "HUD layout")
                battle->SetHudOffsets(DrawSettings().hudOffsets);   // (round 505, layout.txt / [Layout])
            }
        // the war map's view is the view size (one of the sizes, else 640 x 480)
        if (WarMap* map = ActiveWarMap())
        {
            int w = 640, h = 480;
            for (const Mode& mode : Modes) if (mode.w == sizedW && mode.h == sizedH) { w = mode.w; h = mode.h; }
            // (round 631) zoomed, the map's view at its own size, scaled to the picture
            int lw = w, lh = h;
            WarView(*map, warZoom, w, h, lw, lh);
            if (map->PictureW() != w || map->PictureH() != h || map->LandW() != lw || map->LandH() != lh) map->SetView(w, h, lw, lh);
            // (MODERN: the HUD scale)
            int pw = w, ph = h;
            PanelSize(w, h, pw, ph);
            map->SetHudSize(pw, ph);
            map->SetHudLayout(DrawSettings().hudLayout);            // (round 502, [Modern] "HUD layout")
            map->SetHudOffsets(DrawSettings().hudOffsets);          // (round 505, layout.txt / [Layout])
        }
        // the cursor animates (0x403890 -> 0x40CDC0 -> 0x40EF20(0x80, loop)): the wait cursor's frames go round, a
        // one-frame cursor stays as it is
        cursorFrame += 0x80;
        if (cursorGtype && !res.GetFrame(cursorGtype, cursorFrame >> 8)) cursorFrame = 0;
        sound.Update();
        if (!screen) return;
        if (delayed)
        {
            // 0x811C(1) one tick after the click: bigBlack at 50% (0x406860), and 0x811C(2) a tick after that: black;
            // 0x811B: the command 5 ticks after the click
            delayTicks++;
            overlay = delayTicks >= 2 ? 2 : 1;
            if (delayTicks >= 5)
            {
                Command c = *delayed;
                delayed.reset();
                const Screen* was = screen.get();
                Execute(c);
                // (a command that left the same view up: it fades back in rather than staying black)
                if (screen.get() == was) { fadeIn = 2; overlay = 2; }
            }
            return;
        }
        if (fadeIn > 0) { fadeIn--; overlay = fadeIn; }
        // (in a network match the maps run by the lockstep's ticks, in NetUpdate)
        // (update 283: a paused match's look at a sector's battle map runs here, with random numbers of its own)
        if (netMatch && screen->Id() == BattleMap::Id && static_cast<BattleMap*>(screen.get())->Visit())
        {
            const random::Saved game = random::Save();
            random::Restore(netMatch->visitRandom);
            screen->Update();
            netMatch->visitRandom = random::Save();
            random::Restore(game);
        }
        else if (!(netMatch && (screen->Id() == WarMap::Id || screen->Id() == BattleMap::Id))) screen->Update();
        // the battle map built behind the Briefing once its first picture has been shown (the original loads it as the
        // Briefing goes, 0x439770; here it's done while the Briefing's up, so nothing of it shows being put together)
        // (not in a network match: there it's built as both players' battle begins, from the stage's random stream)
        if (screen->Id() == Briefing::Id && !pendingBattle && !netMatch && ++briefingTicks == 2) pendingBattle = BuildBattleMap();
        stillTicks++;
        UpdateTooltip();
        for (int id : screen->TakeSounds()) sound.Play(id);
        if (screen->Id() == ResearchScreen::Id)
        {
            auto* rs = static_cast<ResearchScreen*>(screen.get());
            // (the speech is queued speech, opcode 6: it has no handle, so it's stopped by its id, update 265)
            if (rs->TakeSpeechFade() && rs->SpeechId()) { sound.FadeOutId(rs->SpeechId(), 30); rs->SetSpeech(0); rs->SetSpeechId(0); }
            if (int id = rs->TakeSpeechStart())
            {
                if (rs->SpeechId()) sound.FadeOutId(rs->SpeechId(), 30);
                rs->SetSpeech(sound.Play(id));
                rs->SetSpeechId(id);
            }
        }
        if (checksumLog && !netMatch)
        {
            if (screen->Id() == BattleMap::Id)
            {
                const auto* bm = static_cast<const BattleMap*>(screen.get());
                std::fprintf(checksumLog, "B %d %016llx\n", bm->Tick(), static_cast<unsigned long long>(bm->Checksum()));
            }
            else if (screen->Id() == WarMap::Id)
                std::fprintf(checksumLog, "W %d %016llx\n", frames, static_cast<unsigned long long>(static_cast<const WarMap*>(screen.get())->Checksum()));
        }
        if (battleMusicTimer > 0 && screen->Id() == BattleMap::Id && --battleMusicTimer == 0) BattleMusicStep();
        if (WarMap* map = ActiveWarMap()) { if (!inBattle) WarMapSounds(*map); }
        else if (musicTimer >= 0) StopWarMapSounds();
        // a screen's own commands fade out as a click's do; the credits' exit too (0x405689 -> 0x4065E0)
        if (auto command = screen->TakeCommand()) Dispatch(*command, true);
    }

    // The tool-tip manager (WDesktop 0x433870), every update: with a tip up for the part of the screen under the
    // mouse and the mouse still for less than [Screen] "Tool Tip Delay" (70), it stays (until a mouse button goes
    // down). Otherwise a button held takes it away; a new part under the mouse marks where the hovering started;
    // and the time the mouse has been still picks a level, 1 past "Quick Tool Tip Delay" (15), 2 past 70, 3 past
    // "Slow Tool Tip Delay" (150), which is asked for (then the levels below it) and shown if there's any text.
    void FrontEnd::UpdateTooltip()
    {
        if (!ini.GetBool("Screen", "Tool Tip Enable", true) || !screen || !mouseInside || screen->Id() == MovieScreen::Id)
        {
            tip.reset();
            return;
        }
        const int quick = ini.GetInt("Screen", "Quick Tool Tip Delay", 15), normal = ini.GetInt("Screen", "Tool Tip Delay", 70),
                  slow = ini.GetInt("Screen", "Slow Tool Tip Delay", 150);
        int owner = screen->TipOwner(mouseX, mouseY);
        const bool held = mouseHeld || rightHeld; // GetAsyncKeyState(1) / (2)
        // 0x433916 / 0x433943: the buttons are only asked about for a window that answers 0x80CF
        const bool hides = held && screen->TipHidesOnPress(owner);
        if (tip && owner == hoverOwner && stillTicks < normal)
        {
            if (hides) tip.reset();
            return;
        }
        if (hides) { tip.reset(); return; }
        if (owner != hoverOwner) { hoverX = mouseX; hoverY = mouseY; }
        hoverOwner = owner;
        int level = stillTicks > slow ? 3 : stillTicks > normal ? 2 : stillTicks > quick ? 1 : 0;
        std::string text;
        for (; level >= 1 && text.empty(); level--) text = screen->TipText(owner, level);
        if (text.empty()) { tip.reset(); return; }
        if (auto at = screen->TipAnchor(owner)) tip = Tip{ text, at->first, at->second, true };
        else tip = Tip{ text, hoverX, hoverY };
    }

    // The tip (0x49D470): boxed text in font 0x6F made with grey (dword_4DAF90, 6-bit 48, 48, 48) in Human games
    // and black (dword_4DAF88) in Martian ones, the text 1 in. Its top left goes 32 right and
    // [Screen] "Tool Tip Offset" (16) less 32 down from where the hovering started; it's kept 4 in from the
    // right edge and its middle at least 4 down, then grown by 2 on the left and top and 1 on the right and bottom.
    void FrontEnd::DrawTooltip(Canvas& canvas) const
    {
        if (tip) DrawTooltip(canvas, tip->x, tip->y);
    }

    void FrontEnd::DrawTooltip(Canvas& canvas, int tipX, int tipY) const
    {
        if (!tip) return;
        const Font* font = res.GetFont(0x6F);
        if (!font) return;
        int tw = 0, lines = 0;
        size_t start = 0;
        for (;;)
        {
            size_t end = tip->text.find('\n', start);
            tw = std::max(tw, font->Measure(tip->text.substr(start, end == std::string::npos ? std::string::npos : end - start)));
            lines++;
            if (end == std::string::npos) break;
            start = end + 1;
        }
        int th = font->Height() * lines + 2 * (lines - 1);
        int w = tw + 2, h = th + 2;
        int offset = ini.GetInt("Screen", "Tool Tip Offset", 16);
        // (0x49D4FD: a window that answers 0x80D0 gives the point itself, in place of where the hovering started
        // less the offset, and the 32 isn't added to it)
        const int add = tip->anchored ? 0 : 32;
        int cx = tipX + add + w / 2, cy = tipY - (tip->anchored ? 0 : offset) + add + h / 2;
        if (cx + w / 2 > canvas.Width() - canvas.OriginX()) cx = canvas.Width() - canvas.OriginX() - w / 2 - 4;
        if (cy < 4 - canvas.OriginY()) cy = 4 - canvas.OriginY();
        Rect text{ cx - w / 2 + 1, cy - h / 2 + 1, tw, th };
        Rect box{ cx - w / 2 - 2, cy - h / 2 - 2, w + 3, h + 3 };
        // BoxedText's draw (0x49D300): the box filled with the colour it was made with, then a 1-pixel outline
        // (dword_4DAF88 black for the Humans, the Martians' side colour dword_4DAF9C, 6-bit 12, 42, 4)
        const uint32_t fill = res.Human() ? 0xC0C0C0 : 0;
        auto six = [](int v) { return uint32_t((v * 255 + 31) / 63); };
        const uint32_t outline = res.Human() ? 0 : (six(12) << 16 | six(42) << 8 | six(4));
        uint32_t* out = canvas.Pixels();
        for (int y = box.y; y < box.y + box.h; y++)
            for (int x = box.x; x < box.x + box.w; x++)
            {
                const int px = x + canvas.OriginX(), py = y + canvas.OriginY();
                if (px < 0 || py < 0 || px >= canvas.Width() || py >= canvas.Height()) continue;
                bool edge = x == box.x || y == box.y || x == box.x + box.w - 1 || y == box.y + box.h - 1;
                out[size_t(py) * size_t(canvas.Width()) + size_t(px)] = edge ? outline : fill;
            }
        canvas.DrawString(0x6F, tip->text, text, TextCentreX | TextCentreY);
    }

    const TexturePack* FrontEnd::Textures()
    {
        if (!texturePack)
        {
            texturePack.emplace();
            std::vector<std::filesystem::path> places;
            if (const char* base = SDL_GetBasePath()) { places.emplace_back(std::filesystem::path(base) / "TEXTURES"); places.emplace_back(std::filesystem::path(base) / "textures"); }
#ifdef WOWENGINE_SOURCE_DIR
            places.emplace_back(std::filesystem::path(WOWENGINE_SOURCE_DIR) / "textures");
#endif
            // (round 366) the mods' own TEXTURES first, the first mod's before the next's
            for (const auto& mod : modFolders)
                if (auto t = GameFiles::ResolveIn(mod, "TEXTURES"); t && texturePack->Add(*t))
                    SDL_Log("Texture pack: the mod's %s", t->string().c_str());
            for (const auto& place : places)
                if (texturePack->Add(place))
                {
                    SDL_Log("Texture pack: %zu pictures and %zu models in %s", texturePack->Count(), texturePack->ModelCount(), place.string().c_str());
                    break;
                }
        }
        return texturePack->Empty() ? nullptr : &*texturePack;
    }

    // EnterBattleMap (0x439770), as far as it goes: the sector's landscape (0x47AF10, lit for the calendar's hour,
    // ftol(+0x28) % 24) and its shade tables (0x40B570, from the enemy count of the battle before), the briefing
    // sound stopped (0x41B360), then the count for the next battle (0x43983E)
    std::unique_ptr<BattleMap> FrontEnd::BuildBattleMap()
    {
        battleZoom = 0;     // (MODERN: each battle starts unzoomed)
        WarMap* map = ActiveWarMap();
        if (!map) return nullptr;
        BriefingInfo b = map->Briefing();
        // (round 369, docs/MULTIVERSE.md) a Multiverse sector's battle is fought on the original sector's land it
        // borrows: the battle map is given that sector (its map, site plan, key buildings and entry points), and
        // each unit's sector before is turned into the original's neighbour that lies the same way
        auto name = sectorMaps.find(warmap::LandOf(b.sector));
        if (name == sectorMaps.end()) return nullptr;
        BattleMap::Setup s;
        s.sector = warmap::LandOf(b.sector);
        if (warmap::Geo().generated) s.entryFrom = [sector = b.sector](int previous) { return warmap::EntrySector(sector, previous); };
        // (round 372, docs/MULTIVERSE.md "Battle maps", experimental: lands=1) the sector's own land, made from the seed
        // the first time it's fought on: the borrowed map's size (so its entry points and sites keep their scale), hills
        // and water from the seed (more water on a coast), its ground painted from the borrowed map's; no scenery yet
        // (round 438, the owner: "the enemy ai definitely works in the new maps ... they can traverse the new terrain")
        // a battle skirmish's too, with lands=1 (off by default): its land made from its seed on its sector, made
        // afresh each battle ("sk" files), so the arena can play the AI against itself on made land
        // (round 611) a made earth's railways leave this sector's map at the places its neighbours' units come in by
        // (round 642: here, so a procedural map is made knowing them as well as the battle map laying them)
        auto railPlaces = [&]() {
            std::vector<std::array<int, 2>> out;
            if (!playingEarth || playingEarth->rails <= 0 || !warmap::Geo().generated) return out;
            for (const int* nb = warmap::Neighbours(b.sector); *nb >= 0; nb++)
            {
                const int n = *nb;
                if (!(warmap::RouteLinkKind(b.sector, n) & 1) || !railways::Linked(playingEarth->seed, b.sector, n, playingEarth->rails)) continue;
                int x = 0, y = 0;
                if (!s.entryPoint || !s.entryPoint(warmap::EntrySector(b.sector, n), 0, x, y))     // (round 640: a procedural map's own)
                    deploy::EntryPoint(warmap::EntrySector(b.sector, n), s.sector, 0, x, y);
                if (x || y) out.push_back({ x, y });
            }
            return out;
        };
        // (round 647, mapgen=8, docs/PROCEDURAL-MAPS.md phase 2) a procedural map matching its war map lays the earth's
        // own railways (warmap::EarthRailways) where its frame has them, in place of the exits' plan
        bool earthRailMode = false;
        std::vector<railways::Line> earthRailLines;
        std::string madeLand;
        const std::optional<skirmish::Settings>& landSk = BattleSkirmish();     // (round 555: a network skirmish's too)
        const bool skirmishLand = !playingEarth && landSk && landSk->kind == skirmish::Kind::Battle && landSk->lands;
        if ((playingEarth && playingEarth->lands) || skirmishLand)
        {
            const uint64_t landSeed = skirmishLand ? landSk->seed : playingEarth->seed;
            const int landsKind = skirmishLand ? landSk->lands : playingEarth->lands;
            // (round 570, V034-PLAN.md 5.5 / 5.9, mapgrow=) the made map's size: the borrowed map's times mapgrow, or
            // with mapscale=1 (a made earth's) only a sector whose map is smaller than its share, as far as its share;
            // its world kept under 30,000 (the battle map's positions are 16 bits)
            const int grow = std::clamp(skirmishLand ? landSk->mapGrow : playingEarth->mapGrow, 100, 200);
            auto grownSize = [&](const Terrain& src) {
                double k = grow / 100.0;
                if (!skirmishLand && playingEarth->mapScale)
                {
                    const std::vector<double> r = warmap::MapScales(warmap::Geo());
                    const double ratio = size_t(b.sector) < r.size() ? r[size_t(b.sector)] : 0.0;
                    k = ratio > 0.0 && ratio < 1.0 ? std::min(k, std::sqrt(1.0 / ratio)) : 1.0;
                }
                const int64_t cell = src.header[9] ? int64_t(src.header[9]) : 1310982;
                const int most = int((int64_t(30000) << 16) / cell) + 1;
                int w = int(std::lround((src.width - 1) * k)) + 1, h = int(std::lround((src.height - 1) * k)) + 1;
                w = std::clamp(w, src.width, std::max(src.width, most));
                h = std::clamp(h, src.height, std::max(src.height, most));
                return std::pair<int, int>{ w, h };
            };
            // (round 539, V034-PLAN.md 3.4, lands=3) the original's towns moved by the seed, clear of both sides' build
            // sites and the sector's entry points (the same plan for the land and its scenery, from the same files)
            auto townMoves = [&](const Terrain& src, const std::vector<SceneryObject>& list) {
                std::vector<landmaker::TownMove> moves;
                if (landsKind < 3) return moves;
                std::vector<std::pair<int, int>> clear;
                for (int f = 0; f < 2; f++)
                    for (const WarMap::AiSite& a : map->FactionSitesIn(f, b.sector)) clear.push_back({ a.x, a.y });
                for (int previous = 1; previous <= 99; previous++)
                    for (int moveClass : { 0, 5 })
                    {
                        int x = 0, y = 0;
                        deploy::EntryPoint(previous, warmap::LandOf(b.sector), moveClass, x, y);
                        if (x || y) clear.push_back({ x, y });
                    }
                return landmaker::PlanTownMoves(package::SectorSeed(landSeed, b.sector), src, list, clear, 4, true, landsKind >= 4 ? 50 : 0);   // (round 541: lands=4, new villages)
            };
            char file[32];
            std::snprintf(file, sizeof file, skirmishLand ? "sk%02d" : "mv%02d", b.sector);
            const std::string base = std::string("maps\\") + file;
            // (round 640, docs/PROCEDURAL-MAPS.md phase 3) a procedural map matching its war map (landmatch=1): the
            // earth under it, and its ways in on the edges facing each neighbour (every battle, made or not yet)
            procmap::Frame frame;
            std::vector<procmap::Way> ways;
            const warmap::Geography& geo = warmap::Geo();
            if (landsKind == skirmish::ProceduralLands && !skirmishLand && playingEarth->landMatch && geo.generated && !geo.labels.empty())
            {
                const std::string borrowed = name->second.substr(0, name->second.rfind('.'));
                if (auto bc = res.LoadFile("maps\\" + borrowed + ".cls"); bc && bc->size() >= 68)
                {
                    auto s32 = [&](size_t at) { return int32_t(uint32_t((*bc)[at]) | uint32_t((*bc)[at + 1]) << 8 | uint32_t((*bc)[at + 2]) << 16 | uint32_t((*bc)[at + 3]) << 24); };
                    const int bw = s32(0), bh = s32(4);
                    if (bw > 16 && bh > 16)
                    {
                        frame = procmap::FrameOf(geo.labels, geo.relief, geo.width, geo.height, b.sector, double(bw - 1) / double(bh - 1));
                        // (round 644, mapgen=5, phase 2) the earth's rivers under it, worked out once for the earth
                        if ((playingEarth->mapGen ? playingEarth->mapGen : procmap::Version) >= 5)
                        {
                            static std::string riversOf;
                            static warmap::RiverLayer rivers;
                            // (round 656, mapgen=12) with the capital's river through the Humans' home
                            const int capital = (playingEarth->mapGen ? playingEarth->mapGen : procmap::Version) >= 12 ? geo.humanHome : 0;
                            const std::string key = geo.line + "/" + std::to_string(geo.width) + "x" + std::to_string(geo.height) + "/" + std::to_string(capital);
                            if (riversOf != key) { rivers = warmap::RiverFlow(geo, warmap::BattleRiverArea(geo), nullptr, capital); riversOf = key; }
                            procmap::AddRivers(frame, rivers.flow, rivers.down, geo.width, geo.height);
                        }
                        // (round 645, mapgen=6) and its towns and roads
                        if ((playingEarth->mapGen ? playingEarth->mapGen : procmap::Version) >= 6)
                        {
                            const warmap::EarthTowns towns = warmap::TownsOf(geo);
                            std::vector<std::array<int, 3>> places;
                            for (const warmap::EarthPlace& p : towns.places) places.push_back({ p.x, p.y, p.kind });
                            procmap::AddTowns(frame, places, towns.roads, geo.width, geo.height);
                        }
                        // (round 646, mapgen=7) and its land cover
                        if ((playingEarth->mapGen ? playingEarth->mapGen : procmap::Version) >= 7)
                            procmap::AddCover(frame, warmap::CoverOf(geo), geo.width, geo.height);
                        // (round 647, mapgen=8) and its railways, in this map's world units
                        if ((playingEarth->mapGen ? playingEarth->mapGen : procmap::Version) >= 8)
                        {
                            earthRailMode = true;
                            std::vector<std::vector<std::array<double, 2>>> lines;
                            for (const warmap::EarthRailway& r : warmap::RailwaysOf(geo, playingEarth->seed, playingEarth->rails)) lines.push_back(r.points);
                            procmap::AddRails(frame, lines);
                            for (const auto& run : procmap::FrameRailsWorld(frame, bw, bh, s32(36)))
                            {
                                railways::Line l;
                                for (const auto& [x, y] : run) l.points.push_back({ x, y });
                                earthRailLines.push_back(std::move(l));
                            }
                        }
                        std::vector<int> around;
                        for (const int* nb = warmap::Neighbours(b.sector); *nb >= 0; nb++) around.push_back(*nb);
                        ways = procmap::WaysIn(geo.labels, geo.width, geo.height, frame, b.sector, around, bw, bh, s32(36));
                    }
                }
                if (!ways.empty())
                {
                    // by the original neighbour the battle map is given (EntrySector), the first way for it
                    std::map<int, procmap::Way> byPrevious;
                    for (const procmap::Way& w : ways) byPrevious.emplace(warmap::EntrySector(b.sector, w.neighbour), w);
                    s.entryPoint = [byPrevious](int previous, int moveClass, int& x, int& y) {
                        auto it = byPrevious.find(previous);
                        if (it == byPrevious.end()) return false;
                        const bool boat = moveClass == 5 || moveClass == 6;
                        x = boat ? it->second.boatX : it->second.landX;
                        y = boat ? it->second.boatY : it->second.landY;
                        return true;
                    };
                    SDL_Log("Multiverse: sector %d's ways in from the war map: %zu", b.sector, ways.size());
                }
            }
            if (skirmishLand || !res.LoadFile(base + ".cls"))
            {
                // (round 640, docs/PROCEDURAL-MAPS.md, lands=5) the land made wholly from the seed: the borrowed map's
                // size and scale (its entry points and the bases' sites keep their places, kept dry and joined by
                // roads), with landmatch=1 its hills, coast and sea from the war map's own earth under the sector
                if (landsKind == skirmish::ProceduralLands)
                {
                    const std::string borrowed = name->second.substr(0, name->second.rfind('.'));
                    auto cls = res.LoadFile("maps\\" + borrowed + ".cls");
                    auto atm = res.LoadFile("maps\\" + borrowed + ".atm");
                    try
                    {
                        if (!cls || !atm) throw std::runtime_error(borrowed + "'s files not read");
                        const Terrain src = Terrain::Load(*cls, *atm);
                        procmap::Request q;
                        q.seed = package::SectorSeed(landSeed, b.sector);
                        // (round 648, phase 13: "Make this sector again") a sub-seed set for this sector (sectorseed=)
                        if (!skirmishLand)
                            if (const int sub = skirmish::SectorSubSeed(*playingEarth, b.sector))
                            {
                                q.seed = skirmish::WithSubSeed(q.seed, sub);
                                SDL_Log("Multiverse: sector %d's map made again, sub-seed %d", b.sector, sub);
                            }
                        q.width = src.width;
                        q.height = src.height;
                        if (src.header[9]) q.cell = int32_t(src.header[9]);
                        if (src.header[10]) q.rowStep = int32_t(src.header[10]);
                        if (src.header[11]) q.heightScale = int32_t(src.header[11]);
                        q.coastal = !warmap::Landlocked(b.sector);
                        q.frame = frame;
                        if (const int gen = skirmishLand ? landSk->mapGen : playingEarth->mapGen) q.version = gen;   // (round 641: a line's own generator)
                        // (round 642, mapgen=3) the railways the battle map will lay on it (BattleMap::LayMadeRails' own
                        // plan), so its buildings and woods keep off them and the water under them is bridged
                        if (earthRailMode)
                            for (const railways::Line& line : earthRailLines)
                            {
                                std::vector<std::pair<double, double>> pts;
                                for (const auto& pt : line.points) pts.push_back({ pt[0], pt[1] });
                                q.rails.push_back(std::move(pts));
                            }
                        else if (!skirmishLand)
                        {
                            const Landscape here = Landscape::Create(src);
                            const double rw = here.WorldWidth(), rh = double((int64_t(here.Height()) * here.Cell()) >> 16);
                            for (const railways::Line& line : railways::PlanFromPlaces(package::SectorSeed(playingEarth->seed, b.sector), railPlaces(), rw, rh))
                            {
                                std::vector<std::pair<double, double>> pts;
                                for (const auto& pt : line.points) pts.push_back({ pt[0], pt[1] });
                                q.rails.push_back(std::move(pts));
                            }
                        }
                        for (const procmap::Way& w : ways)
                        {
                            q.keepDry.push_back({ w.landX, w.landY, 6 });
                            q.roadEnds.push_back({ w.landX, w.landY });
                            if (q.coastal && w.boat) q.boatEntries.push_back({ w.boatX, w.boatY });
                        }
                        if (ways.empty())
                        for (int previous = 1; previous <= 99; previous++)
                            for (int moveClass : { 0, 5 })
                            {
                                int x = 0, y = 0;
                                deploy::EntryPoint(previous, s.sector, moveClass, x, y);
                                if (!x && !y) continue;
                                if (moveClass == 5) { if (q.coastal) q.boatEntries.push_back({ x, y }); }
                                else { q.keepDry.push_back({ x, y, 6 }); q.roadEnds.push_back({ x, y }); }
                            }
                        for (int f = 0; f < 2; f++)
                        {
                            const std::vector<WarMap::AiSite> sites = map->FactionSitesIn(f, b.sector);
                            for (const WarMap::AiSite& a : sites)
                            {
                                q.keepDry.push_back({ a.x, a.y, 4 });
                                q.sites.push_back({ a.x, a.y, a.type });     // (round 643, mapgen=4: no road across it)
                            }
                            if (!sites.empty()) q.roadEnds.push_back({ sites.front().x, sites.front().y });
                        }
                        // (round 654, mapgen=11) a side's home made as its capital: London's river past the Humans' HQ,
                        // the Grampians' stepped ring under the Martians' (its HQ the capital's site the home's plan has,
                        // FrontEnd's ByLand and WarMap::SkirmishBase; the reach its base's farthest site)
                        if (!skirmishLand)
                            for (int f = 0; f < 2; f++)
                            {
                                if (b.sector != (f == 0 ? geo.humanHome : geo.martianHome)) continue;
                                const std::vector<WarMap::AiSite> sites = map->FactionSitesIn(f, b.sector);
                                if (sites.empty()) continue;
                                const int capitalType = f == 0 ? 278 : 830, post = f == 0 ? 58 : 120;
                                const WarMap::AiSite* hq = &sites.front();
                                for (const WarMap::AiSite& a : sites) if (a.type == capitalType) { hq = &a; break; }
                                if (hq->type != capitalType)
                                    for (const WarMap::AiSite& a : sites) if (a.type == post) { hq = &a; break; }
                                int reach = 0;
                                for (const WarMap::AiSite& a : sites)
                                    if (a.x && a.y) reach = std::max(reach, int(std::lround(std::hypot(double(a.x - hq->x), double(a.y - hq->y)))));
                                q.capital = f + 1;
                                q.capitalX = hq->x;
                                q.capitalY = hq->y;
                                q.capitalReach = reach;
                                SDL_Log("Multiverse: sector %d is the %s' home, made as %s round %d,%d (its base %d world units across)", b.sector,
                                        f == 0 ? "Humans" : "Martians", f == 0 ? "London (a broad river past it)" : "the Grampians (a stepped ring)", hq->x, hq->y, reach * 2);
                            }
                        procmap::Made m = procmap::Make(q);
                        if (m.cls.empty()) throw std::runtime_error("nothing made");
                        char mini[48];
                        std::snprintf(mini, sizeof mini, res.Human() ? "maps\\hmin%02d.spr" : "maps\\mmin%02d.spr", s.sector);
                        if (const IndexedImage* original = res.GetFileImage(mini))
                            res.SetGeneratedImage(base + (res.Human() ? "h.spr" : "m.spr"), procmap::MiniMap(m.land, src, *original));
                        res.SetGeneratedFile("dat\\" + std::string(file) + ".nsb", WriteScenery(m.scenery));
                        SDL_Log("Multiverse: sector %d's procedural battle map made (seed 0x%016llx, %d x %d, %s, looks %d, mapgen %d): %d rivers, %d road cells, %d tree circles, %d joined, %d settlements, %d buildings, %d lamps, %d bridges, %d necks, %d railways, %d railway bridges, %d embankments, %d docks",
                                b.sector, static_cast<unsigned long long>(q.seed), m.land.width, m.land.height, q.frame.Empty() ? "from the seed" : "matching the war map", m.looksIndex, q.version,
                                m.rivers, m.roads, m.trees, m.joined, m.settlements, m.buildings, m.lamps, m.bridges, m.necks, int(q.rails.size()), m.railBridges, m.embankments, m.docks);
                        // (round 650, docs/PROCEDURAL-MAPS.md phase 14) how long it took, and where
                        {
                            std::string stages;
                            for (const auto& [stageName, ms] : m.timings) stages += std::string(stages.empty() ? "" : ", ") + stageName + " " + std::to_string(int(ms + 0.5));
                            SDL_Log("Multiverse: sector %d's map made in %d ms (%s)", b.sector, int(m.totalMs + 0.5), stages.c_str());
                        }
                        for (const auto& [px, py] : m.places) SDL_Log("Multiverse: a settlement at cell %d,%d", px, py);
                        for (const auto& [px, py] : m.docksAt) SDL_Log("Multiverse: docks at cell %d,%d", px, py);
                        // (round 651, a developer's) WOWENGINE_MAPGEN_OUT=<folder>: the made map's files written there too
                        // (<sk|mv>NN.cls, .atm, .nsb), to look at with wowdump's tools
                        if (const char* out = std::getenv("WOWENGINE_MAPGEN_OUT"))
                        {
                            const std::string at = std::string(out) + "/" + file;
                            auto put = [](const std::string& path, const std::vector<uint8_t>& bytes) {
                                if (FILE* fh = std::fopen(path.c_str(), "wb")) { std::fwrite(bytes.data(), 1, bytes.size(), fh); std::fclose(fh); }
                            };
                            put(at + ".cls", m.cls);
                            put(at + ".atm", m.atm);
                            put(at + ".nsb", WriteScenery(m.scenery));
                            SDL_Log("Multiverse: sector %d's map written to %s.*", b.sector, at.c_str());
                        }
                        res.SetGeneratedFile(base + ".cls", std::move(m.cls));
                        res.SetGeneratedFile(base + ".atm", std::move(m.atm));
                    }
                    catch (const std::exception& e) { SDL_Log("Multiverse: sector %d's procedural battle map not made: %s", b.sector, e.what()); }
                }
                else
                {
                    const std::string borrowed = name->second.substr(0, name->second.rfind('.'));
                    auto cls = res.LoadFile("maps\\" + borrowed + ".cls");
                    auto atm = res.LoadFile("maps\\" + borrowed + ".atm");
                    if (cls && atm)
                    {
                        try
                        {
                            const Terrain src = Terrain::Load(*cls, *atm);
                            // (round 376: core/Package's, which the pack for the original game makes them with too)
                            // (round 536) with lands=2, the original's ground kept round its built places (its scenery)
                            std::vector<SceneryObject> built;
                            const bool withScenery = landsKind >= 2;
                            if (withScenery)
                                if (auto nsb = res.LoadFile("dat\\" + std::to_string(s.sector) + ".nsb"))
                                    try { built = wow::LoadScenery(*nsb); } catch (const std::exception&) {}
                            // (round 570) a larger map: the scenery taken out to its scale, the towns where they were
                            const auto [bigW, bigH] = grownSize(src);
                            const bool larger = bigW > src.width || bigH > src.height;
                            if (larger)
                                built = landmaker::ScaledScenery(built, double(bigW - 1) / double(src.width - 1), double(bigH - 1) / double(src.height - 1));
                            const std::vector<landmaker::TownMove> moves = larger ? std::vector<landmaker::TownMove>{} : townMoves(src, built);
                            package::Made m = package::MakeSector(package::SectorSeed(landSeed, b.sector), src,
                                                                  package::WaterFor(warmap::Landlocked(b.sector)), withScenery ? &built : nullptr, &moves,
                                                                  bigW, bigH, netMatch || ini.GetBool("Modern", "Level made railways", true));
                            if (!moves.empty()) SDL_Log("Multiverse: sector %d's towns moved: %d", b.sector, int(moves.size()));
                            const landmaker::Land& made = m.land;
                            res.SetGeneratedFile(base + ".cls", std::move(m.cls));
                            res.SetGeneratedFile(base + ".atm", std::move(m.atm));
                            // its mini-map, from the borrowed one's colours (the side's own: hmin or mmin)
                            char mini[48];
                            std::snprintf(mini, sizeof mini, res.Human() ? "maps\\hmin%02d.spr" : "maps\\mmin%02d.spr", s.sector);
                            if (const IndexedImage* original = res.GetFileImage(mini))
                                res.SetGeneratedImage(base + (res.Human() ? "h.spr" : "m.spr"), landmaker::MakeMiniMap(made, src, *original));
                            SDL_Log("Multiverse: sector %d's battle map made (%d x %d, its ground %s's)", b.sector, made.width, made.height, borrowed.c_str());
                        }
                        catch (const std::exception& e) { SDL_Log("Multiverse: sector %d's battle map not made: %s", b.sector, e.what()); }
                    }
                    else SDL_Log("Multiverse: sector %d's battle map not made: %s's files not read", b.sector, borrowed.c_str());
                }
            }
            if (res.LoadFile(base + ".cls"))
            {
                madeLand = std::string(file) + ".cls";
                s.loadScenery = false;
                // (round 570) a made map larger than its borrowed one: the battle map told its scale, so the war map's
                // places (on the borrowed map's scale) are taken out to it and back
                std::optional<std::pair<int, int>> bornSize;
                {
                    const std::string borrowedName = name->second.substr(0, name->second.rfind('.'));
                    auto mc = res.LoadFile(base + ".cls");
                    auto bc = res.LoadFile("maps\\" + borrowedName + ".cls");
                    if (mc && bc && mc->size() >= 8 && bc->size() >= 8)
                    {
                        auto s32 = [](const std::vector<uint8_t>& d, size_t at) { return int(uint32_t(d[at]) | uint32_t(d[at + 1]) << 8 | uint32_t(d[at + 2]) << 16 | uint32_t(d[at + 3]) << 24); };
                        const int mw = s32(*mc, 0), mh = s32(*mc, 4), bw = s32(*bc, 0), bh = s32(*bc, 4);
                        if (mw > bw && bw > 1 && mh > 1 && bh > 1)
                        {
                            s.scaleX = double(mw - 1) / double(bw - 1);
                            s.scaleY = double(std::max(mh, bh) - 1) / double(bh - 1);
                            bornSize = std::pair<int, int>{ mw, mh };
                            SDL_Log("Multiverse: sector %d's made map %d x %d, its borrowed map %d x %d", b.sector, mw, mh, bw, bh);
                        }
                    }
                }
                // (round 534, V034-PLAN.md 3.4, lands=2) the borrowed map's scenery kept where the made land lets it
                // stand (made again each battle from the two files, so it always matches the land)
                const int lands = landsKind;
                auto madeCls = res.LoadFile(base + ".cls");
                auto madeAtm = res.LoadFile(base + ".atm");
                auto nsb = res.LoadFile("dat\\" + std::to_string(s.sector) + ".nsb");
                if (lands == skirmish::ProceduralLands)
                {
                    // (round 640) its own trees, made with it
                    const std::string sceneryFile = std::string("dat\\") + file + ".nsb";
                    if (res.LoadFile(sceneryFile)) { s.sceneryFile = sceneryFile; s.loadScenery = true; }
                }
                else if (lands >= 2 && madeCls && madeAtm && nsb)
                {
                    try
                    {
                        landmaker::SceneryKept n;
                        // (round 537) with the borrowed map, so what the original stands in its water stays there
                        std::optional<Terrain> borrowedMap;
                        const std::string borrowed = name->second.substr(0, name->second.rfind('.'));
                        if (auto bc = res.LoadFile("maps\\" + borrowed + ".cls"))
                            if (auto ba = res.LoadFile("maps\\" + borrowed + ".atm")) borrowedMap = Terrain::Load(*bc, *ba);
                        std::vector<SceneryObject> list = wow::LoadScenery(*nsb);
                        // (round 570) on a larger made map, the scenery and the borrowed map taken out to its scale
                        if (bornSize && borrowedMap)
                        {
                            list = landmaker::ScaledScenery(list, s.scaleX, s.scaleY);
                            borrowedMap = landmaker::Enlarged(*borrowedMap, bornSize->first, bornSize->second);
                        }
                        // (round 539, lands=3) the towns where the land was made with them
                        else if (borrowedMap)
                        {
                            const std::vector<landmaker::TownMove> moves = townMoves(*borrowedMap, list);
                            if (!moves.empty()) { list = landmaker::MoveScenery(list, moves, *borrowedMap); borrowedMap = landmaker::MovedOriginal(*borrowedMap, moves); }
                        }
                        const std::vector<SceneryObject> kept = landmaker::KeepScenery(Terrain::Load(*madeCls, *madeAtm), list, &n,
                                                                                       borrowedMap ? &*borrowedMap : nullptr);
                        const std::string sceneryFile = std::string("dat\\") + file + ".nsb";
                        res.SetGeneratedFile(sceneryFile, WriteScenery(kept));
                        s.sceneryFile = sceneryFile;
                        s.loadScenery = true;
                        SDL_Log("Multiverse: sector %d's scenery on its made land: %d kept, %d moved, %d left out", b.sector, n.kept, n.moved, n.dropped);
                    }
                    catch (const std::exception& e) { SDL_Log("Multiverse: sector %d's scenery not kept: %s", b.sector, e.what()); }
                }
                if (res.GetFileImage(base + (res.Human() ? "h.spr" : "m.spr"))) s.miniMapFile = base + (res.Human() ? "h.spr" : "m.spr");
            }
        }
        s.mapName = madeLand.empty() ? name->second : madeLand;
        // (round 561, TASKLIST A6b) the road and railway brushes' widths and whether they draw curves
        s.stripWidth[0] = std::clamp(ini.GetInt("Editor", "Road brush width", 16), 4, 64);
        s.stripWidth[1] = std::clamp(ini.GetInt("Editor", "Railway brush width", 14), 4, 64);
        s.stripCurves = ini.GetBool("Editor", "Road brush curves", true);
        // (round 611, TASKLIST A6f, the owner: "generated railways will become a part of the seed, we should also ensure
        // they actually flow from battlemap to battlemap as if they were connected") a made earth's rails=: each land
        // link of this sector's the seed gives a railway leaves its map at the point the units from that neighbour come
        // in by, and the neighbour's map has its end facing this one the same way
        if (earthRailMode)
        {
            // (round 647, mapgen=8) the earth's own, as the procedural map was made knowing them
            s.madeRailLines = earthRailLines;
            s.railSeed = package::SectorSeed(playingEarth->seed, b.sector);
            if (auto m8 = sectorMaps.find(8); m8 != sectorMaps.end()) s.railSourceMap = m8->second;
            if (!earthRailLines.empty()) SDL_Log("Multiverse: sector %d's %zu railways from the earth's", b.sector, earthRailLines.size());
        }
        else if (playingEarth && playingEarth->rails > 0 && warmap::Geo().generated)
        {
            for (auto [x, y] : railPlaces())
            {
                if (s.scaleX > 0) x = int(std::lround(x * s.scaleX));
                if (s.scaleY > 0) y = int(std::lround(y * s.scaleY));
                s.railExits.push_back({ x, y });
            }
            s.railSeed = package::SectorSeed(playingEarth->seed, b.sector);
            if (auto m8 = sectorMaps.find(8); m8 != sectorMaps.end()) s.railSourceMap = m8->second;
            if (!s.railExits.empty()) SDL_Log("Multiverse: sector %d's railways toward %zu neighbours", b.sector, s.railExits.size());
        }
        s.stripCurvesChanged = [this](bool on) { ini.SetBool("Editor", "Road brush curves", on); };
        s.walkKeyHeld = [this](int gameKey) { return WalkKeyHeld(gameKey); };     // (round 632)
        // (round 561) a battle skirmish's roads and railways: from its seed line, and back into it as they're drawn
        if (skirmishActive && skirmishActive->kind == skirmish::Kind::Battle)
            s.roadsEdited = [this](const std::string& roads) {
                if (!skirmishActive) return;
                skirmishActive->roads = roads;
                if (skirmishLast) skirmishLast->roads = roads;
                KeepSkirmishChoices(*skirmishActive);
            };
        if (const std::optional<skirmish::Settings>& rk = BattleSkirmish(); rk && rk->kind == skirmish::Kind::Battle) s.roads = rk->roads;
        // (round 373, the battle map editor) the sector's ground as edited, kept beside the game's save as
        // <save>.groundNN (its heights, then its ATM)
        if (playingSlot >= SaveSlot::First && playingSlot <= SaveSlot::Max && !netMatch)
        {
            char tail[16];
            std::snprintf(tail, sizeof tail, ".ground%02d", b.sector);
            const std::filesystem::path ground = SlotFile(playingSlot).string() + tail;
            std::error_code ec;
            if (std::filesystem::exists(ground, ec)) s.groundEdits = ReadFileBytes(ground);
            s.groundEdited = [this, ground](const std::vector<uint8_t>& heights, const std::vector<uint8_t>& atm, const std::vector<uint8_t>& tail) {
                std::vector<uint8_t> all = heights;
                all.insert(all.end(), atm.begin(), atm.end());
                all.insert(all.end(), tail.begin(), tail.end());     // (round 409) the clone brush's strokes
                WriteSaveFile(ground, all);
            };
            // (round 487, V034-PLAN.md 1.9) the scenery the editor placed here, <save>.sceneryNN
            std::snprintf(tail, sizeof tail, ".scenery%02d", b.sector);
            const std::filesystem::path scenery = SlotFile(playingSlot).string() + tail;
            if (std::filesystem::exists(scenery, ec))
            {
                const std::vector<uint8_t> text = ReadFileBytes(scenery);
                s.placedScenery = ParsePlacedScenery(std::string_view(reinterpret_cast<const char*>(text.data()), text.size()));
            }
            s.sceneryPlaced = [this, scenery](const std::vector<PlacedObject>& placed) {
                const std::string text = PlacedSceneryText(placed);
                WriteSaveFile(scenery, std::vector<uint8_t>(text.begin(), text.end()));
            };
        }
        if (WarMap* wm = ActiveWarMap())
        {
            const WarMap::DamageLayer& d = wm->Damage(b.sector);
            s.damageWidth = d.width;
            s.damageHeight = d.height;
            s.damage = d.grid;
        }
        s.damageDivisor = ini.GetInt("BattleMap", "Damage reduction divisor", 500);
        // (a network match: the battle's own tick count, which both machines share; the frame counter runs on
        // through the menus and the briefing, more on one than the other)
        s.frame = netMatch ? nullptr : &frames;
        s.network = netMatch != nullptr;
        s.viewOther = netMatch ? !netMatch->host : map->ViewingOther();    // (update 310: the editor's side)
        s.hotseat = !netMatch && map->Hotseat();
        s.editor = !netMatch && map->Editing();
        // (round 411, TASKLIST A3) the sector's build sites, both factions', for the editor's markers (I)
        if (s.editor)
            for (int f = 0; f < 2; f++)
                for (const WarMap::AiSite& a : map->FactionSitesIn(f, b.sector)) s.sites.push_back({ a.type, a.x, a.y, f });
        s.sideSwap = !netMatch && !networkGame && ini.GetInt("Modern", "Side swap", 0) > 0;
        // (update 335, docs/MODES.md "The lock-down list" 1) the cheats a skirmish's battle is played with: written into
        // its record, and a replay plays with the record's, whatever is typed now
        bool noFog = cheats.noFog, shym = cheats.shym, mat = Mat();
        if (skirmishActive && !netMatch)
        {
            if (skirmishReplay)
            {
                noFog = (skirmishReplayCheats & 1) != 0; shym = (skirmishReplayCheats & 2) != 0; mat = (skirmishReplayCheats & 4) != 0;
                if (skirmishReplayCheats) SDL_Log("Skirmish: replayed with the record's cheats (%s%s%s)", noFog ? " no-fog" : "", shym ? " clear-damage" : "", mat ? " mat" : "");
            }
            else skirmishCheats = (noFog ? 1 : 0) | (shym ? 2 : 0) | (cheats.mat ? 4 : 0);
        }
        s.fogEnabled = ini.GetInt("BattleMap", "EnableFogOfWar", 1) != 0 && !noFog;   // 0x434744
        s.clearDamage = shym;               // byte_4D25A0, cleared once it's used (0x405059)
        cheats.shym = false;
        s.fogDarkness = ini.GetFloat("BattleMap", "Fog darkness", 0.7f);
        s.fogReturnRate = ini.GetInt("BattleMap", "Fog return rate", 5);
        s.fogUpdateFreq = ini.GetInt("BattleMap", "Fog update freq", 15);
        s.fogSmooth = ini.GetInt("BattleMap", "Fog smooth index", 128);
        s.fogDropoff = ini.GetInt("BattleMap", "Fog vert dropoff", 3);
        s.fogDamageDelta = ini.GetInt("BattleMap", "Fog damage delta", 0);
        s.fogDamageRadius = ini.GetInt("BattleMap", "Fog vert damage radius", 16);
        // (MODERN, update 249: "Bridges stay broken") the sector's bridges down from earlier battles
        if (WarMap* map = ActiveWarMap())
            for (const WarMap::BrokenBridge& b : map->BrokenBridges(map->BattleSector())) s.brokenBridges.push_back({ b.x, b.y, b.hours > 0 });
        // (round 606, core/Station.h) [Modern] "Railway stations": the railways' stations (not in network matches)
        s.railwayStations = !netMatch && ini.GetBool("Modern", "Railway stations", true);
        s.stationsByRule = !netMatch && ini.GetBool("Modern", "Stations on every railway", false);     // (round 611)
        s.levelRails = netMatch || ini.GetBool("Modern", "Level made railways", true);                // (round 614; on in network matches, both alike)
        // (round 581, "Scenery stays destroyed") and its scenery fallen in them
        if (WarMap* map = ActiveWarMap(); map && map->SceneryStaysDestroyed())
        {
            s.sceneryStays = true;
            for (const WarMap::FallenPiece& f : map->FallenScenery(map->BattleSector())) s.fallenScenery.push_back({ f.type, f.x, f.y });
        }
        s.hours = b.hours;
        // 0x40B030: with the curtains cheat on (byte_4D1279) and [Game] "Time Of Day" not 0, that hour lights the map
        int lightHour = int(b.hours) % 24;
        if (const int forced = ini.GetInt("Game", "Time Of Day", 0); Mat() && forced != 0) lightHour = forced;
        if (auto d = dayTimes.find(lightHour); d != dayTimes.end()) s.dayTime = &d->second;
        // MODERN FIX (update 261, the owner): the land's and nature's shade digit from this sector's own Martian
        // infestation. The game takes it from dword_4F7430 as the battle before left it (0x43981C sets it after the
        // tables are chosen), so the first battle after starting, at a base full of Martian buildings, had the
        // unspoilt land and its red weed drawn green, and every sector had the last battle's.
        // The Martian Civil War's Resistance (update 261): in a sector it holds the weed still grows (the burnt roll
        // goes by the count) but the land and the nature are drawn unspoilt: green growth, not red weed.
        {
            int infestation = map->MartianInfestation(b.sector, map->PlayersHuman());
            if (map->CampaignKind() == Campaign::MartianCivilWar)
            {
                const int holder = map->SectorOwner(b.sector);      // 0 the player's side, 1 the other's
                const bool playerResistance = !(map->CampaignFlagsWord() & CampaignFlags::OtherSide);
                if (holder != 2 && (holder == 0) == playerResistance) infestation = 0;
            }
            s.shadeClass = Landscape::ShadeClass(infestation);
        }
        // (the simulation's faction, the players' side's: the host's in a network match; the screen's own looks
        // go by res.Human())
        s.human = map->PlayersHuman();
        s.quickCancelTimeout = ini.GetInt("Tweak", "Quick Cancel Timeout", 5);
        s.enemyCount = map->MartianInfestation(b.sector, map->PlayersHuman());
        // (a paused match's look at a sector takes nothing from the war map, update 283)
        s.visit = netMatch && netMatch->visiting;
        s.pod = s.visit ? false : map->TakePod(b.sector);
        s.loadScenery = s.loadScenery && ini.GetBool("Debug", "Load scenery", true);    // (round 372: none on a made land)
        s.units = &map->Units();
        s.otherUnits = &map->Units(false);
        s.build = map;          // building on the battle map: the war map's factories (it stays behind the battle)
        // MODERN (docs/TEXTURES.md): the texture pack, with Enhanced assets on (--no-loose keeps it off)
        // (update 264) a custom campaign's reskins (its folder, laid out as TEXTURES) over the pack, Enhanced assets
        // or not: they're the campaign's own look
        const TexturePack* pack = res.EnhancedAssets() || !modFolders.empty() ? Textures() : nullptr;     // (round 366: a mod's too)
        if (activeCustom)
            if (auto folder = activeCustom->Reskins())
            {
                if (!campaignPack || campaignPackRoot != *folder)
                {
                    campaignPack.emplace();
                    campaignPackRoot = *folder;
                    if (campaignPack->Open(*folder))
                        SDL_Log("Custom campaign's reskins: %zu pictures and %zu models in %s", campaignPack->Count(), campaignPack->ModelCount(), folder->string().c_str());
                }
                if (!campaignPack->Empty())
                {
                    campaignPack->SetFallback(pack);
                    pack = &*campaignPack;
                }
            }
        if (pack)
        {
            s.textures = pack;
            s.textureFolders = textures::Folders(res.GTypes(), map->Units());
        }
        s.six = &wofTypes;
        s.lights = &lightTypes;
        s.moveCosts = &moveCosts;
        s.moveSlopes = &moveSlopes;
        s.weapons = &weaponData;
        // MODERN FIX: the lights are always on unless the original Display Settings are asked for (see DisplaySettings)
        s.showLights = !ini.GetBool("Modern", "Original Display Settings", false) || ini.GetBool("Options", "Show lights", true);
        s.showShadows = ini.GetBool("Options", "Show vehicle shadows", true);
        s.wofBrightness = ini.GetFloat("Game", "WOF Brightness", 2.5f);
        s.zoomerSpeed = ini.GetFloat("Tweak", "Battlemap Zoomer Speed", 2.5f);
        s.lookScale = ini.GetFloat("Tweak", "Audible radius multiplier", 1.0f);
        // "Game Frequency" is a registry value at the game key's root (0x401770 -> 0x411810 / 0x4119A0, default 30),
        // which the registry redirect keeps in the ini's root section, [Main]
        s.gameFrequency = std::max(1, ini.GetInt("Main", "Game Frequency", 30));
        s.waterTwinkles = ini.GetInt("Tweak", "Water twinkles per frame", 20);
        s.isoBrightness = ini.GetFloat("Game", "ISO Brightness", 0.5f);
        s.showSmoke = ini.GetBool("Options", "Show Smoke & particles", true);
        s.stickyPopup = ini.GetBool("Modern", "Sticky popup menus", false);   // a modern option (docs/MODERN.md)
        s.selectionKeys = ini.GetBool("Modern", "Selection keys", true);       // the same
        // (round 572) a replay of a battle begun with the computer on both sides (a demo battle taken over: its record's
        // "ai both") begins so too, the take in its orders
        const bool bothAi = arena || (skirmishReplay && replayBothAi);
        s.aiSides = bothAi && !netMatch ? 3 : 2;     // (update 329, docs/ARENA.md: both sides the original's AI)
        if (!arena && !netMatch && map && map->FullSwap() && map->ViewingOther()) s.aiSides = 1;   // (round 560: the full swap)
        // (update 341) the computer player's depth: 0 the original's; the arena's own for each side
        s.aiDepth[1] = netMatch ? 0 : std::clamp(ini.GetInt("Modern", "Computer player depth", 0), 0, 10);
        if (bothAi) { s.aiDepth[0] = arena ? arenaDepth[0] : 0; s.aiDepth[1] = arena ? arenaDepth[1] : 0; }
        s.walkAbout = ini.GetBool("Modern", "Walk about", false);     // (update 326, docs/WALKABOUT.md)
        s.walkDrawing = std::clamp(ini.GetInt("Modern", "Walk about drawing", 3), 0, 3);     // (rounds 545-547)
        // (round 551, V034-PLAN.md 4.4) [Modern] "Watch in 3D": 0 never (the default), 1 the demo battles, 2 the
        // replays, 3 both, opened in the 3D view from above with the camera following the fighting
        {
            const int watch = std::clamp(ini.GetInt("Modern", "Watch in 3D", 0), 0, 3);
            s.watch3D = ((watch & 1) && demo) || ((watch & 2) && !replayFile.empty());
        }
        // (round 551, the owner) [Modern] "Replay clock" (on): a replay's speed set as the war map clock's; [Modern]
        // "Hide the HUD": 0 never (the default), 1 in the replays and demo battles, 2 in every battle (F9 either way)
        s.replayClock = ini.GetBool("Modern", "Replay clock", true);
        if (WarMap* map = ActiveWarMap()) for (int i = 0; i < 6; i++) s.date[i] = map->Game().dateTime[i];
        {
            const int hide = std::clamp(ini.GetInt("Modern", "Hide the HUD", 0), 0, 2);
            s.hideHud = hide == 2 || (hide == 1 && (demo || !replayFile.empty()));
        }
        s.groupIcons = std::clamp(ini.GetInt("Modern", "Group icons", 0), 0, 2);              // (round 571)
        s.healthRow = std::clamp(ini.GetInt("Modern", "Health boxes a row", 5), 0, 10);       // (round 594)
        s.rideView = std::clamp(ini.GetInt("Modern", "Ride view", 0), 0, 1);                  // (round 549)
        // (round 587, V034-PLAN.md 4.6) RideCameras.ini: a mod's own (read only), else the game folder's (made when first written)
        s.rideCamerasOn = ini.GetBool("Modern", "Ride cameras", true);
        {
            s.rideCamerasOwn = true;
            std::optional<std::filesystem::path> found;
            for (const std::filesystem::path& overlay : files.Overlays())
                if (auto f = GameFiles::ResolveIn(overlay, "RideCameras.ini"))
                {
                    std::error_code ec;
                    s.rideCamerasOwn = std::filesystem::equivalent(overlay, files.Root(), ec);
                    found = f;
                    break;
                }
            if (!found) found = GameFiles::ResolveIn(files.Root(), "RideCameras.ini");
            const std::u8string u8 = (found ? *found : files.Root() / "RideCameras.ini").u8string();
            s.rideCameras.assign(u8.begin(), u8.end());
        }
        s.hudLayout = std::clamp(ini.GetInt("Modern", "Martian HUD layout", 0), 0, 8);
        s.hudSight = std::clamp(ini.GetInt("Modern", "Martian HUD sight", 1), 0, 2);
        s.placeHologram = ini.GetBool("Modern", "Placement hologram", false);     // (round 497, docs/MODERN.md)
        // (update 331, PLAN I10; update 336: the game's own where it has them, frontend/Colours.cpp)
        s.hueHumans = Hue(0);
        s.hueMartians = Hue(1);
        s.hueCivilOther = Hue(2);
        s.bridgeControl = BridgeControl();     // the same (update 246; 249 with the orders)
        s.keepBases = ini.GetBool("Modern", "Enemy bases outlast their HQ", false);   // the same (update 266)
        s.mat = mat;        // the developers' flag (docs/ODDITIES.md; a replay's from its record)
        s.groups = map->BattleGroups(b.sector);
        // (round 573, V034-PLAN.md 5.10) carried units aboard their carriers in the battle (not in a skirmish's,
        // whose record doesn't hold the carriers' rules)
        if (const warmap::CarryRules cr = map->CarryingNow(); ini.GetBool("Modern", "Carried in battle", true) && !BattleSkirmish())
        {
            s.carriers = warmap::CarrierTable(cr, true);      // (round 575: the carrier table; round 576: each side's,
            s.otherCarriers = warmap::CarrierTable(cr, false);    // by its research grades, and its drop chance)
            s.dropChance[0] = warmap::DropChance(cr, true);
            s.dropChance[1] = warmap::DropChance(cr, false);
        }
        // (round 574) a skirmish battle's from its seed line (carry=F:B), so its record replays it
        if (const auto& bs = BattleSkirmish(); bs && bs->kind == skirmish::Kind::Battle)
        {
            // (only the base game's two: the seed line holds their loads, nothing of the ini's table)
            warmap::CarryRules sr;
            sr.fliers = bs->carryFliers > 0, sr.flierLoad = bs->carryFliers;
            sr.boats = bs->carryBoats > 0, sr.boatLoad = bs->carryBoats;
            s.carriers = s.otherCarriers = warmap::CarrierTable(sr);
        }
        s.carryHold = ini.GetBool("Modern", "Loaded carriers hold fire", true);
        s.riderModels = ini.GetBool("Modern", "Riders drawn", true);     // (round 580)
        if (BattleSkirmish()) s.carryHold = true;      // (round 574: a skirmish's battle as its record replays it)
        // (round 552, V034-PLAN.md 5.1) a battle skirmish's sides=3 or 4: the computer's attacking unit objects (those
        // that came from a sector, when the base isn't the computer's) dealt out in turn among sides 1 to sides-1, each
        // added side coming in by another of the sector's entry points (the original's table) than the first's, when
        // the sector has one. A base of the computer's isn't split (a base for each side is 5.2's)
        // (round 554, V034-PLAN.md 5.2) bases=: each group its side's, deployed round its side's base
        // (round 555) a network skirmish's too: side 1 the other player's, sides 2-3 bots on both machines
        const std::optional<skirmish::Settings>& sk = BattleSkirmish();
        const bool basesBattle = sk && sk->kind == skirmish::Kind::Battle && sk->bases >= 2;
        // (round 556, V034-PLAN.md 5.3) bots=own: each computer side its own computer player
        s.botsOwn = sk && sk->kind == skirmish::Kind::Battle && sk->bots;
        if (basesBattle)
        {
            int dealt[4] = {};
            for (BattleGroup& g : s.groups)
            {
                const int side = map->SkirmishSideOf(g.ref);
                if (side < 0 || (side == 0) != g.Players()) continue;
                g.side = side;
                int x = 0, y = 0;
                if (g.list / 2 == 0 && map->SkirmishHome(side, x, y)) { g.startX = x; g.startY = y; }
                dealt[side]++;
            }
            SDL_Log("Skirmish: %d bases on the battle map (groups: %d, %d, %d, %d)", sk->bases, dealt[0], dealt[1], dealt[2], dealt[3]);
        }
        if (sk && sk->kind == skirmish::Kind::Battle && sk->sides > 2 &&
            (basesBattle || map->SectorOwner(b.sector) != 1))
        {
            // (round 555) a network match's bots: the computer player on both machines for sides 2-3 only
            s.networkBots = netMatch != nullptr;
            const int sides = sk->sides;
            if (!basesBattle)
            {
            std::vector<int> ways = deploy::EntriesInto(warmap::Geo().generated ? 0 : b.sector);
            int k = 0, first = 0;
            for (const BattleGroup& g : s.groups) if (!g.Players() && g.list / 2 == 0 && g.previous) { first = g.previous; break; }
            std::erase(ways, first);
            for (BattleGroup& g : s.groups)
            {
                if (g.Players() || g.list / 2 != 0 || !g.previous) continue;
                g.side = 1 + k++ % (sides - 1);
                if (g.side >= 2 && !ways.empty()) g.enterFrom = ways[size_t(g.side - 2) % ways.size()];
            }
            SDL_Log("Skirmish: %d sides on the battle map (%d of the computer's unit objects dealt out, %zu other ways in)", sides, k, ways.size());
            }
            // (round 553) teams=: each side's team, a digit a side; the player's and the first computer side kept apart
            const std::string& t = sk->teams;
            if (t.size() >= 2 && t[0] != t[1])
            {
                for (size_t i = 0; i < t.size() && i < 4; i++) s.teams[i] = t[i] - '0';
                // a side not named its own team, apart from the named ones
                for (size_t i = t.size(); i < 4; i++) s.teams[i] = 4 + int(i);
                std::string line;
                for (int i = 0; i < sides; i++)
                {
                    std::vector<int> with;
                    for (int j = 0; j < sides; j++) if (j != i && s.teams[j] == s.teams[i]) with.push_back(j);
                    if (i == 0 || !with.empty()) { line += " side " + std::to_string(i) + (with.empty() ? " alone" : " with"); for (int j : with) line += " " + std::to_string(j); line += ";"; }
                }
                SDL_Log("Skirmish: the teams (teams=%s):%s", t.c_str(), line.c_str());
            }
            else if (!t.empty()) SDL_Log("Skirmish: teams=%s not taken (the player's side and the first computer side must be apart)", t.c_str());
        }
        s.hueSides[0] = ini.GetInt("Colours", "Hue third side", 120);
        s.hueSides[1] = ini.GetInt("Colours", "Hue fourth side", 240);
        for (const WarMap::ReinforcementSource& r : map->ReinforcementSources()) s.sources.push_back({ r.sector, r.players, r.hq });
        s.hasRoom = [this](bool land, int sector, int count, bool players) { WarMap* wm = ActiveWarMap(); return !wm || wm->HasRoom(land, sector, count, players); };
        // the owner as a faction (0x43CA30): the side being played, the other, or no one
        const int owner = map->SectorOwner(b.sector), played = map->PlayersHuman() ? 0 : 1;
        s.ownerFaction = owner == 2 ? 2 : owner == 0 ? played : 1 - played;
        s.noBuildBorder = ini.GetInt("Tweak", "No-build border width (vertices)", 16);
        s.maxSlope = ini.GetInt("Tweak", "Max Slope For Building On", 6);
        s.isoColRadMul = ini.GetFloat("Tweak", "ISO obj col rad mul", 0.66f);
        s.vehicles.maxAcc = ini.GetFloat("Vehicles", "maxAcc", 1.0f);
        s.vehicles.targAccWeight = ini.GetFloat("Vehicles", "targAccWeight", 0.003f);
        s.vehicles.targAccMax = ini.GetFloat("Vehicles", "targAccMax", 0.15f);
        s.vehicles.arrivalRadius = ini.GetFloat("Vehicles", "arrivalRadius", 1.5f);
        s.vehicles.speedCostDivisor = ini.GetFloat("Vehicles", "speedCostDivisor", 25.0f);
        s.vehicles.separationAccWeight = ini.GetFloat("Vehicles", "separationAccWeight", 0.2f);
        s.vehicles.separationAccMax = ini.GetFloat("Vehicles", "separationAccMax", 0.1f);
        s.vehicles.velMatchAccWeight = ini.GetFloat("Vehicles", "velMatchAccWeight", 0.08f);
        s.vehicles.velMatchAccMax = ini.GetFloat("Vehicles", "velMatchAccMax", 0.03f);
        s.vehicles.avoidanceAccWeight = ini.GetFloat("Vehicles", "avoidanceAccWeight", 0.15f);
        s.vehicles.avoidanceAccMax = ini.GetFloat("Vehicles", "avoidanceAccMax", 0.1f);
        s.vehicles.brakingAccWeight = ini.GetFloat("Vehicles", "brakingAccWeight", 0.1f);
        s.vehicles.brakingAccMax = ini.GetFloat("Vehicles", "brakingAccMax", 0.2f);
        s.vehicles.collisionCheckDist = ini.GetFloat("Vehicles", "collisionCheckDist", 0.5f);
        s.vehicles.attributeAccWeight = ini.GetFloat("Vehicles", "attributeAccWeight", 0.3f);
        s.vehicles.attributeAccMax = ini.GetFloat("Vehicles", "attributeAccMax", 0.2f);
        s.vehicles.arrivalAccWeight = ini.GetFloat("Vehicles", "arrivalAccWeight", 0.33f);
        s.vehicles.arrivalAccMax = ini.GetFloat("Vehicles", "arrivalAccMax", 0.2f);
        s.vehicles.attractAccWeight = ini.GetFloat("Vehicles", "attractAccWeight", 0.001f);
        s.vehicles.attractAccMax = ini.GetFloat("Vehicles", "attractAccMax", 0.1f);
        s.vehicles.startTurnRate = ini.GetInt("Vehicles", "startTurnRate", 12);
        s.vehicles.turnAnimRate = ini.GetFloat("Vehicles", "turnAnimRate", 0.02f);
        s.zMapRes = ini.GetInt("System", "ZMapRes", 400);
        s.infoPageLevel = ini.GetInt("Colours", "Info Page Text", 15);
        s.boxDetailLevel = ini.GetInt("Colours", "Messagebox Detail", 21);
        s.sound = &sound;
        s.armour.visRadMul = ini.GetFloat("Tweak", "VisRadMul", 1.5f);   // 0x4373D0 (flt_4F706C), record 32
        s.armour.scenery = ini.GetFloat("Tweak", "Scenery Armour Modifier", 1.2f);
        s.armour.humanFriend = ini.GetFloat("Tweak", "HumanFriend Armour Modifier", 1.8f);
        s.armour.humanEnemy = ini.GetFloat("Tweak", "HumanEnemy Armour Modifier", 1.8f) * DifficultyFactor();
        s.armour.martianFriend = ini.GetFloat("Tweak", "MartianFriend Armour Modifier", 1.8f);
        s.armour.martianEnemy = ini.GetFloat("Tweak", "MartianEnemy Armour Modifier", 1.8f) * DifficultyFactor();
        if (netMatch) MatchSides(s.armour, netMatch->setup.options.sides, false);        // (round 609)
        // (update 310: each side's research by the side, whichever the view: the editor switches the view, and a
        // civil war match's joining player had the sides' research the wrong way round by side)
        s.researchDone = [this](bool side, int index) {
            WarMap* wm = ActiveWarMap();
            if (!wm) return false;
            Research* r = wm->SideResearch(side == wm->PlayersHuman());
            if (!r || index < 0 || size_t(index) >= r->Items().size()) return false;
            return r->Items()[size_t(index)].state == 2;
        };
        s.researchMultiplier = [this](bool side, int type) {
            WarMap* wm = ActiveWarMap();
            Research* r = wm ? wm->SideResearch(side == wm->PlayersHuman()) : nullptr;
            return r ? r->Multiplier(type) : 1.0f;
        };
        // MODERN (the civil wars): research by side, as both sides are one faction
        s.civilWar = IsCivilWar(map->CampaignKind());
        if (s.civilWar) s.otherHome = map->OtherHome();     // (update 261: the side the player chose)
        // (round 511) the homes moved (a skirmish's homes=, a made earth's own): the battle that ends the war is there
        else if (map->OtherHome() != (map->PlayersHuman() ? 3 : 30)) s.otherHome = map->OtherHome();
        s.researchDoneBySide = [this](bool players, int index) {
            WarMap* wm = ActiveWarMap();
            Research* r = wm ? wm->SideResearch(players) : nullptr;
            if (!r || index < 0 || size_t(index) >= r->Items().size()) return false;
            return r->Items()[size_t(index)].state == 2;
        };
        s.researchMultiplierBySide = [this](bool players, int type) {
            WarMap* wm = ActiveWarMap();
            Research* r = wm ? wm->SideResearch(players) : nullptr;
            return r ? r->Multiplier(type) : 1.0f;
        };
        if (std::getenv("WOWENGINE_RESEARCH_LOG"))      // (round 555, a developer's: the multipliers each machine fights with)
            for (int t : { 0x256, 0x257, 0x259, 0x25C, 0x25D, 0x266, 0x27B, 0x27C, 0x27F })
                SDL_Log("Research multiplier %X: Human %.3f, Martian %.3f", t, double(s.researchMultiplier(true, t)), double(s.researchMultiplier(false, t)));
        if (s.zMapRes < 1) s.zMapRes = 400;
        for (const Mode& mode : Modes) if (mode.w == sizedW && mode.h == sizedH) { s.viewW = mode.w; s.viewH = mode.h; }
        try
        {
            auto battle = std::make_unique<BattleMap>(res, s);
            playUndo.clear(); playRedo.clear();     // (round 482) a battle fought isn't taken back
            SDL_Log("Battle map: sector %d, %s, hour %d, view at %d,%d", s.sector, s.mapName.c_str(), int(b.hours) % 24, battle->ScrollX(), battle->ScrollY());
            return battle;
        }
        catch (const std::exception& e)
        {
            SDL_Log("battle map: %s", e.what());
            return nullptr;
        }
    }

    bool FrontEnd::StartBattleMap()
    {
        WarMap* map = ActiveWarMap();
        if (!map) return false;
        std::unique_ptr<BattleMap> battle = std::move(pendingBattle);
        if (!battle) battle = BuildBattleMap();
        if (!battle) return false;
        // 0x41B360 (from EnterBattleMap 0x439EB4): the briefing sound faded out over 120 ticks (0x464EB0, 0x78)
        sound.FadeOut(briefingSound, 120);
        briefingSound = 0;
        // (update 309, docs/SKIRMISH.md "Records") a skirmish's battle records its orders, or plays a record back
        if (skirmishActive && !netMatch)
        {
            if (skirmishReplay)
            {
                battle->PlayBack(*skirmishReplay, skirmishReplaySums, skirmishReplayEndTick, skirmishReplayEndCommand);
                // (round 578) the replay's keys said, as a demo's are
                if (!demo && ini.GetBool("Modern", "Join replays", true))
                {
                    demoLines = { res.String(enginetext::RjHint) };
                    replayNote = true;
                    replayNoteTicks = 0;
                    demoTakenAt = skirmishRecord.size();
                }
            }
            else { skirmishRecord.clear(); skirmishSums.clear(); skirmishEndTick = -1; skirmishEndCommand = 0; skirmishBothAi = arena; battle->RecordTo(&skirmishRecord, &skirmishSums); }
        }
        battle->Begin();
        Show(std::move(battle));
        BattleMusicStep();      // 0x439DBE: 0x813C to the battle's view as the battle map is entered
        return true;
    }

    // The battle map's music step (0x4861E0, on 0x813C): with [Sound\Volume] "CD" on (byte dword_4B8A88), a
    // track still playing is stopped (0x412960) and it looks again in 10 seconds; else the next of tracks 4 and 5
    // (dword_4D0118, the index dword_4D0124 from 1, so 4 first) is played if it's over 10 seconds long, and the
    // next step comes at its end (its seconds x "Game Frequency" ticks), or in 10 seconds if it isn't. With the
    // CD off nothing happens, and no step is posted again (0x4862B0).
    void FrontEnd::BattleMusicStep()
    {
        constexpr int TenSeconds = 10 * 30;
        Crumb("battle map: the music step (a track stopped or started)");
        battleMusicTimer = -1;
        if (!ini.GetBool(SoundSection, "CD", true)) return;
        if (demo && !ini.GetBool("Modern", "Demo battle music", true)) { music.Stop(); return; }   // (round 560)
        // MODERN FIX (update 328, the owner: "the music is supposed to play during skirmishes and battles on the battle
        // map throughout"): a track still playing is left to play, and the step comes back as it ends; entering the
        // battle map moves on to the battle's own tracks at once. The original's hold (below) is kept behind
        // [Modern] "Music holds as the original" = 1. (The music can always be turned off: Sound, the music box.)
        if (!ini.GetBool("Modern", "Music holds as the original", false))
        {
            cdHeld = false;
            const bool battleTrackOn = music.Playing() && !music.Finished() && (music.Track() == 4 || music.Track() == 5);
            if (battleTrackOn)
            {
                const uint32_t left = music.LengthMs() > music.PositionMs() ? music.LengthMs() - music.PositionMs() : 0;
                battleMusicTimer = int(left / 1000 + 1) * 30;
                SDL_Log("Music: track %d plays on (%u seconds left)", music.Track(), unsigned(left / 1000));
                return;
            }
            if (music.Playing() && !music.Finished()) music.Stop();     // (the war map's, or the briefing's: the battle's now)
        }
        // (the drive's position not at a track's start: a track playing, or one stopped part way, cdHeld)
        else if ((music.Playing() && !music.Finished()) || cdHeld) { music.Stop(); cdHeld = true; battleMusicTimer = TenSeconds; return; }
        static constexpr int Tracks[2] = { 4, 5 };
        battleTrack = (battleTrack + 1) % 2;
        const int track = Tracks[battleTrack];
        char name[64];
        std::snprintf(name, sizeof(name), "Music-%s\\%02d Track%02d.wav", res.Human() ? "Human" : "Martian", track, track);
        auto path = Music::Find(files, name);     // (round 367: a mod's OGG or MP3 too)
        // (a track of 10 seconds or less posts no step again, 0x4862..., as the war map's 0x41B11A)
        battleMusicTimer = -1;
        if (path && music.PlayFile(*path) && music.LengthMs() / 1000 > 10)
        {
            music.SetTrack(track);
            SDL_Log("Playing track %d for %u seconds", track, unsigned(music.LengthMs() / 1000));
            // the track's length as the drive gives it, minutes and seconds + 1 (0x413DF0), in updates
            battleMusicTimer = (int(music.LengthMs() / 1000) + 1) * 30;
        }
    }

    void FrontEnd::SetChecksumLog(const std::string& path)
    {
        if (checksumLog) std::fclose(checksumLog);
        checksumLog = std::fopen(path.c_str(), "w");
    }

    WarMap* FrontEnd::ActiveWarMap() const
    {
        if (screen && screen->Id() == WarMap::Id) return static_cast<WarMap*>(screen.get());
        return static_cast<WarMap*>(warMap.get());
    }

    void FrontEnd::WarMapSounds(WarMap& map)
    {
        if (musicTimer > 0 && --musicTimer == 0) MusicStep();
        // the information page's speech (0x4A41C2 / 0x4A40FE): started 15 updates after the page, faded over 30 as
        // the page goes
        if (map.TakeInfoSpeechFade() && infoSpeech) { sound.FadeOut(infoSpeech, 30); infoSpeech = 0; }
        if (const int id = map.TakeInfoSpeechStart()) infoSpeech = sound.Play(id);
        // the clock (0x41F860, on each change of speed): a Human clock ticks only while stopped (0x1A2, looping,
        // faded out over 15 ticks once it runs again); a Martian one has a sound for every speed (0x1A1 + speed,
        // the old one faded over 5 ticks and the new one faded in over 5)
        int speed = map.Speed();
        if (speed == clockSpeed) return;
        clockSpeed = speed;
        if (res.Human())
        {
            if (speed) { sound.FadeOut(clockSound, 15); clockSound = 0; }
            else if (!sound.Active(clockSound)) clockSound = sound.Play(0x1A2);
        }
        else
        {
            sound.FadeOut(clockSound, 5);
            clockSound = sound.Play(0x1A1 + speed);
            sound.FadeIn(clockSound, 5);
        }
    }

    // (round 615) a track playing, whichever it is, plays on: the timer set to bring the step back as it ends
    bool FrontEnd::MusicPlaysOn(int& timer)
    {
        // (round 616: its own setting, not "Music holds as the original", which WoW Engine's options off turn on)
        if (!ini.GetBool(SoundSection, "CD", true) || !ini.GetBool("WoW Engine", "Music plays on past the menus", true)) return false;
        if (!music.Playing() || music.Finished() || music.Paused()) return false;
        const uint32_t left = music.LengthMs() > music.PositionMs() ? music.LengthMs() - music.PositionMs() : 0;
        timer = int(left / 1000 + 1) * 30;
        SDL_Log("Music: track %d plays on past the menu (%u seconds left)", music.Track(), unsigned(left / 1000));
        return true;
    }

    void FrontEnd::MusicStep()
    {
        Crumb("war map: the music step (a track stopped or started)");
        // the ambient sound from the last step fades out over 60 ticks
        sound.FadeOut(warAmbient, 60);
        warAmbient = 0;
        constexpr int TenSeconds = 10 * 30;
        if (ini.GetBool(SoundSection, "CD", true))
        {
            // MODERN FIX (update 328, as the battle map's above): a war map track still playing is left to play
            if (!ini.GetBool("Modern", "Music holds as the original", false))
            {
                cdHeld = false;
                if (music.Playing() && !music.Finished() && (music.Track() == 2 || music.Track() == 3))
                {
                    const uint32_t left = music.LengthMs() > music.PositionMs() ? music.LengthMs() - music.PositionMs() : 0;
                    musicTimer = int(left / 1000 + 1) * 30;
                    SDL_Log("Music: track %d plays on (%u seconds left)", music.Track(), unsigned(left / 1000));
                    return;
                }
                if (music.Playing() && !music.Finished()) music.Stop();
            }
            // still playing (the CD player's music, say): stop it and look again in 10 seconds
            // (the drive's position not at a track's start: a track playing, or one stopped part way, cdHeld)
            else if ((music.Playing() && !music.Finished()) || cdHeld) { music.Stop(); cdHeld = true; musicTimer = TenSeconds; return; }
            static constexpr int Tracks[2] = { 2, 3 };  // ArgList 0x4B9DD8
            musicTrack = (musicTrack + 1) % 2;
            int track = Tracks[musicTrack];
            char name[64];
            std::snprintf(name, sizeof(name), "Music-%s\\%02d Track%02d.wav", res.Human() ? "Human" : "Martian", track, track);
            auto path = Music::Find(files, name);     // (round 367: a mod's OGG or MP3 too)
            if (path && music.PlayFile(*path) && music.LengthMs() / 1000 > 10)
            {
                music.SetTrack(track);
                SDL_Log("Playing track %d for %u seconds", track, unsigned(music.LengthMs() / 1000));
                musicTimer = (int(music.LengthMs() / 1000) + 1) * 30;   // (0x413DF0's minutes and seconds + 1)
                return;
            }
            musicTimer = -1;    // (10 seconds or less, or none: no step is posted again, 0x41B11A)
            return;
        }
        warAmbient = sound.Play(0xFD + random::ViewRand() % 3);   // (the view's stream: N0.2)
        sound.FadeIn(warAmbient, 60);
        musicTimer = TenSeconds;
    }

    // 0x41B210 ("Fading up briefing sound over 1 second"): every sound fades out over 30 ticks, the ambient sound
    // goes, the CD stops and its position is reset (0x412C00, 0x412940), the view gets 0x6E, and the briefing sound
    // 0x18E starts at the mouse, faded in over 60 ticks (dword_4E9B84). The war map's music waits until it's back.
    void FrontEnd::BriefingTransition()
    {
        if (screen && screen->Id() == WarMap::Id) warMap.reset(screen.release());
        sound.FadeOutAll(30);
        warAmbient = clockSound = 0;
        music.Stop();
        ResetCdPosition();      // (0x41B269 / 0x41B26E)
        inBattle = true;
        briefingSound = sound.Play(0x18E);
        sound.FadeIn(briefingSound, 60);
    }

    BattleColours FrontEnd::BattleColoursFromIni() const
    {
        BattleColours c;
        c.sectorName = ini.GetInt("Colours", "Briefing Sector Name", c.sectorName);
        c.heading = ini.GetInt("Colours", "Briefing Heading", c.heading);
        c.detail = ini.GetInt("Colours", "Briefing Detail", c.detail);
        return c;
    }

    void FrontEnd::StopWarMapSounds()
    {
        if (musicTimer >= 0) music.Stop();
        musicTimer = -1;
        sound.FadeOut(warAmbient, 0);
        sound.FadeOut(clockSound, 0);
        warAmbient = clockSound = 0;
        clockSpeed = -1;
    }

    // (round 424, the owner: "if people play on Christmas day ... a santa hat or two ... on the main menus and pause
    // menus ... per time zone local") the seasonal touches: by the computer's own local date, so it's Christmas Day
    // wherever the player is; WOWENGINE_DATE=MM-DD stands in for the date to try one. The first of what could become
    // a day's touch for every day of the year (TASKLIST).
    std::string FrontEnd::SeasonToday() const
    {
        // (round 627, the owner: "just strip that ini option altogether, heck its one day a year, it doesnt need to be an
        // ini option") always on: round 424's [Modern] "Seasonal touches" (off by default) is gone, taken out of the ini
        // by settingstable::Retired
        int month = 0, day = 0;
        if (const char* forced = std::getenv("WOWENGINE_DATE"); forced && std::sscanf(forced, "%d-%d", &month, &day) == 2) {}
        else
        {
            const std::time_t now = std::time(nullptr);
            std::tm local{};
#ifdef _WIN32
            localtime_s(&local, &now);
#else
            localtime_r(&now, &local);
#endif
            month = local.tm_mon + 1;
            day = local.tm_mday;
        }
        if (const seasons::Day* d = seasons::Find(month, day))
        {
            if (season.empty()) SDL_Log("Seasonal touches: %02d-%02d, %s", month, day, d->touch);
            seasonDay = d;
            return d->touch;
        }
        seasonDay = nullptr;
        return {};
    }

    // A Santa hat, 18 x 15 at each of its pixels scale x scale, drawn with its brim's middle at (x, y), mirrored for
    // the right-hand one
    static void DrawSantaHat(Canvas& canvas, int x, int y, bool mirror, int scale = 2)
    {
        static const char* const Hat[] = {
            "..............ww..",
            ".............wWWw.",
            "...........rRwWWw.",
            ".........rRRR.ww..",
            ".......rRRRRR.....",
            "......RRRRRRr.....",
            ".....RRRRRRRr.....",
            "....rRRRRRRRR.....",
            "...rRRRRRRRRRr....",
            "..rRRRRRRRRRRR....",
            "..RRRRRRRRRRRRr...",
            ".wWWWWWWWWWWWWWw..",
            "wWWWWWWWWWWWWWWWw.",
            "wWWWWWWWWWWWWWWWw.",
            ".wwwwwwwwwwwwwww..",
        };
        const int h = int(std::size(Hat)), w = 18;
        uint32_t* px = canvas.Pixels();
        const int cw = canvas.Width(), ch = canvas.Height();
        for (int r = 0; r < h; r++)
            for (int c = 0; c < w; c++)
            {
                const char k = Hat[r][mirror ? w - 1 - c : c];
                uint32_t colour = 0;
                switch (k)
                {
                case 'R': colour = 0xFFC8202A; break;
                case 'r': colour = 0xFF8A1218; break;
                case 'W': colour = 0xFFF6F6F2; break;
                case 'w': colour = 0xFFC8C8C4; break;
                default: continue;
                }
                for (int dy = 0; dy < scale; dy++)
                    for (int dx = 0; dx < scale; dx++)
                    {
                        const int sx = canvas.OriginX() + x + (c - w / 2) * scale + dx, sy = canvas.OriginY() + y + (r - h + 3) * scale + dy;
                        if (sx >= 0 && sy >= 0 && sx < cw && sy < ch) px[size_t(sy) * size_t(cw) + size_t(sx)] = colour;
                    }
            }
    }

    void FrontEnd::DrawSeason(Canvas& canvas) const
    {
        const uint64_t now = SDL_GetTicks();
        if (seasonChecked == 0 || now - seasonChecked > 60000) { season = SeasonToday(); seasonChecked = now ? now : 1; }
        if (season.empty() || !dynamic_cast<const Menu*>(screen.get())) return;
        Rect top{};
        if (!screen->TopButton(top)) return;
        if (season == "christmas")
        {
            // two hats on the menu's top button, one at each corner, tipped outwards
            DrawSantaHat(canvas, top.x + 12, top.y + 3, false);
            DrawSantaHat(canvas, top.x + top.w - 12, top.y + 3, true);
        }
        // the day's cheer, a line of the side's own, loose over the picture under the menu's bottom button (above it
        // if there's no room), in the engine's language
        if (seasonDay)
        {
            const Button* last = screen->BottomButton();
            const Rect bottom = last ? last->rect : top;
            const int side = res.Human() ? 0 : 1;
            const int language = std::clamp(res.EngineLanguage(), 0, 4);
            const std::string text = enginetext::Latin1(seasonDay->cheer[side][language]);
            int y = bottom.y + bottom.h + 10;
            if (y + 20 > 480) y = top.y - 34;
            const Rect box{ 0, y, 640, 20 };
            // in the menu's own lettering (its buttons' font and shade), so it reads on either side's pictures
            canvas.DrawString(last && last->font ? last->font : 0x6F, text, box, TextCentreX | TextCentreY, last ? last->level : 0);
        }
    }

    void FrontEnd::Draw(Canvas& canvas) const
    {
        canvas.Clear(0);
        canvas.SetOrigin(0, 0);
        pictureW = canvas.Width();
        pictureH = canvas.Height();
        if (!screen) return;
        // the war map's menus are drawn over the map
        if (battleMap && !screen->Background()) battleMap->Draw(canvas);
        else if (warMap && !screen->Background()) warMap->Draw(canvas);
        // the background from the picture's top left, at its own size (the one made for the view size, if any);
        // everything else from the screen's 0, 0, which is the middle 640 x 480 of a larger picture
        int ox = 0, oy = 0;
        Origin(ox, oy);
        // (a background no larger than 640 x 480 is the game's own, drawn for controls at fixed places: it goes
        // in the middle with them)
        if (screen->Background())
        {
            const IndexedImage* back = res.GetFrame(screen->Background(), 0);
            const bool own = back && back->width <= 640 && back->height <= 480;
            canvas.DrawSprite(screen->Background(), 0, own ? ox : 0, own ? oy : 0);
        }
        int mx = 0, my = 0, mw = 0, mh = 0;
        if (MenuArea(mx, my, mw, mh))
        {
            // MODERN ("Menu scale"): the part of the picture the menu covers, with the menu laid on it at 640 x 480
            // and scaled up (frontend/PanelLayer.h), so its see-through parts mix with what is under them
            const int pw = canvas.Width();
            menuPart.resize(size_t(mw) * size_t(mh));
            for (int y = 0; y < mh; y++)
                std::copy_n(canvas.Pixels() + size_t(my + y) * size_t(pw) + size_t(mx), mw, menuPart.data() + size_t(y) * size_t(mw));
            int lw = 640, room = 480;
            MenuLayer(mw, mh, lw, room);     // (round 465: taller with Longer menu pages; 506: the window for an editor)
            Screen::room = EditorWhole(screen.get()) ? Rect{ -(lw - 640) / 2, -(room - 480) / 2, lw, room } : Rect{ 0, 0, 640, 480 };
            LayPanels(menuPart.data(), mw, mh, lw, room, menuUnder, menuOver, [&](uint32_t* pixels, int w, int h) {
                Canvas layer(pixels, w, h, res);
                layer.SetOrigin((lw - 640) / 2, (room - 480) / 2);
                screen->Draw(layer);
                DrawSeason(layer);
                DrawMenuEditor(layer);      // (round 586)
                DrawTooltip(layer);
            });
            for (int y = 0; y < mh; y++)
                std::copy_n(menuPart.data() + size_t(y) * size_t(mw), mw, canvas.Pixels() + size_t(my + y) * size_t(pw) + size_t(mx));
        }
        else
        {
            Screen::room = Rect{ 0, 0, 640, 480 };
            canvas.SetOrigin(ox, oy);
            screen->Draw(canvas);
            DrawSeason(canvas);
            DrawMenuEditor(canvas);         // (round 586)
            const bool onMap = screen->Id() == WarMap::Id || screen->Id() == BattleMap::Id;
            int pw = canvas.Width(), ph = canvas.Height();
            if (onMap) PanelSize(canvas.Width(), canvas.Height(), pw, ph);
            if (tip && onMap && (pw != canvas.Width() || ph != canvas.Height()))
            {
                // MODERN (update 232): the maps' tool tips (a sector's name, a counter's, the panels' buttons') are
                // laid on with the maps' panels, at the HUD scale, where the mouse is in the panels' space
                canvas.SetOrigin(0, 0);
                const int tx = int(int64_t(tip->x) * pw / canvas.Width()), ty = int(int64_t(tip->y) * ph / canvas.Height());
                LayPanels(canvas.Pixels(), canvas.Width(), canvas.Height(), pw, ph, menuUnder, menuOver, [&](uint32_t* pixels, int w, int h) {
                    Canvas layer(pixels, w, h, res);
                    DrawTooltip(layer, tx, ty);
                });
            }
            else DrawTooltip(canvas);
        }
        canvas.SetOrigin(0, 0);
        DrawNetOverlay(canvas);     // (MODERN, update 282: a network match's lines over the game)
        // (bigBlack is 640 x 480: on a larger picture it is laid side by side until the picture is covered)
        if (overlay)
            if (const IndexedImage* black = res.GetFrame(0x5C, 0); black && black->width > 0 && black->height > 0)
                for (int y = 0; y < canvas.Height(); y += black->height)
                    for (int x = 0; x < canvas.Width(); x += black->width)
                        canvas.DrawSprite(0x5C, 0, x, y, 0, overlay == 1 ? Canvas::Blend::Translucent : Canvas::Blend::Opaque);
        // the pointer at its own size where the mouse is on the picture (a scaled menu's screen point is elsewhere)
        // (round 616, the owner: "when opening or closing the pause menu the mouse cursor moves position from where
        // it was to bottom right") the screen's point is worked out again from the mouse on the picture, so a screen
        // just shown (a menu centred over the map, or the map back from it) has the pointer where the mouse is,
        // not where the last screen's point would put it
        int cx = mouseX, cy = mouseY;
        if (pointerX >= 0) { cx = pointerX; cy = pointerY; ToScreen(cx, cy); canvas.SetOrigin(pointerX - cx, pointerY - cy); }
        else if (MenuArea(mx, my, mw, mh)) canvas.SetOrigin(pointerX - mouseX, pointerY - mouseY);
        else canvas.SetOrigin(ox, oy);
        DrawCursor(canvas, cx, cy);
        canvas.SetOrigin(0, 0);
        ColourVisionPass(canvas);   // (round 403: last, so it reaches everything drawn)
    }

    // (round 403, the owner: "a basic colour blindness pass ... accessibility should be the aim") [Modern] "Colour
    // vision": the whole picture corrected for a kind of colour blindness (daltonised: the colours a viewer can't tell
    // apart, from a simulation of what they see, moved into ones they can), after everything is drawn, so every
    // screen, palette, mod and overlay is reached and nothing can keep a colour from it. Normal leaves it as it is.
    void FrontEnd::ColourVisionPass(Canvas& canvas) const
    {
        const std::string& kind = DrawSettings().colourVision;
        // each kind's simulation in RGB (Vienot et al.), then the correction I + M (I - S), M moving the lost
        // difference into the channels left
        static const double Sim[3][9] = {
            { 0.56667, 0.43333, 0, 0.55833, 0.44167, 0, 0, 0.24167, 0.75833 },     // protanopia
            { 0.625, 0.375, 0, 0.7, 0.3, 0, 0, 0.3, 0.7 },                         // deuteranopia
            { 0.95, 0.05, 0, 0, 0.43333, 0.56667, 0, 0.475, 0.525 } };             // tritanopia
        static const double Shift[9] = { 0, 0, 0, 0.7, 1, 0, 0.7, 0, 1 };
        const int which = kind == "Protanopia" ? 0 : kind == "Deuteranopia" ? 1 : kind == "Tritanopia" ? 2 : -1;
        if (which < 0) return;
        double C[9];
        for (int r = 0; r < 3; r++)
            for (int c = 0; c < 3; c++)
            {
                double v = r == c ? 1.0 : 0.0;
                for (int k = 0; k < 3; k++) v += Shift[r * 3 + k] * ((k == c ? 1.0 : 0.0) - Sim[which][k * 3 + c]);
                C[r * 3 + c] = v;
            }
        int M[9];
        for (int i = 0; i < 9; i++) M[i] = int(C[i] * 256.0 + (C[i] < 0 ? -0.5 : 0.5));
        uint32_t* px = canvas.Pixels();
        const size_t n = size_t(canvas.Width()) * size_t(canvas.Height());
        for (size_t i = 0; i < n; i++)
        {
            const uint32_t p = px[i];
            const int r = int((p >> 16) & 0xFF), g = int((p >> 8) & 0xFF), b = int(p & 0xFF);
            const int nr = std::clamp((M[0] * r + M[1] * g + M[2] * b) >> 8, 0, 255);
            const int ng = std::clamp((M[3] * r + M[4] * g + M[5] * b) >> 8, 0, 255);
            const int nb = std::clamp((M[6] * r + M[7] * g + M[8] * b) >> 8, 0, 255);
            px[i] = (p & 0xFF000000u) | (uint32_t(nr) << 16) | (uint32_t(ng) << 8) | uint32_t(nb);
        }
    }

    // (round 431, the performance review: settings read every frame, each a lock and a search) kept, and read again
    // only when a setting has changed (Settings::Generation)
    const FrontEnd::FrameSettings& FrontEnd::DrawSettings() const
    {
        if (frameSettings.generation != ini.Generation() + 1)
        {
            frameSettings.generation = ini.Generation() + 1;
            frameSettings.colourVision = ini.GetString("Modern", "Colour vision", "Normal");
            frameSettings.menuScale = std::clamp(ini.GetInt("Modern", "Menu scale", 100), 100, 300);
            frameSettings.hudScale = std::clamp(ini.GetInt("Modern", "HUD scale", 100), 50, 300);
            frameSettings.hudLayout = std::clamp(ini.GetInt("Modern", "HUD layout", 0), 0, 3);     // (round 502)
            frameSettings.menuLayout = std::clamp(ini.GetInt("Modern", "Menu layout", 0), 0, 3);   // (round 504)
            frameSettings.editorWhole = ini.GetBool("Editor", "Full window", false);              // (round 506)
            // (round 505, core/HudPieces.h) each HUD piece moved by hand: the mods' layout.txt (the first mod's last,
            // so it's the one that stays), then the player's [Layout], which wins
            frameSettings.hudOffsets = {};
            for (auto folder = modFolders.rbegin(); folder != modFolders.rend(); ++folder)
            {
                std::ifstream in(*folder / "layout.txt", std::ios::binary);
                if (!in) continue;
                std::stringstream text;
                text << in.rdbuf();
                hud::Apply(frameSettings.hudOffsets, text.str());
            }
            // ("0 0", the written default, is no move: it leaves a mod's as it is)
            for (int i = 0; i < hud::PieceCount; i++)
            {
                hud::Offsets one;
                if (hud::Set(one, hud::Names[i], ini.GetString("Layout", hud::Names[i], "")) && (one.dx[size_t(i)] || one.dy[size_t(i)]))
                    hud::Set(frameSettings.hudOffsets, hud::Names[i], ini.GetString("Layout", hud::Names[i], ""));
            }
        }
        return frameSettings;
    }

    int FrontEnd::MenuRoom(const char* list, bool menu) const
    {
        // (round 506) an editor's list in an editor filling the window: as tall as the window; the AI and OJD editors'
        // lists, new to the rows a page, grow only then (Longer menu pages leaves them as they were)
        const bool whole = list && EditorList(list) && DrawSettings().editorWhole;
        const bool newList = list && (std::string_view(list) == "AI editor" || std::string_view(list) == "OJD editor");
        // (round 602, the owner: "I thought it was supposed to only split them into pages if it was required for the given
        // resolution?") a menu's own rows (menu: its pages and the room it's drawn in) take the screen's room with [Menu
        // pages] "Only when needed" (1), Longer menu pages or not; lists keep to Longer menu pages
        const bool menuRoom = menu && ini.GetBool("Menu pages", "Only when needed", true);
        if (!whole && !menuRoom && (newList || !ini.GetBool("Modern", "Longer menu pages", false))) return 480;
        int w = 0, h = 0;
        ViewSize(w, h);         // (the size the picture is made at: menus are laid out before it's drawn)
        const int fit = std::min(w * 100 / 640, h * 100 / 480);
        const int p = std::max(100, std::min(std::clamp(ini.GetInt("Modern", "Menu scale", 100), 100, 300), fit));
        int room = std::max(480, h * 100 / p);
        // (round 466, the owner: "set limits to menu lengths as well, such that we dont run over the backdrop lamp")
        // [Menu pages] "Room": the tallest the menus grow, in their own pixels (0 or under 480: as tall as the screen)
        // (round 467) a mod's backdrop gives its own clear band: mod.txt "menu room", under the player's own
        int most = 0;
        // (round 468) one list's own room first ("Keys room"; a mod's "keys room"): each screen's backdrop its own
        if (list)
        {
            most = ini.GetInt("Menu pages", (std::string(list) + " room").c_str(), 0);
            std::string key = std::string(list) + " room";
            for (char& c : key) c = char(std::tolower((unsigned char)c));
            if (most <= 0) most = ModNumber(key).value_or(0);
        }
        if (most <= 0) most = ini.GetInt("Menu pages", "Room", 0);
        if (most <= 0) most = ModNumber("menu room").value_or(0);
        if (most >= 480) room = std::min(room, most);
        return room;
    }

    int FrontEnd::PageRows(int base, const char* list) const
    {
        int rowH = 0;
        for (int plate : { 0x38, 0x43, 0x3B })
            if (const IndexedImage* f = res.GetFrame(plate, 0)) rowH = std::max(rowH, f->height);
        if (rowH <= 0) rowH = 24;
        int rows = base + std::max(0, (MenuRoom(list) - 480) / rowH);
        // (round 466) the caps: the list's own, else every list's (0: none)
        int cap = list ? ini.GetInt("Menu pages", (std::string(list) + " rows").c_str(), 0) : 0;
        if (cap <= 0) cap = ini.GetInt("Menu pages", "Rows", 0);
        // (round 467) else a mod's own (mod.txt "saves rows", "menu rows"): the player's settings come first
        if (cap <= 0 && list)
        {
            std::string key = std::string(list) + " rows";
            for (char& c : key) c = char(std::tolower((unsigned char)c));
            cap = ModNumber(key).value_or(0);
        }
        if (cap <= 0) cap = ModNumber("menu rows").value_or(0);
        if (cap > 0) rows = std::min(rows, cap);
        return std::max(1, rows);
    }

    std::optional<int> FrontEnd::ModNumber(const std::string& key) const
    {
        if (!modNumbers)
        {
            modNumbers.emplace();
            for (const auto& folder : modFolders)
            {
                std::ifstream in(folder / "mod.txt", std::ios::binary);
                std::string line;
                while (std::getline(in, line))
                {
                    const size_t eq = line.find('=');
                    if (eq == std::string::npos) continue;
                    std::string k = line.substr(0, eq);
                    while (!k.empty() && (k.back() == ' ' || k.back() == '\t')) k.pop_back();
                    while (!k.empty() && (k.front() == ' ' || k.front() == '\t')) k.erase(k.begin());
                    for (char& c : k) c = char(std::tolower((unsigned char)c));
                    const std::string v = line.substr(eq + 1);
                    if (v.find_first_of("0123456789") == std::string::npos) continue;
                    modNumbers->emplace(k, std::atoi(v.c_str()));      // (emplace: the first mod's stays)
                }
            }
        }
        const auto it = modNumbers->find(key);
        if (it == modNumbers->end()) return std::nullopt;
        return it->second;
    }

    bool FrontEnd::EditorScreen(int id)
    {
        // the save editor's menus (0x9026-0x902D), the war map editor's (0x9040-0x9049), the earth editor's (0x9054-
        // 0x9065, 0x906B-0x906F), an object's (0x9068-0x9069), the battle editor's place menu (0x9071-0x9072), the
        // Editors list (0x907F), Unit records, AI tables and Texts (0x908D-0x9098), the AI and OJD editors
        // (0x9099-0x90A0)
        return (id >= 0x9026 && id <= 0x902D) || (id >= 0x9040 && id <= 0x9049) || (id >= 0x9054 && id <= 0x9065) || id == 0x9068 || id == 0x9069
            || (id >= 0x906B && id <= 0x906F) || id == 0x9071 || id == 0x9072 || id == 0x907F || (id >= 0x908D && id <= 0x90A0);
    }

    bool FrontEnd::EditorList(const char* list)
    {
        for (const char* name : { "Save editor", "Units", "Research", "Seed keys", "AI editor", "OJD editor" })
            if (std::string_view(list) == name) return true;
        return false;
    }

    bool FrontEnd::EditorWhole(const Screen* s) const
    {
        return s && DrawSettings().editorWhole && EditorScreen(s->Id()) && dynamic_cast<const Menu*>(s);
    }

    void FrontEnd::MenuLayer(int mw, int mh, int& lw, int& lh) const
    {
        if (EditorWhole(screen.get()))
        {
            // the window in the menu's pixels at the scale the menu is drawn (mw: the window's width)
            const int fit = std::min(pictureW * 100 / 640, pictureH * 100 / 480);
            const int p = std::max(100, std::min(DrawSettings().menuScale, fit));
            lw = std::max(640, mw * 100 / p);
            lh = std::max(480, mh * 100 / p);
            return;
        }
        lw = 640;
        lh = std::max(480, mh * 480 / std::max(1, 480 * mw / 640));    // (round 465) the room's height
    }

    bool FrontEnd::MenuArea(int& x, int& y, int& w, int& h) const
    {
        if (!dynamic_cast<const Menu*>(screen.get())) return false;
        const int percent = DrawSettings().menuScale;
        // no larger than the picture
        const int fit = std::min(pictureW * 100 / 640, pictureH * 100 / 480);
        // (round 506) an editor filling the window: the whole picture, at any Menu scale (100: drawn as it is)
        if (EditorWhole(screen.get()) && pictureW >= 640 && pictureH >= 480)
        {
            x = y = 0;
            w = pictureW;
            h = pictureH;
            return true;
        }
        const int p = std::min(percent, fit);
        if (p <= 100) return false;
        w = 640 * p / 100;
        h = std::min(pictureH, MenuRoom(nullptr, true) * p / 100);      // (round 465: taller with "Longer menu pages")
        x = (pictureW - w) / 2;
        y = (pictureH - h) / 2;
        return true;
    }

    void FrontEnd::ToScreen(int& x, int& y) const
    {
        int mx = 0, my = 0, mw = 0, mh = 0;
        if (MenuArea(mx, my, mw, mh))
        {
            // the picture's pixel to the menu's, the middle of the one it was scaled from
            int lw = 640, room = 480;
            MenuLayer(mw, mh, lw, room);
            x = int((int64_t(x - mx) * lw) / mw - (x < mx ? 1 : 0)) - (lw - 640) / 2;
            y = int((int64_t(y - my) * room) / mh - (y < my ? 1 : 0)) - (room - 480) / 2;
            return;
        }
        int ox = 0, oy = 0;
        Origin(ox, oy);
        x -= ox;
        y -= oy;
    }

    namespace
    {
        // a screen that is still drawn at 640 x 480 and scaled by the window: the movies. The maps' views are
        // the view size.
        bool SmallPicture(const Screen* screen)
        {
            return screen && screen->Id() == MovieScreen::Id;
        }
    }

    void FrontEnd::ViewSize(int& width, int& height) const
    {
        width = 640;
        height = 480;
        if (SmallPicture(screen.get()))
        {
            const MovieScreen* movie = static_cast<const MovieScreen*>(screen.get());
            width = movie->PictureW();
            height = movie->PictureH();
            return;
        }
        const std::string size = ini.GetString("Screen", "Size", "640,480");
        int w = std::atoi(size.c_str()), h = 0;
        if (auto comma = size.find(','); comma != std::string::npos) h = std::atoi(size.c_str() + comma + 1);
        for (const Mode& mode : Modes)
            if (mode.w == w && mode.h == h) { width = w; height = h; break; }
    }

    // MODERN: the battle's view. The picture is the view size; the land is drawn at the zoom (each step 1.25 times:
    // closer draws less of it, further more) and the panels at the HUD scale ([Modern] "HUD scale", a percentage),
    // each then scaled to the picture (BattleMap::SetView). The land's view is never less than half the picture
    // nor more than twice it, nor more than the land; the panels' space never less than 640 x 480, which they
    // are made for.
    void FrontEnd::BattleView(const BattleMap& battle, int zoom, int w, int h, int& landW, int& landH, int& panelW, int& panelH) const
    {
        landW = panelW = w;
        landH = panelH = h;
        if (zoom)
        {
            const double f = std::pow(1.25, -zoom);
            const int lw = int(w * f + 0.5) & ~1, lh = int(h * f + 0.5) & ~1;
            if (lw >= w / 2 && lh >= h / 2 && lw <= w * 2 && lh <= h * 2 && lw <= battle.WorldW() - 2 && lh <= battle.WorldH() - 2) { landW = lw; landH = lh; }
        }
        PanelSize(w, h, panelW, panelH);
    }

    // MODERN: the space the maps' panels are laid out in, the picture's size over the HUD scale
    void FrontEnd::PanelSize(int w, int h, int& panelW, int& panelH) const
    {
        panelW = w;
        panelH = h;
        const int percent = DrawSettings().hudScale;
        if (percent == 100) return;
        const int pw = (w * 100 / percent) & ~1, ph = (h * 100 / percent) & ~1;
        if (pw >= 640 && ph >= 480) { panelW = pw; panelH = ph; return; }
        // as large as the panels' 640 x 480 allows, the picture's shape kept
        const double most = std::min(w / 640.0, h / 480.0);
        if (most > 1.0) { panelW = int(w / most + 0.5) & ~1; panelH = int(h / most + 0.5) & ~1; }
    }

    void FrontEnd::ZoomBattle(int steps)
    {
        if (!screen || screen->Id() != BattleMap::Id || !ini.GetBool("Modern", "Battle zoom", true)) return;
        if (!steps) { battleZoom = 0; return; }
        // a step is taken only if its view is allowed (BattleView leaves the land's view alone when it isn't)
        const BattleMap& battle = *static_cast<const BattleMap*>(screen.get());
        int w = 640, h = 480;
        ViewSize(w, h);
        const int next = battleZoom + (steps > 0 ? 1 : -1);
        int lw = 0, lh = 0, pw = 0, ph = 0;
        BattleView(battle, next, w, h, lw, lh, pw, ph);
        if (next == 0 || lw != w) battleZoom = next;
    }

    // (round 631, the owner: "5 worthwhile adding a zoom there as well") the war map's view at the zoom: each step
    // 1.25 times, the view never less than half the picture nor more than twice it, nor more than the map's picture
    // (a Multiverse earth's own), so there's never black around it. [Modern] "War map zoom".
    void FrontEnd::WarView(const WarMap& map, int zoom, int w, int h, int& landW, int& landH) const
    {
        landW = w;
        landH = h;
        if (!zoom) return;
        const double f = std::pow(1.25, -zoom);
        const int lw = int(w * f + 0.5) & ~1, lh = int(h * f + 0.5) & ~1;
        if (lw >= w / 2 && lh >= h / 2 && lw <= w * 2 && lh <= h * 2 && lw <= map.MapPictureW() && lh <= map.MapPictureH()) { landW = lw; landH = lh; }
    }

    void FrontEnd::ZoomWar(int steps)
    {
        const WarMap* map = screen ? dynamic_cast<const WarMap*>(screen.get()) : nullptr;
        if (!map || !ini.GetBool("Modern", "War map zoom", true)) return;
        if (!steps) { warZoom = 0; return; }
        int w = 640, h = 480;
        ViewSize(w, h);
        const int next = warZoom + (steps > 0 ? 1 : -1);
        int lw = 0, lh = 0;
        WarView(*map, next, w, h, lw, lh);
        if (next == 0 || lw != w) warZoom = next;
    }

    // MODERN (docs/MODERN.md "Key bindings"): the keys of the two maps can be changed in WoWRevived.ini's [Keys], an
    // entry for each action with the key's name ("Up", "Backspace", "F1", "R", "="; SDL's names). The game's
    // key for an action is what the map itself answers to, so a binding is a translation: the key set for an
    // action arrives as the game's key for it, and the game's key, once its action has another, as nothing
    // (unless another action has been given it).
    int FrontEnd::BoundKey(int key, int group) const { return BoundKey(key, group, {}); }

    // (round 632) walk about's held keys follow [Keys] too: a key is down that the walk's bindings turn into gameKey
    // (the game key itself unless it has been given away, and any key set for its action). (Round 633) Held is what
    // "Every key" makes of the keys and buttons held, so a mouse's or a pad's button held counts as well
    bool FrontEnd::WalkKeyHeld(int gameKey) const
    {
        if (KeyHeld(gameKey) && BoundKey(gameKey, KeysWalk) == gameKey) return true;
        for (const KeyAction& a : KeyActions(KeysWalk))
        {
            if (a.key != gameKey) continue;
            const std::string name = ini.GetString("Keys", a.name, "");
            if (name.empty()) continue;
            const int set = input::KeyFromName(name);
            if (set && set != gameKey && KeyHeld(set)) return true;
        }
        return false;
    }

    // (round 633) the keys and buttons held, as they were pressed (main.cpp tells each press and letting go)
    void FrontEnd::NoteHeld(int key, bool down)
    {
        const auto at = std::find(held.begin(), held.end(), key);
        if (down && at == held.end()) held.push_back(key);
        else if (!down && at != held.end()) held.erase(at);
    }

    bool FrontEnd::KeyHeld(int gameKey) const
    {
        for (int k : held) if (BoundKey(k, KeysEvery) == gameKey) return true;
        return false;
    }

    int FrontEnd::BoundKey(int key, int group, std::initializer_list<int> only) const
    {
        const auto& table = KeyActions(group);      // (update 350: the table shared with the Keys screen, Keys.cpp)
        struct Action { const char* name; int key; };
        std::vector<Action> list;
        for (const KeyAction& a : table)
            if (only.size() == 0 || std::find(only.begin(), only.end(), a.key) != only.end()) list.push_back({ a.name, a.key });
        const Action* actions = list.data();
        const size_t count = list.size();
        bool freed = false;         // the key is the game's for an action that has been given another
        for (size_t i = 0; i < count; i++)
        {
            const std::string name = ini.GetString("Keys", actions[i].name, "");
            if (name.empty()) continue;
            const int set = input::KeyFromName(name);       // (round 385: a mouse or pad button too)
            if (!set || set == actions[i].key) continue;
            if (key == set) return actions[i].key;
            if (key == actions[i].key) freed = true;
        }
        return freed ? 0 : key;
    }

    // (WoWRevived's rule: the CD player while its menu is up; a campaign while its war map exists, whatever is
    // shown over it; else the menus)
    int FrontEnd::PresenceState() const
    {
        if (screen && screen->Id() == CdPlayer::Id) return 4;
        const bool campaign = warMap || battleMap || (screen && (screen->Id() == WarMap::Id || screen->Id() == BattleMap::Id));
        if (campaign) return res.Human() ? 1 : 2;
        return 0;
    }

    void FrontEnd::OnWheel(int steps)
    {
        if (!steps) return;
        if (auto c = EarthWheel(steps)) { Execute(*c); return; }    // (round 371: the earth editor's row under the mouse)
        if (auto* p = dynamic_cast<MapPreviewMenu*>(screen.get()))                                   // (round 563)
            if (auto c = p->WheelAt(steps, (SDL_GetModState() & SDL_KMOD_SHIFT) != 0, (SDL_GetModState() & SDL_KMOD_CTRL) != 0, (SDL_GetModState() & SDL_KMOD_ALT) != 0)) { Execute(*c); return; }
        if (WarMap* map = dynamic_cast<WarMap*>(screen.get()))
        {
            // (round 584) the deposits before the wheel, so a turn of it on one sector's kind is one undo
            const std::string depositsBefore = map->DepositsText();
            auto saveBefore = map->Editing() ? map->SaveData() : std::nullopt;
            if (map->EditorWheel(steps))     // (round 464)
            {
                if (map->depositsChanged)
                {
                    map->depositsChanged = false;
                    const std::array<int, 2> at{ map->depositWheelSector, map->depositWheelKind + 1 };
                    if (saveBefore && (at != depositWheelUndo || editUndo.empty() || editUndoPath != lastGamePath))
                    {
                        if (editUndoPath != lastGamePath) { editUndo.clear(); editUndoLine.clear(); editUndoDeposits.clear(); editUndoPath = lastGamePath; }
                        editUndo.push_back(*saveBefore);
                        editUndoLine.push_back(playingEarth && MultiverseGame() ? skirmish::Describe(*playingEarth) : std::string());
                        editUndoDeposits.push_back(depositsBefore);
                        depositWheelUndo = at;
                    }
                    WriteDepositsFile(map->DepositsText());
                }
                return;
            }
        }
        if (BattleMap* b = dynamic_cast<BattleMap*>(screen.get()); b && b->Walking()) { b->WalkWheel(steps); return; }  // (round 544)
        if (BattleMap* b = dynamic_cast<BattleMap*>(screen.get()); b && b->PlacingWheel(steps)) return;   // (round 607)
        ZoomBattle(steps);
        ZoomWar(steps);     // (round 631)
    }

    void FrontEnd::ViewSizeFor(int desktopW, int desktopH, int& width, int& height)
    {
        width = 640;
        height = 480;
        if (desktopW <= 0 || desktopH <= 0) return;
        auto shapeOff = [&](const Mode& m) { return std::abs(m.w * desktopH - m.h * desktopW); };
        const Mode* best = nullptr;
        if (desktopW > 1920 || desktopH > 1080)
        {
            // past the largest: the size nearest the desktop's shape, the larger of equals
            for (const Mode& m : Modes)
                if (!best || shapeOff(m) * int64_t(best->w) * best->h < shapeOff(*best) * int64_t(m.w) * m.h ||
                    (shapeOff(m) == 0 && shapeOff(*best) == 0 && m.w > best->w)) best = &m;
        }
        else
        {
            for (const Mode& m : Modes) if (m.w == desktopW && m.h == desktopH) best = &m;
            // not one of them: the largest that fits, one of the desktop's shape first
            if (!best)
                for (const Mode& m : Modes)
                {
                    if (m.w > desktopW || m.h > desktopH) continue;
                    const bool same = shapeOff(m) == 0, bestSame = best && shapeOff(*best) == 0;
                    if (!best || (same && !bestSame) || (same == bestSame && m.w * m.h > best->w * best->h)) best = &m;
                }
        }
        if (best) { width = best->w; height = best->h; }
    }

    void FrontEnd::Origin(int& x, int& y) const
    {
        x = y = 0;
        // the maps are the whole picture; their menus, like every other 640 x 480 screen, sit in its middle
        if (SmallPicture(screen.get()) || (screen && (screen->Id() == WarMap::Id || screen->Id() == BattleMap::Id))) return;
        // the briefing, debriefing, research and CD player are drawn at the top left: their backgrounds for a
        // larger view (the owner's, 1920 x 1080) have the original 640 x 480 picture's frames there, with the
        // rest of the room around them
        if (screen)
        {
            const int id = screen->Id();
            if (id == Briefing::Id || id == Debriefing::Id || id == ResearchScreen::Id || id == CdPlayer::Id) return;
        }
        x = std::max(0, (pictureW - 640) / 2);
        y = std::max(0, (pictureH - 480) / 2);
    }

    void FrontEnd::DrawCursor(Canvas& canvas, int mouseX, int mouseY) const
    {
        // The cursor table (0x4B9200, read by 0x40CD30): GType and an offset from the mouse position for each
        // cursor the controls can ask for. The sprite's own OBJ.ojd hotspot applies as well.
        struct CursorDef { int gtype, dx, dy; };
        static constexpr CursorDef Cursors[] = {
            { 0x1, 0, 0 },     { 0x2, -16, -16 }, { 0x3, -16, -16 }, { 0x4, -16, -16 }, { 0x9, -16, -16 }, { 0xA, -16, -16 },
            { 0x1, -8, -8 },   { 0x1, -8, -8 },   { 0x1, -8, -8 },   { 0x1, -8, -8 },   { 0x1, -8, -8 },   { 0x1, -8, -8 },
            { 0xB, 0, 0 },     { 0xC, -16, -16 }, { 0xD, 0, 0 },     { 0xE, 0, 0 },     { 0xF, 0, 0 },     { 0x10, 0, 0 },
        };
        if (!GameCursor() || !mouseInside || !screen) return;
        if (screen->Id() == MovieScreen::Id) return; // no cursor over a movie
        int index = screen->CursorAt(mouseX, mouseY);
        if (index < 0 || index >= int(std::size(Cursors))) index = 0;
        const CursorDef& c = Cursors[index];
        if (c.gtype != cursorGtype) { cursorGtype = c.gtype; cursorFrame = 0; }     // a new cursor starts at its first frame (0x40CD30)
        canvas.DrawSprite(c.gtype, cursorFrame >> 8, mouseX + c.dx, mouseY + c.dy);
    }

    // The typed cheats (0x401000, every letter, not in a network game): with none under way (dword_4D1130 0) a
    // letter starts one by its first letter (y youlikeit, e englishrose, s shym, d datsun, c curtains, i icomeback,
    // p punyhumans, a atchooo), the next letter count (dword_4D1134) at 1; each code's own handler (0x4011F0,
    // 0x401280, ..., 0x4014F0; s and d inline) takes the next letter when it's the right one and does the cheat at
    // the last, and any wrong letter ends it (dword_4D1130 0, the letter not tried as a first one).
    // (update 293) the other side's game: its strings, graphics, sounds and look, from the main menu or as a network
    // match is joined (the joining player's side is the other one, or the same in a civil war). The music stops; the
    // menus' palette group is loaded again as the next screen shows.
    void FrontEnd::SwitchSide(bool human, bool keepMusic)
    {
        if (human == res.Human()) return;
        // (round 600, the owner: "pressing 'see them' on models colours causes the music to stop playing") a side only
        // borrowed for a moment (the Colours page's models drawn from each side's battle) leaves the music playing
        if (!keepMusic) music.Stop();
        res.SetHuman(human);
        sound.SetHuman(human);
        ambient = 0;
        loadedGroup = -1;
        SDL_Log("Side: %s", human ? "Humans" : "Martians");
    }

    static constexpr const char* CheatCodes[9] = { nullptr, "youlikeit", "englishrose", "shym", "datsun", "curtains",
                                                   "icomeback", "punyhumans", "atchooo" };

    // (round 585, V034-PLAN.md 5.11) a macro: [Macros] "<F key>" (Shift+ or Alt+ before it), a comma list of keys as
    // [Keys] names them, wait:n, WheelUp / WheelDown, or file:<name> for Multiverse\Macros\<name>.txt
    bool FrontEnd::StartMacro(int key)
    {
        if (macroPlaying || key < int(SDLK_F1) || key > int(SDLK_F12)) return false;
        const SDL_Keymod mods = SDL_GetModState();
        if (mods & SDL_KMOD_CTRL) return false;     // (the editors' switcher)
        std::string name = std::string((mods & SDL_KMOD_SHIFT) ? "Shift+" : (mods & SDL_KMOD_ALT) ? "Alt+" : "") + "F" + std::to_string(key - int(SDLK_F1) + 1);
        std::string text = ini.GetString("Macros", name.c_str(), "");
        if (text.empty()) return false;
        if (text.rfind("file:", 0) == 0)
        {
            const std::string file = "Multiverse\\Macros\\" + text.substr(5) + ".txt";
            auto path = files.Resolve(file);
            if (!path) { SDL_Log("Macro %s: %s not found", name.c_str(), file.c_str()); return true; }
            std::ifstream in(*path, std::ios::binary);
            text.assign(std::istreambuf_iterator<char>(in), {});
        }
        for (char& c : text) if (c == '\n' || c == '\r' || c == ';') c = ',';
        std::vector<int> steps;
        size_t start = 0;
        while (start <= text.size())
        {
            const size_t end = text.find(',', start);
            std::string k = text.substr(start, end == std::string::npos ? std::string::npos : end - start);
            start = end == std::string::npos ? text.size() + 1 : end + 1;
            while (!k.empty() && (k.front() == ' ' || k.front() == '\t')) k.erase(k.begin());
            while (!k.empty() && (k.back() == ' ' || k.back() == '\t')) k.pop_back();
            if (k.empty() || k[0] == '#') continue;
            std::string lower = k;
            for (char& c : lower) c = char(std::tolower(static_cast<unsigned char>(c)));
            if (lower.rfind("wait:", 0) == 0) { steps.push_back(-std::clamp(std::atoi(k.c_str() + 5), 1, 30 * 60)); continue; }
            if (lower == "wheelup") { steps.push_back(int(SDLK_F24)); continue; }
            if (lower == "wheeldown") { steps.push_back(int(SDLK_F23)); continue; }
            const int code = input::KeyFromName(k);
            if (code > 0) steps.push_back(code);
            else SDL_Log("Macro %s: \"%s\" isn't a key", name.c_str(), k.c_str());
        }
        if (steps.size() > 1000) steps.resize(1000);
        SDL_Log("Macro %s: %zu step(s)", name.c_str(), steps.size());
        if (WarMap* map = dynamic_cast<WarMap*>(screen.get()))
            map->Message(enginetext::FillText(res.String(enginetext::MaRan), name));
        macroSteps = std::move(steps);
        macroAt = 0;
        macroWait = 0;
        RunMacro();
        return true;
    }

    // the macro's keys up to its next wait (each update), as the player would press them (a macro in it not taken)
    void FrontEnd::RunMacro()
    {
        if (macroWait > 0) { macroWait--; return; }
        macroPlaying = true;
        while (macroAt < macroSteps.size())
        {
            const int step = macroSteps[macroAt++];
            if (step < 0) { macroWait = -step - 1; break; }
            if (step == int(SDLK_F24) || step == int(SDLK_F23)) OnWheel(step == int(SDLK_F24) ? 1 : -1);
            else OnKey(step);
        }
        macroPlaying = false;
        if (macroAt >= macroSteps.size() && macroWait == 0) macroSteps.clear();
    }

    // (round 629, a player's notes: "camera keys with inertia, or locking the mouse"; the owner: "3 are worthwhile
    // additional options") [Modern] "Lock mouse": 0 never, 1 while a map (the war map, a battle map) is up, 2 always
    bool FrontEnd::MouseLockWanted() const
    {
        const int mode = std::clamp(ini.GetInt("Modern", "Lock mouse", 0), 0, 2);
        if (mode == 2) return true;
        return mode == 1 && screen && (screen->Id() == WarMap::Id || screen->Id() == BattleMap::Id);
    }

    // [Modern] "Smooth key scrolling": a scroll key (after [Keys]) held moves the view a little each update,
    // speeding up to [Screen] "Scroll Speed" pixels an update (twice that with Ctrl) and slowing to a stop once
    // let go; the game's own keys jump a sixteenth of the view a press (0x41A450, 0x4865E0). Not while walking about.
    bool FrontEnd::SmoothScrollKey(int key, bool down)
    {
        const int bit = key == int(SDLK_UP) ? 1 : key == int(SDLK_DOWN) ? 2 : key == int(SDLK_LEFT) ? 4 : key == int(SDLK_RIGHT) ? 8 : 0;
        if (!bit) return false;
        if (!down)
        {
            const bool had = (heldScroll & bit) != 0;
            heldScroll &= ~bit;
            return had;
        }
        if (!screen || !ini.GetBool("Modern", "Smooth key scrolling", false)) return false;
        if (screen->Id() != WarMap::Id && screen->Id() != BattleMap::Id) return false;
        if (screen->Id() == BattleMap::Id && static_cast<const BattleMap*>(screen.get())->Walking()) return false;
        if (glideScreen != screen.get()) { glideX = glideY = glideRestX = glideRestY = 0; glideScreen = screen.get(); }
        heldScroll |= bit;
        return true;
    }

    void FrontEnd::GlideUpdate()
    {
        if (!screen || screen.get() != glideScreen || !SDL_GetKeyboardFocus())
        {
            heldScroll = 0;
            glideX = glideY = glideRestX = glideRestY = 0;
            glideScreen = screen.get();
            return;
        }
        if (!heldScroll && glideX == 0 && glideY == 0) return;
        const float top = float(std::max(1, Screen::scrollSpeed)) * ((SDL_GetModState() & SDL_KMOD_CTRL) ? 2.0f : 1.0f);
        const float wantX = ((heldScroll & 8) ? top : 0.0f) - ((heldScroll & 4) ? top : 0.0f);
        const float wantY = ((heldScroll & 2) ? top : 0.0f) - ((heldScroll & 1) ? top : 0.0f);
        // a quarter of the way to the wanted speed each update: up to speed in about a third of a second, and a
        // glide to a stop as long once the key is up
        glideX += (wantX - glideX) * 0.25f;
        glideY += (wantY - glideY) * 0.25f;
        if (!heldScroll && std::fabs(glideX) < 0.5f && std::fabs(glideY) < 0.5f) { glideX = glideY = glideRestX = glideRestY = 0; return; }
        glideRestX += glideX;
        glideRestY += glideY;
        const int dx = int(glideRestX), dy = int(glideRestY);
        glideRestX -= float(dx);
        glideRestY -= float(dy);
        if ((dx || dy) && !screen->ScrollBy(dx, dy)) { heldScroll = 0; glideX = glideY = glideRestX = glideRestY = 0; }
    }

    void FrontEnd::OnKeyUp(int key)
    {
        if (screen && heldScroll && (screen->Id() == BattleMap::Id || screen->Id() == WarMap::Id))
            if (const int k = BoundKey(key, screen->Id() == BattleMap::Id ? KeysBattle : KeysWar)) SmoothScrollKey(k, false);
        if (screen) screen->OnKeyUp(key);
    }

    void FrontEnd::OnKey(int key)
    {
        if (MenuEditKey(key)) return;   // (round 586: the menu editor, Ctrl+F11)
        if (StartMacro(key)) return;    // (round 585: [Macros])
        if (DemoKey(key)) return;   // (round 572: a demo's own keys)
        if (ReplayKey(key)) return; // (round 578: a replay joined)
        // (round 572, the owner: "you can even randomly pause an idle screen battle, or any old battle") the Pause key
        // holds any battle that isn't a network match's (a demo, a replay, single player), and lets it go on
        if (key == int(SDLK_PAUSE) && screen && screen->Id() == BattleMap::Id && !netMatch && !networkGame && ini.GetBool("Modern", "Pause key", true))
        {
            auto* b = static_cast<BattleMap*>(screen.get());
            b->SetWatchPaused(!b->WatchPaused());
            if (demo) idleTicks = 0;
            SDL_Log("Battle: %s (the Pause key)", b->WatchPaused() ? "paused" : "going on");
            return;
        }
        if (EndDemo()) return;      // (round 400: any key ends the demo battle)
        if (NetKey(key)) return;    // (MODERN, update 282: a network match's question and chat line)
        if (KeysKey(key)) return;   // (update 350: a Keys row waiting for its key)
        // (0x401000 isn't called in a network game, byte_4D256C: no cheats there; MODERN: networkGame, for when
        // network play is in)
        if (key >= int(SDLK_A) && key <= int(SDLK_Z) && !networkGame)
        {
            const char letter = char('a' + (key - int(SDLK_A)));
            if (cheatCode == 0)
            {
                cheatProgress = 1;
                for (int c = 1; c <= 8; c++)
                    if (CheatCodes[c][0] == letter) cheatCode = c;
            }
            else if (CheatCodes[cheatCode][cheatProgress] == letter)
            {
                if (CheatCodes[cheatCode][++cheatProgress] == 0)
                {
                    const int done = cheatCode;
                    cheatCode = 0;
                    CheatTyped(done);
                }
            }
            else cheatCode = 0;
        }
        if (!screen) return;
        // (round 507, V034-PLAN.md 2.6) Ctrl+L on a menu with a seed box (the Skirmish menu and its More choices, the
        // earth editor and its Files, the campaign maker): the saved seeds, any one loaded into it
        if (key == int(SDLK_L) && (SDL_GetModState() & SDL_KMOD_CTRL))
        {
            const int id = screen->Id();
            const int target = id == 0x9020 || id == 0x9049 ? 0 : id == 0x9054 || id == 0x905D ? 1 : id == 0x9045 ? 2 : -1;
            if (target >= 0) { Execute(Command{ 0x90A1, target * 10000 }); return; }
        }
        // (update 310, docs/SKIRMISH.md "The editor") H in a game opened in the editor: the other side to order. Only
        // there: in a game played as it is (single player or a match) H does nothing, so it can't be pressed by chance
        if (key == int(SDLK_H) && cheatCode == 0 && !netMatch && (screen->Id() == WarMap::Id || screen->Id() == BattleMap::Id))
            if (WarMap* map = ActiveWarMap(); map && (map->Editing() || (!networkGame && ini.GetInt("Modern", "Side swap", 0) > 0 && (map->SetSideSwap(true, ini.GetInt("Modern", "Side swap", 0) >= 2), true))))
            {
                bool switched = true;
                if (screen->Id() == BattleMap::Id) switched = static_cast<BattleMap*>(screen.get())->EditorSwitchSide();
                if (switched)
                {
                    map->EditorSwitchSide();        // (the war map's view goes with the battle's)
                    // (round 560) the full swap: the battle's computer to the side left
                    if (screen->Id() == BattleMap::Id && map->FullSwap() && !map->Editing())
                        static_cast<BattleMap*>(screen.get())->SetAiSides(map->ViewingOther() ? 1 : 2);
                    const bool human = map->ViewingOther() ? map->OtherIsHuman() : map->PlayersHuman();
                    map->Message(enginetext::FillText(res.String(enginetext::EdSwitched), res.String(human ? enginetext::SkHumans : enginetext::SkMartians)));
                }
                return;
            }
        // MODERN (update 293, the owner): H on the main menu switches between the Humans' game and the Martians'
        // (not while it's part of a cheat code being typed: "englishrose"). (update 308, the owner) Also on the menus
        // of the main menu's chain that list or play something by side: the CD Player, the Multiplayer menu, Load
        // Game (Load Multiplayer Campaign, the custom saves' Load) and Custom Campaigns, each made again for the other
        // side where it is. Not on the options menus (they're the war map's too), the slot pickers of a campaign
        // being started, nor the match's menus that take typing or the side; never with a campaign or a match about.
        if (key == int(SDLK_H) && cheatCode == 0 && !netMatch && !warMap && !battleMap)
        {
            const int id = screen->Id();
            if (id == CmdMainMenu || id == CdPlayer::Id || id == CmdMultiplayer || id == CmdLoadGame || id == CmdCustomCampaigns)
            {
                const int back = screen->Previous();
                SwitchSide(!res.Human());
                if (id == CmdMainMenu) Show(MainMenu());
                else if (id == CdPlayer::Id) Show(std::make_unique<CdPlayer>(res, settings.colours, CmdMainMenu, music, files));
                else if (id == CmdMultiplayer) Dispatch(Command{ CmdMultiplayer, 0 }, false);
                else if (id == CmdLoadGame) { slotPage = 0; ShowMenu(LoadGame(back), back); }
                else { customPage = 0; customList = FindCustomCampaigns(); ShowMenu(CustomCampaignsMenu(CmdMainMenu), CmdMainMenu); }
                return;
            }
        }
        if (EditorsKey(key)) return;    // (round 453: Ctrl+F1-F8, from any editor to another)
        // a key's command fades out as a click does: Escape's back too (0x40A1B0 sends 0x8123, then the previous
        // command, which the menu hands its Fullscreen View, 0x40A1ED -> 0x40A272 -> 0x40A245 -> 0x4065E0)
        // MODERN: the maps' keys as [Keys] has them (a key with nothing bound to it any more does nothing)
        if (screen->Id() == BattleMap::Id || screen->Id() == WarMap::Id)
        {
            // (round 632) walking about: walk about's own keys, and of the battle map's only its walk about and HUD keys
            const bool walking = screen->Id() == BattleMap::Id && static_cast<BattleMap*>(screen.get())->Walking();
            if (walking)
            {
                const int b = BoundKey(key, KeysBattle, { int(SDLK_F8), int(SDLK_F9), int(SDLK_F12) });
                key = b != key ? b : BoundKey(key, KeysWalk);
                if (!key) return;
                if (key == int(SDLK_F12)) { KeepFavourite(); return; }
                if (auto command = screen->OnKey(key)) Dispatch(*command, true);
                return;
            }
            // (round 385) the battle map editor's keys first, while the editor's on: its own bindings, then the map's
            if (screen->Id() == BattleMap::Id && static_cast<BattleMap*>(screen.get())->EditorOn())
            {
                key = BoundKey(key, KeysBattleEditor);
                if (!key) return;
            }
            const int pressed = key;
            key = BoundKey(key, screen->Id() == BattleMap::Id ? KeysBattle : KeysWar);
            if (!key) return;
            // (round 629) with smooth key scrolling a keyboard key's scroll is held, not a jump (a mouse or pad
            // button bound to it keeps the jump: its letting go isn't a key's)
            if (!input::IsMouse(pressed) && !input::IsPad(pressed) && SmoothScrollKey(key, true)) return;
        }
        // (round 578, V034-PLAN.md 5.14) any battle kept as a favourite ([Keys] "Battle keep favourite", F12)
        if (screen->Id() == BattleMap::Id && key == int(SDLK_F12)) { KeepFavourite(); return; }
        // (round 385) the war map editor's keys as [Keys] has them
        if (screen->Id() == 0x905E)
        {
            key = BoundKey(key, KeysWarEditor);
            if (!key) return;
        }
        // (round 632) the earth drawing's keys (Ctrl+Z / Ctrl+Y, Escape and the Menu key stay as they are)
        if (screen->Id() == 0x907B && !(SDL_GetModState() & SDL_KMOD_CTRL))
        {
            key = BoundKey(key, KeysDrawing);
            if (!key) return;
        }
        // MODERN: the battle's zoom
        if (screen->Id() == BattleMap::Id)
        {
            if (key == SDLK_EQUALS || key == SDLK_PLUS || key == SDLK_KP_PLUS) ZoomBattle(1);
            else if (key == SDLK_MINUS || key == SDLK_KP_MINUS) ZoomBattle(-1);
            else if (key == SDLK_R && !(SDL_GetModState() & SDL_KMOD_CTRL)) ZoomBattle(0);     // (round 393: Ctrl+R the editor's)
        }
        // (round 631) the war map's, but + and - while the editor's picked units take them (their groups' size)
        if (screen->Id() == WarMap::Id && !static_cast<WarMap*>(screen.get())->GroupKeysTaken())
        {
            const bool ctrl = (SDL_GetModState() & SDL_KMOD_CTRL) != 0;
            if (key == SDLK_EQUALS || key == SDLK_PLUS || key == SDLK_KP_PLUS) { ZoomWar(1); return; }
            if (key == SDLK_MINUS || key == SDLK_KP_MINUS) { ZoomWar(-1); return; }
            if (key == SDLK_Z && !ctrl) { ZoomWar(0); return; }    // (Ctrl+Z the undo's)
        }
        if (auto command = screen->OnKey(key)) Dispatch(*command, true);
    }

    // 0x4011D0, as a war map is made (0x417CD0) or loaded (0x418500)
    void FrontEnd::ResetCheats()
    {
        cheats = Cheats{};
        creditsEasterEgg = false;   // byte_4D25A4
    }

    void FrontEnd::CheatTyped(int code)
    {
        SDL_Log("Cheat: %s", CheatCodes[code]);
        cheats.used = true;
        WarMap* map = ActiveWarMap();
        switch (code)
        {
        case 1: cheats.resources = true; if (map) map->SetResourceCheat(true); break;      // 0x4011F0
        case 2: creditsEasterEgg = true; break;                                             // 0x401280: byte_4D25A4
        case 3: cheats.shym = true; break;                                                  // byte_4D25A0
        case 4: cheats.noFog = true; break;                                                 // byte_4BAD38 0
        case 5:                                                                             // 0x401320
            cheats.mat = true;
            if (map) map->SetDeveloperFlags(true, ini.GetBool("Debug", "Charlie", false), ini.GetBool("Debug", "Edit functionality", false));
            break;
        case 6: if (map) if (Research* r = map->LocalResearch()) r->CompleteAll(); break;   // 0x4013A0: 0x458460
        case 7:     // 0x401440 / 0x4014F0: 0x806C / 0x806D to the sector (dword_4D2550), with a war map
        case 8:
        {
            // 0x43B15C: punyhumans (0x806C) takes the Humans out and atchooo (0x806D) the Martians, whichever side
            // the player is (the player's +0x24 against 0 / 1 picks its own lists or the other side's). (Update 265,
            // a tester's report: the engine had taken atchooo as the player's own side, so it killed the player.)
            // MODERN (the civil wars, both sides one faction): the cheat that names the war's faction takes the
            // other side out; the other does nothing.
            const bool humans = code == 7;
            bool own = humans == res.Human();
            if (IsCivilWar(campaign))
            {
                if (humans != (campaign == Campaign::HumanCivilWar)) break;
                own = false;
            }
            if (map)
                for (Screen* sc : { battleMap.get(), screen.get() })
                    if (auto* bm = dynamic_cast<BattleMap*>(sc)) { bm->CheatRemoveSide(own); break; }
            break;
        }
        }
    }

    void FrontEnd::OnMouseMove(int x, int y)
    {
        idleTicks = 0;      // (round 400: the demo battle waits for the mouse to rest)
        pointerX = x;
        pointerY = y;
        ToScreen(x, y);
        if (x != mouseX || y != mouseY) stillTicks = 0; // dword_4D14A4: the UI time of the last move
        mouseX = x;
        mouseY = y;
        mouseInside = true;
        if (screen) screen->OnMouseMove(x, y);
    }

    void FrontEnd::SetPaused(bool paused)
    {
        // MODERN ("Music playback" in the Modern Options menu; WoWRevived's own setting, [Sound\Volume] "CD-Focus"):
        // with it on, the music plays on while the window is out of focus or minimised
        const bool musicPlaysOn = ini.GetBool(SoundSection, "CD-Focus", false);
        if (paused && musicPlaysOn) musicWasPaused = true;          // (left alone now, and when the focus comes back)
        else if (paused) musicWasPaused = music.Paused();
        if (!musicWasPaused) music.SetPaused(paused);
        // the menus' own music (sound 0x18C, StartAmbient: the main menu, Game Options and the menus from them) is a
        // sound, not a track: with the option on, the sounds go on too while it plays (update 260, the owner); in
        // the game they stop as before
        if (paused) soundsLeftOn = musicPlaysOn && sound.Active(ambient);
        if (!soundsLeftOn) sound.SetPaused(paused);
        if (!paused) soundsLeftOn = false;
        if (screen) screen->SetPaused(paused);
    }

    void FrontEnd::OnRightButton(int x, int y, bool down)
    {
        rightHeld = down;
        if (!screen) return;
        if (x >= 0) ToScreen(x, y);    // (-1, -1 is a release off the picture)
        if (auto command = screen->OnRightButton(x, y, down)) Dispatch(*command, true);
    }

    void FrontEnd::OnMouseButton(int x, int y, bool down)
    {
        if (down && EndDemo()) return;      // (round 400: a click ends the demo battle)
        mouseHeld = down;
        if (!screen) return;
        if (x >= 0) ToScreen(x, y);
        if (x >= 0 && MenuEditMouse(x, y, down)) return;     // (round 586: the menu editor's picks and drags)
        if (auto command = screen->OnMouseButton(x, y, down)) Dispatch(*command, true);
    }
}

