// MODERN (update 350, PLAN I9, FINAL A7): the Keys screen. The maps' and the editors' keys, changeable in
// WoWRevived.ini's [Keys] (FrontEnd::BoundKey, docs/MODERN.md "Key bindings"), shown and changed from the menus: each
// group's actions cut into pages of nine (so every page fits at 640 x 480), as many pages as there are actions, then
// the keys that don't move; a row for each action with its key; a row pressed waits for the next key (or mouse
// button, or game pad button: core/InputNames.h) and keeps it in [Keys] (Escape keeps the old one); The game's own
// keys clears the page's group.
#include "frontend/FrontEnd.h"

#include <SDL3/SDL_keyboard.h>
#include <SDL3/SDL_keycode.h>

#include "core/EngineText.h"
#include "core/InputNames.h"

#include <algorithm>

namespace wow
{
    namespace
    {
        constexpr int CmdKeys = 0x9037;         // the screen: param the page (0 the war map, 1 the battle map)
        constexpr int CmdKeyRow = 0x9038;       // a row pressed: param the action's place on the page
        constexpr int CmdKeysReset = 0x9039;    // the page's keys back to the game's own
    }

    const std::vector<FrontEnd::KeyAction>& FrontEnd::KeyActions(int group)
    {
        using namespace enginetext;
        static const std::vector<KeyAction> War = {
            { "War map scroll up", SDLK_UP, KyScrollUp }, { "War map scroll down", SDLK_DOWN, KyScrollDown },
            { "War map scroll left", SDLK_LEFT, KyScrollLeft }, { "War map scroll right", SDLK_RIGHT, KyScrollRight },
            { "War map top", SDLK_PAGEUP, KyTop }, { "War map bottom", SDLK_PAGEDOWN, KyBottom },
            { "War map centre on sector", SDLK_HOME, KyCentreSector }, { "War map unit view", SDLK_F1, KyUnitsView },
            { "War map construction view", SDLK_F2, KyConstructionsView }, { "War map resource view 1", SDLK_F3, KyResources1 },
            { "War map resource view 2", SDLK_F4, KyResources2 }, { "War map resource view 3", SDLK_F5, KyResources3 },
            { "War map next view", SDLK_SPACE, KyNextView }, { "War map research", SDLK_R, KyResearch },
            { "War map stop time", SDLK_BACKSPACE, KyStopClock }, { "War map message history", SDLK_M, KyMessages },
            { "War map panel", SDLK_TAB, KyMinimap }, { "War map editor buildings", SDLK_B, KyWarBuildings },
            { "War map editor edit sector", SDLK_E, KyWarEditSector },      // (round 494: Edit sector without the mouse)
            { "War map holdings view", SDLK_F6, KyHoldings }, { "War map tally", SDLK_F7, KyTally },     // (round 585, V034-PLAN 5.11)
            // (round 629, the owner: "in the long run every key should be rebindable") the clock's speeds, '1'-'9' and
            // '0' for 10 (0x41F640)
            { "War map speed 1", SDLK_1, KySpeed, 1 }, { "War map speed 2", SDLK_2, KySpeed, 2 }, { "War map speed 3", SDLK_3, KySpeed, 3 },
            { "War map speed 4", SDLK_4, KySpeed, 4 }, { "War map speed 5", SDLK_5, KySpeed, 5 }, { "War map speed 6", SDLK_6, KySpeed, 6 },
            { "War map speed 7", SDLK_7, KySpeed, 7 }, { "War map speed 8", SDLK_8, KySpeed, 8 }, { "War map speed 9", SDLK_9, KySpeed, 9 },
            { "War map speed 10", SDLK_0, KySpeed, 10 },
            // (round 631, the owner: "5 worthwhile adding a zoom there as well") the war map's zoom ([Modern] "War map
            // zoom"); its reset Z, as R is the research's
            { "War map zoom in", SDLK_EQUALS, KyZoomIn }, { "War map zoom out", SDLK_MINUS, KyZoomOut },
            { "War map zoom reset", SDLK_Z, KyZoomReset },
        };
        static const std::vector<KeyAction> Battle = {
            { "Battle scroll up", SDLK_UP, KyScrollUp }, { "Battle scroll down", SDLK_DOWN, KyScrollDown },
            { "Battle scroll left", SDLK_LEFT, KyScrollLeft }, { "Battle scroll right", SDLK_RIGHT, KyScrollRight },
            { "Battle top", SDLK_PAGEUP, KyTop }, { "Battle bottom", SDLK_PAGEDOWN, KyBottom },
            { "Battle centre on selection", SDLK_HOME, KyCentreSelection }, { "Battle previous unit", SDLK_COMMA, KyPreviousUnit },
            { "Battle next unit", SDLK_PERIOD, KyNextUnit }, { "Battle halt", SDLK_BACKSPACE, KyHalt },
            { "Battle minimap", SDLK_TAB, KyMinimap }, { "Battle zoom in", SDLK_EQUALS, KyZoomIn },
            { "Battle zoom out", SDLK_MINUS, KyZoomOut }, { "Battle zoom reset", SDLK_R, KyZoomReset },
            { "Battle build list", SDLK_B, KyBuildList }, { "Battle large map", SDLK_M, KyBigMap },
            { "Battle keep favourite", SDLK_F12, KyFavourite },     // (round 578, V034-PLAN.md 5.14: any battle's)
            // (round 632, the owner: "in the long run every key should be rebindable") the battle map's last fixed keys
            { "Battle walk about", SDLK_F8, KyWalkAbout }, { "Battle hide the HUD", SDLK_F9, KyHideHud },
            { "Battle station's other side", SDLK_X, KyStationSide },
        };
        // (round 385) the battle map editor's keys (the ground under the mouse; only while the editor's on)
        static const std::vector<KeyAction> BattleEditor = {
            { "Battle editor raise", SDLK_PAGEUP, KyEdRaise }, { "Battle editor lower", SDLK_PAGEDOWN, KyEdLower },
            { "Battle editor flatten", SDLK_END, KyEdFlatten }, { "Battle editor water", SDLK_W, KyEdWater },
            { "Battle editor pod", SDLK_P, KyEdPod }, { "Battle editor fractal", SDLK_F, KyEdFractal },
            { "Battle editor next fractal", SDLK_G, KyEdNextFractal }, { "Battle editor place a unit", SDLK_U, KyEdPlace },
            { "Battle editor clone brush", SDLK_C, KyEdClone }, { "Battle editor build sites", SDLK_I, KyEdSites },
            { "Battle editor place menu", SDLK_N, KyEdPlaceMenu }, { "Battle editor pause", SDLK_SPACE, KyEdPause },
            { "Battle editor unit records", SDLK_E, KyEdUnitRecords }, { "Battle editor path nodes", SDLK_O, KyEdNodes },
            { "Battle editor AI tables", SDLK_A, KyEdAiTables },
            { "Battle editor texts", SDLK_T, KyEdTexts },
            { "Battle editor road brush", SDLK_L, KyEdRoad }, { "Battle editor railway brush", SDLK_K, KyEdRailway },
            { "Battle editor bridge", SDLK_J, KyEdBridge },
            { "Battle editor take off", SDLK_DELETE, KyEdTakeOff }, { "Battle editor move here", SDLK_INSERT, KyEdMoveHere },   // (round 632)
        };
        // (round 385) the war map editor's keys (EarthEditor.cpp)
        static const std::vector<KeyAction> WarEditor = {
            { "War map editor add sector", SDLK_A, KyMapAdd }, { "War map editor cut sector", SDLK_DELETE, KyMapCut },
            { "War map editor larger", SDLK_EQUALS, KyMapLarger }, { "War map editor smaller", SDLK_MINUS, KyMapSmaller },
            { "War map editor wider", SDLK_RIGHTBRACKET, KyMapWider }, { "War map editor narrower", SDLK_LEFTBRACKET, KyMapNarrower },
            { "War map editor reset", SDLK_R, KyMapReset }, { "War map editor new seed", SDLK_N, KyMapNewSeed },
            { "War map editor other side", SDLK_H, KyMapSide }, { "War map editor jelly", SDLK_J, KyMapJelly },
            { "War map editor land pull", SDLK_L, KyMapLandPull }, { "War map editor undo", SDLK_BACKSPACE, KyMapUndo },
            { "War map editor merge", SDLK_M, KyMapMerge }, { "War map editor border roughness", SDLK_E, KyMapEdge },
            { "War map editor border fractal", SDLK_F, KyMapEdgeFractal }, { "War map editor paint sea", SDLK_W, KyMapPaint }, { "War map editor paint colour", SDLK_T, KyMapTint },
        };
        // (round 632) walk about's keys (BattleMap::OnKey and its held keys, Walk.cpp), only while walking; each key
        // does its own thing in each of the views (walking, from above, riding), as the labels say
        static const std::vector<KeyAction> Walk = {
            { "Walk forward", SDLK_W, KwForward }, { "Walk back", SDLK_S, KwBack },
            { "Walk aside left", SDLK_A, KwAsideLeft }, { "Walk aside right", SDLK_D, KwAsideRight },
            { "Walk forward 2", SDLK_UP, KwForward2 }, { "Walk back 2", SDLK_DOWN, KwBack2 },
            { "Walk turn left", SDLK_LEFT, KwTurnLeft }, { "Walk turn right", SDLK_RIGHT, KwTurnRight },
            { "Walk round left", SDLK_Q, KwRoundLeft }, { "Walk round right", SDLK_E, KwRoundRight },
            { "Walk aside left 2", SDLK_COMMA, KwAsideLeft2 }, { "Walk aside right 2", SDLK_PERIOD, KwAsideRight2 },
            { "Walk rise", SDLK_PAGEUP, KwRise }, { "Walk sink", SDLK_PAGEDOWN, KwSink },
            { "Walk look up", SDLK_EQUALS, KwLookUp }, { "Walk look down", SDLK_MINUS, KwLookDown },
            { "Walk level", SDLK_HOME, KwHome }, { "Walk seat pitch down", SDLK_END, KwEnd },
            { "Walk switch view", SDLK_V, KwView }, { "Walk run the battle", SDLK_P, KwRun },
            { "Walk follow the fighting", SDLK_C, KwFollow }, { "Walk show what's missing", SDLK_L, KwMissing },
            { "Walk ride", SDLK_R, KwRide }, { "Walk fly round", SDLK_O, KwFly }, { "Walk fire", SDLK_SPACE, KwFire },
            { "Walk HUD layout", SDLK_H, KwHudLayout }, { "Walk HUD sight", SDLK_G, KwHudSight },
        };
        // (round 632) the earth drawing's keys (EarthEditor.cpp, EarthDrawScreen)
        static const std::vector<KeyAction> Drawing = {
            { "Drawing brush", SDLK_B, KdBrush }, { "Drawing fill", SDLK_F, KdFill },
            { "Drawing brush smaller", SDLK_LEFTBRACKET, KdSmaller }, { "Drawing brush larger", SDLK_RIGHTBRACKET, KdLarger },
            { "Drawing view", SDLK_V, KdView }, { "Drawing look", SDLK_T, KdTheme },
            { "Drawing whole map", SDLK_HOME, KdWhole }, { "Drawing whole map 2", SDLK_W, KdWhole2 },
            { "Drawing new seed", SDLK_N, KdNew }, { "Drawing zoom in", SDLK_EQUALS, KdZoomIn }, { "Drawing zoom out", SDLK_MINUS, KdZoomOut },
            { "Drawing pan left", SDLK_LEFT, KdPanLeft }, { "Drawing pan right", SDLK_RIGHT, KdPanRight },
            { "Drawing pan up", SDLK_UP, KdPanUp }, { "Drawing pan down", SDLK_DOWN, KdPanDown },
            { "Drawing make this earth", SDLK_RETURN, KdMake }, { "Drawing more tools", SDLK_TAB, KdMore },
        };
        // (round 633, the owner: "everything should always be rebindable because of accessibility generally") every key
        // the game reads, each a row of its own ("Key Escape" and so on, the row named by the key itself): a key set
        // there acts as that key everywhere, before the groups above, and the key it stands for does nothing unless it
        // is set for another. Left click and Right click let a key click where the pointer is
        static const std::vector<KeyAction> Every = [] {
            static const int Codes[] = {
                SDLK_ESCAPE, SDLK_RETURN, SDLK_SPACE, SDLK_TAB, SDLK_BACKSPACE, SDLK_DELETE, SDLK_INSERT, SDLK_HOME, SDLK_END,
                SDLK_PAGEUP, SDLK_PAGEDOWN, SDLK_UP, SDLK_DOWN, SDLK_LEFT, SDLK_RIGHT, input::ClickLeft, input::ClickRight,
                SDLK_LCTRL, SDLK_RCTRL, SDLK_LSHIFT, SDLK_RSHIFT, SDLK_LALT, SDLK_RALT, SDLK_PAUSE,
                SDLK_F1, SDLK_F2, SDLK_F3, SDLK_F4, SDLK_F5, SDLK_F6, SDLK_F7, SDLK_F8, SDLK_F9, SDLK_F10, SDLK_F11, SDLK_F12,
                SDLK_1, SDLK_2, SDLK_3, SDLK_4, SDLK_5, SDLK_6, SDLK_7, SDLK_8, SDLK_9, SDLK_0,
                SDLK_A, SDLK_B, SDLK_C, SDLK_D, SDLK_E, SDLK_F, SDLK_G, SDLK_H, SDLK_I, SDLK_J, SDLK_K, SDLK_L, SDLK_M,
                SDLK_N, SDLK_O, SDLK_P, SDLK_Q, SDLK_R, SDLK_S, SDLK_T, SDLK_U, SDLK_V, SDLK_W, SDLK_X, SDLK_Y, SDLK_Z,
                SDLK_EQUALS, SDLK_MINUS, SDLK_LEFTBRACKET, SDLK_RIGHTBRACKET, SDLK_COMMA, SDLK_PERIOD, SDLK_SLASH,
                SDLK_SEMICOLON, SDLK_APOSTROPHE, SDLK_GRAVE, SDLK_BACKSLASH, SDLK_KP_PLUS, SDLK_KP_MINUS, SDLK_KP_ENTER };
            static std::vector<std::string> names;      // the rows' [Keys] names, kept for the table's life
            names.reserve(sizeof(Codes) / sizeof(Codes[0]));
            std::vector<KeyAction> rows;
            for (int code : Codes)
            {
                // (an ini's name can't hold = ; [ ] and the like: those keys are named in words)
                static const std::pair<int, const char*> Words[] = {
                    { SDLK_EQUALS, "Equals" }, { SDLK_MINUS, "Minus" }, { SDLK_LEFTBRACKET, "Left Bracket" },
                    { SDLK_RIGHTBRACKET, "Right Bracket" }, { SDLK_COMMA, "Comma" }, { SDLK_PERIOD, "Full Stop" },
                    { SDLK_SLASH, "Slash" }, { SDLK_SEMICOLON, "Semicolon" }, { SDLK_APOSTROPHE, "Apostrophe" },
                    { SDLK_GRAVE, "Grave" }, { SDLK_BACKSLASH, "Backslash" }, { SDLK_KP_PLUS, "Keypad Plus" },
                    { SDLK_KP_MINUS, "Keypad Minus" } };
                std::string word = input::KeyName(code);
                for (const auto& w : Words) if (w.first == code) word = w.second;
                names.push_back("Key " + word);
                rows.push_back({ names.back().c_str(), code, 0 });
            }
            return rows;
        }();
        static const std::vector<KeyAction> None;
        switch (group)
        {
        case KeysWar: return War;
        case KeysBattle: return Battle;
        case KeysBattleEditor: return BattleEditor;
        case KeysWarEditor: return WarEditor;
        case KeysWalk: return Walk;
        case KeysDrawing: return Drawing;
        case KeysEvery: return Every;
        default: return None;
        }
    }

