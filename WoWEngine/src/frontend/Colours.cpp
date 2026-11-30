// MODERN (update 332, PLAN I10): the colour picker. Each kind of side's battle map colours turned round the colour
// wheel ([Colours] "Hue Humans", "Hue Martians", "Hue civil war other side", update 331), as sliders of 15 degrees,
// each with a strip of its side's colours as they'll look beside it; "The original colours" puts them back. Opened
// from Modern Gameplay (and from the battle's own menus through it); a battle under way takes the new colours at once.
// Only the look: not in the rules fingerprint, so each player of a network match may choose their own.
#include "frontend/FrontEnd.h"

#include <algorithm>
#include <string>

#include "core/EngineText.h"
#include "core/ShadeTable.h"
#include "frontend/Canvas.h"

namespace wow
{
    namespace
    {
        constexpr int Step = 15;           // degrees a slider step
        constexpr int Steps = 360 / Step - 1;

        // each kind of side's colours to show, as its units have them (sampled from the battle map: the Martians'
        // blue and green lights, their hulls' white and bronze; the Humans' olive, brown, brass and red)
        constexpr uint32_t MartianSamples[] = { 0x2840C8, 0x3CD250, 0xE6E1D2, 0xBE9650, 0x6450B4, 0x8C8C9B };
        constexpr uint32_t HumanSamples[] = { 0x607040, 0x806038, 0xC8AA5A, 0xB03020, 0x40583C, 0x9A9AA6 };

        struct Row { const char* key; int text; int fallback; };
        constexpr Row Rows[] = {
            { "Hue Humans", enginetext::CoHumans, 0 },
            { "Hue Martians", enginetext::CoMartians, 0 },
            { "Hue civil war other side", enginetext::CoCivilOther, 150 },
        };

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
        m->hueOf = [this](int r) { return ((ini.GetInt("Colours", Rows[r].key, Rows[r].fallback) % 360) + 360) % 360; };
        m->AddHeadingText(res.String(enginetext::CoColours));
        m->AddTextBlock(m->WrapBlock(res.String(enginetext::CoAbout)));
        ColourMenu* menu = m.get();
        for (size_t r = 0; r < std::size(Rows); r++)
        {
            const Row row = Rows[r];
            const std::string format = res.String(row.text);
            const int now = m->hueOf(int(r));
            menu->sliderRows.push_back(m->ButtonCount());
            m->AddSlider(std::clamp(now / Step, 0, Steps), Steps,
                [format](int v) { return enginetext::FillText(format, std::to_string(v * Step)); },
                [this, row](Button& b) { ini.SetInt("Colours", row.key, b.value * Step); ApplyColours(); });
            m->WidenLast();
        }
        m->AddButtonText(CmdColourOriginal, res.String(enginetext::CoOriginal));
        m->AddBottomButton(previous, previous == 0x90 ? 0x530 : 0x40F);
        m->FocusLast();
        return m;
    }

    // the colours taken by a battle under way (its tables made again), and by the next battle from its setup
    void FrontEnd::ApplyColours()
    {
        int h = ini.GetInt("Colours", "Hue Humans", 0), m = ini.GetInt("Colours", "Hue Martians", 0);
        int c = ini.GetInt("Colours", "Hue civil war other side", 150);
        // (update 333) a custom campaign's own colours stay its own
        if (activeCustom && !netMatch)
        {
            if (activeCustom->hueHumans) h = *activeCustom->hueHumans;
            if (activeCustom->hueMartians) m = *activeCustom->hueMartians;
            if (activeCustom->hueCivilOther) c = *activeCustom->hueCivilOther;
        }
        for (Screen* sc : { battleMap.get(), screen.get() })
            if (sc && sc->Id() == BattleMap::Id) static_cast<BattleMap*>(sc)->SetHues(h, m, c);
    }

    bool FrontEnd::ColourCommand(const Command& command)
    {
        if (command.id == CmdColourPicker)
        {
            const int back = BackTo(command.id, screen ? screen->Id() : 0x90);
            ShowMenu(ColourPicker(back), back);
            return true;
        }
        if (command.id == CmdColourOriginal)
        {
            ini.SetInt("Colours", "Hue Humans", 0);
            ini.SetInt("Colours", "Hue Martians", 0);
            ini.SetInt("Colours", "Hue civil war other side", 150);
            ApplyColours();
            const int back = screen ? screen->Previous() : 0x90;   // (0x90 the main menu)
            ShowMenu(ColourPicker(back), back);
            return true;
        }
        return false;
    }
}
