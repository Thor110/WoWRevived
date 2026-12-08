// The editor (docs/SKIRMISH.md "The editor", update 310): a single-player game opened so that both sides are the
// player's to order, one at a time (H switches which), with the computer playing neither (hotseat) or still playing
// its own side. It is reached only on purpose, under Options: a game's own Options turn it on and off; the main
// menu's open any save of this side in it, a multiplayer save among them while it isn't being played. In a network
// match it isn't offered. Saving is the game's own, to the save's own file. And the rules fingerprint: a short code
// of the settings that change play, kept beside saves and in skirmish records, so two games can be compared. It tries
// to show when rules differ; it can't stop anyone changing them, and editing is welcome anyway.
#include "frontend/FrontEnd.h"
#include "core/FileBytes.h"

#include <cctype>
#include <cstdio>
#include <algorithm>
#include <cstring>
#include <fstream>
#include <iterator>

#include <SDL3/SDL_log.h>

#include "core/EngineText.h"
#include "core/Hash.h"
#include "core/Hooks.h"
#include "core/Random.h"
#include "core/SaveGame.h"
#include "core/Skirmish.h"
#include "warmap/WarMap.h"

namespace wow
{
    namespace
    {
        constexpr int CmdEditor = 0x9026;           // the editor on or off (a game's own Options)
        constexpr int CmdEditorAi = 0x9027;         // the other side: the player's too, or the computer's
        constexpr int CmdSaveEditor = 0x9028;       // the save editor's list: param the page
        constexpr int CmdEditorOpen = 0x9029;       // a save opened in it: param kind x 10000 + slot
        constexpr int CmdEditorNew = 0x902B;        // (update 347) a new save from the side's start file, opened in it
        constexpr int CmdEditorUndo = 0x902C;       // (round 393) the last edit undone (the save as it was before it)
        constexpr int CmdBattlePlaceList = 0x9071;  // (round 395) the battle editor's U menu: param faction x 1000 + page
        constexpr int CmdBattlePlaceUnit = 0x9072;  // a unit placed: param faction x 100000 + type
        constexpr int CmdEditorSure = 0x902D;       // (round 393) the editor turned on mid-game, once it's said what it does
        constexpr int CmdEditSector = 0x903A;       // (update 351) the war map's Edit sector (WarMap::EditSectorCommand)
        constexpr int CmdEditOwner = 0x903B;        // the sector's holder changed
        constexpr int CmdAiTablesPut = 0x9092;      // (round 488) AI tables: every change put back as the game's (param the view)
        constexpr int CmdAiTablesSave = 0x9093;     // the session's changes written as a mod (param the view)
        constexpr int CmdAiTablesView = 0x9094;     // param the view: 0 / 1 the tweaks' pages, 0x10000 + type, -1 - page the types
        constexpr int CmdTextsView = 0x9096;        // (round 489) Texts: param the view (TextsMenu)
        constexpr int CmdTextsPut = 0x9097;         // the text put back as the game's: param its id
        constexpr int CmdTextsSave = 0x9098;        // the session's texts written as a mod: param the view
        constexpr int CmdBattlePlaceScenery = 0x9090;   // (round 487) the place menu's Everything else: param the type
        constexpr int CmdUnitRecordsPut = 0x908D;   // (round 486) Unit records: param the type put back as the game's
        constexpr int CmdUnitRecordsSave = 0x908E;  // the session's changes written as a mod: param the type shown
        constexpr int CmdUnitRecordsList = 0x908F;  // the types on the map: param the page
        constexpr int CmdEditBattle = 0x90C7;       // (round 595, TASKLIST B1) the sector's battle one place sooner
        constexpr int CmdEditHome = 0x908B;         // (round 483, V034-PLAN.md 1.8) a Multiverse game's home moved here: param 0 the Humans', 1 the Martians'
        constexpr int CmdEditRemove = 0x903C;       // an object removed: param list x 1000 + its place in the list
        constexpr int CmdEditAddList = 0x903D;      // the unit types to add: param faction x 1000 + page
        constexpr int CmdEditAdd = 0x903E;          // a unit added: param faction x 100000 + type
        constexpr int CmdEditBack = 0x903F;         // back to the war map
        constexpr int CmdEditAddKind = 0x9040;      // (update 352) what to add: a unit, a construction or a resource, a side's
        constexpr int CmdEditGame = 0x9041;         // the game's own: the date, each side's research
        constexpr int CmdEditDate = 0x9042;         // the date on: param 1 a day, 2 a month
        constexpr int CmdEditResearch = 0x9043;     // a side's research list: param faction x 1000 + page
        constexpr int CmdEditResearchDone = 0x9044; // an item set done: param faction x 10000 + its place (9999: all)
        constexpr int CmdCampaignMaker = 0x9045;    // (update 354) Make a campaign: the preface and the starts
        constexpr int CmdMakerStart = 0x9046;       // a start: param 1 the Humans', 0 the Martians'; + 10 a random map; 20 a new seed
        constexpr int CmdSaveAsCampaign = 0x9047;   // the war map's Save as a campaign: the name and author
        constexpr int CmdSaveCampaignNow = 0x9048;  // the files written
        constexpr int CmdSaveForOriginal = 0x9076;  // (round 429) a copy of the game in the original's form
        constexpr int CmdEditObject = 0x9068;       // (round 387) an object's own menu: param list x 1000 + its place
        constexpr int CmdEditGroup = 0x9069;        // a unit's group one larger (param + 100000) or one smaller
        constexpr int TypesPerPageBase = 8;
        constexpr int EditHoldCommand = 0x9088;     // (round 481) a building picked to drop on the war map (param faction x 100000 + type)
        constexpr int PlacePod = 99999;             // (round 461) CmdBattlePlaceUnit's param for a pod
        constexpr int PerPageBase = 5;          // (update 351: 8 before; two new-save rows above them now; 354: and Make a campaign)
        enum Kind { Regular = 0, Civil = 1, Custom = 2, Network = 3, Multiverse = 4 };     // (Multiverse: round 374)
        std::string KindPath(int kind, bool human, int slot)
        {
            return kind == Regular ? SaveSlot::GamePath(human, slot, false) : kind == Civil ? SaveSlot::GamePath(human, slot, true)
                 : kind == Custom ? SaveSlot::CustomPath(slot) : kind == Multiverse ? SaveSlot::MultiversePath(slot) : SaveSlot::NetworkPath(slot);
        }

        std::vector<uint8_t> ReadAll(const std::filesystem::path& p)
        {
            return ReadFileBytes(p);
        }
    }

    std::string FrontEnd::RulesFingerprint() const
    {
        std::string rules = MatchRulesText();
        // (round 423) settings added after the fingerprint was first kept count only when they aren't the original's,
        // so every other game's code is unchanged (they still go to the other players in MatchRulesText)
        // (round 424, the review: by the value the game uses, not the ini's text, so "08" or "8 " count as 8)
        auto drop = [&](const char* line) {
            if (const size_t at = rules.find(line); at != std::string::npos) rules.erase(at, rules.find('\n', at) + 1 - at);
        };
        if (std::clamp(ini.GetInt("Tweak", "Pods", 8), 0, 999) == 8) drop("Tweak|Pods=");
        // (round 475) where the pods land and what they carry, the same way: drawn (0, none) leaves the code as it was
        if (std::clamp(ini.GetInt("Tweak", "Pod sector", 0), 0, warmap::SectorCount) == 0) drop("Tweak|Pod sector=");
        if (std::clamp(ini.GetInt("Modern", "Pod requests", 0), 0, 2) == 0) drop("Modern|Pod requests=");     // (round 476)
        if (std::clamp(ini.GetInt("Tweak", "Pod research hours", 240), 1, 2000) == 240) drop("Tweak|Pod research hours=");   // (round 477)
        if (std::clamp(ini.GetInt("Tweak", "Pod request hours", 72), 1, 720) == 72) drop("Tweak|Pod request hours=");
        if (std::clamp(ini.GetInt("Tweak", "Pod load", 0), 0, 4) == 0) drop("Tweak|Pod load=");
        if (ini.GetString("Tweak", "Pod units", "").find_first_of("0123456789") == std::string::npos) drop("Tweak|Pod units=");
        // (round 576) the carriers' research hours, the same way (the research itself is [Modern], outside the rules)
        if (std::clamp(ini.GetInt("Tweak", "Carrying research hours", 48), 1, 2000) == 48) drop("Tweak|Carrying research hours=");
        // (round 424) the two settings the multiplayer review added to the rules, the same way
        if (ini.GetInt("System", "ZMapRes", 400) == 400) drop("System|ZMapRes=");
        if (std::max(1, ini.GetInt("Main", "Game Frequency", 30)) == 30) drop("Main|Game Frequency=");
        // (update 324, wave 1) outside a network match the [Debug] settings that change play are the ini's own, not
        // the match's fixed ones: added only when they differ from those, so every other game's code is unchanged
        if (!netMatch)
        {
            // (update 335: the ini's own; a typed cheat's Mat goes into a skirmish record's cheats line instead)
            if (ini.GetBool("Debug", "Mat", false)) rules += "Debug|Mat=1 (this game's)\n";
            if (!ini.GetBool("Debug", "Load scenery", true)) rules += "Debug|Load scenery=0 (this game's)\n";
        }
        Hash h;
        h.Bytes(rules.data(), rules.size());
        char buf[20];
        std::snprintf(buf, sizeof buf, "%08X", unsigned(h.Value() >> 32) ^ unsigned(h.Value()));
        return buf;
    }

    void FrontEnd::AddEditorRows(Menu& m)
    {
        if (netMatch || skirmishActive) return;
        auto fill = [&](int id, int value) { return enginetext::FillText(res.String(id), res.String(value)); };
        if (WarMap* map = ActiveWarMap())
        {
            m.AddButtonText(CmdEditor, fill(enginetext::EdEditor, map->Editing() ? enginetext::EdOn : enginetext::EdOff));
            if (map->Editing())
            {
                m.AddButtonText(CmdEditorAi, fill(enginetext::EdComputer, map->Hotseat() ? enginetext::EdHotseat : enginetext::EdComputerPlays));
                // (round 393, TASKLIST A1) every edit kept, so they undo one at a time back to where the editor was opened
                if (!editUndo.empty() && editUndoPath == lastGamePath)
                    m.AddButtonText(CmdEditorUndo, enginetext::FillText(res.String(enginetext::EdUndo), std::to_string(editUndo.size())));
                m.AddButtonText(CmdEditGame, res.String(enginetext::EdGame));     // (update 352: the date, the research)
                m.AddButtonText(CmdSaveAsCampaign, res.String(enginetext::EdSaveAsCampaign));    // (update 354)
            }
        }
        else m.AddButtonText(CmdSaveEditor, res.String(enginetext::EdSaveEditor), 0);
    }

