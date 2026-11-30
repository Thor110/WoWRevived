// The editor (docs/SKIRMISH.md "The editor", update 310): a single-player game opened so that both sides are the
// player's to order, one at a time (H switches which), with the computer playing neither (hotseat) or still playing
// its own side. It is reached only on purpose, under Options: a game's own Options turn it on and off; the main
// menu's open any save of this side in it, a multiplayer save among them while it isn't being played. In a network
// match it isn't offered. Saving is the game's own, to the save's own file. And the rules fingerprint: a short code
// of the settings that change play, kept beside saves and in skirmish records, so two games can be compared. It tries
// to show when rules differ; it can't stop anyone changing them, and editing is welcome anyway.
#include "frontend/FrontEnd.h"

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
        constexpr int PerPage = 8;
        enum Kind { Regular = 0, Civil = 1, Custom = 2, Network = 3 };
        std::string KindPath(int kind, bool human, int slot)
        {
            return kind == Regular ? SaveSlot::GamePath(human, slot, false) : kind == Civil ? SaveSlot::GamePath(human, slot, true)
                 : kind == Custom ? SaveSlot::CustomPath(slot) : SaveSlot::NetworkPath(slot);
        }

        std::vector<uint8_t> ReadAll(const std::filesystem::path& p)
        {
            std::ifstream in(p, std::ios::binary);
            return std::vector<uint8_t>((std::istreambuf_iterator<char>(in)), {});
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
        // every save of this side: the campaigns, the civil wars, the custom campaigns, and the multiplayer ones this
        // machine hosted as this side (as Load Multiplayer Campaign lists them)
        struct Entry { int command; std::string name; };
        std::vector<Entry> all;
        const bool human = res.Human();
        // (update 324, wave 1) the custom campaigns of this side only, as their Load list has them: a save of the
        // other faction opened here would be read as this side's and tagged so
        const std::vector<int> customs = CustomSlots(true);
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
                    // (the joining player's copy too: the editor gives both sides anyway; it's the same game)
                    if (d.size() < 7 || std::memcmp(d.data(), "WOWM", 4) != 0 || d[4] != 1 || (d[d.size() - 2] != 0) != human) continue;
                }
                const std::string name = SaveSlot::NameAt(files, path).value_or("?");
                const int label = kind == Civil ? enginetext::EdCivil : kind == Custom ? enginetext::EdCustom : kind == Network ? enginetext::EdMultiplayer : 0;
                const std::string text = label ? enginetext::FillText(res.String(label), name) : name;
                all.push_back({ kind * 10000 + slot, text });
            }
        auto m = NewMenu(CmdSaveEditor);
        m->AddHeadingText(res.String(enginetext::EdChooseSave));
        // (update 347, the owner: the first time in, something to open) a new save from the side's start file, first
        m->AddButtonText(CmdEditorNew, res.String(enginetext::EdNewSave));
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
            return EditorCommand({ CmdEditorOpen, Regular * 10000 + slot });
        }
        case CmdEditorOpen:
        {
            const int kind = command.param / 10000, slot = command.param % 10000;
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
}
