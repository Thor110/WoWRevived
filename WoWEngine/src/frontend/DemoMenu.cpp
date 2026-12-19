// MODERN (round 560, V034-PLAN.md 5.4 V5, the owner: every option "easily accessible and customisable through the
// menus") the demo battles' own menu: when one plays, whose side it's seen from, whether the editors' menus start one,
// and its skirmish choices, each a row; all of them [Modern] "Demo battle ..." in WoWRevived.ini as well. The choices
// are the keys of [Modern] "Demo battle settings", a seed line's (README-SKIRMISH.txt): a row's key is set or taken out
// of the line, the rest of it (keys this menu has no row for) kept as written.
#include "frontend/FrontEnd.h"

#include <algorithm>
#include <sstream>

#include "core/EngineText.h"
#include "frontend/Menu.h"

namespace wow
{
    namespace
    {
        constexpr int CmdDemoMenu = 0x90B9, CmdDemoNow = 0x90BA, CmdDemoChoices = 0x90C4;
        const char* const DefaultKeys = "size=2 attack=600 garrison=30 base=2";

        // a key's value in a line of keys, -1 for none (drawn from the seed)
        int KeyValue(const std::string& line, const std::string& key)
        {
            std::istringstream in(line);
            for (std::string word; in >> word;)
                if (word.rfind(key + "=", 0) == 0) return std::atoi(word.c_str() + key.size() + 1);
            return -1;
        }
        // the key set to the value (-1: taken out), the line's other keys kept in their order
        std::string WithKey(const std::string& line, const std::string& key, int value)
        {
            std::istringstream in(line);
            std::string out;
            bool done = false;
            for (std::string word; in >> word;)
            {
                if (word.rfind(key + "=", 0) == 0)
                {
                    if (done || value < 0) continue;
                    word = key + "=" + std::to_string(value);
                    done = true;
                }
                out += (out.empty() ? "" : " ") + word;
            }
            if (!done && value >= 0) out += (out.empty() ? "" : " ") + key + "=" + std::to_string(value);
            return out;
        }
    }