    std::unique_ptr<Screen> FrontEnd::SaveEditorMenu(int page)
    {
        // every save of both sides (update 351, the owner: a proper save editor; before, this side's only): the
        // campaigns, the civil wars, the custom campaigns, and the multiplayer ones this machine hosted as that side
        // (as Load Multiplayer Campaign lists them); each named with its side, opened as that side
        struct Entry { int command; std::string name; };
        std::vector<Entry> all;
        for (const bool human : { res.Human(), !res.Human() })
        {
            // (update 324, wave 1) the custom campaigns of that side only, as their Load list has them: a save of the
            // other faction opened as this one would be read as this side's and tagged so
            const std::vector<int> customs = CustomSlots(true, human ? 1 : 0);
            for (int kind = Regular; kind <= Multiverse; kind++)
                for (int slot = SaveSlot::First; slot <= SaveSlot::Max; slot++)
                {
                    const std::string path = KindPath(kind, human, slot);
                    if (!files.Resolve(path)) continue;
                    if (kind == Custom && std::find(customs.begin(), customs.end(), slot) == customs.end()) continue;
                    // (a Multiverse save of that side: its tag's Martian flag)
                    if (kind == Multiverse)
                    {
                        auto word = SaveSlot::CampaignWord(files, path);
                        if (!word || !(*word & CampaignFlags::Martian) != human) continue;
                    }
                    if (kind == Network)
                    {
                        auto match = files.Resolve(path + ".match");
                        const std::vector<uint8_t> d = match ? ReadAll(*match) : std::vector<uint8_t>{};
                        // (the match file's last two bytes: the host's faction, whether this machine hosted it)
                        if (d.size() < 7 || std::memcmp(d.data(), "WOWM", 4) != 0 || d[4] != 1 || (d[d.size() - 2] != 0) != human) continue;
                    }
                    const std::string name = SaveSlot::NameAt(files, path).value_or("?");
                    const int label = kind == Civil ? enginetext::EdCivil : kind == Custom ? enginetext::EdCustom : kind == Network ? enginetext::EdMultiplayer
                                    : kind == Multiverse ? enginetext::EdMultiverse : 0;
                    const std::string text = res.String(human ? enginetext::SkHumans : enginetext::SkMartians) + ": " +
                                             (label ? enginetext::FillText(res.String(label), name) : name);
                    all.push_back({ (human ? 1 : 0) * 100000 + kind * 10000 + slot, text });
                }
        }
        auto m = NewMenu(CmdSaveEditor);
        m->AddHeadingText(res.String(enginetext::EdChooseSave));
        // (update 354, the owner) a campaign made here: the preface, then a start opened in the editor
        m->AddButtonText(CmdCampaignMaker, res.String(enginetext::EdMakeCampaign));
        // (round 374, the owner: "the current save and map and campaign editors can all flow between one another") the
        // earth editor from here, and the save editor from there (its E)
        m->AddButtonText(0x9054, res.String(enginetext::EeMenu));
        // (update 347, the owner: the first time in, something to open) a new save from the side's start file, first
        m->AddButtonText(CmdEditorNew, res.String(enginetext::EdNewHuman), 1);
        m->AddButtonText(CmdEditorNew, res.String(enginetext::EdNewMartian), 0);
        if (all.empty()) m->AddTextBlock(m->WrapBlock(res.String(enginetext::EdNoSaves)));
        const int pages = std::max(1, int((all.size() + PageRows(PerPageBase, "Save editor") - 1) / PageRows(PerPageBase, "Save editor")));
        page = std::clamp(page, 0, pages - 1);
        for (size_t i = size_t(page) * PageRows(PerPageBase, "Save editor"); i < all.size() && i < size_t(page + 1) * PageRows(PerPageBase, "Save editor"); i++)
        {
            m->AddButtonText(CmdEditorOpen, all[i].name, all[i].command);
            if ((all[i].command % 100000) / 10000 == Multiverse) m->WarnLast();     // (round 379: a made earth's, in red)
        }
        if (pages > 1) m->AddButtonText(CmdSaveEditor, res.String(enginetext::EdNext), (page + 1) % pages);
        m->AddBottomButton(saveEditorFrom, 0x40F);     // back to Options, or the earth editor it was opened from
        m->SetPrevious(saveEditorFrom);
        return m;
    }

