// (round 522, V034-PLAN.md 2.11) The state browser in the game: from the war map editor's sector menu, every value of
// the running game (core/StateBrowser.h) that belongs to the game as a whole or to this sector, with the sector's
// live economy as the war map has it worked out (WarMap::Economy and Efficiency, docs/WARMAP.md "The economy"). A row
// that can be set opens a page of steps; each step goes through the save editor's ApplySaveEdit (undoable, the game
// opened again), so what's written is the save's own form. [Editor] "State browser" (0 off, as before).
#include "frontend/FrontEnd.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <optional>

#include <SDL3/SDL_log.h>

#include "core/EngineText.h"
#include "core/SaveGame.h"
#include "core/StateBrowser.h"
#include "warmap/WarMap.h"

namespace wow
{
    namespace
    {
        // the rows the browser shows for a sector: the game's own values, and this sector's (not the other sectors')
        bool ForSector(const std::string& path, int sector)
        {
            if (path.rfind("sector.", 0) != 0) return true;
            const std::string mine = "sector." + std::to_string(sector) + ".";
            return path.rfind(mine, 0) == 0;
        }
        const int Steps[] = { -100, -10, -1, 1, 10, 100 };
    }

    bool FrontEnd::StateBrowserOn() const { return ini.GetBool("Editor", "State browser", false); }

    std::vector<StateValue> FrontEnd::StateRows() const
    {
        std::vector<StateValue> rows;
        const WarMap* map = ActiveWarMap();
        if (!map) return rows;
        auto data = map->SaveData();
        if (!data) return rows;
        try
        {
            const SaveFile save = SaveFile::Parse(*data);
            for (StateValue& v : StateValues(save))
                if (ForSector(v.path, editSector)) rows.push_back(std::move(v));
        }
        catch (const std::exception&) {}
        return rows;
    }

    std::unique_ptr<Screen> FrontEnd::StateBrowserMenu(int page)
    {
        WarMap* map = ActiveWarMap();
        auto m = std::make_unique<Menu>(CmdStateBrowser, res, settings.colours, 0, warmap::PaletteGroup);
        stateRows = StateRows();
        const std::string title = res.String(enginetext::SvHeading) + ": " + res.String(warmap::NameText(editSector));
        // the first page: the sections, each with its count (the economy's first, worked out live; the rest the
        // first part of the values' paths, in the save's order)
        if (stateSection.empty())
        {
            stateSections.clear();
            std::vector<size_t> counts;
            if (map) { stateSections.push_back("economy"); counts.push_back(7); }
            for (const StateValue& v : stateRows)
            {
                const std::string head = v.path.substr(0, v.path.find('.'));
                auto at = std::find(stateSections.begin(), stateSections.end(), head);
                if (at == stateSections.end()) { stateSections.push_back(head); counts.push_back(1); }
                else counts[size_t(at - stateSections.begin())]++;
            }
            m->AddHeadingText(title);
            if (stateSections.empty()) m->AddTextBlock(m->WrapBlock(res.String(enginetext::EdNoNewSave)));
            for (size_t i = 0; i < stateSections.size(); i++)
                m->AddButtonText(CmdStateSection, stateSections[i] + " (" + std::to_string(counts[i]) + ")", int(i));
            m->AddBottomButton(CmdStateBack, 0x40F);
            m->SetPrevious(CmdStateBack);
            return m;
        }
        std::vector<std::pair<std::string, std::string>> shown;     // (the row, its tip)
        std::vector<int> values;                                    // each row's value (-1 for the economy's)
        if (stateSection == "economy" && map && editSector >= 0 && editSector < 32)
        {
            // the economy as worked out now: six kinds, each demand, spread demand, supply, spread supply and ratio
            const auto& e = map->Economy(editSector);
            char line[160];
            for (int k = 0; k < 6; k++)
            {
                std::snprintf(line, sizeof line, "%s: %.1f / %.1f, %.1f / %.1f, %.2f", res.String(0x214 + k).c_str(),
                              double(e.demand[size_t(k)]), double(e.effDemand[size_t(k)]), double(e.supply[size_t(k)]),
                              double(e.effSupply[size_t(k)]), double(e.ratio[size_t(k)]));
                shown.push_back({ line, res.String(enginetext::SvEconomyTip) });
                values.push_back(-1);
            }
            std::snprintf(line, sizeof line, "%s: %.3f", res.String(enginetext::SvEfficiency).c_str(), double(map->Efficiency(editSector)));
            shown.push_back({ line, res.String(enginetext::SvEfficiencyTip) });
            values.push_back(-1);
        }
        const std::string prefix = stateSection + ".";
        for (size_t i = 0; i < stateRows.size(); i++)
        {
            const StateValue& v = stateRows[i];
            if (v.path.rfind(prefix, 0) != 0) continue;
            std::string tip = v.where;
            if (!v.rule.empty()) tip += "\n" + v.rule;
            if (!v.editable) tip += "\n" + res.String(enginetext::SvReadOnly);
            shown.push_back({ v.path + " = " + v.value, tip });
            values.push_back(int(i));
        }
        const int per = PageRows(9, "State");
        const int pages = std::max(1, int((shown.size() + size_t(per) - 1) / size_t(per)));
        page = std::clamp(page, 0, pages - 1);
        statePage = page;
        m->AddHeadingText(title + ", " + stateSection + (pages > 1 ? " " + std::to_string(page + 1) + "/" + std::to_string(pages) : std::string()));
        if (shown.empty()) m->AddTextBlock(m->WrapBlock(res.String(enginetext::EdNoNewSave)));
        for (size_t i = size_t(page) * size_t(per); i < shown.size() && i < size_t(page + 1) * size_t(per); i++)
        {
            const int at = values[i];
            const bool editable = at >= 0 && stateRows[size_t(at)].editable;
            m->AddButtonText(editable ? CmdStateValue : CmdStateBrowser, shown[i].first, editable ? at : page);
            m->SetLastTip(shown[i].second);
        }
        if (pages > 1)
        {
            m->AddButtonText(CmdStateBrowser, res.String(enginetext::NextPage), (page + 1) % pages);
            m->AddButtonText(CmdStateBrowser, res.String(enginetext::PreviousPage), (page + pages - 1) % pages);
        }
        m->AddBottomButton(CmdStateSections, 0x40F);
        m->SetPrevious(CmdStateSections);
        return m;
    }