    std::unique_ptr<Screen> FrontEnd::DemoMenu(int previous)
    {
        int background = 0, group = 0;
        MenuLook(previous, background, group);
        auto m = std::make_unique<Menu>(CmdDemoMenu, res, settings.colours, background, group, 0);
        m->AddHeadingText(res.String(enginetext::DmMenu));
        const std::string off = res.String(enginetext::DsOff), random = res.String(enginetext::SkRandom);

        // when one plays: off (the original's: none), or minutes idle on the main menu
        static const int Minutes[] = { 0, 1, 2, 3, 5, 10, 15, 20, 30, 60 };
        const int after = std::clamp(ini.GetInt("Modern", "Demo battle after", 3), 0, 600);
        int at = 0;
        for (int i = 0; i < int(std::size(Minutes)); i++) if (Minutes[i] <= after) at = i;
        const std::string afterText = res.String(enginetext::DmAfter), minutes = res.String(enginetext::DmMinutes);
        m->AddSlider(at, int(std::size(Minutes)) - 1,
            [afterText, minutes, off](int v) { return enginetext::FillText(afterText, v == 0 ? off : enginetext::FillText(minutes, std::to_string(Minutes[v]))); },
            [this](Button& b) { ini.SetInt("Modern", "Demo battle after", Minutes[std::clamp(b.value, 0, int(std::size(Minutes)) - 1)]); });
        m->WidenLast();

        // whose side: half each (in turn), the Humans' or the Martians'
        const std::string side = ini.GetString("Modern", "Demo battle side", "Both");
        const std::string seen = res.String(enginetext::DmSeen);
        const std::string sides[3] = { res.String(enginetext::DmHalf), res.String(enginetext::SkHumans), res.String(enginetext::SkMartians) };
        m->AddSlider(side == "Humans" ? 1 : side == "Martians" ? 2 : 0, 2,
            [seen, sides](int v) { return enginetext::FillText(seen, sides[std::clamp(v, 0, 2)]); },
            [this](Button& b) { static const char* const Names[3] = { "Both", "Humans", "Martians" }; ini.SetString("Modern", "Demo battle side", Names[std::clamp(b.value, 0, 2)]); });
        m->WidenLast();

        // (round 578) the battles' choices on a page of their own: with them here the menu ran past 640 x 480
        m->AddButtonText(CmdDemoChoices, res.String(enginetext::DmChoices));
        m->SetLastPlate(0x38, 0x39);

        // (round 560, the owner: "the demos should show active battles") a battle with nothing hurt for so long moves on
        static const int Seconds[] = { 0, 20, 30, 40, 60, 90, 120, 300 };
        const int quietNow = std::clamp(ini.GetInt("Modern", "Demo battle quiet", 40), 0, 3600);
        int qi = 0;
        for (int i = 0; i < int(std::size(Seconds)); i++) if (Seconds[i] <= quietNow) qi = i;
        const std::string quiet = res.String(enginetext::DmQuiet), seconds = res.String(enginetext::DmSeconds);
        m->AddSlider(qi, int(std::size(Seconds)) - 1,
            [quiet, seconds, off](int v) { return enginetext::FillText(quiet, v == 0 ? off : enginetext::FillText(seconds, std::to_string(Seconds[v]))); },
            [this](Button& b) { ini.SetInt("Modern", "Demo battle quiet", Seconds[std::clamp(b.value, 0, int(std::size(Seconds)) - 1)]); });
        m->WidenLast();

        // the editors' menus too
        const std::string editors = res.String(enginetext::DmEditors), on = res.String(enginetext::DsOn);
        const std::string musicText = res.String(enginetext::DmMusic);
        m->AddSlider(ini.GetBool("Modern", "Demo battle music", true) ? 1 : 0, 1,
            [musicText, on, off](int v) { return enginetext::FillText(musicText, v ? on : off); },
            [this](Button& b) { ini.SetBool("Modern", "Demo battle music", b.value != 0); });
        m->WidenLast();
        m->AddSlider(ini.GetBool("Modern", "Demo battle in editors", false) ? 1 : 0, 1,
            [editors, on, off](int v) { return enginetext::FillText(editors, v ? on : off); },
            [this](Button& b) { ini.SetBool("Modern", "Demo battle in editors", b.value != 0); });
        m->WidenLast();
        // (round 572) [Modern] "Demo battle keys": pause, take control, again, a favourite
        const std::string keysText = res.String(enginetext::DmTakeRow);
        m->AddSlider(ini.GetBool("Modern", "Demo battle keys", true) ? 1 : 0, 1,
            [keysText, on, off](int v) { return enginetext::FillText(keysText, v ? on : off); },
            [this](Button& b) { ini.SetBool("Modern", "Demo battle keys", b.value != 0); });
        m->WidenLast();
        m->SetLastTip(res.String(enginetext::DmTakeTip));
        // (round 578, V034-PLAN.md 5.14) [Modern] "Join replays": Enter during a replay takes it over from there
        const std::string joinText = res.String(enginetext::RjRow);
        m->AddSlider(ini.GetBool("Modern", "Join replays", true) ? 1 : 0, 1,
            [joinText, on, off](int v) { return enginetext::FillText(joinText, v ? on : off); },
            [this](Button& b) { ini.SetBool("Modern", "Join replays", b.value != 0); });
        m->WidenLast();
        m->SetLastTip(res.String(enginetext::RjTip));
        m->AddButtonText(CmdDemoNow, res.String(enginetext::DmNow));
        m->SetLastTip(res.String(enginetext::DmAbout) + " " + enginetext::FillText(res.String(enginetext::DmLine), ini.GetString("Modern", "Demo battle settings", DefaultKeys)));
        m->AddBottomButton(previous, 0x40F);
        m->FocusLast();
        return m;
    }

