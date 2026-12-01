// The editor (docs/SKIRMISH.md "The editor", update 310): a single-player game opened so that both sides are the
// player's to order, one at a time (H switches which), with the computer playing neither (hotseat) or still playing
// its own side. It is reached only on purpose, under Options: a game's own Options turn it on and off; the main
// menu's open any save of this side in it, a multiplayer save among them while it isn't being played. In a network
// match it isn't offered. Saving is the game's own, to the save's own file. And the rules fingerprint: a short code
// of the settings that change play, kept beside saves and in skirmish records, so two games can be compared. It tries
// to show when rules differ; it can't stop anyone changing them, and editing is welcome anyway.
#include "frontend/FrontEnd.h"
#include "core/FileBytes.h"

#include <cstdio>
#include <algorithm>
#include <cstring>
#include <fstream>
#include <iterator>

#include <SDL3/SDL_log.h>

#include "core/EngineText.h"
#include "core/Hash.h"
#include "core/SaveGame.h"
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
        constexpr int CmdEditSector = 0x903A;       // (update 351) the war map's Edit sector (WarMap::EditSectorCommand)
        constexpr int CmdEditOwner = 0x903B;        // the sector's holder changed
        constexpr int CmdEditRemove = 0x903C;       // an object removed: param list x 1000 + its place in the list
        constexpr int CmdEditAddList = 0x903D;      // the unit types to add: param faction x 1000 + page
        constexpr int CmdEditAdd = 0x903E;          // a unit added: param faction x 100000 + type
        constexpr int CmdEditBack = 0x903F;         // back to the war map
        constexpr int TypesPerPage = 8;
        constexpr int PerPage = 6;          // (update 351: 8 before; two new-save rows above them now)
        enum Kind { Regular = 0, Civil = 1, Custom = 2, Network = 3 };
        std::string KindPath(int kind, bool human, int slot)
        {
            return kind == Regular ? SaveSlot::GamePath(human, slot, false) : kind == Civil ? SaveSlot::GamePath(human, slot, true)
                 : kind == Custom ? SaveSlot::CustomPath(slot) : SaveSlot::NetworkPath(slot);
        }

        std::vector<uint8_t> ReadAll(const std::filesystem::path& p)
        {
            return ReadFileBytes(p);
        }
    }

    std::string FrontEnd::RulesFingerprint() const
    {
        std::string rules = MatchRulesText();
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
                m.AddButtonText(CmdEditorAi, fill(enginetext::EdComputer, map->Hotseat() ? enginetext::EdHotseat : enginetext::EdComputerPlays));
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
            for (int kind = Regular; kind <= Network; kind++)
                for (int slot = SaveSlot::First; slot <= SaveSlot::Max; slot++)
                {
                    const std::string path = KindPath(kind, human, slot);
                    if (!files.Resolve(path)) continue;
                    if (kind == Custom && std::find(customs.begin(), customs.end(), slot) == customs.end()) continue;
                    if (kind == Network)
                    {
                        auto match = files.Resolve(path + ".match");
                        const std::vector<uint8_t> d = match ? ReadAll(*match) : std::vector<uint8_t>{};
                        // (the match file's last two bytes: the host's faction, whether this machine hosted it)
                        if (d.size() < 7 || std::memcmp(d.data(), "WOWM", 4) != 0 || d[4] != 1 || (d[d.size() - 2] != 0) != human) continue;
                    }
                    const std::string name = SaveSlot::NameAt(files, path).value_or("?");
                    const int label = kind == Civil ? enginetext::EdCivil : kind == Custom ? enginetext::EdCustom : kind == Network ? enginetext::EdMultiplayer : 0;
                    const std::string text = res.String(human ? enginetext::SkHumans : enginetext::SkMartians) + ": " +
                                             (label ? enginetext::FillText(res.String(label), name) : name);
                    all.push_back({ (human ? 1 : 0) * 100000 + kind * 10000 + slot, text });
                }
        }
        auto m = NewMenu(CmdSaveEditor);
        m->AddHeadingText(res.String(enginetext::EdChooseSave));
        // (update 347, the owner: the first time in, something to open) a new save from the side's start file, first
        m->AddButtonText(CmdEditorNew, res.String(enginetext::EdNewHuman), 1);
        m->AddButtonText(CmdEditorNew, res.String(enginetext::EdNewMartian), 0);
        if (all.empty()) m->AddTextBlock(m->WrapBlock(res.String(enginetext::EdNoSaves)));
        const int pages = std::max(1, int((all.size() + PerPage - 1) / PerPage));
        page = std::clamp(page, 0, pages - 1);
        for (size_t i = size_t(page) * PerPage; i < all.size() && i < size_t(page + 1) * PerPage; i++)
            m->AddButtonText(CmdEditorOpen, all[i].name, all[i].command);
        if (pages > 1) m->AddButtonText(CmdSaveEditor, res.String(enginetext::EdNext), (page + 1) % pages);
        m->AddBottomButton(0x8E, 0x40F);    // back to Options
        m->SetPrevious(0x8E);
        return m;
    }

    bool FrontEnd::EditorCommand(const Command& command)
    {
        // the menu the row was on, made again with its new value
        auto ShowAgain = [this]() {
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
                map->SetEditor(!map->Editing(), true);
                if (map->Editing()) map->Message(res.String(enginetext::EdOpened));
                SDL_Log("Editor %s", map->Editing() ? "on" : "off");
                ShowAgain();
            }
            return true;
        case CmdEditorAi:
            if (WarMap* map = ActiveWarMap(); map && map->Editing())
            {
                map->SetEditor(true, !map->Hotseat());
                ShowAgain();
            }
            return true;
        case CmdSaveEditor:
            ShowMenu(SaveEditorMenu(command.param), 0x8E);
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
        case CmdEditAddList:
            Show(EditAddMenu(command.param / 1000, command.param % 1000));
            return true;
        case CmdEditAdd:
        {
            const int faction = command.param / 100000, type = command.param % 100000;
            WarMap* map = ActiveWarMap();
            if (!map) return true;
            const bool playerFaction = (faction == 0) == map->PlayersHuman();
            int vehicles = 1;
            if (auto u = map->Units().find(type); u != map->Units().end()) vehicles = std::max(1, u->second.battleUnits);
            ApplySaveEdit([&](SaveFile& save) {
                // the player's side's units in list 0 (HUNI), the other's in list 1 (AUNI), as a new one the game makes
                const int list = playerFaction ? 0 : 1;
                SaveObject o = SaveObject::MakeUnit(type, list, editSector, vehicles, 0, false);
                std::vector<bool> used = save.UsedIds();
                o.Renumber(used);
                o.SetSector(editSector);
                // (where it stands in the sector's battle: at the first placed object's, as wowdump --addunit puts them)
                for (const auto& l : save.Sector(editSector).lists)
                    for (const auto& other : l)
                        if (!other.BattlePositions().empty() && other.BattlePositions()[0].first != 0)
                        {
                            o.SetBattlePosition(other.BattlePositions()[0].first, other.BattlePositions()[0].second);
                            goto placed;
                        }
            placed:
                save.Sector(editSector).lists[size_t(list)].push_back(o);
                SDL_Log("Editor: sector %d: type %d added (%d vehicles) to list %d", editSector, type, vehicles, list);
                return true;
            });
            Show(EditSectorMenu(editSector));
            return true;
        }
        case CmdEditorOpen:
        {
            // (update 351) param: the side (1 Humans) x 100000 + the kind x 10000 + the slot; the game switched to that side
            SwitchSide(command.param / 100000 == 1);
            const int kind = command.param / 10000 % 10, slot = command.param % 10000;
            editingNetwork = kind == Network;
            campaign = kind == Civil ? CivilWarHere() : Campaign::Regular;
            customCampaign = kind == Custom;
            const std::string path = KindPath(kind, res.Human(), slot);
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
    bool FrontEnd::ApplySaveEdit(const std::function<bool(SaveFile&)>& edit)
    {
        WarMap* map = ActiveWarMap();
        if (!map || playingSlot < SaveSlot::First || playingSlot > SaveSlot::Max)
        {
            SDL_Log("Editor: this game has no slot of its own to write the edit to");
            return false;
        }
        auto data = map->SaveData();
        if (!data) return false;
        try
        {
            SaveFile save = SaveFile::Parse(*data);
            if (!edit(save)) return false;
            const std::vector<uint8_t> bytes = save.Write();
            if (!WriteSaveFile(SlotFile(playingSlot), bytes)) return false;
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
                    m->AddButtonText(CmdEditRemove, res.String(enginetext::EdRemove) + ": " + sideName(human) + ", " + name, list * 1000 + int(i));
                }
            }
            m->AddButtonText(CmdEditAddList, res.String(enginetext::EdAddHuman), 0 * 1000);
            m->AddButtonText(CmdEditAddList, res.String(enginetext::EdAddMartian), 1 * 1000);
        }
        else m->AddTextBlock(m->WrapBlock(res.String(enginetext::EdNoNewSave)));
        m->AddBottomButton(CmdEditBack, 0x40F);
        m->SetPrevious(WarMap::Id);
        return m;
    }

    // a faction's vehicle types (category 1, faction 0 the Humans, 1 the Martians), a page at a time
    std::unique_ptr<Screen> FrontEnd::EditAddMenu(int faction, int page)
    {
        WarMap* map = ActiveWarMap();
        auto m = std::make_unique<Menu>(CmdEditAddList, res, settings.colours, 0, warmap::PaletteGroup);
        m->AddHeadingText(res.String(faction == 0 ? enginetext::EdAddHuman : enginetext::EdAddMartian));
        std::vector<int> types;
        if (map)
            for (const auto& [type, u] : map->Units())
                if (u.category == 1 && u.faction == faction && u.nameText) types.push_back(type);
        const int pages = std::max(1, int((types.size() + TypesPerPage - 1) / TypesPerPage));
        page = std::clamp(page, 0, pages - 1);
        for (size_t i = size_t(page) * TypesPerPage; i < types.size() && i < size_t(page + 1) * TypesPerPage; i++)
            m->AddButtonText(CmdEditAdd, res.String(map->Units().at(types[i]).nameText), faction * 100000 + types[i]);
        if (pages > 1) m->AddButtonText(CmdEditAddList, res.String(enginetext::KyMore), faction * 1000 + (page + 1) % pages);
        m->AddBottomButton(CmdEditSector, 0x40F);
        return m;
    }
}
