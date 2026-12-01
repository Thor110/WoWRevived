// MODERN (update 332, PLAN I10): the colour picker. Each kind of side's battle map colours turned round the colour
// wheel ([Colours] "Hue Humans", "Hue Martians", "Hue civil war other side", update 331), as sliders of 15 degrees,
// each with a strip of its side's colours as they'll look beside it; "The original colours" puts them back.
// (Update 341, the owner: "freely customisable and flowing": a degree a step, any of the 360, the arrow keys five at
// a time; and "Every side alike", every side turned as the Humans are, so a civil war's two sides look the same, for
// fun, beside the original colours and random ones.) Opened
// from Modern Gameplay (and from the battle's own menus through it); a battle under way takes the new colours at once.
// Only the look: not in the rules fingerprint, so each player of a network match may choose their own.
#include "frontend/FrontEnd.h"

#include <algorithm>
#include <chrono>
#include <fstream>
#include <iterator>
#include <random>
#include <string>

#include <SDL3/SDL_log.h>

#include "core/EngineText.h"
#include "core/Skirmish.h"
#include "core/ShadeTable.h"
#include "frontend/Canvas.h"

namespace wow
{
    namespace
    {
        constexpr int Step = 1;            // degrees a slider step (15 until update 341)
        constexpr int Steps = 360 / Step - 1;

        // each kind of side's colours to show, as its units have them (sampled from the battle map: the Martians'
        // blue and green lights, their hulls' white and bronze; the Humans' olive, brown, brass and red)
        constexpr uint32_t MartianSamples[] = { 0x2840C8, 0x3CD250, 0xE6E1D2, 0xBE9650, 0x6450B4, 0x8C8C9B };
        constexpr uint32_t HumanSamples[] = { 0x607040, 0x806038, 0xC8AA5A, 0xB03020, 0x40583C, 0x9A9AA6 };

        // (update 350, REVIEW-341 item 2) the colour keys in one table: the ini's, the `<save>.colours` file's (and a
        // custom campaign's, core/CustomCampaign), the picker's caption and the original's value
        struct Row { const char* key; const char* fileKey; int text; int fallback; };
        constexpr Row Rows[] = {
            { "Hue Humans", "hue humans", enginetext::CoHumans, 0 },
            { "Hue Martians", "hue martians", enginetext::CoMartians, 0 },
            { "Hue civil war other side", "hue civil war other side", enginetext::CoCivilOther, 150 },
        };

        // (round 362, the owner: "a band of decent presets") named sets of the three turns, stepped through by one
        // row, the original's first; picked for sides that stay easy to tell apart (Dusk the owner's 200 and 90)
        struct Preset { int text; int hue[3]; };
        constexpr Preset Presets[] = {
            { enginetext::CoOriginal, { 0, 0, 150 } },
            { enginetext::CoPresetDusk, { 200, 90, 150 } },
            { enginetext::CoPresetDesert, { 30, 330, 180 } },
            { enginetext::CoPresetArctic, { 180, 30, 300 } },
            { enginetext::CoPresetRoyal, { 250, 150, 60 } },
            { enginetext::CoPresetForest, { 60, 120, 300 } },
            { enginetext::CoPresetEmber, { 330, 20, 200 } },
        };
        // the preset the three turns are, -1 none
        int PresetOf(int a, int b, int c)
        {
            for (size_t i = 0; i < std::size(Presets); i++)
                if (Presets[i].hue[0] == a && Presets[i].hue[1] == b && Presets[i].hue[2] == c) return int(i);
            return -1;
        }

        // the menu, drawn as any of the game's, then each slider's strip beside it
        class ColourMenu : public Menu
        {
        public:
            using Menu::Menu;
            std::function<int(int)> hueOf;        // a row's turn now
            std::vector<size_t> sliderRows;       // the buttons that are the sliders, in Rows' order
            bool humanSide = true;                // the civil war's other side shown in the player's own colours

            void Draw(Canvas& canvas) const override
            {
                Menu::Draw(canvas);
                uint32_t* px = canvas.Pixels();
                const int W = canvas.Width(), H = canvas.Height();
                for (size_t r = 0; r < sliderRows.size() && r < std::size(Rows); r++)
                {
                    if (sliderRows[r] >= buttons.size()) continue;
                    const Rect& b = buttons[sliderRows[r]].rect;
                    const bool human = r == 0 || (r == 2 && humanSide);
                    const uint32_t* samples = human ? HumanSamples : MartianSamples;
                    // (inside the row, at its right end, as the game's own controls keep to their plates)
                    const int n = 4;
                    const int size = std::clamp(b.h - 12, 6, 12);
                    const int x0 = canvas.OriginX() + b.x + b.w - n * (size + 2) - 6, y0 = canvas.OriginY() + b.y + (b.h - size) / 2;
                    const float turn = float(hueOf ? hueOf(int(r)) : 0);
                    for (int k = 0; k < n; k++)
                    {
                        const uint32_t c = 0xFF000000u | ShadeTable::HueTurned(samples[k], turn);
                        for (int y = 0; y < size; y++)
                            for (int x = 0; x < size; x++)
                            {
                                const int sx = x0 + k * (size + 2) + x, sy = y0 + y;
                                if (sx < 0 || sy < 0 || sx >= W || sy >= H) continue;
                                const bool edge = x == 0 || y == 0 || x == size - 1 || y == size - 1;
                                px[size_t(sy) * size_t(W) + size_t(sx)] = edge ? 0xFF101010u : c;
                            }
                    }
                }
            }
        };
    }

