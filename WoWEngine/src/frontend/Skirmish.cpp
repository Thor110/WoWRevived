// The skirmishes' menus and their way through the game (docs/SKIRMISH.md, update 309). A skirmish is the game's own
// path with its start made from a seed: the player's faction's start file read as a new campaign's would be (never
// saved: no slot), the settings' sector made on it (WarMap::MakeSkirmishBattle), the game's random numbers started
// from the seed, then the battle's briefing, the battle and the debriefing as any battle has them. After the
// debriefing the result replaces the war map, and a line goes in SaveGame\Skirmish.txt.
#include "frontend/FrontEnd.h"

#include <chrono>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <sstream>

#include <SDL3/SDL_log.h>

#include "core/EngineText.h"
#include "core/Random.h"
#include "core/Skirmish.h"
#include "frontend/Briefing.h"
#include "battlemap/BattleMap.h"
#include "frontend/Menu.h"
#include "warmap/WarMap.h"
#include "warmap/WarMapData.h"
#include "Version.h"

namespace wow
{
    namespace
    {
        constexpr int CmdMainMenu = 0x90;
        constexpr int CmdBadSave = 0x9009;
        constexpr int CmdSkirmish = 0x9020;         // the menu (and back to it)
        constexpr int CmdSkirmishOption = 0x9021;   // a row's value stepped on: param the row
        constexpr int CmdSkirmishStart = 0x9022;
        constexpr int CmdSkirmishAgain = 0x9023;    // the result's Again: the same settings, the same seed
        constexpr int CmdSkirmishNew = 0x9024;      // the result's new seed, the same choices
        constexpr int CmdSkirmishReplay = 0x9025;   // the last record played back
        constexpr const char* Section = "Skirmish";

        // each row's values in turn (-1 drawn from the seed)
        const std::vector<int>& Steps(int row)
        {
            static const std::vector<int> side = { -1, 0, 1 }, role = { -1, 1, 0 }, three = { -1, 0, 1, 2 }, gens = { -1, 1, 2, 3 },
                per = { 0, 2, 3, 4, 6, 10, 20, 50, 100, 256 }, four = { -1, 0, 1, 2, 3 }, kind = { 0, 1 };
            static std::vector<int> sectors, hours;
            if (sectors.empty())
            {
                sectors.push_back(-1);
                for (int s = 1; s <= warmap::SectorCount; s++) sectors.push_back(s);
                hours.push_back(-1);
                for (int h = 0; h < 24; h += 3) hours.push_back(h);
            }
            switch (row)
            {
            case 0: return kind;
            case 1: return side;
            case 2: return role;
            case 3: return sectors;
            case 4: return hours;
            case 5: case 6: return three;
            case 7: case 8: return gens;
            case 9: return per;
            default: return four;
            }
        }
        int& Field(skirmish::Settings& s, int row)
        {
            static int kind = 0;
            switch (row)
            {
            case 0: kind = int(s.kind); return kind;
            case 1: return s.faction;
            case 2: return s.defends;
            case 3: return s.sector;
            case 4: return s.hour;
            case 5: return s.size;
            case 6: return s.base;
            case 7: return s.generation[0];
            case 8: return s.generation[1];
            case 9: return s.perObject;
            default: return s.balance;
            }
        }
        std::vector<int> NeighboursOf(int sector)
        {
            std::vector<int> out;
            if (sector < 1 || sector > warmap::SectorCount) return out;
            for (const int* n = warmap::Neighbours(sector); *n >= 0; n++)
                if (*n >= 1 && *n <= warmap::SectorCount) out.push_back(*n);
            return out;
        }
    }

    skirmish::Settings FrontEnd::SkirmishChoices() const
    {
        skirmish::Settings s;
        if (auto parsed = skirmish::Parse(ini.GetString(Section, "Choices", ""))) s = *parsed;
        s.version = skirmish::Version;
        if (s.seed == 0) s.seed = skirmish::FreshSeed();
        return s;
    }

    void FrontEnd::KeepSkirmishChoices(const skirmish::Settings& s) { ini.SetString(Section, "Choices", skirmish::Describe(s)); }

