// MODERN (round 528, V034-PLAN.md 3.3c, TASKLIST AX2): the rest of the UI's colours. Every [Colours] text level the
// engine reads (the menus', the war map's messages, the info pages' and message boxes', the briefing's, the research
// screen's) as a slider, a group at a time, each row drawn in the level it's set to, so the colour is seen as it's
// picked; "The original's text colours" puts the original's levels back. And the made earths' look ([Modern] "Relief
// light", "Relief height colours", "Relief dither", "Relief shallows", round 526) as sliders, the rows the Colours page
// was waiting on.
//
// The levels are rows of the font's shade table (dark to bright, then the coloured runs the original uses for its
// highlights); a slider shows the menus' font's, which is the same table the other screens' fonts share.
#include "frontend/FrontEnd.h"

#include <algorithm>
#include <iterator>
#include <string>

#include "core/EngineText.h"
#include "core/ShadeTable.h"

namespace wow
{
    namespace
    {
        struct TextRow { const char* key; int text; int fallback; };
        // each group's rows, the original's levels the fallbacks (main.cpp, Briefing.h, ResearchScreen.h, FrontEnd.cpp)
        constexpr TextRow Menus[] = {
            { "Menu Heading", enginetext::TxMenuHeading, 7 },
            { "Menu Items", enginetext::TxMenuItems, 4 },
            { "Menu Static Text", enginetext::TxMenuStatic, 4 },
            { "Menu Glow First", enginetext::TxGlowFirst, 4 },
            { "Menu Glow Last", enginetext::TxGlowLast, 9 },
        };
        constexpr TextRow Messages[] = {
            { "Message Text", enginetext::TxMessageText, 19 },
            { "Info Page Text", enginetext::TxInfoPage, 15 },
            { "Messagebox Detail", enginetext::TxBoxDetail, 21 },
            { "Messagebox Command", enginetext::TxBoxCommand, 22 },
        };
        constexpr TextRow Briefing[] = {
            { "Briefing Sector Name", enginetext::TxBrSector, 17 },
            { "Briefing Heading", enginetext::TxBrHeading, 17 },
            { "Briefing Detail", enginetext::TxBrDetail, 18 },
        };
        constexpr TextRow Research[] = {
            { "Research Current", enginetext::TxReCurrent, 25 },
            { "Research Normal", enginetext::TxReNormal, 26 },
            { "Research New", enginetext::TxReNew, 27 },
            { "Research Heading", enginetext::TxReHeading, 17 },
            { "Research Proposal", enginetext::TxReProposal, 26 },
            { "Research Detail", enginetext::TxReDetail, 26 },
            { "Research Specification", enginetext::TxReSpec, 26 },
            { "Research Enhancement", enginetext::TxReEnh, 26 },
        };
        struct Group { int name; const TextRow* rows; size_t count; };
        constexpr Group Groups[] = {
            { enginetext::TxGrMenus, Menus, std::size(Menus) },
            { enginetext::TxGrMessages, Messages, std::size(Messages) },
            { enginetext::TxGrBriefing, Briefing, std::size(Briefing) },
            { enginetext::TxGrResearch, Research, std::size(Research) },
        };

        // the relief look's rows: key, caption, as made, lowest, highest, a slider step
        struct ReliefRow { const char* key; int text; int fallback, low, high, step; };
        constexpr ReliefRow Relief[] = {
            { "Relief light", enginetext::RlLight, 100, 0, 300, 10 },
            { "Relief height colours", enginetext::RlHeight, 100, 0, 300, 10 },
            { "Relief dither", enginetext::RlDither, 100, 0, 300, 10 },
            { "Relief shallows", enginetext::RlShallows, 90, 5, 255, 5 },
        };
        // (round 613) how a Multiverse earth's war map is painted for each side; the relief for both by default (the owner:
        // "yes make relief the default ... we might even end up removing the old way to present it as it looked bad")
        struct PaintRow { const char* key; int text; int fallback; };
        constexpr PaintRow Paint[] = {
            { "Layered war map, Humans", enginetext::RlPaintHumans, 2 },
            { "Layered war map, Martians", enginetext::RlPaintMartians, 2 },
        };
        constexpr int PaintNames[] = { enginetext::RlPaintBlocks, enginetext::RlPaintLayers, enginetext::RlPaintRelief };
    }

    // the menus' own levels from the ini, so a menu opened after a change has them (main.cpp reads them at start)
    void FrontEnd::ReadMenuColours()
    {
        settings.colours.heading = ini.GetInt("Colours", "Menu Heading", 7);
        settings.colours.items = ini.GetInt("Colours", "Menu Items", 4);
        settings.colours.staticText = ini.GetInt("Colours", "Menu Static Text", 4);
        settings.colours.glowFirst = ini.GetInt("Colours", "Menu Glow First", 4);
        settings.colours.glowLast = ini.GetInt("Colours", "Menu Glow Last", 9);
        settings.colours.messageText = ini.GetInt("Colours", "Message Text", 19);
    }