    std::unique_ptr<Screen> FrontEnd::ColourPicker(int previous)
    {
        int background = 0, group = 0;
        MenuLook(previous, background, group);
        auto m = std::make_unique<ColourMenu>(CmdColourPicker, res, settings.colours, background, group, 0);
        m->humanSide = res.Human();
        // (update 336) in a single-player game the picker sets that game's colours (kept beside its saves); from the
        // menus outside a game, the player's own for every game
        const bool game = InGame() && !colourPreview;   // (round 363: the preview battle sets the player's own)
        m->hueOf = [this](int r) { return Hue(r); };
        m->AddHeadingText(res.String(enginetext::CoColours));
        m->AddTextBlock(m->WrapBlock(res.String(game ? enginetext::CoAboutGame : enginetext::CoAbout)));
        ColourMenu* menu = m.get();
        for (size_t r = 0; r < std::size(Rows); r++)
        {
            const Row row = Rows[r];
            const std::string format = res.String(row.text);
            const int now = m->hueOf(int(r));
            menu->sliderRows.push_back(m->ButtonCount());
            m->AddSlider(std::clamp(now / Step, 0, Steps), Steps,
                [format](int v) { return enginetext::FillText(format, std::to_string(v * Step)); },
                [this, row, r, game](Button& b) {
                    if (game) gameHue[r] = b.value * Step;
                    else ini.SetInt("Colours", row.key, b.value * Step);
                    ApplyColours();
                });
            m->WidenLast();
        }
        m->AddButtonText(CmdColourRandom, res.String(enginetext::CoRandom));
        m->AddButtonText(CmdColourAlike, res.String(enginetext::CoAlike));
        {
            const int now = PresetOf(Hue(0), Hue(1), Hue(2));
            const std::string name = now >= 0 ? res.String(Presets[now].text) : "-";
            m->AddButtonText(CmdColourPreset, enginetext::FillText(res.String(enginetext::CoPreset), name));
        }
        // (round 362, the owner: "the regular campaign doesn't use the different colours ... unless specifically
        // instructed to, so that a careless player doesn't ... play the game in the wrong colours") from the menus:
        // whether these colours reach the Human and Martian campaigns too (off: the original colours there)
        // (round 363, the owner) the colours seen in a battle: a short skirmish, the player's side holding a fortress at
        // noon and a small force coming at it; its Escape menu has Colours, and leaving it comes back here
        if (!InGame()) m->AddButtonText(CmdColourBattle, res.String(enginetext::CoSeeInBattle));
        if (!game)
            m->AddButtonText(CmdColourCampaigns, res.String(ini.GetBool("Colours", "In campaigns", false) ? enginetext::CoCampaignsMine : enginetext::CoCampaignsOriginal));
        m->AddBottomButton(previous, previous == 0x90 ? 0x530 : 0x40F);
        m->FocusLast();
        return m;
    }

    // the colours in force: the game's own where it has them (set in that game, or its custom campaign's); else in a
    // Human or Martian campaign the original's unless [Colours] "In campaigns" (round 362); else the player's (the
    // civil wars, skirmishes, network matches, the menus)
    int FrontEnd::Hue(int which) const
    {
        which = std::clamp(which, 0, 2);
        int v = 0;
        if (gameHue[which] && InGame()) v = *gameHue[which];
        else if (InGame() && !skirmishActive && !IsCivilWar(campaign) && !ini.GetBool("Colours", "In campaigns", false)) v = Rows[which].fallback;
        else v = ini.GetInt("Colours", Rows[which].key, Rows[which].fallback);
        return ShadeTable::NormalDegrees(v);
    }

    bool FrontEnd::InGame() const { return !netMatch && (warMap || ActiveWarMap()); }