    std::unique_ptr<Screen> FrontEnd::SkirmishMenu()
    {
        const skirmish::Settings s = SkirmishChoices();
        auto m = NewMenu(CmdSkirmish);
        auto text = [&](int id) { return res.String(id); };
        auto fill = [&](int id, const std::string& value) {
            std::string t = text(id);
            if (auto at = t.find("%s"); at != std::string::npos) t.replace(at, 2, value);
            return t;
        };
        const std::string random = text(enginetext::SkRandom);
        const bool battle = s.kind == skirmish::Kind::Battle;
        m->AddHeadingText(text(enginetext::Skirmish));
        m->AddButtonText(CmdSkirmishOption, fill(enginetext::SkKind, text(battle ? enginetext::SkBattle : enginetext::SkWarMap)), 0);
        m->AddButtonText(CmdSkirmishOption, fill(enginetext::SkSide, s.faction < 0 ? random : text(s.faction == 0 ? enginetext::SkHumans : enginetext::SkMartians)), 1);
        if (battle)
        {
            m->AddButtonText(CmdSkirmishOption, fill(enginetext::SkRole, s.defends < 0 ? random : text(s.defends ? enginetext::SkDefend : enginetext::SkAttack)), 2);
            m->AddButtonText(CmdSkirmishOption, fill(enginetext::SkSector, s.sector < 1 ? random : res.String(warmap::NameText(s.sector))), 3);
        }
        char hour[16];
        std::snprintf(hour, sizeof hour, "%02d:00", s.hour);
        m->AddButtonText(CmdSkirmishOption, fill(enginetext::SkTime, s.hour < 0 ? random : hour), 4);
        static const int Sizes[3] = { enginetext::SkSmall, enginetext::SkMedium, enginetext::SkLarge };
        m->AddButtonText(CmdSkirmishOption, fill(enginetext::SkForces, s.size < 0 ? random : text(Sizes[s.size])), 5);
        if (battle)
        {
            static const int Bases[3] = { enginetext::SkOutpost, enginetext::SkBaseFull, enginetext::SkFortress };
            m->AddButtonText(CmdSkirmishOption, fill(enginetext::SkBase, s.base < 0 ? random : text(Bases[s.base])), 6);
        }
        else
        {
            static const int Balances[4] = { enginetext::SkEven, enginetext::SkAhead, enginetext::SkBehind, enginetext::SkFoothold };
            m->AddButtonText(CmdSkirmishOption, fill(enginetext::SkBalance, s.balance < 0 ? random : text(Balances[s.balance])), 10);
        }
        auto generation = [&](int g) { return g < 1 ? random : fill(enginetext::SkGeneration, std::to_string(g)); };
        m->AddButtonText(CmdSkirmishOption, fill(enginetext::SkYourWeapons, generation(s.generation[0])), 7);
        m->AddButtonText(CmdSkirmishOption, fill(enginetext::SkTheirWeapons, generation(s.generation[1])), 8);
        m->AddButtonText(CmdSkirmishOption, fill(enginetext::SkPerObject, s.perObject <= 0 ? text(enginetext::SkTypesOwn) : std::to_string(s.perObject)), 9);
        m->AddTextBlock(text(enginetext::SkSeed));
        m->AddTextEntry(skirmish::Code(s.seed), 16, 0, [this](const std::string& t) {
            if (auto v = skirmish::ParseCode(t)) { skirmish::Settings c = SkirmishChoices(); c.seed = *v; KeepSkirmishChoices(c); }
        });
        m->AddButtonText(CmdSkirmishOption, text(enginetext::SkNewSeed), 20);
        m->AddButtonText(CmdSkirmishStart, text(enginetext::SkStart));
        if (std::filesystem::exists(SlotFile(1).parent_path() / "Skirmish.rec")) m->AddButtonText(CmdSkirmishReplay, text(enginetext::SkLastReplay));
        m->AddBottomButton(CmdMainMenu, 0x530);
        m->FocusLast();
        m->SetPrevious(CmdMainMenu);
        return m;
    }