    namespace
    {
        // (round 385, the owner: "pages to the keys menu ... dynamic so that as new keys get added, new pages and keys
        // appear") a page: a group's rows from one to another, or (group -1) the keys that don't move. Each group's
        // rows are cut into pages of RowsPerPage (so each fits 640 x 480), however many there are
        constexpr size_t RowsPerPageBase = 9;      // (round 465: more where the menus have room, FrontEnd::PageRows)
        struct KeysPage { int group; size_t from, to; };
        std::vector<KeysPage> KeysPages(size_t RowsPerPage)
        {
            std::vector<KeysPage> pages;
            for (int g = 0; g < FrontEnd::KeyGroups; g++)
            {
                const size_t n = FrontEnd::KeyActions(g).size();
                for (size_t at = 0; at < n; at += RowsPerPage) pages.push_back({ g, at, std::min(n, at + RowsPerPage) });
            }
            pages.push_back({ -1, 0, 0 });
            return pages;
        }
    }

    // (round 614) the first page of a group's keys: the battle map's menu opens Keys on the battle map's own
    int FrontEnd::KeysFirstPage(int group) const
    {
        const auto pages = KeysPages(size_t(PageRows(int(RowsPerPageBase), "Keys")));
        for (size_t i = 0; i < pages.size(); i++) if (pages[i].group == group) return int(i);
        return 0;
    }

