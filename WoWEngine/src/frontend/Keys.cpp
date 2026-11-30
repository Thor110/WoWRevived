// MODERN (update 350, PLAN I9, FINAL A7): the Keys screen. The two maps' keys, already changeable in WoWRevived.ini's
// [Keys] (FrontEnd::BoundKey, docs/MODERN.md "Key bindings"), shown and changed from the menus: five pages (each map's
// actions in two halves, so every page fits at 640 x 480, PLAN I50, and the keys that don't move), a row for each
// action with its key; a row pressed waits for the next key and keeps it in [Keys] (Escape keeps the old one); The
// game's own keys clears the page's map.
#include "frontend/FrontEnd.h"

#include <SDL3/SDL_keyboard.h>
#include <SDL3/SDL_keycode.h>

#include "core/EngineText.h"

namespace wow
{
    namespace
    {
        constexpr int CmdKeys = 0x9037;         // the screen: param the page (0 the war map, 1 the battle map)
        constexpr int CmdKeyRow = 0x9038;       // a row pressed: param the action's place on the page
        constexpr int CmdKeysReset = 0x9039;    // the page's keys back to the game's own
    }

    const std::vector<FrontEnd::KeyAction>& FrontEnd::KeyActions(bool battle)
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
            { "War map panel", SDLK_TAB, KyMinimap },
        };
        static const std::vector<KeyAction> Battle = {
            { "Battle scroll up", SDLK_UP, KyScrollUp }, { "Battle scroll down", SDLK_DOWN, KyScrollDown },
            { "Battle scroll left", SDLK_LEFT, KyScrollLeft }, { "Battle scroll right", SDLK_RIGHT, KyScrollRight },
            { "Battle top", SDLK_PAGEUP, KyTop }, { "Battle bottom", SDLK_PAGEDOWN, KyBottom },
            { "Battle centre on selection", SDLK_HOME, KyCentreSelection }, { "Battle previous unit", SDLK_COMMA, KyPreviousUnit },
            { "Battle next unit", SDLK_PERIOD, KyNextUnit }, { "Battle halt", SDLK_BACKSPACE, KyHalt },
            { "Battle minimap", SDLK_TAB, KyMinimap }, { "Battle zoom in", SDLK_EQUALS, KyZoomIn },
            { "Battle zoom out", SDLK_MINUS, KyZoomOut }, { "Battle zoom reset", SDLK_R, KyZoomReset },
        };
        return battle ? Battle : War;
    }

    // pages 0 and 1 the war map's actions, 2 and 3 the battle map's (half a map's to a page, so each fits at 640 x
    // 480), 4 the keys that don't move; More keys steps through them
    std::unique_ptr<Screen> FrontEnd::KeysMenu(int page, int previous)
    {
        page = ((page % 5) + 5) % 5;
        keysPage = page;
        keysBack = previous;
        const bool battle = page == 2 || page == 3, second = page == 1 || page == 3;
        int background = 0, group = 0;
        MenuLook(previous, background, group);
        auto m = std::make_unique<Menu>(CmdKeys, res, settings.colours, background, group, 0);
        const std::string counter = " (" + std::to_string(page + 1) + "/5)";
        m->AddHeadingText((page == 4 ? res.String(enginetext::KyMenu) : res.String(battle ? enginetext::KyBattleHeading : enginetext::KyWarHeading)) + counter);
        if (page == 4) m->AddTextBlock(m->WrapBlock(res.String(enginetext::KyFixed)));
        else
        {
            const auto& actions = KeyActions(battle);
            const size_t half = (actions.size() + 1) / 2, from = second ? half : 0, to = second ? actions.size() : half;
            for (size_t i = from; i < to; i++)
            {
                const KeyAction& a = actions[i];
                const std::string set = ini.GetString("Keys", a.name, "");
                const std::string key = int(i) == keyCapture ? res.String(enginetext::KyPress)
                                      : !set.empty() ? set : std::string(SDL_GetKeyName(SDL_Keycode(a.key)));
                m->AddButtonText(CmdKeyRow, res.String(a.text) + ": " + key, int(i));
            }
        }
        m->AddButtonText(CmdKeys, res.String(enginetext::KyMore), page + 1);
        if (page != 4) m->AddButtonText(CmdKeysReset, res.String(enginetext::KyReset));
        m->AddBottomButton(previous, 0x40F);
        m->FocusLast();
        return m;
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
            for (const KeyAction& a : KeyActions(keysPage == 2 || keysPage == 3)) ini.SetString("Keys", a.name, "");
            keyCapture = -1;
            ShowMenu(KeysMenu(keysPage, keysBack), keysBack);
            return true;
        default:
            return false;
        }
    }

    // a row waiting: the next key is its (by SDL's name, as [Keys] keeps them); Escape keeps the old one
    bool FrontEnd::KeysKey(int key)
    {
        if (keyCapture < 0 || !screen || screen->Id() != CmdKeys) { keyCapture = -1; return false; }
        const auto& actions = KeyActions(keysPage == 2 || keysPage == 3);
        if (key != int(SDLK_ESCAPE) && size_t(keyCapture) < actions.size())
        {
            const KeyAction& a = actions[size_t(keyCapture)];
            const char* name = SDL_GetKeyName(SDL_Keycode(key));
            if (name && *name)
            {
                // the game's own key kept as "nothing set", so [Keys] stays as small as it can
                ini.SetString("Keys", a.name, key == a.key ? std::string() : std::string(name));
                SDL_Log("Keys: %s set to %s", a.name, name);
            }
        }
        keyCapture = -1;
        ShowMenu(KeysMenu(keysPage, keysBack), keysBack);
        return true;
    }
}