    bool FrontEnd::SkirmishCommand(const Command& command)
    {
        switch (command.id)
        {
        case CmdSkirmish:
            skirmishActive.reset();
            warMap.reset();
            ShowMenu(SkirmishMenu(), CmdMainMenu);
            return true;
        case CmdSkirmishOption:
        {
            skirmish::Settings s = SkirmishChoices();
            if (command.param == 20) s.seed = skirmish::FreshSeed();
            else
            {
                const std::vector<int>& steps = Steps(command.param);
                int value = Field(s, command.param);
                auto at = std::find(steps.begin(), steps.end(), value);
                value = at == steps.end() || at + 1 == steps.end() ? steps.front() : *(at + 1);
                if (command.param == 0) s.kind = skirmish::Kind(value);
                else Field(s, command.param) = value;
            }
            KeepSkirmishChoices(s);
            ShowMenu(SkirmishMenu(), CmdMainMenu);
            return true;
        }
        case CmdSkirmishNew:
        {
            skirmish::Settings s = SkirmishChoices();
            s.seed = skirmish::FreshSeed();
            KeepSkirmishChoices(s);
            StartSkirmish(s);
            return true;
        }
        case CmdSkirmishStart:
        case CmdSkirmishAgain:
            skirmishReplay.reset();
            StartSkirmish(SkirmishChoices());
            return true;
        case CmdSkirmishReplay:
        {
            skirmish::Settings s;
            BattleMap::Record r;
            if (!ReadSkirmishRecord(s, r)) return true;
            skirmishReplay = std::move(r);
            const skirmish::Settings keep = SkirmishChoices();
            StartSkirmish(s);
            KeepSkirmishChoices(keep);      // (the menu's own choices stay as they were)
            return true;
        }
        default:
            return false;
        }
    }

    void FrontEnd::StartSkirmish(const skirmish::Settings& choices)
    {
        KeepSkirmishChoices(choices);       // (its seed kept: Again plays the same one)
        const skirmish::Settings s = skirmish::Resolve(choices, NeighboursOf);
        SDL_Log("Skirmish: starting %s", skirmish::Describe(s).c_str());
        if (s.kind == skirmish::Kind::WarMap) { StartSkirmishCampaign(s); return; }
        if ((s.faction == 0) != res.Human()) SwitchSide(s.faction == 0);
        skirmishActive.reset();
        StartWarMap(res.Human() ? "Human.000" : "Martian.000", res.String(enginetext::Skirmish));
        WarMap* map = ActiveWarMap();
        if (!map || !map->MakeSkirmishBattle(s))
        {
            warMap.reset();
            auto m = NewMenu(CmdBadSave);
            m->AddHeadingText(res.String(enginetext::SkCouldNot));
            m->AddBottomButton(CmdSkirmish, 0x40F);
            Show(std::move(m));
            return;
        }
        skirmishActive = s;
        skirmishStarted = std::chrono::steady_clock::now();
        // the battle's random numbers from the seed (the game's srand and its table), so the same seed is the same
        // battle wherever it's played
        random::StartMatch(skirmish::GameSeed(s.seed));
        Execute({ Briefing::Id, 0 });
    }

    // After the debriefing: who holds the sector now, against which side the player was
    void FrontEnd::ShowSkirmishResult()
    {
        const skirmish::Settings s = *skirmishActive;
        WarMap* map = ActiveWarMap();
        const bool mine = map && map->Mine(s.sector);
        const bool won = mine;      // (defending, the base held; attacking, it taken)
        const int line = s.defends ? (mine ? enginetext::SkHeld : enginetext::SkFell) : (mine ? enginetext::SkTook : enginetext::SkRepelled);
        std::string text = res.String(line);
        if (auto at = text.find("%s"); at != std::string::npos) text.replace(at, 2, res.String(warmap::NameText(s.sector)));
        // the history: one line a skirmish (docs/SKIRMISH.md "The history"); a replay isn't one
        if (!skirmishReplay)
        {
            const auto seconds = std::chrono::duration_cast<std::chrono::seconds>(std::chrono::steady_clock::now() - skirmishStarted).count();
            const std::time_t now = std::time(nullptr);
            char date[32] = {};
            std::strftime(date, sizeof date, "%Y-%m-%d %H:%M", std::localtime(&now));
            std::error_code ec;
            const std::filesystem::path folder = SlotFile(1).parent_path();
            std::filesystem::create_directories(folder, ec);
            std::ofstream out(folder / "Skirmish.txt", std::ios::app | std::ios::binary);
            out << date << "  " << skirmish::Describe(s) << "  result=" << (won ? "won" : "lost") << " seconds=" << seconds
                << " rules=" << RulesFingerprint() << "\r\n";
        }
        SDL_Log("Skirmish: %s (%s)", won ? "won" : "lost", text.c_str());
        const bool replayed = skirmishReplay.has_value();
        if (!replayed) WriteSkirmishRecord(s);
        skirmishReplay.reset();
        auto m = NewMenu(CmdSkirmish);
        m->AddHeadingText(res.String(won ? enginetext::SkVictory : enginetext::SkDefeat));
        m->AddTextBlock(m->WrapBlock(text + "\n" + res.String(enginetext::SkSeed) + " " + skirmish::Code(s.seed)));
        m->AddButtonText(CmdSkirmishAgain, res.String(enginetext::SkAgain));
        m->AddButtonText(CmdSkirmishNew, res.String(enginetext::SkNewBattle));
        m->AddButtonText(CmdSkirmishReplay, res.String(enginetext::SkReplay));
        m->AddBottomButton(CmdSkirmish, 0x40F);
        m->FocusLast();
        skirmishActive.reset();
        warMap.reset();
        Show(std::move(m));
    }
}