    // `<save>.colours`: "hue humans = 30" lines, only the game's own; none, and the file goes
    void FrontEnd::SaveGameColours(const std::filesystem::path& save) const
    {
        std::string text;
        for (int i = 0; i < 3; i++)
            if (gameHue[i]) text += std::string(Rows[i].fileKey) + " = " + std::to_string(*gameHue[i]) + "\r\n";
        std::error_code ec;
        const std::filesystem::path file = save.string() + ".colours";
        if (text.empty()) { std::filesystem::remove(file, ec); return; }
        std::ofstream out(file, std::ios::binary);
        out << text;
    }

    void FrontEnd::LoadGameColours(const std::string& gamePath)
    {
        for (auto& h : gameHue) h.reset();
        if (activeCustom)
        {
            gameHue[0] = activeCustom->hueHumans;
            gameHue[1] = activeCustom->hueMartians;
            gameHue[2] = activeCustom->hueCivilOther;
        }
        if (auto kept = files.Resolve(gamePath + ".colours"))
        {
            std::ifstream in(*kept, std::ios::binary);
            std::string line;
            while (std::getline(in, line))
            {
                const size_t eq = line.find('=');
                if (eq == std::string::npos) continue;
                std::string key = line.substr(0, eq);
                while (!key.empty() && key.back() == ' ') key.pop_back();
                const int v = std::atoi(line.c_str() + eq + 1);
                int i = -1;
                for (int k = 0; k < 3; k++) if (key == Rows[k].fileKey) i = k;
                if (i >= 0) gameHue[i] = ShadeTable::NormalDegrees(v);
            }
        }
    }

    // the colours taken by a battle under way (its tables made again), and by the next battle from its setup
    void FrontEnd::ApplyColours()
    {
        for (Screen* sc : { battleMap.get(), screen.get() })
            if (sc && sc->Id() == BattleMap::Id) static_cast<BattleMap*>(sc)->SetHues(Hue(0), Hue(1), Hue(2));
    }

    bool FrontEnd::ColourCommand(const Command& command)
    {
        if (command.id == CmdColourPicker)
        {
            const int back = BackTo(command.id, screen ? screen->Id() : 0x90);
            ShowMenu(ColourPicker(back), back);
            return true;
        }
        if (command.id == CmdColourBattle)
        {
            skirmish::Settings s;
            s.kind = skirmish::Kind::Battle;
            s.seed = *skirmish::ParseCode("4F2A-91C3-0000-2");
            s.faction = res.Human() ? 0 : 1;
            s.defends = 1;
            s.sector = 12;
            s.hour = 12;
            s.size = 0;
            s.base = 2;
            s.generation[0] = s.generation[1] = 2;
            s.attack = 100;
            s.garrison = 30;
            const skirmish::Settings keep = SkirmishChoices();
            colourPreview = true;
            SDL_Log("Colours: the preview battle");
            StartSkirmish(s);
            KeepSkirmishChoices(keep);      // (the Skirmish menu's own choices stay as they were)
            return true;
        }
        if (command.id == CmdColourPreset)
        {
            // the next preset after the one the colours are (the first when they're none)
            const int now = PresetOf(Hue(0), Hue(1), Hue(2));
            const Preset& p = Presets[size_t((now + 1) % int(std::size(Presets)))];
            for (size_t r = 0; r < std::size(Rows); r++)
            {
                if (InGame() && !colourPreview) gameHue[r] = p.hue[r];
                else ini.SetInt("Colours", Rows[r].key, p.hue[r]);
            }
            ApplyColours();
            const int back = screen ? screen->Previous() : 0x90;
            ShowMenu(ColourPicker(back), back);
            return true;
        }
        if (command.id == CmdColourCampaigns)
        {
            ini.SetBool("Colours", "In campaigns", !ini.GetBool("Colours", "In campaigns", false));
            const int back = screen ? screen->Previous() : 0x90;
            ShowMenu(ColourPicker(back), back);
            return true;
        }
        if (command.id == CmdColourOriginal || command.id == CmdColourRandom || command.id == CmdColourAlike)
        {
            // the original's (0, 0, and the civil war's 150), each side a random turn (the engine's own random
            // numbers, never the game's), or every side the Humans' turn
            static std::mt19937 pick(uint32_t(std::chrono::steady_clock::now().time_since_epoch().count()));
            const bool game = InGame() && !colourPreview;
            const int alike = Hue(0);
            for (size_t r = 0; r < std::size(Rows); r++)
            {
                const int v = command.id == CmdColourRandom ? int(pick() % uint32_t(Steps + 1)) * Step
                            : command.id == CmdColourAlike ? alike : Rows[r].fallback;
                if (game) gameHue[r] = v;
                else ini.SetInt("Colours", Rows[r].key, v);
            }
            ApplyColours();
            const int back = screen ? screen->Previous() : 0x90;   // (0x90 the main menu)
            ShowMenu(ColourPicker(back), back);
            return true;
        }
        return false;
    }
}