    // one value: its path, value, where and rule, and its steps
    std::unique_ptr<Screen> FrontEnd::StateValueMenu(const std::string& note)
    {
        auto m = std::make_unique<Menu>(CmdStateValue, res, settings.colours, 0, warmap::PaletteGroup);
        stateRows = StateRows();
        auto it = std::find_if(stateRows.begin(), stateRows.end(), [&](const StateValue& v) { return v.path == statePath; });
        m->AddHeadingText(statePath);
        if (it == stateRows.end()) m->AddTextBlock(m->WrapBlock(res.String(enginetext::EdNoNewSave)));
        else
        {
            m->AddTextBlock(m->WrapBlock(it->value));
            m->AddTextBlock(m->WrapBlock(it->where + (it->rule.empty() ? std::string() : "\n" + it->rule)));
            if (!note.empty()) { m->AddTextBlock(m->WrapBlock(note)); m->WarnLast(); }
            char* end = nullptr;
            std::strtol(it->value.c_str(), &end, 10);
            const bool number = !it->value.empty() && end && *end == 0;
            if (number)
                for (int s = 0; s < int(std::size(Steps)); s++)
                    m->AddButtonText(CmdStateStep, (Steps[s] > 0 ? "+" : "") + std::to_string(Steps[s]), s);
            else m->AddTextBlock(m->WrapBlock(res.String(enginetext::SvNotNumber)));
        }
        m->AddBottomButton(CmdStateReturn, 0x40F);
        m->SetPrevious(CmdStateReturn);
        return m;
    }

    bool FrontEnd::StateCommand(const Command& command)
    {
        switch (command.id)
        {
        case CmdStateOpen:
            if (WarMap* map = ActiveWarMap(); map && map->Editing() && StateBrowserOn())
            {
                editSector = command.param;
                stateSection.clear();
                Show(StateBrowserMenu(0));
            }
            return true;
        case CmdStateBrowser:
            if (StateBrowserOn()) Show(StateBrowserMenu(command.param));
            return true;
        case CmdStateSection:
            // a section's row: that section from its first page
            if (!StateBrowserOn() || command.param < 0 || size_t(command.param) >= stateSections.size()) return true;
            stateSection = stateSections[size_t(command.param)];
            Show(StateBrowserMenu(0));
            return true;
        case CmdStateSections:
            // a section's way back: the list of them
            if (!StateBrowserOn()) return true;
            stateSection.clear();
            Show(StateBrowserMenu(0));
            return true;
        case CmdStateReturn:
            if (StateBrowserOn()) Show(StateBrowserMenu(statePage));
            return true;
        case CmdStateBack:
            if (ActiveWarMap()) Show(EditSectorMenu(editSector));
            return true;
        case CmdStateValue:
            if (command.param < 0 || size_t(command.param) >= stateRows.size()) return true;
            statePath = stateRows[size_t(command.param)].path;
            Show(StateValueMenu());
            return true;
        case CmdStateStep:
        {
            if (command.param < 0 || command.param >= int(std::size(Steps))) return true;
            std::string why;
            ApplySaveEdit([&](SaveFile& save) {
                for (const StateValue& v : StateValues(save))
                    if (v.path == statePath)
                    {
                        const long long now = std::strtoll(v.value.c_str(), nullptr, 10);
                        why = SetStateValue(save, statePath, std::to_string(now + Steps[command.param]));
                        if (why.empty()) SDL_Log("State browser: %s from %lld by %d", statePath.c_str(), now, Steps[command.param]);
                        return why.empty();
                    }
                why = res.String(enginetext::EdNoNewSave);
                return false;
            });
            Show(StateValueMenu(why));
            return true;
        }
        default:
            return false;
        }
    }
}
