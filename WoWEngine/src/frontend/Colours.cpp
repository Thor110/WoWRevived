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
#include <cctype>
#include <chrono>
#include <fstream>
#include <iterator>
#include <random>
#include <string>

#include <SDL3/SDL_log.h>

#include "core/EngineText.h"
#include "core/Skirmish.h"
#include "core/FileBytes.h"
#include "core/GameFiles.h"
#include <map>
#include "core/ShadeTable.h"
#include "frontend/Canvas.h"
#include "battlemap/BattleMap.h"
#include "warmap/WarMap.h"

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
            size_t iconRow = size_t(-1);          // (round 414) the icon's row, and the icon drawn at its end
            IconImage icon;

            void Draw(Canvas& canvas) const override
            {
                Menu::Draw(canvas);
                uint32_t* px = canvas.Pixels();
                const int W = canvas.Width(), H = canvas.Height();
                // (round 414) the player's icon at its row's right end, as tall as the row allows, its see-through
                // pixels the row's own (each pixel the icon's nearest, so a 32 x 32 one keeps its sharp pixels)
                if (iconRow < buttons.size() && icon.width > 0 && icon.height > 0)
                {
                    const Rect& b = buttons[iconRow].rect;
                    const int size = std::max(8, b.h - 4);
                    const int x0 = canvas.OriginX() + b.x + b.w - size - 8, y0 = canvas.OriginY() + b.y + (b.h - size) / 2;
                    for (int y = 0; y < size; y++)
                        for (int x = 0; x < size; x++)
                        {
                            const uint32_t c = icon.rgba[size_t(y * icon.height / size) * size_t(icon.width) + size_t(x * icon.width / size)];
                            const int a = int(c >> 24), sx = x0 + x, sy = y0 + y;
                            if (!a || sx < 0 || sy < 0 || sx >= W || sy >= H) continue;
                            uint32_t& d = px[size_t(sy) * size_t(W) + size_t(sx)];
                            auto mix = [&](int sh) { return uint32_t((int((c >> sh) & 0xFF) * a + int((d >> sh) & 0xFF) * (255 - a)) / 255) << sh; };
                            d = 0xFF000000u | mix(16) | mix(8) | mix(0);
                        }
                }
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
        // (round 364) the models page first (the four models turned live), the battle from there
        if (!InGame()) m->AddButtonText(CmdColourModels, res.String(enginetext::CoModels));
        // (round 414, the owner: "the icons can be picked for players just like the colours") the player's icon, the
        // Icons folder's presets in turn ([Multiplayer] "Player icon", none by default); the clan tag sent to the other
        // players is to come (TASKLIST N1)
        if (!InGame())
        {
            const std::string chosen = ini.GetString("Multiplayer", "Player icon", "");
            std::string shown = res.String(enginetext::CoIconNone);
            for (auto& [name, image] : PlayerIcons())
                if (name == chosen) { shown = name; m->icon = image; }
            m->iconRow = m->ButtonCount();
            m->AddButtonText(CmdColourIcon, enginetext::FillText(res.String(enginetext::CoIcon), shown));
        }
        // (round 431, TASKLIST AX2) the whole picture corrected for colour blindness, stepped through its four kinds
        {
            static const char* const Kinds[] = { "Normal", "Protanopia", "Deuteranopia", "Tritanopia" };
            static const int Names[] = { enginetext::CoVisNormal, enginetext::CoVisProtan, enginetext::CoVisDeutan, enginetext::CoVisTritan };
            const std::string now = ini.GetString("Modern", "Colour vision", "Normal");
            int at = 0;
            for (int k = 0; k < 4; k++) if (now == Kinds[k]) at = k;
            m->AddButtonText(CmdColourVision, enginetext::FillText(res.String(enginetext::CoVision), res.String(Names[at])));
        }
        // (round 528, 3.3c) the text colours, every one; and the made earths' look
        // (round 555) with the third and fourth sides' colours, one row for the rest (the page full at 640 x 480)
        m->AddButtonText(CmdColourMore, res.String(enginetext::CoMoreColours));
        if (!game)
            m->AddButtonText(CmdColourCampaigns, res.String(ini.GetBool("Colours", "In campaigns", false) ? enginetext::CoCampaignsMine : enginetext::CoCampaignsOriginal));
        m->AddBottomButton(previous, previous == 0x90 ? 0x530 : 0x40F);
        m->FocusLast();
        return m;
    }

    // (round 555) the Colours page's More colours: the third and fourth sides' turns (a skirmish's sides= 3 or 4, a
    // network match's bots; [Colours] "Hue third side" and "Hue fourth side", the player's own, for every game), and the
    // text colours and made earths' look that were rows of the page
    std::unique_ptr<Screen> FrontEnd::ColourMoreMenu()
    {
        auto m = MenuOver(CmdColourMore, 0, 0);     // (round 614: over the map when one is held)
        m->AddHeadingText(res.String(enginetext::CoColours));
        // the third and fourth sides' turns (sides= 3 or 4 in a skirmish, a network match's bots too),
        // [Colours] "Hue third side" and "Hue fourth side"; the player's own, for every game
        for (int k = 0; k < 2; k++)
        {
            const char* key = k ? "Hue fourth side" : "Hue third side";
            const std::string format = res.String(k ? enginetext::CoFourthSide : enginetext::CoThirdSide);
            m->AddSlider(std::clamp(ini.GetInt("Colours", key, k ? 240 : 120) / Step, 0, Steps), Steps,
                [format](int v) { return enginetext::FillText(format, std::to_string(v * Step)); },
                [this, key](Button& b) { ini.SetInt("Colours", key, b.value * Step); });
            m->WidenLast();
        }
        m->AddButtonText(CmdTextColours, res.String(enginetext::TxColours));
        m->AddButtonText(CmdReliefLook, res.String(enginetext::RlHeading));
        m->AddBottomButton(CmdColourPicker, 0x40F);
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
        else if (const std::optional<int> mod = ModHue(which)) v = *mod;
        else if (InGame() && !skirmishActive && !IsCivilWar(campaign) && !ini.GetBool("Colours", "In campaigns", false)) v = Rows[which].fallback;
        else v = ini.GetInt("Colours", Rows[which].key, Rows[which].fallback);
        return ShadeTable::NormalDegrees(v);
    }

    bool FrontEnd::InGame() const { return !netMatch && (warMap || ActiveWarMap()); }

    // (round 426, the owner: an editor or game "loadable in any mod's colours") a mod's own colours: its mod.txt's
    // "hue humans = 30" lines, the same keys as a save's .colours file, the first mod in the list that gives each;
    // under a game's own colours, over the player's and the original's
    std::optional<int> FrontEnd::ModHue(int which) const
    {
        if (!modHuesRead)
        {
            modHuesRead = true;
            for (const auto& folder : modFolders)
            {
                std::ifstream in(folder / "mod.txt", std::ios::binary);
                std::string line;
                while (std::getline(in, line))
                {
                    const size_t eq = line.find('=');
                    if (eq == std::string::npos) continue;
                    std::string key = line.substr(0, eq);
                    while (!key.empty() && (key.back() == ' ' || key.back() == '\t')) key.pop_back();
                    for (int k = 0; k < 3; k++)
                        if (key == Rows[k].fileKey && !modHues[k]) modHues[k] = ShadeTable::NormalDegrees(std::atoi(line.c_str() + eq + 1));
                }
            }
        }
        return modHues[std::clamp(which, 0, 2)];
    }

    void FrontEnd::PodRules(int& count, int& hours) const
    {
        count = std::clamp(ini.GetInt("Tweak", "Pods", 8), 0, 999);
        hours = std::clamp(ini.GetInt("Tweak", "Pod Interval (hours)", 24), 1, 720);
        if (networkGame || netMatch) return;
        std::optional<int> modCount, modHours;
        for (const auto& folder : modFolders)
        {
            std::ifstream in(folder / "mod.txt", std::ios::binary);
            std::string line;
            while (std::getline(in, line))
            {
                const size_t eq = line.find('=');
                if (eq == std::string::npos) continue;
                std::string key = line.substr(0, eq);
                while (!key.empty() && (key.back() == ' ' || key.back() == '\t')) key.pop_back();
                if (key == "pod count" && !modCount) modCount = std::clamp(std::atoi(line.c_str() + eq + 1), 0, 999);
                if (key == "pod hours" && !modHours) modHours = std::clamp(std::atoi(line.c_str() + eq + 1), 1, 720);
            }
        }
        if (modCount) count = *modCount;
        if (modHours) hours = *modHours;
        if (customCampaign && activeCustom)
        {
            if (activeCustom->podCount) count = *activeCustom->podCount;
            if (activeCustom->podHours) hours = *activeCustom->podHours;
        }
        // (round 588, TASKLIST S5) a random campaign's own, from its seed line (pods=, podhours=), over everything
        if (gamePods.first >= 0) count = std::clamp(gamePods.first, 0, 999);
        if (gamePods.second >= 1) hours = std::clamp(gamePods.second, 1, 720);
    }

    void FrontEnd::PodChoiceRules(int& sector, int& load, std::vector<int>& chosen) const
    {
        struct { int sector = 0, load = 0; std::vector<int>& units; } c{ 0, 0, chosen };
        chosen.clear();
        sector = load = 0;
        if (networkGame || netMatch) return;
        c.sector = std::clamp(ini.GetInt("Tweak", "Pod sector", 0), 0, warmap::SectorCount);
        c.load = std::clamp(ini.GetInt("Tweak", "Pod load", 0), 0, 4);
        std::string units = ini.GetString("Tweak", "Pod units", "");
        std::optional<int> modSector, modLoad;
        std::optional<std::string> modUnits;
        for (const auto& folder : modFolders)
        {
            std::ifstream in(folder / "mod.txt", std::ios::binary);
            std::string line;
            while (std::getline(in, line))
            {
                const size_t eq = line.find('=');
                if (eq == std::string::npos) continue;
                std::string key = line.substr(0, eq);
                while (!key.empty() && (key.back() == ' ' || key.back() == '\t')) key.pop_back();
                if (key == "pod sector" && !modSector) modSector = std::clamp(std::atoi(line.c_str() + eq + 1), 0, warmap::SectorCount);
                if (key == "pod load" && !modLoad) modLoad = std::clamp(std::atoi(line.c_str() + eq + 1), 0, 4);
                if (key == "pod units" && !modUnits) modUnits = line.substr(eq + 1);
            }
        }
        if (modSector) c.sector = *modSector;
        if (modLoad) c.load = *modLoad;
        if (modUnits) units = *modUnits;
        // a custom campaign's own over both: its maker's rules stand, as its pod count and hours do
        if (customCampaign && activeCustom)
        {
            if (activeCustom->podSector) c.sector = *activeCustom->podSector;
            if (activeCustom->podLoad) c.load = *activeCustom->podLoad;
            if (activeCustom->podUnits) units = *activeCustom->podUnits;
        }
        // "62, 89, 91": the types the pod carries (at most 16; any the unit table doesn't know is left out when it lands)
        for (size_t at = 0; at < units.size() && c.units.size() < 16;)
        {
            while (at < units.size() && (units[at] < '0' || units[at] > '9')) at++;
            if (at >= units.size()) break;
            const int type = std::atoi(units.c_str() + at);
            while (at < units.size() && units[at] >= '0' && units[at] <= '9') at++;
            if (type > 0 && type < 0x10000) c.units.push_back(type);
        }
        sector = c.sector;
        load = c.load;
    }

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
        if (command.id == CmdColourMore)
        {
            ShowMenu(ColourMoreMenu(), CmdColourPicker);
            return true;
        }
        if (command.id == CmdColourModels)
        {
            CaptureColourModels();
            ShowMenu(ColourModelsMenu(0x90), 0x90);
            return true;
        }
        if (command.id == CmdColourDump)
        {
            // (round 600, the owner: "dump the game for reskinning also lags, we should give some sort of in progress
            // message") a page saying so first; the steps then run one an update (ReskinStepUpdate), the page saying
            // which, and the answer at the end
            std::error_code ec;
            std::filesystem::create_directories(files.Root() / "Reskin dump", ec);
            reskinStep = 0;
            reskinFiles = 0;
            ShowReskinProgress(0, int(ReskinSteps().size()));
            return true;
        }
        if (command.id == CmdColourDumpStop)
        {
            // (round 600) the steps done stay; the one under way had finished before the click was read (a step runs
            // whole within an update)
            if (reskinStep >= 0) SDL_Log("Reskin dump: cancelled after %d parts, %d files", reskinStep, reskinFiles);
            reskinStep = -1;
            auto m = NewMenu(CmdColourDump);
            m->AddHeadingText(res.String(enginetext::CoDump));
            m->AddTextBlock(m->WrapBlock(enginetext::FillText(res.String(enginetext::CoDumpStopped), std::to_string(reskinFiles))));
            m->AddBottomButton(CmdColourModels, 0x40F);
            Show(std::move(m));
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
            if (screen && screen->Id() == CmdColourModels) ShowMenu(ColourModelsMenu(back), back);
            else ShowMenu(ColourPicker(back), back);
            return true;
        }
        if (command.id == CmdColourCampaigns)
        {
            ini.SetBool("Colours", "In campaigns", !ini.GetBool("Colours", "In campaigns", false));
            const int back = screen ? screen->Previous() : 0x90;
            ShowMenu(ColourPicker(back), back);
            return true;
        }
        if (command.id == CmdColourVision)
        {
            static const char* const Kinds[] = { "Normal", "Protanopia", "Deuteranopia", "Tritanopia" };
            const std::string now = ini.GetString("Modern", "Colour vision", "Normal");
            int at = 0;
            for (int k = 0; k < 4; k++) if (now == Kinds[k]) at = k;
            ini.SetString("Modern", "Colour vision", Kinds[(at + 1) % 4]);
            const int back = screen ? screen->Previous() : 0x90;
            ShowMenu(ColourPicker(back), back);
            return true;
        }
        if (command.id == CmdColourIcon)
        {
            // the next icon by name, after the last none
            const auto icons = PlayerIcons();
            const std::string chosen = ini.GetString("Multiplayer", "Player icon", "");
            std::string next;
            for (size_t i = 0; i < icons.size(); i++)
                if (icons[i].first == chosen) { next = i + 1 < icons.size() ? icons[i + 1].first : ""; break; }
            if (chosen.empty() && !icons.empty()) next = icons[0].first;
            ini.SetString("Multiplayer", "Player icon", next);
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
            if (screen && screen->Id() == CmdColourModels) ShowMenu(ColourModelsMenu(back), back);
            else ShowMenu(ColourPicker(back), back);
            return true;
        }
        return false;
    }

    namespace
    {
        // (round 364) the models page: the four cut-outs in a 2 x 2 grid in the space the page keeps for them, each
        // pixel turned by its side's turn as the battle's tables turn theirs (ShadeTable::HueTurned), redone when a
        // turn changes
        class ModelsMenu : public Menu
        {
        public:
            using Menu::Menu;
            const std::vector<uint32_t>* cut[4] = {};
            int hue[2] = { 0, 0 };          // the Humans', the Martians'
            int cutW = 0, cutH = 0, smallW = 0;
            size_t space = 0;               // the text block the grid is drawn over
            mutable std::vector<uint32_t> turned[4];
            mutable int turnedHue[4] = { -1, -1, -1, -1 };

            void Draw(Canvas& canvas) const override
            {
                Menu::Draw(canvas);
                if (space >= buttons.size()) return;
                const Rect& r = buttons[space].rect;
                uint32_t* px = canvas.Pixels();
                const int W = canvas.Width(), H = canvas.Height();
                // a row a side: its command building, then its construction machine
                const int gap = 8, ch = cutH;
                const int left = canvas.OriginX() + r.x + (r.w - cutW - smallW - gap) / 2, top = canvas.OriginY() + r.y + (r.h - 2 * ch - gap) / 2;
                for (int k = 0; k < 4; k++)
                {
                    const int cw = k % 2 == 0 ? cutW : smallW;
                    if (!cut[k] || cut[k]->size() != size_t(cw) * size_t(ch)) continue;
                    const int h = hue[k / 2];
                    if (turnedHue[k] != h)
                    {
                        turned[k].resize(cut[k]->size());
                        for (size_t i = 0; i < cut[k]->size(); i++)
                        {
                            const uint32_t c = (*cut[k])[i];
                            turned[k][i] = c ? (0xFF000000u | ShadeTable::HueTurned(c & 0xFFFFFF, float(h))) : 0;
                        }
                        turnedHue[k] = h;
                    }
                    const int x0 = left + (k % 2) * (cutW + gap), y0 = top + (k / 2) * (ch + gap);
                    for (int y = 0; y < ch; y++)
                        for (int x = 0; x < cw; x++)
                        {
                            const uint32_t c = turned[k][size_t(y) * size_t(cw) + size_t(x)];
                            const int sx = x0 + x, sy = y0 + y;
                            if (!c || sx < 0 || sy < 0 || sx >= W || sy >= H) continue;
                            px[size_t(sy) * size_t(W) + size_t(sx)] = c;
                        }
                }
            }
        };
    }

    std::unique_ptr<Screen> FrontEnd::ColourModelsMenu(int previous)
    {
        int background = 0, group = 0;
        MenuLook(previous, background, group);
        auto m = std::make_unique<ModelsMenu>(CmdColourModels, res, settings.colours, background, group, 0);
        m->AddHeadingText(res.String(enginetext::CoColours));
        const bool any = !colourCut[0].empty() || !colourCut[2].empty();
        // the grid's space: a block of empty lines as tall as the two rows of models
        std::string blank;
        for (int i = 0; i < 14; i++) blank += " \n";
        m->AddTextBlock(any ? m->WrapBlock(blank) : m->WrapBlock(res.String(enginetext::CoModelsNone)));
        m->space = m->ButtonCount() - 1;
        for (int k = 0; k < 4; k++) m->cut[k] = &colourCut[k];
        m->cutW = CutW;
        m->smallW = CutSmallW;
        m->cutH = CutH;
        m->hue[0] = Hue(0);
        m->hue[1] = Hue(1);
        {
            const int now = PresetOf(Hue(0), Hue(1), Hue(2));
            m->AddButtonText(CmdColourPreset, enginetext::FillText(res.String(enginetext::CoPreset), now >= 0 ? res.String(Presets[now].text) : "-"));
        }
        m->AddButtonText(CmdColourRandom, res.String(enginetext::CoRandom));
        m->AddButtonText(CmdColourBattle, res.String(enginetext::CoSeeInBattle));
        m->AddButtonText(CmdColourDump, res.String(enginetext::CoDump));     // (round 365, the owner)
        m->AddBottomButton(CmdColourPicker, 0x40F);
        m->SetPrevious(previous);
        return m;
    }

    // the four models, once a session: for each side a hidden battle made as the colours' preview battle is (its
    // fortress on sector 12 at noon), its construction machine added, the battle map built (its deployment places
    // them) and each drawn at the original colours and cut out; the side played, and the screen, put back after
    void FrontEnd::CaptureColourModels()
    {
        if (colourCutTried) return;
        colourCutTried = true;
        const bool human = res.Human();
        // (round 600) the war maps and battles here are only borrowed: the music and its timer left as they are
        borrowingWarMap = true;
        const int keepTimer = musicTimer;
        static constexpr int Hq[2] = { 58, 120 }, Builder[2] = { 28, 89 };
        for (int f = 0; f < 2; f++)
        {
            SwitchSide(f == 0, true);
            campaign = Campaign::Regular;
            customCampaign = false;
            StartWarMap(f == 0 ? "Human.000" : "Martian.000", res.String(enginetext::CoColours));
            WarMap* map = ActiveWarMap();
            if (!map) { SDL_Log("Colours: no war map to draw the models from"); continue; }
            skirmish::Settings s;
            s.kind = skirmish::Kind::Battle;
            s.seed = 1;
            s.faction = f;
            s.defends = 1;
            s.sector = 12;
            s.from = 15;
            s.hour = 12;
            s.size = 0;
            s.base = 2;
            s.generation[0] = s.generation[1] = 1;
            s.attack = 25;
            s.garrison = 0;
            if (!map->MakeSkirmishBattle(s)) { SDL_Log("Colours: the models' battle couldn't be made"); continue; }
            map->SetEditor(true, true);         // (EditorAdd is the editor's)
            map->EditorAdd(Builder[f], 12, true, 0);
            map->SetEditor(false, false);
            std::unique_ptr<BattleMap> bm = BuildBattleMap();
            if (!bm) { SDL_Log("Colours: the models' battle map couldn't be built"); continue; }
            bm->SetHues(0, 0, 150);
            const bool a = bm->CutOut(Hq[f], CutW, CutH, colourCut[f * 2]);
            const bool b = bm->CutOut(Builder[f], CutSmallW, CutH, colourCut[f * 2 + 1]);
            SDL_Log("Colours: the %s models drawn (%s, %s)", f == 0 ? "Human" : "Martian", a ? "its command building" : "no command building",
                    b ? "its construction machine" : "no construction machine");
        }
        warMap.reset();
        skirmishActive.reset();
        SwitchSide(human, true);
        borrowingWarMap = false;
        musicTimer = keepTimer;
    }

    std::vector<std::pair<std::string, IconImage>> FrontEnd::PlayerIcons() const
    {
        std::map<std::string, IconImage> byName;
        // (round 593, found in the docs' read-through: Icons\README.txt says a mod's icon replaces the game folder's) the
        // game folder's first, then the mods from the last to the first, so the first mod's icon of a name is the one kept
        std::vector<std::filesystem::path> places{ files.Root() };
        places.insert(places.end(), files.Overlays().rbegin(), files.Overlays().rend());
        for (const auto& place : places)
        {
            auto folder = GameFiles::ResolveIn(place, "Icons");
            std::error_code ec;
            if (!folder || !std::filesystem::is_directory(*folder, ec)) continue;
            for (const auto& entry : std::filesystem::directory_iterator(*folder, ec))
            {
                std::string ext = entry.path().extension().string();
                for (char& c : ext) c = char(std::tolower(static_cast<unsigned char>(c)));
                if (ext != ".ico") continue;
                const std::vector<uint8_t> data = ReadFileBytes(entry.path());
                try { byName[entry.path().stem().string()] = DecodeIco(data); }
                catch (const std::exception& e) { SDL_Log("Icons: %s not read: %s", entry.path().string().c_str(), e.what()); }
            }
        }
        return { byName.begin(), byName.end() };
    }
}