    std::unique_ptr<Screen> FrontEnd::TextColoursMenu()
    {
        auto m = MenuOver(CmdTextColours, 0, 0);    // (round 614: over the map when one is held)
        const Group& g = Groups[size_t(std::clamp(textColourGroup, 0, int(std::size(Groups)) - 1))];
        const ShadeTable* shade = res.ShadeFor(0x73);
        const int top = std::max(1, (shade ? shade->Levels() : 32) - 1);
        m->AddHeadingText(res.String(enginetext::TxColours));
        m->AddTextBlock(m->WrapBlock(res.String(enginetext::TxAbout)));
        m->AddButtonText(CmdTextColourGroup, enginetext::FillText(res.String(enginetext::TxGroup), res.String(g.name)));
        for (size_t r = 0; r < g.count; r++)
        {
            const TextRow row = g.rows[r];
            const std::string format = res.String(row.text);
            const int now = std::clamp(ini.GetInt("Colours", row.key, row.fallback), 0, top);
            m->AddSlider(now, top, [format](int v) { return enginetext::FillText(format, std::to_string(v)); },
                [this, row](Button& b) {
                    ini.SetInt("Colours", row.key, b.value);
                    b.level = b.value;          // (the row in its own colour)
                    ReadMenuColours();
                });
            m->WidenLast();
            m->SetLastLevel(now);
        }
        m->AddButtonText(CmdTextColourOriginal, res.String(enginetext::TxOriginal));
        m->AddBottomButton(CmdColourMore, 0x40F);
        m->FocusLast();
        return m;
    }

    std::unique_ptr<Screen> FrontEnd::ReliefLookMenu()
    {
        auto m = MenuOver(CmdReliefLook, 0, 0);     // (round 614)
        m->AddHeadingText(res.String(enginetext::RlHeading));
        m->AddTextBlock(m->WrapBlock(res.String(enginetext::RlAbout)));
        // (round 613, the owner: "The new terrain painting for the warmap, I see the old weird one that looks like it was
        // chopped out of the original map. We setup a detailed one, no?") [Modern] "Layered war map, Humans" / "... Martians"
        // were ini-only; a row each here, 0 blocks, 1 layers, 2 the relief painting in one piece
        for (const PaintRow& row : Paint)
        {
            const std::string format = res.String(row.text);
            const int now = std::clamp(ini.GetInt("Modern", row.key, row.fallback), 0, 2);
            m->AddSlider(now, 2,
                [this, format](int v) { return enginetext::FillText(format, res.String(PaintNames[std::clamp(v, 0, 2)])); },
                [this, row](Button& b) { ini.SetInt("Modern", row.key, b.value); });
            m->WidenLast();
        }
        for (const ReliefRow& row : Relief)
        {
            const std::string format = res.String(row.text);
            const int now = std::clamp(ini.GetInt("Modern", row.key, row.fallback), row.low, row.high);
            const int steps = (row.high - row.low) / row.step;
            m->AddSlider((now - row.low + row.step / 2) / row.step, steps,
                [format, row](int v) { return enginetext::FillText(format, std::to_string(row.low + v * row.step)); },
                [this, row](Button& b) { ini.SetInt("Modern", row.key, row.low + b.value * row.step); });
            m->WidenLast();
        }
        m->AddButtonText(CmdReliefOriginal, res.String(enginetext::RlOriginal));
        m->AddBottomButton(CmdColourMore, 0x40F);
        m->FocusLast();
        return m;
    }

    bool FrontEnd::TextColourCommand(const Command& command)
    {
        if (command.id == CmdTextColours)
        {
            ShowMenu(TextColoursMenu(), CmdColourMore);
            return true;
        }
        if (command.id == CmdTextColourGroup)
        {
            textColourGroup = (textColourGroup + 1) % int(std::size(Groups));
            ShowMenu(TextColoursMenu(), CmdColourMore);
            return true;
        }
        if (command.id == CmdTextColourOriginal)
        {
            for (const Group& g : Groups)
                for (size_t r = 0; r < g.count; r++) ini.SetInt("Colours", g.rows[r].key, g.rows[r].fallback);
            ReadMenuColours();
            ShowMenu(TextColoursMenu(), CmdColourMore);
            return true;
        }
        if (command.id == CmdReliefLook)
        {
            ShowMenu(ReliefLookMenu(), CmdColourMore);
            return true;
        }
        if (command.id == CmdReliefOriginal)
        {
            for (const ReliefRow& row : Relief) ini.SetInt("Modern", row.key, row.fallback);
            for (const PaintRow& row : Paint) ini.SetInt("Modern", row.key, row.fallback);
            ShowMenu(ReliefLookMenu(), CmdColourMore);
            return true;
        }
        return false;
    }
}