    bool FrontEnd::EditorCommand(const Command& command)
    {
        if (AiEditorCommand(command)) return true;     // (round 490) the AI editor's pages, AiEditor.cpp
        if (OjdEditorCommand(command)) return true;    // (round 491) the TEXT, OBJ and SFX editors' pages, OjdEditors.cpp
        if (StateCommand(command)) return true;        // (round 522) the state browser, StateScreen.cpp
        // the menu the row was on, made again with its new value
        auto ShowAgain = [this]() {
            // (round 393: from the editor's question, the menu it was asked from)
            if (screen && screen->Id() == CmdEditorSure)
            {
                if (screen->Previous() == 0x80B5) Show(WarMapMenu());
                else ShowMenu(GameOptions(sureFrom), sureFrom);
                return;
            }
            if (screen && screen->Id() == 0x80B5) Show(WarMapMenu());
            else ShowMenu(GameOptions(screen ? screen->Previous() : 0x90), screen ? screen->Previous() : 0x90);
        };
        switch (command.id)
        {
        case CmdEditor:
            // (update 343, the configuration tests: its rows were hidden in a skirmish and a match, but the command
            // itself was refused in a match only; now in both, and the log says why)
            if (netMatch || skirmishActive)
            {
                SDL_Log("Editor: not in a %s", netMatch ? "network match" : "skirmish");
                return true;
            }
            if (WarMap* map = ActiveWarMap(); map)
            {
                // (round 393, TASKLIST A1) turned on mid-game: first what it does, and a second press to mean it
                if (!map->Editing() && command.param != CmdEditorSure)
                {
                    const bool fromMapMenu = screen && screen->Id() == 0x80B5;
                    sureFrom = screen ? screen->Previous() : 0x90;
                    auto m = std::make_unique<Menu>(CmdEditorSure, res, settings.colours, 0, warmap::PaletteGroup);
                    std::string heading = res.String(enginetext::EdEditor);
                    heading = heading.substr(0, heading.find(':'));
                    while (!heading.empty() && heading.back() == ' ') heading.pop_back();
                    m->AddHeadingText(heading);
                    m->AddTextBlock(m->WrapBlock(res.String(enginetext::EdSureText)));
                    m->AddButtonText(CmdEditor, res.String(enginetext::EdSureYes), CmdEditorSure);
                    m->AddBottomButton(fromMapMenu ? 0x80B5 : 0x8E, 0x40F);
                    m->SetPrevious(fromMapMenu ? 0x80B5 : 0x8E);
                    Show(std::move(m));
                    return true;
                }
                if (!map->Editing()) { editUndo.clear(); editUndoLine.clear(); editUndoDeposits.clear(); editUndoPath = lastGamePath; }
                else
                {
                    // (round 486) the editor off: the Unit records' changes are the editor's, the game's own again
                    for (const auto& [type, fields] : unitEdits)
                        if (auto base = unitBase.find(type); base != unitBase.end())
                            for (const auto& [field, value] : fields)
                            {
                                double was = 0;
                                if (ObjOjd::GetUnitField(base->second, field, was)) map->SetUnitField(type, field, was);
                            }
                    unitEdits.clear();
                    PutBackAiEdits();       // (round 488) and the AI tables'
                    textEdits.clear();      // (round 489) and the texts
                    ApplyTextEdits();
                }
                map->SetEditor(!map->Editing(), true);
                if (map->Editing()) map->Message(res.String(enginetext::EdOpened));
                SDL_Log("Editor %s", map->Editing() ? "on" : "off");
                ShowAgain();
            }
            return true;
        // (round 486, V034-PLAN.md 1.7j, docs/MODERN.md "Unit records") the battle map editor's E: the records over the
        // held battle (the menu holds it, as U's does)
        case BattleMap::UnitRecordsCommand:
        case CmdUnitRecordsList:
            if (screen && screen->Id() == BattleMap::Id) battleMap = std::move(screen);
            if (!dynamic_cast<const BattleMap*>(battleMap.get()) || !ActiveWarMap()) return true;
            if (command.id == BattleMap::UnitRecordsCommand && command.param == 0) unitRecordsNote.clear();
            Show(command.id == CmdUnitRecordsList ? UnitRecordsMenu(-1 - command.param) : UnitRecordsMenu(command.param));
            return true;
        case CmdUnitRecordsPut:
            if (WarMap* map = ActiveWarMap())
            {
                auto edits = unitEdits.find(command.param);
                auto base = unitBase.find(command.param);
                if (edits != unitEdits.end() && base != unitBase.end())
                {
                    BattleMap* bm = dynamic_cast<BattleMap*>(battleMap.get());
                    const int before = bm ? bm->EditorMaxHealth(command.param) : 0;
                    for (const auto& [name, value] : edits->second)
                    {
                        double was = 0;
                        if (ObjOjd::GetUnitField(base->second, name, was)) map->SetUnitField(command.param, name, was);
                    }
                    unitEdits.erase(edits);
                    if (bm && before > 0) bm->EditorHealthScaled(command.param, double(bm->EditorMaxHealth(command.param)) / double(before));
                }
                unitRecordsNote.clear();
                Show(UnitRecordsMenu(command.param));
            }
            return true;
        case CmdUnitRecordsSave:
        {
            std::string where;
            if (SavesRefused(&unitRecordsNote)) { Show(UnitRecordsMenu(command.param)); return true; }     // (round 491) not in a replay
            const bool saved = SaveUnitEditsMod(where);
            unitRecordsNote = saved ? enginetext::FillText(res.String(enginetext::UrSaved), ShownPath(where)) : where;
            Show(UnitRecordsMenu(command.param));
            return true;
        }
        // (round 488, V034-PLAN.md 1.7j, docs/MODERN.md "AI tables") the battle map editor's A over the held battle
        case BattleMap::AiTablesCommand:
        case CmdAiTablesView:
            if (screen && screen->Id() == BattleMap::Id) battleMap = std::move(screen);
            if (!dynamic_cast<const BattleMap*>(battleMap.get()) || !ActiveWarMap()) return true;
            if (command.id == BattleMap::AiTablesCommand) aiTablesNote.clear();
            Show(AiTablesMenu(command.id == CmdAiTablesView ? command.param : command.param > 0 ? 0x10000 + command.param : 0));
            return true;
        // (round 489, V034-PLAN.md 1.7j, docs/MODERN.md "Texts") the battle map editor's T over the held battle
        case BattleMap::TextsCommand:
        case CmdTextsView:
            if (screen && screen->Id() == BattleMap::Id) battleMap = std::move(screen);
            if (!dynamic_cast<const BattleMap*>(battleMap.get())) return true;
            if (command.id == BattleMap::TextsCommand) textsNote.clear();
            Show(TextsMenu(command.id == CmdTextsView ? command.param : command.param > 0 ? 0x10000 + command.param : 0));
            return true;
        case CmdTextsPut:
            textEdits.erase(command.param);
            ApplyTextEdits();
            textsNote.clear();
            Show(TextsMenu(command.param));
            return true;
        case CmdTextsSave:
        {
            std::string where;
            if (SavesRefused(&textsNote)) { Show(TextsMenu(command.param)); return true; }     // (round 491) not in a replay
            const bool saved = SaveTextEditsMod(where);
            textsNote = saved ? enginetext::FillText(res.String(enginetext::UrSaved), ShownPath(where)) : where;
            Show(TextsMenu(command.param));
            return true;
        }
        case CmdAiTablesPut:
            PutBackAiEdits();
            aiTablesNote.clear();
            Show(AiTablesMenu(command.param));
            return true;
        case CmdAiTablesSave:
        {
            std::string where;
            if (SavesRefused(&aiTablesNote)) { Show(AiTablesMenu(command.param)); return true; }     // (round 491) not in a replay
            const bool saved = SaveAiEditsMod(where);
            aiTablesNote = saved ? enginetext::FillText(res.String(enginetext::UrSaved), ShownPath(where)) : where;
            Show(AiTablesMenu(command.param));
            return true;
        }
        case BattleMap::PlaceCommand:
        case CmdBattlePlaceList:
        {
            if (screen && screen->Id() == BattleMap::Id) battleMap = std::move(screen);
            const BattleMap* bm = dynamic_cast<const BattleMap*>(battleMap.get());
            if (!bm) return true;
            // the ordered side's faction first (the other side's in a game of two factions)
            const bool players = bm->OrderingPlayers();
            const int which = command.id == CmdBattlePlaceList ? command.param / 10000 * 10 + command.param / 1000 % 10 : ((players == res.Human()) ? 0 : 1);
            Show(BattlePlaceMenu(which, command.id == CmdBattlePlaceList ? command.param % 1000 : 0));
            return true;
        }
        case CmdBattlePlaceUnit:
        {
            BattleMap* bm = dynamic_cast<BattleMap*>(battleMap.get());
            WarMap* map = ActiveWarMap();
            if (!bm || !map) return true;
            if (command.param == PlacePod)
            {
                bm->EditorLandPod();
                std::unique_ptr<Screen> keep = std::move(battleMap);
                Show(std::move(keep));
                return true;
            }
            const int type = command.param % 100000;
            const bool building = command.param >= 1000000;
            const bool players = bm->OrderingPlayers();
            // (round 487) a resource building (category 3) goes in the resources' lists, as the war map's own do
            auto u = map->Units().find(type);
            const int kind = !building ? 0 : u != map->Units().end() && u->second.category == 3 ? 4 : 2;
            const int counter = map->EditorAdd(type, bm->Sector(), players, kind);
            if (auto g = map->EditorGroup(counter))
            {
                g->list = kind + (players ? 0 : 1);
                // (round 458, [Editor] "Place by hologram") held under the mouse as a hologram until a click
                if (ini.GetInt("Editor", "Place by hologram", 0)) bm->EditorHold(std::move(*g));
                else bm->EditorPlace(std::move(*g));
            }
            else SDL_Log("Editor: type %d couldn't be made", type);
            std::unique_ptr<Screen> keep = std::move(battleMap);
            Show(std::move(keep));
            return true;
        }
        case CmdBattlePlaceScenery:
        {
            BattleMap* bm = dynamic_cast<BattleMap*>(battleMap.get());
            if (!bm) return true;
            bm->EditorPlaceScenery(command.param);
            std::unique_ptr<Screen> keep = std::move(battleMap);
            Show(std::move(keep));
            return true;
        }
        case WarMap::PlayUndoCommand:
        {
            // (round 482, V034-PLAN.md 1.7d) a single-player game stepped back to before its last order, or on again:
            // the war map opened from the game as it was, as a load is, the slot and its file left as they are
            WarMap* map = ActiveWarMap();
            if (!map || InMatch() || networkGame) return true;
            auto& from = command.param == 1 ? playRedo : playUndo;
            auto& to = command.param == 1 ? playUndo : playRedo;
            if (from.empty()) { map->Message(res.String(enginetext::PlNoUndo)); return true; }
            // (the owner: "make sure undo cant do if units have started moving between sectors ... the same spirit"
            // as the right button's cancel, which only calls back a route that hasn't started)
            if (command.param != 1 && map->AnySetOff(from.back().sent)) { map->Message(res.String(enginetext::PlSetOff)); return true; }
            auto now = map->SaveData();
            if (!now) return true;
            PlayPoint back = std::move(from.back());
            from.pop_back();
            to.push_back({ std::move(*now), back.sent });
            StartWarMap(lastGamePath, {}, playingSlot, false, &back.bytes);
            if (WarMap* again = ActiveWarMap())
                again->Message(command.param == 1 ? res.String(enginetext::PlRedone)
                                                  : enginetext::FillText(res.String(enginetext::PlUndone), std::to_string(playUndo.size())));
            return true;
        }
        case CmdEditorUndo:
        {
            // (round 393) the save as it was before the last edit, written back and opened again as an edit is
            if (editUndo.empty() || editUndoPath != lastGamePath) return true;
            std::vector<uint8_t> before = std::move(editUndo.back());
            editUndo.pop_back();
            // (round 483) the Multiverse line as it was with it (a home moved back), written before the reload reads it
            if (!editUndoLine.empty())
            {
                const std::string line = std::move(editUndoLine.back());
                editUndoLine.pop_back();
                if (!line.empty() && playingEarth && line != skirmish::Describe(*playingEarth))
                {
                    const std::string text = line + "\r\n";
                    WriteSaveFile(SlotFile(playingSlot).string() + ".multiverse", std::vector<uint8_t>(text.begin(), text.end()));
                }
            }
            // (round 584) the sectors' deposits as they were with it, written before the reload reads them
            if (!editUndoDeposits.empty())
            {
                WriteDepositsFile(editUndoDeposits.back());
                editUndoDeposits.pop_back();
            }
            depositWheelUndo = {};
            undoing = true;
            const bool done = ApplySaveEdit([&](SaveFile& save) { save = SaveFile::Parse(before); return true; });
            undoing = false;
            if (WarMap* map = ActiveWarMap(); map && done) map->Message(res.String(enginetext::EdUndone));
            if (ActiveWarMap() && command.param != 1) Show(WarMapMenu());
            else if (warMap) Show(std::move(warMap));   // (round 479: Ctrl+Z on the map stays there)
            return true;
        }
        case CmdEditorAi:
            if (WarMap* map = ActiveWarMap(); map && map->Editing())
            {
                map->SetEditor(true, !map->Hotseat());
                ShowAgain();
            }
            return true;
        case CmdSaveEditor:
            // (round 398, TASKLIST A4) from the earth editor (its E) back there; from Options back to them
            if (screen && screen->Id() >= 0x9054 && screen->Id() <= 0x9070) saveEditorFrom = 0x9054;
            else if (screen && screen->Id() != CmdSaveEditor && screen->Id() != CmdCampaignMaker) saveEditorFrom = 0x8E;
            ShowMenu(SaveEditorMenu(command.param), saveEditorFrom);
            return true;
        case CmdEditorNew:
        {
            // the first free campaign slot, made as a new campaign is (the side's start file, named as the editor's)
            SwitchSide(command.param == 1);     // (update 351: the side asked for, whichever the menus show)
            campaign = Campaign::Regular;
            customCampaign = false;
            int slot = 0;
            for (int s = SaveSlot::First; s <= SaveSlot::Max && !slot; s++)
                if (!files.Resolve(KindPath(Regular, res.Human(), s))) slot = s;
            if (!slot || !NewCampaignFile(slot, res.String(enginetext::EdNewSaveName)))
            {
                SDL_Log("Editor: no new save could be made (%s)", slot ? "the start file couldn't be written" : "every slot is taken");
                auto m = NewMenu(0x9009);           // (the bad save's menu, FrontEnd.cpp's CmdBadSave)
                m->AddHeadingText(res.String(enginetext::EdChooseSave));
                m->AddTextBlock(m->WrapBlock(res.String(enginetext::EdNoNewSave)));
                m->AddBottomButton(CmdSaveEditor, 0x40F);
                Show(std::move(m));
                return true;
            }
            SDL_Log("Editor: a new save made in slot %d", slot);
            return EditorCommand({ CmdEditorOpen, (command.param == 1 ? 1 : 0) * 100000 + Regular * 10000 + slot });
        }
        case CmdCampaignMaker:
            ShowMenu(CampaignMakerMenu(), CmdSaveEditor);
            return true;
        case CmdMakerStart:
        {
            if (command.param == 20)
            {
                makerSeed = skirmish::FreshSeed();
                ShowMenu(CampaignMakerMenu(), CmdSaveEditor);
                return true;
            }
            const bool human = command.param % 10 == 1, randomMap = command.param >= 10;
            makerSeedSlot = 0;
            EditorCommand({ CmdEditorNew, human ? 1 : 0 });
            WarMap* map = ActiveWarMap();
            if (!map || !map->Editing()) return true;      // (no new save: CmdEditorNew said why)
            if (randomMap)
            {
                // the skirmish's random campaign maker (WarMap::MakeSkirmishCampaign) on the new save, from the seed:
                // its settings drawn as the Skirmish menu's War map draws them, so the same seed and side make the
                // same map there and here
                if (!makerSeed) makerSeed = skirmish::FreshSeed();
                skirmish::Settings s;
                s.kind = skirmish::Kind::WarMap;
                s.seed = *makerSeed;
                s.faction = human ? 0 : 1;
                s = skirmish::Resolve(s, [](int) { return std::vector<int>{}; });
                if (map->MakeSkirmishCampaign(s))
                {
                    random::StartMatch(skirmish::GameSeed(s.seed));
                    map->Message(res.String(enginetext::SkWarMap) + ": " + skirmish::Code(s.seed));
                    WriteEditedSlot();
                    makerSeedSlot = playingSlot;
                    makerSeedUsed = s.seed;
                    SDL_Log("Campaign maker: a random map from seed %s in slot %d", skirmish::Code(s.seed).c_str(), playingSlot);
                }
                else SDL_Log("Campaign maker: the random map from seed %s couldn't be made", skirmish::Code(s.seed).c_str());
            }
            return true;
        }
        case CmdSaveAsCampaign:
            if (WarMap* map = ActiveWarMap(); map && map->Editing())
            {
                if (makerName.empty()) makerName = SaveSlot::NameAt(files, lastGamePath).value_or("");
                ShowMenu(SaveAsCampaignMenu(), 0x80B5);
            }
            return true;
        case CmdSaveForOriginal:
        {
            // (round 429, the owner: saves scaled between the original and the new executable, on every system) the
            // game as it stands, in the original's form (hooks::ConvertForOriginal: its slot's name, groups past five
            // split, keeping every unit), written to a folder of its own so it never takes one of the original's
            // slots by surprise; the player puts it beside Human.000 to load it there
            WarMap* map = ActiveWarMap();
            if (!map) return true;
            auto data = map->SaveData();
            const std::string from = std::filesystem::path(lastGamePath.empty() ? std::string(res.Human() ? "Human.001" : "Martian.001") : lastGamePath).filename().string();
            hooks::Conversion c = data ? hooks::ConvertForOriginal(from, *data) : hooks::Conversion{};
            // (round 437, the owner: the pods "in the save .000 format ... could apply to ported saves") the original
            // drops a pod every interval while fewer than 8 have come (the save's pod count, 0x41A330): so the count is
            // set for the pods this game would still have, none for a campaign without pods, [Tweak] "Pods" less those
            // come (the original can't give more than 8 in all)
            if (c.ok)
                try
                {
                    SaveFile save = SaveFile::Parse(c.bytes);
                    const auto word = SaveSlot::CampaignWord(files, lastGamePath);
                    const bool podsOn = word ? HasPods(Campaign(*word & CampaignFlags::KindMask), *word) : HasPods(campaign, 0);
                    int total = 8, hours = 24;
                    PodRules(total, hours);     // (the campaign's, a mod's or [Tweak]'s, as the engine's own game)
                    const int left = podsOn ? std::max(0, total - int(save.pods)) : 0;
                    const uint32_t forOriginal = uint32_t(std::clamp(8 - left, 0, 8));
                    if (forOriginal != save.pods)
                    {
                        c.changes.push_back(enginetext::FillText(res.String(enginetext::ExPods), std::to_string(std::min(left, 8))));
                        SDL_Log("For the original: the pod count %u made %u (%d still to come)", save.pods, forOriginal, std::min(left, 8));
                        save.pods = forOriginal;
                        c.bytes = save.Write();
                    }
                }
                catch (const std::exception& e) { SDL_Log("For the original: the pods left as they are (%s)", e.what()); }
            if (screen && screen->Id() != WarMap::Id && warMap) Show(std::move(warMap));
            map = ActiveWarMap();
            if (!c.ok)
            {
                SDL_Log("For the original: not made (%s)", c.reason.c_str());
                if (map) map->Message(enginetext::FillText(res.String(enginetext::EdForOriginalNot), c.reason.empty() ? std::string("?") : c.reason));
                return true;
            }
            // (round 493) what it changes by itself said first; chosen again, it's saved
            {
                std::string changes, note;
                for (const std::string& ch : c.changes) changes += (changes.empty() ? "" : "; ") + ch;
                if (OriginalExportWarn("save", changes, note)) { if (map) map->Message(note); return true; }
            }
            const std::filesystem::path folder = files.Root() / "For the original";
            std::error_code ec;
            std::filesystem::create_directories(folder, ec);
            if (!WriteSaveFile(folder / c.name, c.bytes)) { SDL_Log("For the original: couldn't write %s", (folder / c.name).string().c_str()); return true; }
            SDL_Log("For the original: written as %s (%s)", (folder / c.name).string().c_str(), c.reason.c_str());
            if (map) map->Message(enginetext::FillText(res.String(enginetext::EdForOriginalDone), c.name));
            return true;
        }
        case CmdSaveCampaignNow:
        {
            if (screen && screen->Id() == WarMap::Id) warMap.reset(static_cast<WarMap*>(screen.release()));
            std::string written;
            int refusal = 0;
            const bool ok = WriteCampaignFiles(written, refusal);
            if (!ok)
            {
                auto m = std::make_unique<Menu>(CmdSaveAsCampaign, res, settings.colours, 0, warmap::PaletteGroup);
                m->AddHeadingText(res.String(enginetext::EdSaveAsCampaign));
                m->AddTextBlock(m->WrapBlock(res.String(refusal ? refusal : enginetext::EdCampaignNotSaved)));
                m->AddBottomButton(0x80B5, 0x40F);
                ShowMenu(std::move(m), 0x80B5);
                return true;
            }
            if (warMap) Show(std::move(warMap));
            if (WarMap* map = ActiveWarMap()) map->Message(enginetext::FillText(res.String(enginetext::EdCampaignSaved), written));
            return true;
        }
        case CmdEditSector:
            if (WarMap* map = ActiveWarMap(); map && map->Editing())
            {
                if (screen && screen->Id() == WarMap::Id) warMap.reset(static_cast<WarMap*>(screen.release()));
                editSector = command.param;
                Show(EditSectorMenu(editSector));
            }
            return true;
        case CmdEditBack:
            if (warMap) Show(std::move(warMap));
            return true;
        case CmdEditOwner:
            ApplySaveEdit([this](SaveFile& save) {
                SaveSector& sec = save.Sector(editSector);
                sec.SetOwner((sec.Owner() + 1) % 3);     // (0 the Humans, 1 the Martians, 2 no one, in turn)
                SDL_Log("Editor: sector %d's holder now %d", editSector, sec.Owner());
                return true;
            });
            Show(EditSectorMenu(editSector));
            return true;
        case CmdEditBattle:
        {
            // (round 595, TASKLIST B1, the owner: "being able to set up a series of conflicts that could play out one
            // after the other could be useful for custom campaigns") the sector's battle one place sooner (the first's
            // to the end), written to the save as any edit
            WarMap* map = ActiveWarMap();
            if (!map || !map->Editing()) return true;
            const auto before = map->SaveData();
            map->BattleSooner(editSector);
            if (before) ApplySaveEdit([](SaveFile&) { return true; }, &*before);
            Show(EditSectorMenu(editSector));
            return true;
        }
        case CmdEditHome:
        {
            // (round 483, V034-PLAN.md 1.8; the owner: "less while it was running and more during the editor phases")
            // the side's home moved to this sector: the line's homes= changed and written beside the save, the side's
            // base (its constructions in the old home, which stand on the home's borrowed battle map, London's or the
            // landing's, and so go with it) moved over, the sector made the side's; the earth made again on the reload
            WarMap* map = ActiveWarMap();
            if (!map || !playingEarth || !MultiverseGame() || playingSlot < SaveSlot::First) return true;
            const bool human = command.param == 0;
            const int from = human ? warmap::Geo().humanHome : warmap::Geo().martianHome;
            const int other = human ? warmap::Geo().martianHome : warmap::Geo().humanHome;
            const int to = editSector;
            if (to == from || to == other || to < 1) { Show(EditSectorMenu(editSector)); return true; }
            const size_t list = (human == map->PlayersHuman()) ? 2 : 3;
            skirmish::Settings line = *playingEarth;
            (human ? line.humanHome : line.martianHome) = to;
            (human ? line.martianHome : line.humanHome) = other;
            const bool done = ApplySaveEdit([&](SaveFile& save) {
                auto& old = save.Sector(from).lists[list];
                auto& here = save.Sector(to).lists[list];
                SDL_Log("Editor: the %s' home moved from sector %d to %d, %zu constructions with it", human ? "Humans" : "Martians", from, to, old.size());
                for (SaveObject& o : old) here.push_back(std::move(o));
                old.clear();
                save.Sector(to).SetOwner(human ? 0 : 1);
                const std::string text = skirmish::Describe(line) + "\r\n";
                return WriteSaveFile(SlotFile(playingSlot).string() + ".multiverse", std::vector<uint8_t>(text.begin(), text.end()));
            });
            if (WarMap* again = ActiveWarMap(); again && done)
                again->Message(enginetext::FillText(enginetext::FillText(res.String(enginetext::EdHomeMoved),
                    res.String(human ? enginetext::SkHumans : enginetext::SkMartians)), res.String(warmap::NameText(to))));
            Show(EditSectorMenu(editSector));
            return true;
        }
        case CmdEditRemove:
            ApplySaveEdit([this, &command](SaveFile& save) {
                auto& list = save.Sector(editSector).lists[size_t(std::clamp(command.param / 1000, 0, 5))];
                const size_t at = size_t(command.param % 1000);
                if (at >= list.size()) return false;
                SDL_Log("Editor: sector %d: type %d removed from list %d", editSector, list[at].Type(), command.param / 1000);
                list.erase(list.begin() + long(at));
                return true;
            });
            Show(EditSectorMenu(editSector));
            return true;
        case CmdEditObject:
            editObject = command.param;
            Show(EditObjectMenu());
            return true;
        case WarMap::EditBuildingsCommand:
            if (WarMap* map = ActiveWarMap(); map && map->Editing())
            {
                if (screen && screen->Id() == WarMap::Id) warMap.reset(static_cast<WarMap*>(screen.release()));
                Show(EditBuildingsMenu(command.param / 1000, command.param % 1000));
            }
            return true;
        case EditHoldCommand:
        {
            // (round 481) a building picked (param faction x 100000 + type; 0 none): held on the map for whichever side is
            // of its faction (the side being ordered when both are)
            WarMap* map = ActiveWarMap();
            if (!map) return true;
            if (command.param > 0)
            {
                const int faction = command.param / 100000, type = command.param % 100000;
                const bool viewedHuman = map->ViewingOther() ? map->OtherIsHuman() : map->PlayersHuman();
                const bool players = ((faction == 0) == viewedHuman) ? !map->ViewingOther() : map->ViewingOther();
                map->EditorHoldBuilding(type, players);
                map->Message(enginetext::FillText(res.String(enginetext::WmHolding), res.String(map->Units().at(type).nameText)));
            }
            if (warMap) Show(std::move(warMap));
            return true;
        }
        case WarMap::EditPlaceCommand:
        {
            // (round 481) the held building set down on a sector, then written to the save as any edit; Shift keeps it held
            WarMap* map = ActiveWarMap();
            if (!map || !map->Editing() || !map->HeldBuilding()) return true;
            const int type = map->HeldBuilding();
            const bool players = map->HeldPlayers(), keep = (SDL_GetModState() & SDL_KMOD_SHIFT) != 0;
            const auto before = map->SaveData();
            if (map->EditorPlaceBuilding(type, command.param, players) < 0) return true;
            const std::string name = res.String(map->Units().at(type).nameText);
            const bool kept = before && ApplySaveEdit([](SaveFile&) { return true; }, &*before);
            if (WarMap* again = ActiveWarMap())
            {
                if (keep) again->EditorHoldBuilding(type, players);
                std::string note = enginetext::FillText(enginetext::FillText(res.String(enginetext::WmPlaced), name), res.String(warmap::NameText(command.param)));
                if (!kept) note = enginetext::FillText(enginetext::FillText(res.String(enginetext::WmMovedKept), name), res.String(warmap::NameText(command.param)));
                again->Message(note);
            }
            if (warMap) Show(std::move(warMap));
            return true;
        }
        case WarMap::EditMoveCommand:
        {
            // (round 479, V034-PLAN.md 1.7) counters dragged to another sector on the war map: moved there, then the
            // game written to its save as any edit is, the save from before the move kept to undo
            WarMap* map = ActiveWarMap();
            if (!map || !map->Editing()) return true;
            const std::vector<int> which = map->TakeEditorDrop();
            const auto before = map->SaveData();
            if (!map->EditorMoveCounters(which, command.param)) return true;
            const bool kept = before && ApplySaveEdit([](SaveFile&) { return true; }, &*before);
            const std::string note = enginetext::FillText(enginetext::FillText(res.String(kept ? enginetext::WmMoved : enginetext::WmMovedKept),
                                                                               std::to_string(which.size())),
                                                          res.String(warmap::NameText(command.param)));
            if (WarMap* again = ActiveWarMap()) again->Message(note);
            if (warMap) Show(std::move(warMap));        // (the edit put the war map aside; back on screen)
            return true;
        }
        case WarMap::EditGroupCommand:
        {
            // (round 459) from the war map itself: each selected counter's first object, found in the save by its id,
            // one battle unit more or fewer as the object menu's rows do (1 to 256; past the original's most, said)
            WarMap* map = ActiveWarMap();
            if (!map || !map->Editing()) return true;
            const std::vector<int> ids = map->EditorSelectedIds();
            const bool more = command.param != 0;
            int n = 0, most = 0, type = 0;
            ApplySaveEdit([&](SaveFile& save) {
                bool any = false;
                std::vector<bool> used = save.UsedIds();
                // (each sector's lists, and the units on the move in the routes' lists)
                std::vector<std::pair<int, SaveObject*>> all;
                for (int sector = 1; sector <= int(save.sectors.size()); sector++)
                    for (auto& list : save.Sector(sector).lists)
                        for (SaveObject& o : list) all.push_back({ sector, &o });
                for (SaveRoute& r : save.routes)
                    for (SaveObject& o : r.objects) all.push_back({ int(r.origin), &o });
                for (auto [sector, op] : all)
                        {
                            SaveObject& o = *op;
                            if (std::find(ids.begin(), ids.end(), o.Id()) == ids.end() || o.list >= 2) continue;
                            const size_t had = o.BattleUnitCount();
                            if (more)
                            {
                                if (had >= 256 || !o.DuplicateLastVehicle()) continue;
                                const auto offsets = o.IdOffsets();
                                if (!offsets.empty())
                                {
                                    const int id = SaveFile::TakeId(used);
                                    for (int b = 0; b < 4; b++) o.bytes[offsets.back() + size_t(b)] = uint8_t(uint32_t(id) >> (8 * b));
                                }
                            }
                            else if (had <= 1 || !o.RemoveBattleUnit(had - 1)) continue;
                            any = true;
                            n = int(o.BattleUnitCount());
                            type = o.Type();
                            most = GroupMost(type);
                            SDL_Log("Editor: sector %d: type %d's group now %d", sector, type, n);
                        }
                return any;
            });
            if (WarMap* again = ActiveWarMap()) again->EditorSelectIds(ids);
            if (WarMap* again = ActiveWarMap(); again && n > 0)
            {
                const std::string line = enginetext::FillText(enginetext::FillText(res.String(n > most ? enginetext::EdGroupPast : enginetext::EdGroupWithin), std::to_string(n)), std::to_string(most));
                again->Message(line);
            }
            if (warMap) Show(std::move(warMap));        // (the edit put the war map aside; back on screen)
            return true;
        }
        case CmdEditGroup:
        {
            // a unit's group: one more (a copy of its last, with an id of its own) or one fewer, 1 to 256 (the save's
            // own bound); past the original's most it's said, in red, that the original game would crash on it
            const bool more = command.param >= 100000;
            ApplySaveEdit([this, more](SaveFile& save) {
                auto& list = save.Sector(editSector).lists[size_t(std::clamp(editObject / 1000, 0, 5))];
                const size_t at = size_t(editObject % 1000);
                if (at >= list.size()) return false;
                SaveObject& o = list[at];
                const size_t n = o.BattleUnitCount();
                if (more)
                {
                    if (n >= 256 || !o.DuplicateLastVehicle()) return false;
                    std::vector<bool> used = save.UsedIds();
                    const auto ids = o.IdOffsets();
                    if (!ids.empty())
                    {
                        const int id = SaveFile::TakeId(used);
                        for (int b = 0; b < 4; b++) o.bytes[ids.back() + size_t(b)] = uint8_t(uint32_t(id) >> (8 * b));
                    }
                }
                else if (n <= 1 || !o.RemoveBattleUnit(n - 1)) return false;
                SDL_Log("Editor: sector %d: type %d's group now %zu", editSector, o.Type(), o.BattleUnitCount());
                return true;
            });
            Show(EditObjectMenu());
            return true;
        }
        case CmdEditAddKind:
            Show(EditAddKindMenu());
            return true;
        case CmdEditAddList:
            // param: faction x 10000 + kind x 1000 + page (kind 0 units, 1 constructions, 2 resources)
            Show(EditAddMenu(command.param / 10000, command.param / 1000 % 10, command.param % 1000));
            return true;
        case CmdEditAdd:
        {
            // param: kind x 1000000 + faction x 100000 + type; made live as the game makes a new one, then the slot written
            const int kind = command.param / 1000000, faction = command.param / 100000 % 10, type = command.param % 100000;
            WarMap* map = ActiveWarMap();
            if (!map) return true;
            const bool players = (faction == 0) == map->PlayersHuman();
            const int made = map->EditorAdd(type, editSector, players, kind * 2);
            SDL_Log("Editor: sector %d: type %d added as %s (%s)", editSector, type, kind == 0 ? "a unit" : kind == 1 ? "a construction" : "a resource",
                    made >= 0 ? "made" : "not made");
            WriteEditedSlot();
            Show(EditSectorMenu(editSector));
            return true;
        }
        case CmdEditGame:
            if (WarMap* map = ActiveWarMap(); map && map->Editing()) ShowMenu(EditGameMenu(), 0x80B5);
            return true;
        case CmdEditDate:
            ApplySaveEdit([&command](SaveFile& save) {
                // a day or a month on, as the clock goes on (warmap::AdvanceDate: the hours elapsed, the hour, the day
                // and the month from 0, the year), and the clock's own hours with it
                static const int Days[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
                const int hours = 24 * (command.param == 2 ? Days[std::clamp(int(save.dateTime[4]), 0, 11)] : 1);
                warmap::AdvanceDate(save.dateTime, hours);
                save.hours += float(hours);
                SDL_Log("Editor: the date now %d/%d/%d", save.dateTime[3] + 1, save.dateTime[4] + 1, save.dateTime[5]);
                return true;
            });
            ShowMenu(EditGameMenu(), 0x80B5);
            return true;
        case CmdEditResearch:
            ShowMenu(EditResearchMenu(command.param / 1000, command.param % 1000), 0x80B5);
            return true;
        case CmdEditResearchDone:
        {
            WarMap* map = ActiveWarMap();
            if (!map) return true;
            const int faction = command.param / 10000, at = command.param % 10000;
            const bool players = (faction == 0) == map->PlayersHuman();
            if (Research* r = map->SideResearch(players))
            {
                const bool before = Research::notifications;
                Research::notifications = false;     // (no war map messages for each item, as the cheat does)
                if (at == 9999) r->CompleteWhere([](const Research::Item&) { return true; });
                else if (size_t(at) < r->Items().size())
                {
                    const int number = r->Items()[size_t(at)].number;
                    r->CompleteWhere([number](const Research::Item& item) { return item.number == number; });
                }
                Research::notifications = before;
                SDL_Log("Editor: %s research: %s done", faction == 0 ? "Human" : "Martian", at == 9999 ? "everything" : r->Items()[size_t(at)].name.c_str());
                WriteEditedSlot();
            }
            ShowMenu(EditResearchMenu(faction, (at == 9999 ? 0 : at) / PageRows(TypesPerPageBase, "Research")), 0x80B5);
            return true;
        }
        case CmdEditorOpen:
        {
            // (update 351) param: the side (1 Humans) x 100000 + the kind x 10000 + the slot; the game switched to that side
            SwitchSide(command.param / 100000 == 1);
            makerSeedSlot = 0;          // (update 354: a random map's seed is the save the maker made's only)
            makerName.clear();          // (and Save as a campaign's name starts as this save's)
            const int kind = command.param / 10000 % 10, slot = command.param % 10000;
            editingNetwork = kind == Network;
            campaign = kind == Civil ? CivilWarHere() : Campaign::Regular;
            customCampaign = kind == Custom;
            const std::string path = KindPath(kind, res.Human(), slot);
            editUndo.clear(); editUndoLine.clear(); editUndoDeposits.clear();     // (round 393: a game opened afresh, nothing of another's to undo)
            StartWarMap(path, {}, slot, true);
            if (WarMap* map = ActiveWarMap())
            {
                map->SetEditor(true, true);
                map->Message(res.String(enginetext::EdOpened));
                SDL_Log("Editor: %s opened (rules %s)", path.c_str(), RulesFingerprint().c_str());
            }
            else editingNetwork = false;
            return true;
        }
        default:
            return false;
        }
    }

    // (update 351) an edit through the save's own form: the war map's state as the game would save it, changed, written
    // to its slot and opened again in the editor (the side it showed, and whether the computer plays, kept), so what
    // the editor makes is a save as the game makes them
    bool FrontEnd::ApplySaveEdit(const std::function<bool(SaveFile&)>& edit, const std::vector<uint8_t>* before)
    {
        WarMap* map = ActiveWarMap();
        if (!map || playingSlot < SaveSlot::First || playingSlot > SaveSlot::Max)
        {
            SDL_Log("Editor: this game has no slot of its own to write the edit to");
            return false;
        }
        auto data = map->SaveData();
        if (!data) return false;
        // (round 483) a Multiverse game's line as it was, kept with the save to undo a home moved
        const std::string lineBefore = playingEarth && MultiverseGame() ? skirmish::Describe(*playingEarth) : std::string();
        try
        {
            SaveFile save = SaveFile::Parse(*data);
            if (!edit(save)) return false;
            // (round 595, TASKLIST B1) a sector the edit made contested goes at the end of the battles' order
            if (map->Editing()) save.AddNewBattles();
            const std::vector<uint8_t> bytes = save.Write();
            if (!WriteSaveFile(SlotFile(playingSlot), bytes)) return false;
            // (round 393, TASKLIST A1) what it was before, kept to undo (the last 200 edits of this game)
            if (!undoing)
            {
                if (editUndoPath != lastGamePath) { editUndo.clear(); editUndoLine.clear(); editUndoDeposits.clear(); editUndoPath = lastGamePath; }
                editUndo.push_back(before ? *before : *data);
                editUndoLine.push_back(lineBefore);
                editUndoDeposits.push_back(map->DepositsText());     // (round 584)
                depositWheelUndo = {};
                if (editUndo.size() > 200) { editUndo.erase(editUndo.begin()); editUndoLine.erase(editUndoLine.begin()); editUndoDeposits.erase(editUndoDeposits.begin()); }
            }
        }
        catch (const std::exception& e) { SDL_Log("Editor: the edit couldn't be made (%s)", e.what()); return false; }
        const bool hotseat = map->Hotseat(), other = map->ViewingOther();
        const int slot = playingSlot;
        const std::string path = lastGamePath;
        warMap.reset();
        StartWarMap(path, {}, slot, true);
        if (WarMap* again = ActiveWarMap())
        {
            again->SetEditor(true, hotseat);
            if (other) again->EditorSwitchSide();
        }
        if (screen && screen->Id() == WarMap::Id) warMap.reset(static_cast<WarMap*>(screen.release()));
        return true;
    }

    std::unique_ptr<Screen> FrontEnd::EditSectorMenu(int sector)
    {
        WarMap* map = ActiveWarMap();
        auto m = std::make_unique<Menu>(CmdEditSector, res, settings.colours, 0, warmap::PaletteGroup);
        m->AddHeadingText(res.String(enginetext::EdEditSector) + ": " + res.String(warmap::NameText(sector)));
        std::optional<SaveFile> save;
        if (map)
            if (auto data = map->SaveData())
                try { save = SaveFile::Parse(*data); } catch (const std::exception&) {}
        if (save && map)
        {
            const bool playersHuman = map->PlayersHuman();
            auto sideName = [&](bool human) { return res.String(human ? enginetext::SkHumans : enginetext::SkMartians); };
            const int owner = save->Sector(sector).Owner();
            m->AddButtonText(CmdEditOwner, res.String(enginetext::EdHeldBy) + ": " + (owner == 0 ? sideName(true) : owner == 1 ? sideName(false) : res.String(enginetext::EdNoOne)));
            // (round 595, TASKLIST B1) a contested sector's place in the battles' order: a click one place sooner
            if (const int place = map->BattlePlace(sector); place > 0)
            {
                const int of = int(map->BattleOrder().size());
                m->AddButtonText(CmdEditBattle, enginetext::FillText(enginetext::FillText(res.String(enginetext::BqRow), std::to_string(place)), std::to_string(of)));
                m->SetLastTip(res.String(enginetext::BqTip));
            }
            // (round 483, V034-PLAN.md 1.8) a Multiverse game's homes come from its line: either side's moved here
            if (playingEarth && MultiverseGame())
                for (int f = 0; f < 2; f++)
                {
                    const int home = f == 0 ? warmap::Geo().humanHome : warmap::Geo().martianHome;
                    if (home == sector) m->AddHeadingText(enginetext::FillText(res.String(enginetext::EdHomeIs), sideName(f == 0)));
                    else if (sector != (f == 0 ? warmap::Geo().martianHome : warmap::Geo().humanHome))
                        m->AddButtonText(CmdEditHome, enginetext::FillText(res.String(enginetext::EdHomeHere), sideName(f == 0)), f);
                }
            // the objects: the H lists the side played, the A lists the other (units, constructions, resources)
            int rows = 0;
            for (int list = 0; list < 6 && rows < 7; list++)
            {
                const bool human = (list % 2 == 0) == playersHuman;
                const auto& objects = save->Sector(sector).lists[size_t(list)];
                for (size_t i = 0; i < objects.size() && rows < 7; i++, rows++)
                {
                    const int type = objects[i].Type();
                    auto u = map->Units().find(type);
                    const std::string name = u != map->Units().end() && u->second.nameText ? res.String(u->second.nameText) : "#" + std::to_string(type);
                    // (round 387) a unit shows its group's size, red past the original's most; a click opens its menu
                    std::string row = sideName(human) + ", " + name;
                    const size_t group = list < 2 ? objects[i].BattleUnitCount() : 0;
                    if (group) row += " (" + std::to_string(group) + ")";
                    m->AddButtonText(CmdEditObject, row, list * 1000 + int(i));
                    if (group > size_t(GroupMost(type))) m->WarnLast();
                }
            }
            m->AddButtonText(CmdEditAddKind, res.String(enginetext::EdAdd));
            if (StateBrowserOn()) m->AddButtonText(CmdStateOpen, res.String(enginetext::SvOpen), sector);
        }
        else m->AddTextBlock(m->WrapBlock(res.String(enginetext::EdNoNewSave)));
        m->AddBottomButton(CmdEditBack, 0x40F);
        m->SetPrevious(WarMap::Id);
        return m;
    }

    // (round 387, the owner: the save editor's "limit lens" for groups) an object's menu: removed, or a unit's group
    // made larger or smaller; the original's most (8, [Editor] "Most to a group") said, and past it in red
    int FrontEnd::GroupMost() const { return std::clamp(ini.GetInt("Editor", "Most to a group", 8), 1, 256); }

    // (round 405, TASKLIST Q6 / 0n, the owner: "limit 8 (handling machine and digger 4)") a kind's own most: the types
    // the original fields one at a time (the handling machines, the digging machines, the scouts' like) take
    // [Editor] "Most to a group of singles" (4), the rest "Most to a group" (8)
    int FrontEnd::GroupMost(int type) const
    {
        if (const WarMap* map = ActiveWarMap())
            if (auto u = map->Units().find(type); u != map->Units().end() && u->second.battleUnits == 1)
                return std::clamp(ini.GetInt("Editor", "Most to a group of singles", 4), 1, 256);
        return GroupMost();
    }

    std::unique_ptr<Screen> FrontEnd::EditObjectMenu()
    {
        WarMap* map = ActiveWarMap();
        auto m = std::make_unique<Menu>(CmdEditObject, res, settings.colours, 0, warmap::PaletteGroup);
        std::optional<SaveFile> save;
        if (map)
            if (auto data = map->SaveData())
                try { save = SaveFile::Parse(*data); } catch (const std::exception&) {}
        const int list = std::clamp(editObject / 1000, 0, 5);
        const size_t at = size_t(editObject % 1000);
        if (!save || !map || at >= save->Sector(editSector).lists[size_t(list)].size())
        {
            m->AddTextBlock(m->WrapBlock(res.String(enginetext::EdNoNewSave)));
            m->AddBottomButton(CmdEditSector, 0x40F);
            return m;
        }
        const SaveObject& o = save->Sector(editSector).lists[size_t(list)][at];
        auto u = map->Units().find(o.Type());
        const std::string name = u != map->Units().end() && u->second.nameText ? res.String(u->second.nameText) : "#" + std::to_string(o.Type());
        m->AddHeadingText(name);
        if (list < 2)
        {
            const int n = int(o.BattleUnitCount()), most = GroupMost(o.Type());
            m->AddButtonText(CmdEditGroup, enginetext::FillText(res.String(enginetext::EdGroupMore), std::to_string(n)), 100000);
            m->AddButtonText(CmdEditGroup, enginetext::FillText(res.String(enginetext::EdGroupLess), std::to_string(n)), 0);
            const std::string note = enginetext::FillText(enginetext::FillText(res.String(n > most ? enginetext::EdGroupPast : enginetext::EdGroupWithin), std::to_string(n)), std::to_string(most));
            m->AddButtonText(CmdEditObject, note, editObject);
            if (n > most) m->WarnLast();
        }
        m->AddButtonText(CmdEditRemove, res.String(enginetext::EdRemove), editObject);
        m->AddBottomButton(CmdEditSector, 0x40F);
        m->SetPrevious(CmdEditSector);
        return m;
    }

    // (update 352) what to add, and for whom
    std::unique_ptr<Screen> FrontEnd::EditAddKindMenu()
    {
        auto m = std::make_unique<Menu>(CmdEditAddKind, res, settings.colours, 0, warmap::PaletteGroup);
        m->AddHeadingText(res.String(enginetext::EdAdd) + ": " + res.String(warmap::NameText(editSector)));
        static const int Texts[2][3] = { { enginetext::EdAddHuman, enginetext::EdAddHumanBuilding, enginetext::EdAddHumanResource },
                                         { enginetext::EdAddMartian, enginetext::EdAddMartianBuilding, enginetext::EdAddMartianResource } };
        for (int faction = 0; faction < 2; faction++)
            for (int kind = 0; kind < 3; kind++)
                m->AddButtonText(CmdEditAddList, res.String(Texts[faction][kind]), faction * 10000 + kind * 1000);
        m->AddBottomButton(CmdEditSector, 0x40F);
        return m;
    }

    // a faction's types of a kind (units: category 1; constructions: 2; resources: 3), a page at a time
    // (round 395, TASKLIST A3, the owner: "both factions' build menus, H swapping") the battle editor's U: a page of
    // either faction's units, H (or its row) the other faction's; one picked is made on the war map in the battle's
    // sector for the side being ordered (a Martian unit can be the Humans' own: TASKLIST 29a) and set down where the
    // mouse was. Kept with the save as any unit is.
    std::unique_ptr<Screen> FrontEnd::BattlePlaceMenu(int faction, int page)
    {
        // (round 396: buildings too) param: kind x 10000 + faction x 1000 + page; kind 0 units, 1 buildings; (round 487,
        // V034-PLAN.md 1.9) 2 everything else: the scenery standing on this map, then 3 every type with something to
        // show (trees, houses, lamps, rocks, the original's unnamed objects by their number and code)
        const int kind = std::clamp(faction / 10, 0, 3);
        faction = std::clamp(faction % 10, 0, 1);
        WarMap* map = ActiveWarMap();
        auto m = std::make_unique<Menu>(CmdBattlePlaceList, res, settings.colours, 0, 0x2F0);
        if (kind >= 2)
        {
            std::vector<int> types;
            const BattleMap* bm = dynamic_cast<const BattleMap*>(battleMap.get());
            if (map && kind == 2 && bm)
                for (int t : bm->EditorSceneryHere()) types.push_back(t);
            // (round 514, V034-PLAN.md 2.21) the same list as the editor's Build Lists' scenery: by category, then number
            if (map && kind == 3) types = map->SceneryTypes();
            const size_t per = size_t(std::max(1, PageRows(TypesPerPageBase, "Units") - 1));
            const int pages = std::max(1, int((types.size() + per - 1) / per));
            page = std::clamp(page, 0, pages - 1);
            char heading[96];
            std::snprintf(heading, sizeof heading, "%s (%d / %d)", res.String(kind == 2 ? enginetext::EdSceneryHere : enginetext::EdSceneryAll).c_str(), page + 1, pages);
            m->AddHeadingText(heading);
            for (size_t i = size_t(page) * per; i < types.size() && i < size_t(page + 1) * per; i++)
            {
                const ObjOjd::UnitData& u = map->Units().at(types[i]);
                std::string name = u.nameText ? res.String(u.nameText) : std::string();
                if (name.empty()) name = std::to_string(types[i]) + (u.code.empty() ? "" : " (" + u.code + ")");
                m->AddButtonText(CmdBattlePlaceScenery, name, types[i]);
            }
            if (pages > 1) m->AddButtonText(CmdBattlePlaceList, res.String(enginetext::EdMoreTypes), kind * 10000 + (page + 1) % pages);
            if (pages > 5) m->AddButtonText(CmdBattlePlaceList, res.String(enginetext::EdTenOn), kind * 10000 + (page + 10) % pages);
            m->AddButtonText(CmdBattlePlaceList, res.String(kind == 2 ? enginetext::EdSceneryAll : enginetext::EdSceneryHere), (5 - kind) * 10000);
            m->AddButtonText(CmdBattlePlaceList, res.String(enginetext::EdAddHuman), 0);
            m->AddBottomButton(BattleMap::MenuCommand, 0x40F);
            m->SetPrevious(BattleMap::Id);
            return m;
        }
        static const int Heads[2][2] = { { enginetext::EdAddHuman, enginetext::EdAddMartian },
                                         { enginetext::EdAddHumanBuilding, enginetext::EdAddMartianBuilding } };
        m->AddHeadingText(res.String(Heads[kind][faction]));
        std::vector<int> types;
        if (map)
            for (const auto& [type, u] : map->Units())
                if ((u.category == kind + 1 || (kind == 1 && u.category == 3)) && u.faction == faction && u.nameText && type != 59) types.push_back(type);
        // (round 461, the owner: "for the pod ... we can find it in a menu somewhere, like the build menu alongside
        // everything else") the Martians' units list a pod as well, a row of each page (so the menu still fits 640x480)
        const bool pod = kind == 0 && faction == 1;
        const size_t per = size_t(std::max(1, PageRows(TypesPerPageBase, "Units") - 1 - (pod ? 1 : 0)));    // (round 487: one row for Everything else)
        const int pages = std::max(1, int((types.size() + per - 1) / per));
        page = std::clamp(page, 0, pages - 1);
        if (pod) m->AddButtonText(CmdBattlePlaceUnit, res.String(enginetext::EdPlacePod), PlacePod);
        for (size_t i = size_t(page) * per; i < types.size() && i < size_t(page + 1) * per; i++)
        {
            m->AddButtonText(CmdBattlePlaceUnit, res.String(map->Units().at(types[i]).nameText), kind * 1000000 + faction * 100000 + types[i]);
            if (types[i] == 122) m->WarnLast();     // (the Matter Transfer Station: LENS.md "The tip")
        }
        if (pages > 1) m->AddButtonText(CmdBattlePlaceList, res.String(enginetext::EdMoreTypes), kind * 10000 + faction * 1000 + (page + 1) % pages);
        // the other faction's, then the other kind
        m->AddButtonText(CmdBattlePlaceList, res.String(Heads[kind][1 - faction]), kind * 10000 + (1 - faction) * 1000);
        m->AddButtonText(CmdBattlePlaceList, res.String(Heads[1 - kind][faction]), (1 - kind) * 10000 + faction * 1000);
        m->AddButtonText(CmdBattlePlaceList, res.String(enginetext::EdEverythingElse), 2 * 10000);     // (round 487)
        m->AddBottomButton(BattleMap::MenuCommand, 0x40F);
        m->SetPrevious(BattleMap::Id);
        return m;
    }

    // (round 486, V034-PLAN.md 1.7j, docs/MODERN.md "Unit records") the battle map editor's E over the held battle:
    // a type's records as sliders in tenths of the game's own (10% to 300%), each change made at once in the war map's
    // tables, which the battle reads as it runs (the type's health kept in proportion); type -1 - page: the types on
    // the map, a page at a time
    std::unique_ptr<Screen> FrontEnd::UnitRecordsMenu(int type)
    {
        WarMap* map = ActiveWarMap();
        BattleMap* bm = dynamic_cast<BattleMap*>(battleMap.get());
        auto m = std::make_unique<Menu>(BattleMap::UnitRecordsCommand, res, settings.colours, 0, 0x2F0);
        auto shown = map ? map->Units().find(type) : decltype(map->Units().end()){};
        if (!map || type <= 0 || shown == map->Units().end() || !shown->second.nameText)
        {
            m->AddHeadingText(res.String(enginetext::UrPick));
            std::vector<int> types;
            if (map && bm)
                for (int t : bm->EditorTypesHere())
                    if (auto u = map->Units().find(t); u != map->Units().end() && u->second.nameText && t != 59) types.push_back(t);
            const size_t per = size_t(PageRows(TypesPerPageBase, "Units"));
            const int pages = std::max(1, int((types.size() + per - 1) / per));
            const int page = std::clamp(type < 0 ? -1 - type : 0, 0, pages - 1);
            for (size_t i = size_t(page) * per; i < types.size() && i < size_t(page + 1) * per; i++)
                m->AddButtonText(BattleMap::UnitRecordsCommand, res.String(map->Units().at(types[i]).nameText), types[i]);
            if (pages > 1) m->AddButtonText(CmdUnitRecordsList, res.String(enginetext::EdMoreTypes), (page + 1) % pages);
            m->AddBottomButton(BattleMap::MenuCommand, 0x40F);
            m->SetPrevious(BattleMap::Id);
            return m;
        }
        m->AddHeadingText(enginetext::FillText(res.String(enginetext::UrHeading), res.String(shown->second.nameText)));
        static const std::pair<const char*, int> Fields[] = { { "health", enginetext::UrHealth }, { "sight", enginetext::UrSight },
            { "speed", enginetext::UrSpeed }, { "build", enginetext::UrBuild }, { "research", enginetext::UrResearch },
            { "most", enginetext::UrMost } };
        const auto base = unitBase.find(type);
        for (const auto& [name, textId] : Fields)
        {
            double was = 0, now = 0;
            if (base == unitBase.end() || !ObjOjd::GetUnitField(base->second, name, was) || !ObjOjd::GetUnitField(shown->second, name, now)) continue;
            if (!(was > 0)) continue;       // (nothing to scale: a building's speed, a type never researched)
            const int tenths = std::clamp(int(std::lround(now / was * 10.0)), 1, 30);
            const std::string label = res.String(textId), key = name;
            const bool whole = key != "build";
            m->AddSlider(tenths - 1, 29, [label, was, whole](int v) {
                    const double value = was * double(v + 1) / 10.0;
                    char text[96];
                    if (whole) std::snprintf(text, sizeof text, "%s - %ld (%d%%)", label.c_str(), std::lround(value), (v + 1) * 10);
                    else std::snprintf(text, sizeof text, "%s - %.1f (%d%%)", label.c_str(), value, (v + 1) * 10);
                    return std::string(text);
                },
                [this, type, key, was](Button& b) {
                    WarMap* map = ActiveWarMap();
                    BattleMap* bm = dynamic_cast<BattleMap*>(battleMap.get());
                    if (!map) return;
                    const int before = bm ? bm->EditorMaxHealth(type) : 0;
                    const double value = was * double(b.value + 1) / 10.0;
                    map->SetUnitField(type, key, value);
                    if (b.value + 1 == 10) { unitEdits[type].erase(key); if (unitEdits[type].empty()) unitEdits.erase(type); }
                    else unitEdits[type][key] = value;
                    unitEditsPath = lastGamePath;
                    if (bm && before > 0 && key == "health") bm->EditorHealthScaled(type, double(bm->EditorMaxHealth(type)) / double(before));
                });
        }
        m->AddTextBlock(m->WrapBlock(unitRecordsNote.empty() ? res.String(enginetext::UrHelp) : unitRecordsNote));
        m->AddButtonText(CmdUnitRecordsPut, res.String(enginetext::UrPutBack), type);
        m->AddButtonText(CmdUnitRecordsSave, res.String(enginetext::UrSave), type);
        m->AddButtonText(CmdUnitRecordsList, res.String(enginetext::UrPick), 0);
        m->AddBottomButton(BattleMap::MenuCommand, 0x40F);
        m->SetPrevious(BattleMap::Id);
        return m;
    }

    // every session change undone, the tables as loaded again
    void FrontEnd::PutBackAiEdits()
    {
        if (WarMap* map = ActiveWarMap())
        {
            for (const auto& [name, value] : aiEdits.tweaks)
                if (auto base = aiBase.tweaks.find(name); base != aiBase.tweaks.end()) map->SetAiTweak(name, float(base->second));
            for (const auto& [type, value] : aiEdits.weights)
            {
                auto base = aiBase.weights.find(type);
                map->SetAiWeight(type, base == aiBase.weights.end() ? 0 : base->second);
            }
        }
        aiEdits = {};
    }

    // (round 488, V034-PLAN.md 1.7j, docs/MODERN.md "AI tables") the battle map editor's A over the held battle: the war
    // map AI's [Tweak] values, seven a page, as sliders in tenths of the loaded value (10% to 300%), and a type's
    // strength (0% to 300%), each changed at once in the war map, whose AI reads them when it runs again. view: 0 / 1
    // the tweaks' pages, 0x10000 + type a type's strength, -1 - page the types on the map
    std::unique_ptr<Screen> FrontEnd::AiTablesMenu(int view)
    {
        WarMap* map = ActiveWarMap();
        BattleMap* bm = dynamic_cast<BattleMap*>(battleMap.get());
        auto m = std::make_unique<Menu>(BattleMap::AiTablesCommand, res, settings.colours, 0, 0x2F0);
        auto finish = [&]() {
            m->AddTextBlock(m->WrapBlock(aiTablesNote.empty() ? res.String(enginetext::AtHelp) : aiTablesNote));
            m->AddButtonText(CmdAiTablesPut, res.String(enginetext::AtPutBack), view);
            m->AddButtonText(CmdAiTablesSave, res.String(enginetext::UrSave), view);
            m->AddButtonText(0x9099, res.String(enginetext::EdsAi) + " (Ctrl+F7)");     // (round 490) the AI editor: AI.ojd itself
            m->AddBottomButton(BattleMap::MenuCommand, 0x40F);
            m->SetPrevious(BattleMap::Id);
        };
        if (!map) { finish(); return m; }
        if (view < 0)
        {
            m->AddHeadingText(res.String(enginetext::AtPick));
            std::vector<int> types;
            if (bm)
                for (int t : bm->EditorTypesHere())
                    if (auto u = map->Units().find(t); u != map->Units().end() && u->second.nameText && t != 59) types.push_back(t);
            const size_t per = size_t(PageRows(TypesPerPageBase, "Units"));
            const int pages = std::max(1, int((types.size() + per - 1) / per));
            const int page = std::clamp(-1 - view, 0, pages - 1);
            for (size_t i = size_t(page) * per; i < types.size() && i < size_t(page + 1) * per; i++)
                m->AddButtonText(CmdAiTablesView, res.String(map->Units().at(types[i]).nameText), 0x10000 + types[i]);
            if (pages > 1) m->AddButtonText(CmdAiTablesView, res.String(enginetext::EdMoreTypes), -1 - (page + 1) % pages);
            m->AddButtonText(CmdAiTablesView, res.String(enginetext::AtNextPage), 0);
            m->AddBottomButton(BattleMap::MenuCommand, 0x40F);
            m->SetPrevious(BattleMap::Id);
            return m;
        }
        if (view >= 0x10000)
        {
            const int type = view - 0x10000;
            auto u = map->Units().find(type);
            const std::string name = u != map->Units().end() && u->second.nameText ? res.String(u->second.nameText) : std::to_string(type);
            m->AddHeadingText(enginetext::FillText(res.String(enginetext::AtStrength), name));
            auto base = aiBase.weights.find(type);
            const int was = base == aiBase.weights.end() ? 0 : base->second;
            auto now = map->AiWeights().find(type);
            if (was > 0)
            {
                const int tenths = std::clamp(int(std::lround(double(now == map->AiWeights().end() ? 0 : now->second) / was * 10.0)), 0, 30);
                const std::string label = res.String(enginetext::AtStrengthOf);
                m->AddSlider(tenths, 30, [label, was](int v) {
                        char text[96];
                        std::snprintf(text, sizeof text, "%s - %ld (%d%%)", label.c_str(), std::lround(was * v / 10.0), v * 10);
                        return std::string(text);
                    },
                    [this, type, was](Button& b) {
                        WarMap* map = ActiveWarMap();
                        if (!map) return;
                        const int value = int(std::lround(was * b.value / 10.0));
                        map->SetAiWeight(type, value);
                        if (b.value == 10) aiEdits.weights.erase(type);
                        else aiEdits.weights[type] = value;
                        aiEditsPath = lastGamePath;
                    });
            }
            m->AddButtonText(CmdAiTablesView, res.String(enginetext::AtTypes), -1);
            m->AddButtonText(CmdAiTablesView, res.String(enginetext::AtNextPage), 0);
            finish();
            return m;
        }
        const int page = std::clamp(view, 0, 1);
        m->AddHeadingText(enginetext::FillText(res.String(enginetext::AtHeading), std::to_string(page + 1) + "/2"));
        const auto& fields = WarMap::AiTweakFields();
        for (size_t i = size_t(page) * 7; i < fields.size() && i < size_t(page + 1) * 7; i++)
        {
            const std::string key = fields[i].first;
            auto base = aiBase.tweaks.find(key);
            const double was = base == aiBase.tweaks.end() ? 0.0 : base->second;
            if (!(was > 0)) continue;
            const double now = double(map->Tweaks().*(fields[i].second));
            const int tenths = std::clamp(int(std::lround(now / was * 10.0)), 1, 30);
            m->AddSlider(tenths - 1, 29, [key, was](int v) {
                    char text[128];
                    std::snprintf(text, sizeof text, "%s - %g (%d%%)", key.c_str(), was * double(v + 1) / 10.0, (v + 1) * 10);
                    return std::string(text);
                },
                [this, key, was](Button& b) {
                    WarMap* map = ActiveWarMap();
                    if (!map) return;
                    const double value = was * double(b.value + 1) / 10.0;
                    map->SetAiTweak(key, float(value));
                    if (b.value + 1 == 10) aiEdits.tweaks.erase(key);
                    else aiEdits.tweaks[key] = value;
                    aiEditsPath = lastGamePath;
                });
        }
        m->AddButtonText(CmdAiTablesView, res.String(enginetext::AtNextPage), 1 - page);
        m->AddButtonText(CmdAiTablesView, res.String(enginetext::AtTypes), -1);
        finish();
        return m;
    }

    // (round 489, V034-PLAN.md 1.7j, docs/MODERN.md "Texts") the battle map editor's T over the held battle: any of
    // the game's texts (TEXT.ojd's and the engine's own) retyped, shown at once wherever it's used. view: an id (1 to
    // 0xFFFF) that text in a field, 0x10000 + type that type's texts, 0 or less -view the page of the list of them all
    std::unique_ptr<Screen> FrontEnd::TextsMenu(int view)
    {
        auto m = std::make_unique<Menu>(BattleMap::TextsCommand, res, settings.colours, 0, 0x2F0);
        auto shortened = [](std::string t) {
            for (char& c : t) if (c == '\n' || c == '\t') c = ' ';
            if (t.size() > 44) { t.resize(41); t += "..."; }
            return t;
        };
        if (view >= 0x10000)
        {
            const int type = view - 0x10000;
            WarMap* map = ActiveWarMap();
            auto u = map ? map->Units().find(type) : decltype(map->Units().end()){};
            if (!map || u == map->Units().end()) return TextsMenu(0);
            m->AddHeadingText(enginetext::FillText(res.String(enginetext::TxHeading), u->second.nameText ? res.String(u->second.nameText) : std::to_string(type)));
            const std::pair<int, int> rows[] = { { u->second.nameText, enginetext::TxName }, { u->second.researchName, enginetext::TxResearchName },
                { u->second.researchingText, enginetext::TxResearching }, { u->second.researchedText, enginetext::TxResearched } };
            for (const auto& [id, label] : rows)
                if (id > 0) m->AddButtonText(CmdTextsView, shortened(res.String(label) + ": " + res.String(id)), id);
            m->AddButtonText(CmdTextsView, res.String(enginetext::TxAll), 0);
            m->AddBottomButton(BattleMap::MenuCommand, 0x40F);
            m->SetPrevious(BattleMap::Id);
            return m;
        }
        if (view > 0)
        {
            const int id = view;
            m->AddHeadingText(enginetext::FillText(res.String(enginetext::TxHeading), std::to_string(id)));
            m->AddTextBlock(m->WrapBlock(enginetext::FillText(res.String(enginetext::TxGameIs), res.GameString(id))));
            m->AddTextEntry(TextEscaped(res.String(id)), 255, 0, [this, id](const std::string& typed) {
                const std::string text = TextUnescaped(typed);
                if (text == res.GameString(id)) textEdits.erase(id);
                else textEdits[id] = text;
                textEditsPath = lastGamePath;
                ApplyTextEdits();
            });
            m->CaretAtEnd();
            m->FocusLast();
            m->AddTextBlock(m->WrapBlock(textsNote.empty() ? res.String(enginetext::TxHelp) : textsNote));
            m->AddButtonText(CmdTextsPut, res.String(enginetext::UrPutBack), id);
            m->AddButtonText(CmdTextsSave, res.String(enginetext::UrSave), id);
            m->AddButtonText(CmdTextsView, res.String(enginetext::TxAll), -((id - 1) / 10));
            m->AddBottomButton(BattleMap::MenuCommand, 0x40F);
            m->SetPrevious(BattleMap::Id);
            return m;
        }
        // every text there is, ten a page (by id, so a page holds ten ids, the empty ones left out)
        constexpr int Per = 10;
        const int pages = (enginetext::Last + Per - 1) / Per;
        const int page = std::clamp(-view, 0, pages - 1);
        m->AddHeadingText(res.String(enginetext::TxPick));
        for (int id = page * Per + 1; id <= (page + 1) * Per && id <= enginetext::Last; id++)
            if (!res.String(id).empty())
                m->AddButtonText(CmdTextsView, shortened(std::to_string(id) + "  " + res.String(id)), id);
        m->AddButtonText(CmdTextsView, res.String(enginetext::EdMoreTypes), -((page + 1) % pages));
        m->AddButtonText(CmdTextsView, res.String(enginetext::EdTenOn), -((page + 10) % pages));
        m->AddBottomButton(BattleMap::MenuCommand, 0x40F);
        m->SetPrevious(BattleMap::Id);
        return m;
    }

    std::unique_ptr<Screen> FrontEnd::EditAddMenu(int faction, int kind, int page)
    {
        WarMap* map = ActiveWarMap();
        auto m = std::make_unique<Menu>(CmdEditAddList, res, settings.colours, 0, warmap::PaletteGroup);
        static const int Texts[2][3] = { { enginetext::EdAddHuman, enginetext::EdAddHumanBuilding, enginetext::EdAddHumanResource },
                                         { enginetext::EdAddMartian, enginetext::EdAddMartianBuilding, enginetext::EdAddMartianResource } };
        m->AddHeadingText(res.String(Texts[std::clamp(faction, 0, 1)][std::clamp(kind, 0, 2)]));
        std::vector<int> types;
        if (map)
            for (const auto& [type, u] : map->Units())
                // (round 394, the owner) never the Railway Platform (59): an object with no model, which the original
                // crashes on when it's shown or clicked
                if (u.category == kind + 1 && u.faction == faction && u.nameText && type != 59) types.push_back(type);
        const int pages = std::max(1, int((types.size() + PageRows(TypesPerPageBase, "Units") - 1) / PageRows(TypesPerPageBase, "Units")));
        page = std::clamp(page, 0, pages - 1);
        for (size_t i = size_t(page) * PageRows(TypesPerPageBase, "Units"); i < types.size() && i < size_t(page + 1) * PageRows(TypesPerPageBase, "Units"); i++)
        {
            m->AddButtonText(CmdEditAdd, res.String(map->Units().at(types[i]).nameText), kind * 1000000 + faction * 100000 + types[i]);
            // (round 394) the Matter Transfer Station (122): the original places it and draws it, but it does nothing
            // there, the very tip of what the original holds (docs/LENS.md "The tip"); red as past the original's
            if (types[i] == 122) m->WarnLast();
        }
        if (pages > 1) m->AddButtonText(CmdEditAddList, res.String(enginetext::EdMoreTypes), faction * 10000 + kind * 1000 + (page + 1) % pages);
        m->AddBottomButton(CmdEditAddKind, 0x40F);
        return m;
    }

    // (round 481, V034-PLAN.md 1.7c) the war map editor's B: a faction's buildings (constructions, then resources), a page
    // at a time, the other faction a row away; a pick goes back to the map held as a hologram to drop on a sector
    std::unique_ptr<Screen> FrontEnd::EditBuildingsMenu(int faction, int page)
    {
        WarMap* map = ActiveWarMap();
        faction = std::clamp(faction, 0, 1);
        auto m = std::make_unique<Menu>(WarMap::EditBuildingsCommand, res, settings.colours, 0, warmap::PaletteGroup);
        m->AddHeadingText(res.String(faction == 0 ? enginetext::EdAddHumanBuilding : enginetext::EdAddMartianBuilding));
        std::vector<int> types;
        if (map)
            for (int category : { 2, 3 })
                for (const auto& [type, u] : map->Units())
                    if (u.category == category && u.faction == faction && u.nameText && type != 59 && (!u.baseType || u.baseType == type))
                        types.push_back(type);
        const size_t per = size_t(PageRows(TypesPerPageBase, "Units"));
        const int pages = std::max(1, int((types.size() + per - 1) / per));
        page = std::clamp(page, 0, pages - 1);
        for (size_t i = size_t(page) * per; i < types.size() && i < size_t(page + 1) * per; i++)
        {
            m->AddButtonText(EditHoldCommand, res.String(map->Units().at(types[i]).nameText), faction * 100000 + types[i]);
            if (types[i] == 122) m->WarnLast();
        }
        if (pages > 1) m->AddButtonText(WarMap::EditBuildingsCommand, res.String(enginetext::EdMoreTypes), faction * 1000 + (page + 1) % pages);
        m->AddButtonText(WarMap::EditBuildingsCommand, res.String(faction == 0 ? enginetext::EdAddMartianBuilding : enginetext::EdAddHumanBuilding), (1 - faction) * 1000);
        m->AddBottomButton(EditHoldCommand, 0x40F);
        return m;
    }

    // (update 352) the war map's state written to its slot, after an edit made on the live map
    bool FrontEnd::WriteEditedSlot()
    {
        WarMap* map = ActiveWarMap();
        if (!map || playingSlot < SaveSlot::First || playingSlot > SaveSlot::Max) return false;
        auto data = map->SaveData();
        return data && WriteSaveFile(SlotFile(playingSlot), *data);
    }

    // (update 352) the game's own: the date and each side's research, from the war map's menu in the editor
    std::unique_ptr<Screen> FrontEnd::EditGameMenu()
    {
        auto m = std::make_unique<Menu>(CmdEditGame, res, settings.colours, 0, warmap::PaletteGroup);
        m->AddHeadingText(res.String(enginetext::EdGame));
        std::string date = "?";
        if (WarMap* map = ActiveWarMap())
            if (auto data = map->SaveData())
                try
                {
                    const SaveFile save = SaveFile::Parse(*data);
                    date = std::to_string(save.dateTime[3] + 1) + "/" + std::to_string(save.dateTime[4] + 1) + "/" + std::to_string(save.dateTime[5]);
                }
                catch (const std::exception&) {}
        m->AddButtonText(CmdEditDate, res.String(enginetext::EdDate) + ": " + date + ", " + res.String(enginetext::EdDayOn), 1);
        m->AddButtonText(CmdEditDate, res.String(enginetext::EdDate) + ": " + date + ", " + res.String(enginetext::EdMonthOn), 2);
        m->AddButtonText(CmdEditResearch, res.String(enginetext::EdResearchHuman), 0 * 1000);
        m->AddButtonText(CmdEditResearch, res.String(enginetext::EdResearchMartian), 1 * 1000);
        m->AddBottomButton(0x80B5, 0x40F);      // (back to the war map's menu)
        return m;
    }

    // a side's research: each item and whether it's done; pressed, one not done is done (as research only goes on in
    // the game, nothing done is undone); Everything done the cheat's way, without its messages
    std::unique_ptr<Screen> FrontEnd::EditResearchMenu(int faction, int page)
    {
        auto m = std::make_unique<Menu>(CmdEditResearch, res, settings.colours, 0, warmap::PaletteGroup);
        m->AddHeadingText(res.String(faction == 0 ? enginetext::EdResearchHuman : enginetext::EdResearchMartian));
        WarMap* map = ActiveWarMap();
        Research* r = map ? map->SideResearch((faction == 0) == map->PlayersHuman()) : nullptr;
        if (r)
        {
            std::vector<size_t> shown;
            for (size_t i = 0; i < r->Items().size(); i++)
                if (r->Items()[i].type != 0) shown.push_back(i);       // (the triggers aren't shown: they follow the battles)
            const int pages = std::max(1, int((shown.size() + PageRows(TypesPerPageBase, "Research") - 1) / PageRows(TypesPerPageBase, "Research")));
            page = std::clamp(page, 0, pages - 1);
            for (size_t k = size_t(page) * PageRows(TypesPerPageBase, "Research"); k < shown.size() && k < size_t(page + 1) * PageRows(TypesPerPageBase, "Research"); k++)
            {
                const Research::Item& item = r->Items()[shown[k]];
                const std::string name = item.researchName ? res.String(item.researchName) : item.name;
                const bool done = item.state >= Research::Done;     // (Obsolete too: an earlier level once the next is done)
                m->AddButtonText(done ? 0 : CmdEditResearchDone, name + ": " + res.String(done ? enginetext::EdDone : enginetext::EdNotDone),
                                 faction * 10000 + int(shown[k]));
            }
            if (pages > 1) m->AddButtonText(CmdEditResearch, res.String(enginetext::EdMoreTypes), faction * 1000 + (page + 1) % pages);
            m->AddButtonText(CmdEditResearchDone, res.String(enginetext::EdAllDone), faction * 10000 + 9999);
        }
        m->AddBottomButton(CmdEditGame, 0x40F);
        return m;
    }

    // (update 354, the owner: "the campaign editor could just flow into the save editor") the preface: what a
    // campaign made here is and where the readme is, then its start: a side's start file, or a random map from a seed
    std::unique_ptr<Screen> FrontEnd::CampaignMakerMenu()
    {
        if (!makerSeed) makerSeed = skirmish::FreshSeed();
        auto m = NewMenu(CmdCampaignMaker);
        m->AddHeadingText(res.String(enginetext::EdMakeCampaign));
        m->AddTextBlock(m->WrapBlock(res.String(enginetext::EdMakerPreface)));
        m->AddButtonText(CmdMakerStart, res.String(enginetext::EdFromHumanStart), 1);
        m->AddButtonText(CmdMakerStart, res.String(enginetext::EdFromMartianStart), 0);
        m->AddTextEntry(skirmish::Code(*makerSeed), 16, 0, [this](const std::string& t) {
            if (auto v = skirmish::ParseCode(t)) makerSeed = *v;
        });
        m->SetLastTip(res.String(enginetext::SbTip));
        m->AddButtonText(CmdMakerStart, res.String(enginetext::SkNewSeed), 20);
        m->AddButtonText(CmdMakerStart, res.String(enginetext::EdRandomHumans), 11);
        m->AddButtonText(CmdMakerStart, res.String(enginetext::EdRandomMartians), 10);
        // (round 507, V034-PLAN.md 2.6) a kept seed's code into the box (Ctrl+L too)
        m->AddButtonText(0x90A1, enginetext::FillText(res.String(enginetext::SbSaved), std::to_string(SavedSeeds().size())), 20000);
        m->AddBottomButton(CmdSaveEditor, 0x40F);
        m->SetPrevious(CmdSaveEditor);
        return m;
    }

    // the war map's Save as a campaign: its name and author typed, then written
    std::unique_ptr<Screen> FrontEnd::SaveAsCampaignMenu()
    {
        auto m = std::make_unique<Menu>(CmdSaveAsCampaign, res, settings.colours, 0, warmap::PaletteGroup);
        m->AddHeadingText(res.String(enginetext::EdSaveAsCampaign));
        m->AddTextBlock(m->WrapBlock(res.String(enginetext::EdCampaignName)));
        m->AddTextEntry(makerName, 40, 0, [this](const std::string& t) { makerName = t; });
        m->AddTextBlock(m->WrapBlock(res.String(enginetext::EdCampaignAuthor)));
        m->AddTextEntry(makerAuthor, 40, 0, [this](const std::string& t) { makerAuthor = t; });
        m->AddButtonText(CmdSaveCampaignNow, res.String(enginetext::EdSaveCampaignNow));
        // (round 429) the game as a save for the original, beside the campaign's saving (the war map's menu has no
        // room for another row at 640 x 480 once the editor's Undo is there)
        m->AddButtonText(CmdSaveForOriginal, res.String(enginetext::EdForOriginal));
        m->AddBottomButton(0x80B5, 0x40F);
        return m;
    }

    // Campaigns\<name>.000 (the war map's state as the game saves it: the start file) and <name>.txt (README-CUSTOM-
    // CAMPAIGNS.txt's form: name, author, kind, start, pods), in the main folder's Campaigns, made if it isn't there.
    // Saving again under the same name writes them again. A civil war's save is refused: its start would be split
    // again as the campaign began (the layout lines read with a start file, CivilWarLayout).
    bool FrontEnd::WriteCampaignFiles(std::string& written, int& refusal)
    {
        refusal = 0;
        WarMap* map = ActiveWarMap();
        if (!map || !map->Editing()) return false;
        if (IsCivilWar(campaign)) { refusal = enginetext::EdNoCivilCampaign; SDL_Log("Campaign maker: a civil war's save isn't made a campaign"); return false; }
        // the file's name from the campaign's: letters, digits and a few marks kept, the rest made spaces
        auto clean = [](std::string t) {
            for (char& c : t)
                if (c == '#' || c == '\r' || c == '\n' || c == '\t') c = ' ';
            while (!t.empty() && t.back() == ' ') t.pop_back();
            while (!t.empty() && t.front() == ' ') t.erase(t.begin());
            return t;
        };
        const std::string name = clean(makerName).empty() ? res.String(enginetext::EdMakeCampaign) : clean(makerName);
        const std::string author = clean(makerAuthor);
        std::string stem;
        for (const unsigned char c : name)
            stem += (std::isalnum(c) || c >= 0x80 || c == ' ' || c == '-' || c == '_' || c == '\'' || c == '(' || c == ')' || c == ',') ? char(c) : ' ';
        while (!stem.empty() && (stem.back() == ' ' || stem.back() == '.')) stem.pop_back();
        if (stem.empty()) stem = "Campaign";
        auto data = map->SaveData();
        if (!data) { SDL_Log("Campaign maker: the war map's state couldn't be read"); return false; }
        // the message pad emptied: the editor's own lines ("Opened in the editor", the random map's seed) aren't the
        // campaign's to show as it starts
        try
        {
            SaveFile save = SaveFile::Parse(*data);
            save.messages.clear();
            *data = save.Write();
        }
        catch (const std::exception& e) { SDL_Log("Campaign maker: the save couldn't be read (%s)", e.what()); return false; }
        std::error_code ec;
        std::filesystem::path folder = GameFiles::ResolveIn(files.Root(), "Campaigns").value_or(files.Root() / "Campaigns");
        std::filesystem::create_directories(folder, ec);
        const std::filesystem::path start = folder / (stem + ".000"), text = folder / (stem + ".txt");
        if (!WriteSaveFile(start, *data)) { SDL_Log("Campaign maker: %s couldn't be written", start.string().c_str()); return false; }
        // pods: as the save has them (a custom campaign's own flag; the regular game's always land)
        bool pods = true;
        if (auto word = SaveSlot::CampaignWord(files, lastGamePath)) pods = HasPods(Campaign(*word & CampaignFlags::KindMask), *word);
        const bool human = map->PlayersHuman();
        std::ofstream out(text, std::ios::binary | std::ios::trunc);
        if (!out) { SDL_Log("Campaign maker: %s couldn't be written", text.string().c_str()); return false; }
        out << "# Made with WoWEngine's campaign maker (Options, Save editor, Make a campaign).\r\n"
            << "# README-CUSTOM-CAMPAIGNS.txt, beside the game, says what each line does and what else a campaign can have.\r\n"
            << "name = " << name << "\r\n";
        if (!author.empty()) out << "author = " << author << "\r\n";
        out << "kind = " << (human ? "human" : "martian") << "\r\n"
            << "start = " << stem << ".000\r\n"
            << "pods = " << (pods ? "on" : "off") << "\r\n";
        if (makerSeedSlot && makerSeedSlot == playingSlot)
            out << "# made from a random map, seed " << skirmish::Code(makerSeedUsed) << " (Skirmish, War map, as the "
                << (human ? "Humans" : "Martians") << ": the same seed makes the same map)\r\n";
        out << "# its own colours (0 to 359 round the colour wheel), if wanted:\r\n"
            << "# hue humans = 0\r\n# hue martians = 0\r\n"
            << "# a briefing: a file beside this one called \"" << stem << ".briefing.txt\" (a blank line starts a paragraph)\r\n";
        out.close();
        if (!out) { SDL_Log("Campaign maker: %s couldn't be written", text.string().c_str()); return false; }
        written = stem + ".txt";
        SDL_Log("Campaign maker: %s and %s.000 written in %s", written.c_str(), stem.c_str(), folder.string().c_str());
        return true;
    }
}