    // (round 578) the demo battles' skirmish choices, each a row of [Modern] "Demo battle settings" (round 560's, moved
    // here from the Demo battles menu so both fit 640 x 480)
    std::unique_ptr<Screen> FrontEnd::DemoChoicesMenu(int previous)
    {
        int background = 0, group = 0;
        MenuLook(previous, background, group);
        auto m = std::make_unique<Menu>(CmdDemoChoices, res, settings.colours, background, group, 0);
        m->AddHeadingText(res.String(enginetext::DmChoices));
        const std::string random = res.String(enginetext::SkRandom);
        // the skirmish's keys, each a row: drawn from the seed at the bottom
        auto keyRow = [&](const char* key, int text, int lo, int hi, int step, std::vector<std::string> names, std::string unset = {}) {
            if (unset.empty()) unset = random;
            const std::string line = ini.GetString("Modern", "Demo battle settings", DefaultKeys);
            const int v = KeyValue(line, key);
            const int count = (hi - lo) / step + 1;
            const int pos = v < 0 ? 0 : 1 + std::clamp((v - lo) / step, 0, count - 1);
            const std::string format = res.String(text);
            m->AddSlider(pos, count,
                [format, unset, lo, step, names](int p) {
                    if (p == 0) return enginetext::FillText(format, unset);
                    const int value = lo + (p - 1) * step;
                    const bool named = !names.empty() && size_t(p - 1) < names.size();
                    return enginetext::FillText(format, named ? names[size_t(p - 1)] : std::to_string(value) + (step >= 10 ? "%" : ""));
                },
                [this, key, lo, step](Button& b) {
                    const std::string now = ini.GetString("Modern", "Demo battle settings", DefaultKeys);
                    ini.SetString("Modern", "Demo battle settings", WithKey(now, key, b.value == 0 ? -1 : lo + (b.value - 1) * step));
                });
            m->WidenLast();
        };
        keyRow("size", enginetext::SkForces, 0, 2, 1, { res.String(enginetext::SkSmall), res.String(enginetext::SkMedium), res.String(enginetext::SkLarge) });
        keyRow("attack", enginetext::SkAttackStrength, 50, 1000, 50, {});
        keyRow("garrison", enginetext::SkDefenders, 0, 200, 10, {});
        keyRow("base", enginetext::SkBase, 0, 2, 1, { res.String(enginetext::SkOutpost), res.String(enginetext::SkBaseFull), res.String(enginetext::SkFortress) });
        keyRow("sector", enginetext::SkSector, 1, 30, 1, {});
        keyRow("sides", enginetext::SkSidesRow, 2, 4, 1, {}, "2");
        // (round 560, the owner: "and random procedural battles") the battle map: unset, each demo's drawn from its seed
        keyRow("lands", enginetext::EeLands, 0, skirmish::MaxLands, 1, { res.String(enginetext::EeLandsOriginal), res.String(enginetext::EeLandsMade),
            res.String(enginetext::EeLandsScenery), res.String(enginetext::EeLandsTowns), res.String(enginetext::EeLandsVillages), res.String(enginetext::EeLandsProcedural) },
            res.String(enginetext::DmLandsRandom));

        m->AddBottomButton(previous, 0x40F);
        m->FocusLast();
        return m;
    }

    bool FrontEnd::DemoMenuCommand(const Command& command)
    {
        if (command.id == CmdDemoChoices)
        {
            const int back = BackTo(command.id, screen ? screen->Id() : CmdDemoMenu);
            ShowMenu(DemoChoicesMenu(back), back);
            return true;
        }
        if (command.id == CmdDemoMenu)
        {
            const int back = BackTo(command.id, screen ? screen->Id() : 0x90);
            ShowMenu(DemoMenu(back), back);
            return true;
        }
        if (command.id == CmdDemoNow) { if (!InGame()) StartDemo(); return true; }
        return false;
    }
}