namespace wow
{
    // A random campaign goes the way a new campaign does (Start New Campaign: the slot to replace, its name, the
    // intro), its sectors made from the seed once its war map is up (FrontEnd.cpp, 0x8A)
    void FrontEnd::StartSkirmishCampaign(const skirmish::Settings& s)
    {
        if ((s.faction == 0) != res.Human()) SwitchSide(s.faction == 0);
        skirmishCampaign = s;
        campaignName = res.String(enginetext::SkWarMap) + " " + skirmish::Code(s.seed);
        if (campaignName.size() > 36) campaignName.resize(36);
        Execute({ 0x8138, 0 });     // Start New Campaign
    }
}

namespace wow
{
    // The record (docs/SKIRMISH.md "Records"): text, so it can be read, compared and kept. The first line names the
    // format, the second the settings, the third the engine; then one order a line: the tick it was carried out on,
    // the command's code, who gave it, its six arguments, then its ids. The one before is kept as
    // Skirmish.previous.rec, as the logs are.
    bool FrontEnd::WriteSkirmishRecord(const skirmish::Settings& s) const
    {
        const std::filesystem::path folder = SlotFile(1).parent_path();
        std::error_code ec;
        std::filesystem::create_directories(folder, ec);
        const std::filesystem::path file = folder / "Skirmish.rec", previous = folder / "Skirmish.previous.rec";
        if (std::filesystem::exists(file)) std::filesystem::rename(file, previous, ec);
        std::ofstream out(file, std::ios::binary);
        if (!out) return false;
        out << "WoWEngine skirmish record 1\r\n" << skirmish::Describe(s) << "\r\nengine " << WOWENGINE_VERSION << " rules " << RulesFingerprint() << "\r\n";
        for (const auto& [tick, c] : skirmishRecord)
        {
            out << tick << ' ' << c.code << ' ' << int(c.player);
            for (int32_t a : c.args) out << ' ' << a;
            out << " |";
            for (int32_t id : c.ids) out << ' ' << id;
            out << "\r\n";
        }
        SDL_Log("Skirmish: the record written (%zu orders)", skirmishRecord.size());
        return bool(out);
    }

    bool FrontEnd::ReadSkirmishRecord(skirmish::Settings& s, BattleMap::Record& r) const
    {
        std::ifstream in(SlotFile(1).parent_path() / "Skirmish.rec", std::ios::binary);
        std::string line;
        auto next = [&]() {
            if (!std::getline(in, line)) return false;
            while (!line.empty() && (line.back() == '\r' || line.back() == '\n')) line.pop_back();
            return true;
        };
        if (!next() || line.rfind("WoWEngine skirmish record", 0) != 0) return false;
        if (!next()) return false;
        auto parsed = skirmish::Parse(line);
        if (!parsed) return false;
        s = *parsed;
        next();     // the engine
        r.clear();
        while (next())
        {
            std::istringstream words(line);
            int tick = 0, code = 0, player = 0;
            game::Command c;
            if (!(words >> tick >> code >> player)) continue;
            c.code = uint16_t(code);
            c.player = uint8_t(player);
            for (int32_t& a : c.args) words >> a;
            std::string bar;
            words >> bar;
            for (int32_t id; words >> id;) c.ids.push_back(id);
            r.push_back({ tick, std::move(c) });
        }
        return true;
    }
}