    // every group's pages, then the keys that don't move; More keys steps through them
    std::unique_ptr<Screen> FrontEnd::KeysMenu(int page, int previous)
    {
        const auto pages = KeysPages(size_t(PageRows(int(RowsPerPageBase), "Keys")));
        const int count = int(pages.size());
        page = ((page % count) + count) % count;
        keysPage = page;
        keysBack = previous;
        const KeysPage& p = pages[size_t(page)];
        int background = 0, group = 0;
        MenuLook(previous, background, group);
        auto m = std::make_unique<Menu>(CmdKeys, res, settings.colours, background, group, 0);
        const std::string counter = " (" + std::to_string(page + 1) + "/" + std::to_string(count) + ")";
        static const int Headings[KeyGroups] = { enginetext::KyWarHeading, enginetext::KyBattleHeading, enginetext::KyBattleEditorHeading, enginetext::KyWarEditorHeading,
                                                 enginetext::KyWalkHeading, enginetext::KyDrawHeading, enginetext::KyEveryHeading };
        m->AddHeadingText((p.group < 0 ? res.String(enginetext::KyMenu) : res.String(Headings[p.group])) + counter);
        if (p.group < 0) m->AddTextBlock(m->WrapBlock(res.String(enginetext::KyFixed)));
        else if (p.group == KeysEvery && p.from == 0) m->AddTextBlock(m->WrapBlock(res.String(enginetext::KyEveryTip)));     // (round 633)
        else
        {
            const auto& actions = KeyActions(p.group);
            for (size_t i = p.from; i < p.to; i++)
            {
                const KeyAction& a = actions[i];
                const std::string set = ini.GetString("Keys", a.name, "");
                const std::string key = int(i) == keyCapture ? res.String(enginetext::KyPress)
                                      : !set.empty() ? set : input::KeyName(a.key);
                const std::string label = p.group == KeysEvery ? input::KeyName(a.key)      // (round 633: the key itself)
                                        : a.arg ? enginetext::FillText(res.String(a.text), std::to_string(a.arg)) : res.String(a.text);
                m->AddButtonText(CmdKeyRow, label + ": " + key, int(i));
            }
        }
        m->AddButtonText(CmdKeys, res.String(enginetext::KyMore), page + 1);
        if (p.group >= 0) m->AddButtonText(CmdKeysReset, res.String(enginetext::KyReset));
        m->AddBottomButton(previous, 0x40F);
        m->FocusLast();
        return m;
    }

    int FrontEnd::KeysGroupOfPage() const
    {
        const auto pages = KeysPages(size_t(PageRows(int(RowsPerPageBase), "Keys")));
        return keysPage >= 0 && size_t(keysPage) < pages.size() ? pages[size_t(keysPage)].group : -1;
    }

    bool FrontEnd::KeysCommand(const Command& command)
    {
        switch (command.id)
        {
        case CmdKeys:
            keyCapture = -1;
            ShowMenu(KeysMenu(command.param, screen && screen->Id() == CmdKeys ? keysBack : (screen ? screen->Id() : 0x8E)),
                     screen && screen->Id() == CmdKeys ? keysBack : (screen ? screen->Id() : 0x8E));
            return true;
        case CmdKeyRow:
            keyCapture = command.param;
            ShowMenu(KeysMenu(keysPage, keysBack), keysBack);
            return true;
        case CmdKeysReset:
            for (const KeyAction& a : KeyActions(KeysGroupOfPage())) ini.SetString("Keys", a.name, "");
            keyCapture = -1;
            ShowMenu(KeysMenu(keysPage, keysBack), keysBack);
            return true;
        default:
            return false;
        }
    }

    // (round 633) a row waiting for its key: the key pressed is kept as it is, not as "Every key" moves it
    bool FrontEnd::CapturingKey() const { return keyCapture >= 0 && screen && screen->Id() == CmdKeys; }

    // a row waiting: the next key is its (by SDL's name, as [Keys] keeps them); Escape keeps the old one
    bool FrontEnd::KeysKey(int key)
    {
        if (keyCapture < 0 || !screen || screen->Id() != CmdKeys) { keyCapture = -1; return false; }
        const auto& actions = KeyActions(KeysGroupOfPage());
        if (key != int(SDLK_ESCAPE) && size_t(keyCapture) < actions.size())
        {
            const KeyAction& a = actions[size_t(keyCapture)];
            const std::string name = input::KeyName(key);       // (a mouse button or a pad's too, round 385)
            if (!name.empty())
            {
                // the game's own key kept as "nothing set", so [Keys] stays as small as it can
                ini.SetString("Keys", a.name, key == a.key ? std::string() : name);
                SDL_Log("Keys: %s set to %s", a.name, name.c_str());
            }
        }
        keyCapture = -1;
        ShowMenu(KeysMenu(keysPage, keysBack), keysBack);
        return true;
    }
}
