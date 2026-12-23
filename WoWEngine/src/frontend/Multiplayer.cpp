// MODERN (update 282, docs/NETWORK.md Phases 4-6): the network match in the front end. The menus that set one up
// (Host Game, Join Game, Load Multiplayer Campaign), the connection (direct, or through a relay), the start (the
// host's start file or save sent whole, both games built from the same bytes), and the lockstep's tick: each
// update the local player's orders are sent for a few ticks on, and a tick runs once both players' orders for it
// are in, on the map being played (the war map, or a battle). A match is a run of stages, each one map's: the war
// map's (odd), then a battle's (even), and so on; between them each player has their own briefing or debriefing,
// and the next stage starts once both are through.
//
// Everything the two games do alike goes by the lockstep's commands; what's only this player's (the menus, the
// research screen, the information pages, the boxes) is their own, and the game runs on behind it.
#include "frontend/FrontEnd.h"
#include "core/FileBytes.h"
#include "core/Hash.h"
#include "core/EngineText.h"
#include "core/Random.h"
#include "core/SaveGame.h"
#include "core/SettingsTable.h"
#include "frontend/Briefing.h"
#include "frontend/Menu.h"
#include "warmap/WarMap.h"
#include "battlemap/BattleMap.h"
#include "Version.h"

#include <SDL3/SDL.h>

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <fstream>
#include <iterator>

namespace wow
{
    namespace
    {
        // the commands of the multiplayer menus (the engine's own)
        constexpr int CmdMultiplayer = 0x900E;      // the Multiplayer menu (FrontEnd.cpp)
        constexpr int CmdMultiplayerPart = 0x900F;  // its entries: param 0 host, 1 join, 2 load
        constexpr int CmdMpHost = 0x9010;           // Host Game: the match's options
        constexpr int CmdMpOption = 0x9011;         // an option changed: param which
        constexpr int CmdMpHostStart = 0x9012;      // hosting begins
        constexpr int CmdMpWaiting = 0x9013;        // the host's waiting screen (shown again as things change)
        constexpr int CmdMpJoin = 0x9014;           // Join Game
        constexpr int CmdMpJoinGo = 0x9015;         // param -1 the typed address or code, else the LAN list's entry
        constexpr int CmdMpAccept = 0x9017;         // the joining player takes the host's match
        constexpr int CmdMpLeave = 0x9018;          // the match left (Cancel, Back, Leave Match)
        constexpr int CmdMpEnded = 0x9019;          // a message's screen
        constexpr int CmdMpPause = 0x901A;          // Pause Match / Resume Match
        constexpr int CmdMpStageWait = 0x901B;      // waiting for the other player between stages
        constexpr int CmdMpLoadPick = 0x901C;       // Load Multiplayer Campaign's pick: param the slot
        constexpr int CmdMpRefresh = 0x901D;        // the join menu shown again (the LAN list)
        constexpr int CmdMainMenu = 0x90;
        constexpr int CmdGameOver = 0x80FE;

        constexpr uint16_t DirectPort = 29898, RelayPort = 29899, LanPort = 29897;
        constexpr int Delay = 3;                    // ticks between an order and its tick (100 ms at 30 a second)
        constexpr int ChecksumEvery = 10;           // ticks between the checksums compared
        constexpr const char* Section = "Multiplayer";
        constexpr const char LanTag[] = "WOWR1";    // a LAN announcement: the tag, the port (2 bytes), the text
        constexpr int NoteTicks = 30 * 6;           // a note shows for six seconds

        uint64_t NowMs() { return SDL_GetTicks(); }

        std::string Format(const std::string& pattern, const std::string& a)
        {
            std::string out = pattern;
            if (auto at = out.find("%s"); at != std::string::npos) out.replace(at, 2, a);
            return out;
        }
        std::string Format(const std::string& pattern, long long n)
        {
            char buffer[512];
            std::string p = pattern;
            if (auto at = p.find("%u"); at != std::string::npos) p.replace(at, 2, "%lld");
            else if (auto d = p.find("%d"); d != std::string::npos) p.replace(d, 2, "%lld");
            std::snprintf(buffer, sizeof buffer, p.c_str(), n);
            return buffer;
        }

        // "host" or "host:port"; [v6]:port too
        void SplitAddress(const std::string& text, std::string& host, uint16_t& port, uint16_t fallback)
        {
            host = text;
            port = fallback;
            while (!host.empty() && host.back() == ' ') host.pop_back();
            while (!host.empty() && host.front() == ' ') host.erase(host.begin());
            if (!host.empty() && host.front() == '[')
            {
                const auto close = host.find(']');
                if (close != std::string::npos)
                {
                    if (close + 1 < host.size() && host[close + 1] == ':') port = uint16_t(std::atoi(host.c_str() + close + 2));
                    host = host.substr(1, close - 1);
                }
                return;
            }
            const auto colon = host.rfind(':');
            if (colon != std::string::npos && host.find(':') == colon)
            {
                port = uint16_t(std::atoi(host.c_str() + colon + 1));
                host.resize(colon);
            }
        }

        // a relay's game code: four of its letters and digits, no dots or colons
        bool LooksLikeCode(const std::string& text)
        {
            if (text.size() != 4) return false;
            for (char c : text)
                if (!std::isalnum(static_cast<unsigned char>(c))) return false;
            return true;
        }

        // the match's file beside its save (Network.nnn.match): the options, the host's side, whether this machine
        // hosted it
        std::vector<uint8_t> MatchFile(const game::MatchOptions& o, bool hostHuman, bool wasHost)
        {
            std::vector<uint8_t> out{ 'W', 'O', 'W', 'M', 1 };
            o.Write(out);
            out.push_back(hostHuman ? 1 : 0);
            out.push_back(wasHost ? 1 : 0);
            return out;
        }
        struct MatchInfo { game::MatchOptions options; bool hostHuman = true, wasHost = false; };
        std::optional<MatchInfo> ReadMatchFile(const std::vector<uint8_t>& d)
        {
            if (d.size() < 5 || std::memcmp(d.data(), "WOWM", 4) != 0 || d[4] != 1) return std::nullopt;
            size_t pos = 5;
            auto o = game::MatchOptions::Read(d, pos);
            if (!o || pos + 2 > d.size()) return std::nullopt;
            return MatchInfo{ *o, d[pos] != 0, d[pos + 1] != 0 };
        }

        std::vector<uint8_t> ReadFile(const std::filesystem::path& path)
        {
            return ReadFileBytes(path);
        }

        std::string SystemName()
        {
#if defined(_WIN32)
            return "Windows";
#elif defined(__APPLE__)
            return "macOS";
#else
            return "Linux";
#endif
        }
    }

    std::string FrontEnd::MpText(int id) const { return res.String(id); }

    // (round 361) a speed rule's name: Original, Host, Either, Agreed, or Constant with its speed
    std::string FrontEnd::SpeedRuleText(int rule, const std::string& constant) const
    {
        static const int Speeds[4] = { enginetext::MpSpeedOriginal, enginetext::MpSpeedHost, enginetext::MpSpeedEither, enginetext::MpSpeedAgreed };
        return rule == 4 ? enginetext::FillText(MpText(enginetext::MpSpeedConstant), constant) : MpText(Speeds[std::clamp(rule, 0, 3)]);
    }

    // ---- the rules: the settings that change the game, the host's for both ----

    // Every setting of the sections that change what happens (the tuning, the vehicles, the battle map's fog and
    // damage, the light) and the Modern Gameplay rules, as "section|name=value" lines; the developers' switches off.
    // (round 610) the rules sent only when not at their defaults: on the joining machine the ones the host didn't
    // send are its defaults, not that player's own settings (so the two games play by the same)
    namespace
    {
        struct RuleDefault { const char* name; const char* value; };
        constexpr RuleDefault RulesDefaults[] = {
            { "Computer player depth", "0" }, { "Difficulty", "0" },
            { "Matter Transfer Station", "1" }, { "Matter transfer", "0" }, { "Organisation", "0" },
        };
    }

    std::string FrontEnd::MatchRulesText() const
    {
        static const char* const Sections[] = { "Tweak", "Vehicles", "BattleMap", "Game" };
        static const char* const Gameplay[] = { "Upgraded buildings in battle", "Unlimited building", "Bridges stay broken",
                                                "Bridge control", "Bridges fire back", "Enemy bases outlast their HQ",
                                                "Building from the war map", "Losing the capital ends the game" };
        std::string out;
        for (const settingstable::Setting& s : settingstable::Settings)
        {
            bool take = std::find_if(std::begin(Sections), std::end(Sections), [&](const char* n) { return std::strcmp(n, s.section) == 0; }) != std::end(Sections);
            if (std::strcmp(s.section, "Modern") == 0)
                take = std::find_if(std::begin(Gameplay), std::end(Gameplay), [&](const char* n) { return std::strcmp(n, s.name) == 0; }) != std::end(Gameplay);
            if (std::strcmp(s.section, "Debug") == 0) { out += std::string("Debug|") + s.name + "=" + (std::strcmp(s.name, "Load scenery") == 0 ? "1" : "0") + "\n"; continue; }
            if (!take) continue;
            out += std::string(s.section) + "|" + s.name + "=" + ini.GetString(s.section, s.name, s.example) + "\n";
        }
        out += "Modern|Bridges fire back=" + ini.GetString("Modern", "Bridges fire back", "0") + "\n";
        // (round 424, the multiplayer review) two settings outside those sections that change a battle: the steering
        // grid's cell size and the updates a second the guns' timing is counted in, the host's for both
        out += "System|ZMapRes=" + ini.GetString("System", "ZMapRes", "400") + "\n";
        out += "Main|Game Frequency=" + ini.GetString("Main", "Game Frequency", "30") + "\n";
        // (update 341) the computer player's depth, only when it isn't the original's (so no other game's code changes)
        if (const int depth = ini.GetInt("Modern", "Computer player depth", 0); depth != 0)
            out += "Modern|Computer player depth=" + std::to_string(depth) + "\n";
        // (update 345) the difficulty the same way: only when it isn't the original's
        if (const int difficulty = std::clamp(ini.GetInt("Modern", "Difficulty", 0), -2, 2); difficulty != 0)
            out += "Modern|Difficulty=" + std::to_string(difficulty) + "\n";
        // (round 610) the Matter Transfer Station and its two bonuses the same way: only when not at their defaults, so
        // the rules' fingerprint of every game, save and record made before stays as it was (RulesDefaults fills them
        // in on the joining machine)
        for (const RuleDefault& r : RulesDefaults)
            if (std::strcmp(r.name, "Computer player depth") == 0 || std::strcmp(r.name, "Difficulty") == 0) continue;     // (written above)
            else if (const std::string v = ini.GetString("Modern", r.name, r.value); v != r.value)
                out += std::string("Modern|") + r.name + "=" + v + "\n";
        return out;
    }

    // (round 424, the multiplayer review) what the two machines' games are made of, compared in the hello before a
    // match: the engine's update, the unit and AI tables (OBJ.ojd, AI.ojd: a mod's or a hand-edited one included), the
    // mods and loose folders in use (by name) and the texture packs' models (they place the guns). A match between two
    // that differ is refused, saying which part differs, rather than going out of step and settled by the host's.
    std::string FrontEnd::DataFingerprint() const
    {
        auto hashOf = [&](const char* name) {
            Hash h;
            if (auto p = files.Resolve(name)) { const std::vector<uint8_t> b = ReadFileBytes(*p); h.Bytes(b.data(), b.size()); }
            char buf[20];
            std::snprintf(buf, sizeof buf, "%08X", unsigned(h.Value() >> 32) ^ unsigned(h.Value()));
            return std::string(buf);
        };
        std::string folders;
        for (const auto& f : files.Overlays()) { const std::u8string u = f.filename().u8string(); folders += std::string(u.begin(), u.end()) + "+"; }
        for (const auto& f : modFolders) { const std::u8string u = f.filename().u8string(); folders += std::string(u.begin(), u.end()) + "+"; }
        // (round 486) a mod's units.txt changes the unit records, so its contents count, not only its name
        for (const auto& f : modFolders)
            for (const char* file : { "units.txt", "ai.txt" })   // (round 488) and its ai.txt, the computer's tables
                if (std::filesystem::exists(f / file)) { const std::vector<uint8_t> b = ReadFileBytes(f / file); folders.append(b.begin(), b.end()); }
        Hash fh;
        fh.Bytes(folders.data(), folders.size());
        char fb[20];
        std::snprintf(fb, sizeof fb, "%08X", unsigned(fh.Value() >> 32) ^ unsigned(fh.Value()));
        const size_t models = texturePack ? texturePack->ModelCount() : 0;
        return "update=" + std::to_string(WOWENGINE_UPDATE) + " obj=" + hashOf("OBJ.ojd") + " ai=" + hashOf("AI.ojd") +
               " folders=" + fb + " models=" + std::to_string(models);
    }

    // (round 491) DataFingerprint without what doesn't change play (this build's update number, the models' count):
    // what a record keeps of its data, so a record of this build and the next agree while the data's the same
    std::string FrontEnd::RecordData() const
    {
        std::string d = DataFingerprint();
        if (const size_t at = d.find(' '); d.rfind("update=", 0) == 0 && at != std::string::npos) d.erase(0, at + 1);
        if (const size_t at = d.find(" models="); at != std::string::npos) d.erase(at);
        return d;
    }

    std::map<std::pair<std::string, std::string>, std::string> FrontEnd::ParseRules(const std::string& text)
    {
        std::map<std::pair<std::string, std::string>, std::string> out;
        // (round 555: a network skirmish's part before the bridges', both left out)
        const std::string body = text.substr(0, std::min(text.find(BridgesMarker), text.find(SkirmishMarker)));
        size_t start = 0;
        while (start < body.size())
        {
            size_t end = body.find('\n', start);
            if (end == std::string::npos) end = body.size();
            const std::string line = body.substr(start, end - start);
            start = end + 1;
            const auto bar = line.find('|'), eq = line.find('=');
            if (bar == std::string::npos || eq == std::string::npos || eq < bar) continue;
            out[{ line.substr(0, bar), line.substr(bar + 1, eq - bar - 1) }] = line.substr(eq + 1);
        }
        return out;
    }

    // ---- the menus ----

    std::unique_ptr<Screen> FrontEnd::MpHostMenu()
    {
        auto m = std::make_unique<Menu>(CmdMpHost, res, settings.colours, 0x36F, res.Human() ? 0x2F6 : 0x2F7, 2);
        m->AddHeadingText(MpText(enginetext::gametext::StartNetworkGame));
        std::string what;
        bool civil = false;
        if (mpLoadSlot)
            what = SaveSlot::NameAt(files, SaveSlot::NetworkPath(mpLoadSlot)).value_or("?");
        else
        {
            // (update 284) a new campaign, the side's civil war, or one of the custom campaigns
            const int kind = std::clamp(ini.GetInt(Section, "Campaign", 0), 0, 3);
            const std::optional<CustomCampaign> custom = kind == 2 ? MatchCustom() : std::nullopt;
            if (kind == 3)
            {
                // (round 555) a skirmish: the Skirmish menu's settings, a battle's sides and bases with them
                const skirmish::Settings k = SkirmishChoices();
                std::string summary = res.String(k.kind == skirmish::Kind::WarMap ? enginetext::SkWarMap : enginetext::Skirmish) + " " + skirmish::Code(k.seed);
                what = summary;
            }
            else if (custom) what = custom->name;
            else if (kind == 1) { what = res.String(res.Human() ? enginetext::HumanCivilWar : enginetext::MartianCivilWar); civil = true; }
            else what = MpText(enginetext::MpNewCampaign);
        }
        m->AddButtonText(CmdMpOption, Format(MpText(enginetext::MpCampaign), what), 0);
        if (!mpLoadSlot && std::clamp(ini.GetInt(Section, "Campaign", 0), 0, 3) == 3)
        {
            m->SetLastTip(MpText(enginetext::MpSkirmishTip));
            m->AddButtonText(CmdMpOption, MpText(enginetext::MpSetUpSkirmish), 8);
            m->SetLastTip(MpText(enginetext::MpSkirmishTip));
            // a battle's sides in words (the Skirmish menu's Sides row), the two players sides 1 and 2, any more bots
            if (const skirmish::Settings k = SkirmishChoices(); k.kind == skirmish::Kind::Battle)
            {
                m->AddButtonText(CmdMpOption, enginetext::FillText(res.String(enginetext::SkSidesRow), SkirmishSidesText(k)), 8);
                m->SetLastTip(MpText(enginetext::MpSkirmishTip));
            }
        }
        // (update 284, the owner) a civil war's side for the host; the other player plays the other
        if (civil)
        {
            const bool second = ini.GetInt(Section, "Civil side", 0) == 1;
            const int first = res.Human() ? enginetext::HumanRebels : enginetext::MartianResistance;
            const int other = res.Human() ? enginetext::HumanLoyalists : enginetext::MartianImperialists;
            m->AddButtonText(CmdMpOption, Format(MpText(enginetext::MpSide), res.String(second ? other : first)), 6);
            m->SetLastTip(res.String((second ? other : first) + enginetext::TipOffset));
        }
        // (round 361, the owner) Constant: the clock at the host's speed for the whole match, its speed a row of its own
        const int speedRule = std::clamp(ini.GetInt(Section, "Speed control", 4), 0, 4);
        const std::string constant = std::to_string(std::clamp(ini.GetInt(Section, "Constant speed", 5), 1, 10));
        m->AddButtonText(CmdMpOption, Format(MpText(enginetext::MpSpeed), SpeedRuleText(speedRule, constant)), 1);
        if (speedRule == 4) m->AddButtonText(CmdMpOption, Format(MpText(enginetext::MpConstantSpeed), constant), 7);
        static const int Pauses[3] = { enginetext::MpPauseOff, enginetext::MpPauseEither, enginetext::MpPauseAgreed };
        m->AddButtonText(CmdMpOption, Format(MpText(enginetext::MpPause), MpText(Pauses[std::clamp(ini.GetInt(Section, "Pause control", 2), 0, 2)])), 2);
        m->AddButtonText(CmdMpOption, Format(MpText(enginetext::MpBriefings), MpText(ini.GetBool(Section, "Skip briefings", false) ? enginetext::MpSkipped : enginetext::MpShown)), 3);
        // (round 609) the sides' modifiers: as the original, even, or an edge for one faction
        m->AddButtonText(CmdMpOption, Format(MpText(enginetext::MpBalance), res.String(enginetext::MpSides0 + std::clamp(ini.GetInt(Section, "Sides", 1), 0, game::SidesCount - 1))), 9);
        m->SetLastTip(res.String(enginetext::MpBalanceTip));
        const bool relay = ini.GetBool(Section, "Relay", false);
        m->AddButtonText(CmdMpOption, Format(MpText(enginetext::MpConnection), MpText(relay ? enginetext::MpRelay : enginetext::MpDirect)), 4);
        if (relay)
        {
            m->AddTextBlock(MpText(enginetext::MpRelayServer));
            m->AddTextEntry(ini.GetString(Section, "Relay server", ""), 60, 0, [this](const std::string& t) { ini.SetString(Section, "Relay server", t); });
        }
        else
        {
            m->AddTextBlock(MpText(enginetext::MpPort));
            m->AddTextEntry(std::to_string(ini.GetInt(Section, "Port", DirectPort)), 5, 0, [this](const std::string& t) { ini.SetInt(Section, "Port", std::atoi(t.c_str())); });
        }
        // (round 624, TASKLIST N5, the owner: "we should add a password field to the network campaign mode, it should be
        // starred out when typing with the V key noted for viewing the password or hiding it in the tooltip for that field")
        m->AddTextBlock(MpText(enginetext::MpPassword));
        m->SetLastTip(res.String(enginetext::MpPasswordTip));
        m->AddTextEntry(mpHostPassword, 32, 0, [this](const std::string& t) { mpHostPassword = t; });
        m->SetLastSecret();
        m->SetLastTip(res.String(enginetext::MpPasswordTip));
        m->AddButtonText(CmdMpHostStart, MpText(enginetext::MpStartHosting));
        m->AddBottomButton(CmdMultiplayer, 0x40F);
        m->FocusLast();
        m->SetPrevious(CmdMultiplayer);
        return m;
    }

    std::unique_ptr<Screen> FrontEnd::MpWaitingMenu()
    {
        auto m = std::make_unique<Menu>(CmdMpWaiting, res, settings.colours, 0x36F, res.Human() ? 0x2F6 : 0x2F7, 2);
        m->AddHeadingText(MpText(enginetext::MpWaitingFor));
        if (netMatch)
        {
            std::string text;
            if (netMatch->relay)
                text = netMatch->where.empty() ? MpText(enginetext::MpConnectingRelay) : Format(MpText(enginetext::MpRelayCode), netMatch->where);
            else text = Format(MpText(enginetext::MpJoinAt), netMatch->where);
            if (!netMatch->status.empty()) text += "\n\n" + netMatch->status;
            m->AddTextBlock(m->WrapBlock(text));
        }
        m->AddBottomButtonText(CmdMpLeave, res.String(0x40F));
        m->FocusLast();
        m->SetPrevious(CmdMpLeave);
        return m;
    }

    std::unique_ptr<Screen> FrontEnd::MpJoinMenu()
    {
        auto m = std::make_unique<Menu>(CmdMpJoin, res, settings.colours, 0x36F, res.Human() ? 0x2F6 : 0x2F7, 2);
        m->AddHeadingText(MpText(enginetext::gametext::JoinNetworkCampaign));
        const bool relay = ini.GetBool(Section, "Relay", false);
        m->AddButtonText(CmdMpOption, Format(MpText(enginetext::MpConnection), MpText(relay ? enginetext::MpRelay : enginetext::MpDirect)), 5);
        if (relay)
        {
            m->AddTextBlock(MpText(enginetext::MpRelayServer));
            m->AddTextEntry(ini.GetString(Section, "Relay server", ""), 60, 0, [this](const std::string& t) { ini.SetString(Section, "Relay server", t); });
        }
        m->AddTextBlock(MpText(enginetext::MpAddressOrCode));
        m->AddTextEntry(ini.GetString(Section, "Join", ""), 60, CmdMpJoinGo, [this](const std::string& t) { ini.SetString(Section, "Join", t); });
        // (round 624) the host's password, when its match has one (else left empty)
        m->AddTextBlock(MpText(enginetext::MpPassword));
        m->SetLastTip(res.String(enginetext::MpPasswordTip));
        m->AddTextEntry(mpJoinPassword, 32, CmdMpJoinGo, [this](const std::string& t) { mpJoinPassword = t; });
        m->SetLastSecret();
        m->SetLastTip(res.String(enginetext::MpPasswordTip));
        m->AddButtonText(CmdMpJoinGo, MpText(enginetext::MpJoin), -1);
        // the games announced on this network (heard while this menu is up)
        if (netMatch && !netMatch->lanGames.empty() && !relay)
        {
            m->AddTextBlock(MpText(enginetext::MpLanGames));
            for (size_t i = 0; i < netMatch->lanGames.size() && i < 4; i++)
                m->AddButtonText(CmdMpJoinGo, netMatch->lanGames[i].second + "  (" + netMatch->lanGames[i].first + ")", int(i));
        }
        m->AddBottomButton(CmdMpLeave, 0x40F);
        m->SetPrevious(CmdMpLeave);
        return m;
    }

    std::unique_ptr<Screen> FrontEnd::MpAcceptMenu()
    {
        auto m = std::make_unique<Menu>(CmdMpAccept, res, settings.colours, 0x36F, res.Human() ? 0x2F6 : 0x2F7, 2);
        m->AddHeadingText(MpText(enginetext::MpHostOptions));
        if (netMatch && netMatch->session && netMatch->session->Setup())
        {
            const net::MatchSetup& s = *netMatch->session->Setup();
            const bool civil = IsCivilWar(Campaign(s.campaignWord & CampaignFlags::KindMask));
            const std::string hostSide = MpText(s.hostHuman ? enginetext::MpHumans : enginetext::MpMartians);
            const std::string mySide = MpText((civil ? s.hostHuman : !s.hostHuman) ? enginetext::MpHumans : enginetext::MpMartians);
            static const int Pauses[3] = { enginetext::MpPauseOff, enginetext::MpPauseEither, enginetext::MpPauseAgreed };
            std::string text = Format(MpText(enginetext::MpCampaign), s.name) + "\n";
            if (netMatch->switchedSide) text = Format(MpText(enginetext::MpSwitchedSide), MpText(res.Human() ? enginetext::MpHumans : enginetext::MpMartians)) + "\n" + text;
            std::string sides = MpText(civil ? enginetext::MpCivilSides : enginetext::MpSides);
            std::string hostName = hostSide, myName = mySide;
            if (civil)
            {
                // (update 284) a civil war's two sides by name: the host's the second when its start was made for it
                const bool martian = Campaign(s.campaignWord & CampaignFlags::KindMask) == Campaign::MartianCivilWar;
                const int first = martian ? enginetext::MartianResistance : enginetext::HumanRebels;
                const int second = martian ? enginetext::MartianImperialists : enginetext::HumanLoyalists;
                const bool hostSecond = (s.campaignWord & CampaignFlags::OtherSide) != 0;
                hostName = res.String(hostSecond ? second : first);
                myName = res.String(hostSecond ? first : second);
            }
            if (auto at = sides.find("%s"); at != std::string::npos) sides.replace(at, 2, hostName);
            if (auto at = sides.find("%s"); at != std::string::npos) sides.replace(at, 2, myName);
            text += sides + "\n";
            text += Format(MpText(enginetext::MpSpeed), SpeedRuleText(std::min(int(s.options.speed), 4), std::to_string(s.options.constantSpeed))) + "\n";
            text += Format(MpText(enginetext::MpPause), MpText(Pauses[std::min(int(s.options.pause), 2)])) + "\n";
            text += Format(MpText(enginetext::MpBriefings), MpText(s.options.skipBriefings ? enginetext::MpSkipped : enginetext::MpShown));
            text += "\n" + Format(MpText(enginetext::MpBalance), res.String(enginetext::MpSides0 + std::clamp(s.options.sides, 0, game::SidesCount - 1)));     // (round 609)
            // (round 555) a skirmish: its line as the host set it (sides, bases, teams among it)
            if (auto at = s.rules.find(SkirmishMarker); at != std::string::npos)
            {
                std::string line = s.rules.substr(at + std::strlen(SkirmishMarker));
                line = line.substr(0, line.find('\n'));
                if (auto k = skirmish::Parse(line)) text += "\n" + Format(MpText(enginetext::MpSkirmishLine), skirmish::Describe(*k));
            }
            m->AddTextBlock(m->WrapBlock(text));
            m->AddButtonText(CmdMpAccept, MpText(enginetext::MpAccept), 1);
        }
        m->AddBottomButton(CmdMpLeave, 0x40F);
        m->SetPrevious(CmdMpLeave);
        return m;
    }

    std::unique_ptr<Screen> FrontEnd::MpLoadMenu()
    {
        auto m = std::make_unique<Menu>(CmdMultiplayerPart, res, settings.colours, 0x36F, res.Human() ? 0x2F6 : 0x2F7, 2);
        m->AddHeadingText(MpText(enginetext::gametext::LoadNetworkCampaign));
        int listed = 0;
        for (int slot = SaveSlot::First; slot <= SaveSlot::Max && listed < 8; slot++)
        {
            const std::string path = SaveSlot::NetworkPath(slot);
            auto file = files.Resolve(path + ".match");
            if (!file) continue;
            auto info = ReadMatchFile(ReadFile(*file));
            // (a match is loaded again by the machine that hosted it, as the same side: the other player's copy is
            // theirs to keep)
            if (!info || !info->wasHost || info->hostHuman != res.Human()) continue;
            if (auto name = SaveSlot::NameAt(files, path)) { m->AddButtonText(CmdMpLoadPick, *name, slot); listed++; }
        }
        if (!listed) m->AddTextBlock(m->WrapBlock(MpText(enginetext::MpNoSaves)));
        m->AddBottomButton(CmdMultiplayer, 0x40F);
        m->SetPrevious(CmdMultiplayer);
        return m;
    }

    std::unique_ptr<Screen> FrontEnd::MpMessage(const std::string& heading, const std::string& text)
    {
        auto m = std::make_unique<Menu>(CmdMpEnded, res, settings.colours, 0x36F, res.Human() ? 0x2F6 : 0x2F7, 2);
        m->AddHeadingText(heading);
        if (!text.empty()) m->AddTextBlock(m->WrapBlock(text));
        m->AddBottomButton(CmdMultiplayer, 0x40F);
        m->FocusLast();
        m->SetPrevious(CmdMultiplayer);
        return m;
    }

    // (update 284) the custom campaign Host Game has picked ([Multiplayer] "Custom campaign"), of those this side has
    std::optional<CustomCampaign> FrontEnd::MatchCustom() const
    {
        const std::string file = ini.GetString(Section, "Custom campaign", "");
        for (const CustomCampaign& c : FindCustomCampaigns()) if (c.file == file) return c;
        return std::nullopt;
    }

    // ---- setting up ----

    void FrontEnd::HostMatch(std::optional<uint16_t> port)
    {
        EndMatch({}, true);
        netMatch = std::make_unique<NetMatch>();
        NetMatch& n = *netMatch;
        n.host = true;
        n.relay = ini.GetBool(Section, "Relay", false) && !port;
        // the match's slot: the save loaded, or the first free
        n.slot = mpLoadSlot;
        if (!n.slot)
            for (int s = SaveSlot::First; s <= SaveSlot::Max && !n.slot; s++)
                if (!files.Resolve(SaveSlot::NetworkPath(s))) n.slot = s;
        if (!n.slot) n.slot = SaveSlot::First;
        n.skirmish.reset();
        n.skirmishSides.clear();
        n.skirmishHomes.clear();
        if (!mpLoadSlot && std::clamp(ini.GetInt(Section, "Campaign", 0), 0, 3) == 3)
        {
            // (round 555, SKIRMISH.md "Network skirmishes") the Skirmish menu's settings made in the match's slot, as a
            // single player's are made, then sent as the start; its line (and a battle's sides and bases) with the rules
            skirmish::Settings made;
            if (!MakeMatchSkirmish(n.slot, made))
            {
                netMatch.reset();
                Show(MpMessage(MpText(enginetext::gametext::StartNetworkGame), Format(MpText(enginetext::MpCantHost), std::string("the skirmish couldn't be made"))));
                return;
            }
            n.skirmish = made;
            if (WarMap* map = ActiveWarMap())
            {
                n.skirmishSides = map->SkirmishSidesAsSaved();     // (as both machines will read the game)
                for (int side = 0; side < 4; side++)
                {
                    int x = 0, y = 0;
                    if (!map->SkirmishHome(side, x, y)) x = y = 0;
                    n.skirmishHomes.push_back({ x, y });
                }
            }
        }
        else if (!mpLoadSlot)
        {
            // (update 284) the campaign picked: a new one, the side's civil war on the side picked, or a custom one
            const int kind = std::clamp(ini.GetInt(Section, "Campaign", 0), 0, 2);
            const std::optional<CustomCampaign> custom = kind == 2 ? MatchCustom() : std::nullopt;
            campaign = custom ? custom->kind : kind == 1 ? CivilWarHere() : Campaign::Regular;
            customCampaign = custom.has_value();
            if (custom) { customChosen = *custom; n.setup.customFile = custom->file; }
            civilOtherSide = !custom && kind == 1 && ini.GetInt(Section, "Civil side", 0) == 1;
            const std::string name = custom ? custom->name : MpText(enginetext::gametext::NetworkCampaign) + " " + std::to_string(n.slot);
            if (!NewCampaignFile(n.slot, name))
            {
                const std::string why = MpText(enginetext::MpCantHost);
                netMatch.reset();
                Show(MpMessage(MpText(enginetext::gametext::StartNetworkGame), Format(why, std::string("the start file couldn't be written"))));
                return;
            }
        }
        // the start's bytes, and with them what's kept beside the save
        n.setup.start = ReadFile(SlotFile(n.slot));
        n.setup.options.speed = game::SpeedControl(std::clamp(ini.GetInt(Section, "Speed control", 4), 0, 4));
        n.setup.options.constantSpeed = std::clamp(ini.GetInt(Section, "Constant speed", 5), 1, 10);
        n.setup.options.pause = game::PauseControl(std::clamp(ini.GetInt(Section, "Pause control", 2), 0, 2));
        n.setup.options.skipBriefings = ini.GetBool(Section, "Skip briefings", false);
        n.setup.options.sides = std::clamp(ini.GetInt(Section, "Sides", 1), 0, game::SidesCount - 1);      // (round 609)
        n.setup.hostHuman = res.Human() ? 1 : 0;
        n.setup.seed = uint32_t(SDL_GetTicksNS() ^ uint64_t(std::time(nullptr)) * 2654435761u) | 1u;
        // (a developers' aid for the two-process test: WOWENGINE_MATCH_SEED gives every run the same match)
        if (const char* fixed = std::getenv("WOWENGINE_MATCH_SEED")) n.setup.seed = uint32_t(std::strtoul(fixed, nullptr, 0));
        n.setup.gameFrequency = uint16_t(settings.gameFrequency);
        if (n.setup.start.size() >= 12 && std::memcmp(n.setup.start.data(), EngineSaveTag, 4) == 0)
            n.setup.campaignWord = uint32_t(n.setup.start[8]) | uint32_t(n.setup.start[9]) << 8 | uint32_t(n.setup.start[10]) << 16 | uint32_t(n.setup.start[11]) << 24;
        n.setup.name = SaveSlot::NameAt(files, SaveSlot::NetworkPath(n.slot)).value_or("");
        n.setup.rules = MatchRulesText();
        if (n.skirmish)
        {
            // (round 555) the line, then "ref:side,..." and "x:y,..." (each side's base): a line each
            std::string sides, homes;
            for (const auto& [ref, side] : n.skirmishSides) sides += (sides.empty() ? "" : ",") + std::to_string(ref) + ":" + std::to_string(side);
            for (const auto& [x, y] : n.skirmishHomes) homes += (homes.empty() ? "" : ",") + std::to_string(x) + ":" + std::to_string(y);
            n.setup.rules += SkirmishMarker + skirmish::Describe(*n.skirmish, true) + "\n" + sides + "\n" + homes + "\n";
            SDL_Log("Network match: a skirmish, %s (%zu objects with a side)", skirmish::Describe(*n.skirmish).c_str(), n.skirmishSides.size());
        }
        if (auto bridges = files.Resolve(SaveSlot::NetworkPath(n.slot) + ".bridges"))
        {
            const auto b = ReadFile(*bridges);
            n.bridges.assign(b.begin(), b.end());
            n.setup.rules += BridgesMarker + n.bridges;
        }
        if (n.setup.start.empty())
        {
            netMatch.reset();
            Show(MpMessage(MpText(enginetext::gametext::StartNetworkGame), Format(MpText(enginetext::MpCantHost), std::string("the start file couldn't be read"))));
            return;
        }
        std::string error;
        const net::Hello hello{ net::ProtocolVersion, WOWENGINE_VERSION, SystemName(), DataFingerprint(), {} };
        if (n.relay)
        {
            std::string host;
            uint16_t relayPort = RelayPort;
            SplitAddress(ini.GetString(Section, "Relay server", ""), host, relayPort, RelayPort);
            auto socket = host.empty() ? nullptr : net::TcpSocket::Connect(host, relayPort, error);
            if (!socket)
            {
                netMatch.reset();
                Show(MpMessage(MpText(enginetext::gametext::StartNetworkGame), Format(MpText(enginetext::MpCantHost), host.empty() ? std::string("no relay server is set") : error)));
                return;
            }
            n.session = net::Session::Host(net::Link::ViaRelayHost(std::move(socket), n.setup.name), hello, n.setup, mpHostPassword);
        }
        else
        {
            const uint16_t p = port ? *port : uint16_t(ini.GetInt(Section, "Port", DirectPort));
            n.port = p;
            n.listener = net::TcpListener::Listen(p, error);
            if (!n.listener)
            {
                netMatch.reset();
                Show(MpMessage(MpText(enginetext::gametext::StartNetworkGame), Format(MpText(enginetext::MpCantHost), error)));
                return;
            }
            const std::string address = net::LocalAddress();
            n.where = (address.empty() ? std::string("this machine") : address) + ":" + std::to_string(p);
            n.lan = net::UdpSocket::Open(0, error);
        }
        networkGame = true;
        SDL_Log("Network match: hosting %s (%s), seed %u", n.setup.name.c_str(), n.relay ? "through the relay" : n.where.c_str(), n.setup.seed);
        Show(MpWaitingMenu());
    }

    void FrontEnd::JoinMatch(const std::string& where, bool acceptAtOnce)
    {
        EndMatch({}, true);
        netMatch = std::make_unique<NetMatch>();
        NetMatch& n = *netMatch;
        n.acceptAtOnce = acceptAtOnce;
        n.relay = ini.GetBool(Section, "Relay", false) && LooksLikeCode(where);
        std::string error, host;
        uint16_t port = DirectPort;
        std::unique_ptr<net::Link> link;
        if (n.relay)
        {
            uint16_t relayPort = RelayPort;
            SplitAddress(ini.GetString(Section, "Relay server", ""), host, relayPort, RelayPort);
            auto socket = host.empty() ? nullptr : net::TcpSocket::Connect(host, relayPort, error);
            if (socket) link = net::Link::ViaRelayJoin(std::move(socket), where);
            else if (host.empty()) error = "no relay server is set";
        }
        else
        {
            SplitAddress(where, host, port, DirectPort);
            auto socket = host.empty() ? nullptr : net::TcpSocket::Connect(host, port, error);
            if (socket) link = net::Link::Direct(std::move(socket));
            else if (host.empty()) error = "no address was given";
        }
        if (!link)
        {
            netMatch.reset();
            Show(MpMessage(MpText(enginetext::gametext::JoinNetworkCampaign), Format(MpText(enginetext::MpCantJoin), error)));
            return;
        }
        n.where = where;
        n.session = net::Session::Join(std::move(link), net::Hello{ net::ProtocolVersion, WOWENGINE_VERSION, SystemName(), DataFingerprint(), {} }, mpJoinPassword);
        networkGame = true;
        SDL_Log("Network match: joining %s", where.c_str());
        Show(MpMessage(MpText(enginetext::gametext::JoinNetworkCampaign), Format(MpText(enginetext::MpConnecting), where)));
    }

    // The game built on this machine from the host's bytes (the host's from its own): the start written to this
    // machine's slot, the host's rules in place of this machine's settings, the shared seed, then the war map
    bool FrontEnd::StartMatchGame()
    {
        skirmishActive.reset();     // (update 310, the review: nothing of a skirmish or the editor in a match)
        skirmishReplay.reset();
        skirmishCampaign.reset();
        editingNetwork = false;
        NetMatch& n = *netMatch;
        const net::MatchSetup& s = n.host ? n.setup : *n.session->Setup();
        if (!n.host)
        {
            n.setup = s;
            if (auto at = s.rules.find(BridgesMarker); at != std::string::npos) n.bridges = s.rules.substr(at + std::strlen(BridgesMarker));
            // (round 555) a network skirmish's line, sides and bases (the host has its own already)
            n.skirmish.reset();
            n.skirmishSides.clear();
            n.skirmishHomes.clear();
            if (auto at = s.rules.find(SkirmishMarker); at != std::string::npos)
            {
                std::string part = s.rules.substr(at + std::strlen(SkirmishMarker));
                part = part.substr(0, part.find(BridgesMarker));
                std::vector<std::string> lines;
                size_t from = 0;
                while (from <= part.size())
                {
                    const size_t end = part.find('\n', from);
                    lines.push_back(part.substr(from, end == std::string::npos ? std::string::npos : end - from));
                    if (end == std::string::npos) break;
                    from = end + 1;
                }
                if (!lines.empty()) n.skirmish = skirmish::Parse(lines[0]);
                auto pairs = [](const std::string& text, auto put) {
                    size_t p = 0;
                    while (p < text.size())
                    {
                        size_t e = text.find(',', p);
                        if (e == std::string::npos) e = text.size();
                        const std::string item = text.substr(p, e - p);
                        if (const size_t c = item.find(':'); c != std::string::npos) put(std::atoi(item.c_str()), std::atoi(item.c_str() + c + 1));
                        p = e + 1;
                    }
                };
                if (lines.size() > 1) pairs(lines[1], [&](int a, int b) { n.skirmishSides[a] = b; });
                if (lines.size() > 2) pairs(lines[2], [&](int a, int b) { n.skirmishHomes.push_back({ a, b }); });
                SDL_Log("Network match: the host's skirmish, %s (%zu objects with a side)", n.skirmish ? skirmish::Describe(*n.skirmish).c_str() : "unreadable", n.skirmishSides.size());
            }
            for (int slot = SaveSlot::First; slot <= SaveSlot::Max && !n.slot; slot++)
                if (!files.Resolve(SaveSlot::NetworkPath(slot))) n.slot = slot;
            if (!n.slot) n.slot = SaveSlot::Max;
            if (!WriteSaveFile(SlotFile(n.slot), s.start)) return false;
            {
                // (round 555) a skirmish's files beside the save, as the host's: a Multiverse earth's line, the
                // original's earth's moved homes; else none (the slot's earlier game's taken away)
                std::error_code ec;
                const std::string base = SlotFile(n.slot).string();
                std::filesystem::remove(base + ".multiverse", ec);
                std::filesystem::remove(base + ".homes", ec);
                std::filesystem::remove(base + ".pods", ec);    // (round 588: network games play the host's settings)
                if (n.skirmish && n.skirmish->Multiverse())
                {
                    const std::string line = skirmish::Describe(*n.skirmish) + "\r\n";
                    WriteSaveFile(base + ".multiverse", std::vector<uint8_t>(line.begin(), line.end()));
                }
                else if (n.skirmish && (n.skirmish->humanHome || n.skirmish->martianHome))
                {
                    const std::string homes = std::to_string(n.skirmish->humanHome ? n.skirmish->humanHome : 30) + ":" + std::to_string(n.skirmish->martianHome ? n.skirmish->martianHome : 3) + "\r\n";
                    WriteSaveFile(base + ".homes", std::vector<uint8_t>(homes.begin(), homes.end()));
                }
            }
            // (update 284) a custom campaign's own files (movies, reskins), found by its file where it's installed here too
            const std::filesystem::path link = SlotFile(n.slot).string() + ".campaign";
            std::error_code ec;
            if (!s.customFile.empty()) WriteSaveFile(link, std::vector<uint8_t>(s.customFile.begin(), s.customFile.end()));
            else std::filesystem::remove(link, ec);
        }
        WriteSaveFile(SlotFile(n.slot).string() + ".match", MatchFile(n.setup.options, n.setup.hostHuman != 0, n.host));
        // (update 343, the configuration tests: the rules in play logged beside the player's own, so a test can see
        // the host's taken by both; a hash of each rules text, the bridges' part left out)
        auto rulesHash = [](const std::string& t) {
            uint32_t h = 2166136261u;
            for (unsigned char c : t) { h ^= c; h *= 16777619u; }
            return h;
        };
        const uint32_t own = rulesHash(MatchRulesText());
        {
            auto rules = ParseRules(n.setup.rules);
            for (const RuleDefault& r : RulesDefaults) rules.try_emplace({ "Modern", r.name }, r.value);     // (round 610)
            ini.SetOverlay(std::move(rules));
        }
        SDL_Log("Network match: the rules in play %08X (this player's own %08X)", rulesHash(MatchRulesText()), own);
        random::StartMatch(n.setup.seed);
        n.visitRandom = random::Save();
        n.match = std::make_unique<game::Match>(n.setup.options);
        n.step = std::make_unique<game::Lockstep>(n.host ? 0 : 1, Delay);
        n.stage = 1;
        campaignSlot = n.slot;
        StartWarMap(SlotGamePath(n.slot), n.setup.name, n.slot, !n.host && false);
        if (!ActiveWarMap()) return false;
        // (round 555) a skirmish's battle with its sides and bases as the host made them, waiting on both machines
        n.skirmishFought = false;
        if (n.skirmish && n.skirmish->kind == skirmish::Kind::Battle)
        {
            ActiveWarMap()->SetSkirmishSides(n.skirmishSides, n.skirmishHomes);
            ActiveWarMap()->QueueBattle(n.skirmish->sector);
            SDL_Log("Network match: the skirmish's battle waits in sector %d", n.skirmish->sector);
        }
        n.live = 1;
        n.built = true;
        n.playing = false;      // (until both are ready)
        n.lastRun = NowMs();
        return true;
    }

    void FrontEnd::EndMatch(const std::string& why, bool tell)
    {
        if (!netMatch) return;
        SDL_Log("Network match ended%s%s", why.empty() ? "" : ": ", why.c_str());
        if (tell && netMatch->session) netMatch->session->Leave(why.empty() ? "the other player left the match" : why);
        // the war map saved as it stands (a match ended in a battle is saved from before the battle)
        if (netMatch->playing) SaveCampaign();
        ini.ClearOverlay();
        networkGame = false;
        const bool wasPlaying = netMatch->playing || warMap || battleMap;
        netMatch.reset();
        if (wasPlaying)
        {
            battleMap.reset();
            warMap.reset();
            inBattle = false;
            playingSlot = 0;
            topMenu = CmdMainMenu;
            StopWarMapSounds();
        }
    }

    void FrontEnd::NetNote(std::string text)
    {
        if (!netMatch) return;
        SDL_Log("Network match: %s", text.c_str());
        agentNotes.push_back(text);
        if (agentNotes.size() > 20) agentNotes.erase(agentNotes.begin());
        netMatch->notes.push_back({ std::move(text), NoteTicks });
        if (netMatch->notes.size() > 4) netMatch->notes.erase(netMatch->notes.begin());
    }

    void FrontEnd::RequestMatchPause()
    {
        if (!netMatch || !netMatch->playing || !netMatch->match || netMatch->setup.options.pause == game::PauseControl::Off) return;
        const bool paused = netMatch->match->Paused();
        // (update 283) not while a player is on a battle map
        if (paused && netMatch->match->AnyVisiting()) { NetNote(MpText(enginetext::MpVisitBlocks)); return; }
        // (local orders between stages wait for the next stage's first tick)
        if (WarMap* map = netMatch->live == 1 ? ActiveWarMap() : nullptr) map->Issue({ game::MatchPause, 0, {}, { paused ? 0 : 1 } });
        else if (netMatch->live == 2)
        {
            BattleMap* bm = screen && screen->Id() == BattleMap::Id ? static_cast<BattleMap*>(screen.get()) : static_cast<BattleMap*>(battleMap.get());
            if (bm) bm->Issue({ game::MatchPause, 0, {}, { paused ? 0 : 1 } });
        }
        // ("Asked the other player." comes from the match, once it's asked: update 300)
    }

    // ---- the menus' commands ----

    bool FrontEnd::MatchCommand(const Command& command)
    {
        switch (command.id)
        {
        case CmdMultiplayerPart:
            if (command.param == 0) { mpLoadSlot = 0; ShowMenu(MpHostMenu(), CmdMultiplayer); }
            else if (command.param == 1)
            {
                // the join menu listens for the games announced on this network
                EndMatch({}, true);
                netMatch = std::make_unique<NetMatch>();
                std::string error;
                netMatch->lan = net::UdpSocket::Open(LanPort, error);
                ShowMenu(MpJoinMenu(), CmdMultiplayer);
            }
            else ShowMenu(MpLoadMenu(), CmdMultiplayer);
            return true;
        case CmdMpLoadPick:
            mpLoadSlot = command.param;
            if (auto file = files.Resolve(SaveSlot::NetworkPath(mpLoadSlot) + ".match"))
                if (auto info = ReadMatchFile(ReadFile(*file)))
                {
                    // the options the match was played with, to start from
                    ini.SetInt(Section, "Speed control", int(info->options.speed));
                    if (info->options.speed == game::SpeedControl::Constant) ini.SetInt(Section, "Constant speed", info->options.constantSpeed);
                    ini.SetInt(Section, "Pause control", int(info->options.pause));
                    ini.SetBool(Section, "Skip briefings", info->options.skipBriefings);
                    ini.SetInt(Section, "Sides", info->options.sides);      // (round 609: 0 for a match saved before)
                }
            ShowMenu(MpHostMenu(), CmdMultiplayer);
            return true;
        case CmdMpOption:
            switch (command.param)
            {
            case 0:
                // (update 284) a new campaign, the civil war, then each custom campaign of this side in turn
                if (!mpLoadSlot)
                {
                    // (round 555) then a skirmish, then back to a new campaign
                    const int kind = std::clamp(ini.GetInt(Section, "Campaign", 0), 0, 3);
                    const std::vector<CustomCampaign> list = FindCustomCampaigns();
                    if (kind == 0) ini.SetInt(Section, "Campaign", 1);
                    else if (kind == 1 && !list.empty()) { ini.SetInt(Section, "Campaign", 2); ini.SetString(Section, "Custom campaign", list.front().file); }
                    else if (kind == 1) ini.SetInt(Section, "Campaign", 3);
                    else if (kind == 3) ini.SetInt(Section, "Campaign", 0);
                    else
                    {
                        const std::string at = ini.GetString(Section, "Custom campaign", "");
                        size_t i = 0;
                        while (i < list.size() && list[i].file != at) i++;
                        if (i + 1 < list.size()) ini.SetString(Section, "Custom campaign", list[i + 1].file);
                        else ini.SetInt(Section, "Campaign", 3);
                    }
                }
                break;
            case 8:
                // (round 555) the Skirmish menu, its Start the match's: back here with its settings
                skirmishForMatch = true;
                ShowMenu(SkirmishMenu(), CmdMpHost);
                return true;
            case 6: ini.SetInt(Section, "Civil side", 1 - std::clamp(ini.GetInt(Section, "Civil side", 0), 0, 1)); break;
            case 1: ini.SetInt(Section, "Speed control", (std::clamp(ini.GetInt(Section, "Speed control", 4), 0, 4) + 1) % 5); break;
            case 7: ini.SetInt(Section, "Constant speed", std::clamp(ini.GetInt(Section, "Constant speed", 5), 1, 10) % 10 + 1); break;
            case 2: ini.SetInt(Section, "Pause control", (std::clamp(ini.GetInt(Section, "Pause control", 2), 0, 2) + 1) % 3); break;
            case 3: ini.SetBool(Section, "Skip briefings", !ini.GetBool(Section, "Skip briefings", false)); break;
            case 9: ini.SetInt(Section, "Sides", (std::clamp(ini.GetInt(Section, "Sides", 1), 0, game::SidesCount - 1) + 1) % game::SidesCount); break;
            case 4: case 5: ini.SetBool(Section, "Relay", !ini.GetBool(Section, "Relay", false)); break;
            default: break;
            }
            if (command.param == 5) ShowMenu(MpJoinMenu(), CmdMultiplayer);
            else ShowMenu(MpHostMenu(), CmdMultiplayer);
            return true;
        case CmdMpHost: skirmishForMatch = false; ShowMenu(MpHostMenu(), CmdMultiplayer); return true;
        case CmdMpHostStart: HostMatch(); return true;
        case CmdMpWaiting: Show(MpWaitingMenu()); return true;
        case CmdMpRefresh: if (screen && screen->Id() == CmdMpJoin) ShowMenu(MpJoinMenu(), CmdMultiplayer); return true;
        case CmdMpJoinGo:
        {
            std::string where = ini.GetString(Section, "Join", "");
            if (command.param >= 0 && netMatch && size_t(command.param) < netMatch->lanGames.size()) where = netMatch->lanGames[size_t(command.param)].first;
            JoinMatch(where);
            return true;
        }
        case CmdMpAccept:
            if (netMatch && netMatch->session && netMatch->session->Setup() && !netMatch->host)
            {
                if (!StartMatchGame())
                {
                    EndMatch("the other player's game couldn't be built", true);
                    Show(MpMessage(MpText(enginetext::MpEnded), "The match's start couldn't be written to SaveGame."));
                    return true;
                }
                netMatch->session->SendReady();
            }
            return true;
        case CmdMpLeave:
            EndMatch({}, true);
            Execute({ CmdMultiplayer, 0 });
            return true;
        case CmdMpPause:
            RequestMatchPause();
            if (screen && screen->Id() == WarMap::Id) return true;
            Execute({ Commands::Back, 0 });
            return true;
        default:
            return false;
        }
    }

    // ---- the match's updates ----

    void FrontEnd::NetUpdate()
    {
        if (!netMatch) return;
        NetMatch& n = *netMatch;
        const uint64_t now = NowMs();
        for (auto& note : n.notes) note.ticks--;
        n.notes.erase(std::remove_if(n.notes.begin(), n.notes.end(), [](const NetMatch::Note& x) { return x.ticks <= 0; }), n.notes.end());
        // the join menu: the games announced on this network
        if (!n.host && !n.session)
        {
            bool changed = false;
            while (n.lan)
            {
                auto d = n.lan->Receive();
                if (!d) break;
                const size_t tag = sizeof LanTag - 1;
                if (d->data.size() < tag + 2 || std::memcmp(d->data.data(), LanTag, tag) != 0) continue;
                const uint16_t port = uint16_t(d->data[tag] | d->data[tag + 1] << 8);
                std::string text(d->data.begin() + std::ptrdiff_t(tag + 2), d->data.end());
                if (text.size() > 40) text.resize(40);
                const std::string address = d->from + ":" + std::to_string(port);
                if (std::none_of(n.lanGames.begin(), n.lanGames.end(), [&](const auto& g) { return g.first == address; }))
                {
                    n.lanGames.emplace_back(address, text);
                    changed = true;
                }
            }
            if (changed && screen && screen->Id() == CmdMpJoin) ShowMenu(MpJoinMenu(), CmdMultiplayer);
            return;
        }
        // the host: its game announced each second, and the other player's connection taken
        if (n.host && n.listener)
        {
            if (n.lan && now - n.lanSent >= 1000)
            {
                n.lanSent = now;
                std::vector<uint8_t> body(LanTag, LanTag + sizeof LanTag - 1);
                body.push_back(uint8_t(n.listener->Port()));
                body.push_back(uint8_t(n.listener->Port() >> 8));
                body.insert(body.end(), n.setup.name.begin(), n.setup.name.end());
                n.lan->Broadcast(LanPort, body);
            }
            if (auto socket = n.listener->Accept())
            {
                SDL_Log("Network match: %s connected", socket->PeerAddress().c_str());
                n.session = net::Session::Host(net::Link::Direct(std::move(socket)), net::Hello{ net::ProtocolVersion, WOWENGINE_VERSION, SystemName(), DataFingerprint(), {} }, n.setup, mpHostPassword);
                n.listener.reset();
                n.lan.reset();
                n.status = MpText(enginetext::MpPlayerJoined);
                if (screen && screen->Id() == CmdMpWaiting) Show(MpWaitingMenu());
            }
        }
        if (!n.session) return;
        n.session->Pump(now);
        if (n.host && n.relay && n.where.empty() && n.session->GetLink() && !n.session->GetLink()->Code().empty())
        {
            n.where = n.session->GetLink()->Code();
            SDL_Log("Network match: the relay's code is %s", n.where.c_str());
            if (screen && screen->Id() == CmdMpWaiting) Show(MpWaitingMenu());
        }
        // (round 624) a player turned away for the password: a direct host listens again and goes on waiting
        if (n.host && !n.relay && n.session->GetState() == net::Session::State::Ended && n.session->Refused())
        {
            std::string error;
            const std::string why = n.session->Ended();
            SDL_Log("Network match: a player was turned away (%s)", why.c_str());
            n.session.reset();
            n.listener = net::TcpListener::Listen(n.port, error);
            if (n.listener)
            {
                n.lan = net::UdpSocket::Open(0, error);
                n.status = Format(MpText(enginetext::MpTurnedAway), why);
                if (screen && screen->Id() == CmdMpWaiting) Show(MpWaitingMenu());
                return;
            }
            EndMatch(error, false);
            Show(MpMessage(MpText(enginetext::MpEnded), error));
            return;
        }
        if (n.session->GetState() == net::Session::State::Ended)
        {
            const std::string why = n.session->Ended();
            EndMatch(why, false);
            Show(MpMessage(MpText(enginetext::MpEnded), why));
            return;
        }
        // the joining player: the host's match has come; the side and the speed checked, then the question
        if (!n.host && !n.setupSeen && n.session->Setup())
        {
            n.setupSeen = true;
            const net::MatchSetup& s = *n.session->Setup();
            const bool civil = IsCivilWar(Campaign(s.campaignWord & CampaignFlags::KindMask));
            const bool wanted = civil ? s.hostHuman != 0 : s.hostHuman == 0;
            std::string problem;
            // (update 293, the owner) the side the match wants: switched to, as H on the main menu does
            if (wanted != res.Human() && !warMap && !battleMap)
            {
                SwitchSide(wanted);
                n.switchedSide = true;
            }
            if (wanted != res.Human())
            {
                const std::string side = MpText(wanted ? enginetext::MpHumans : enginetext::MpMartians);
                problem = MpText(enginetext::MpWrongSide);
                for (int k = 0; k < 2; k++)
                    if (auto at = problem.find("%s"); at != std::string::npos) problem.replace(at, 2, side);
            }
            else if (s.gameFrequency != settings.gameFrequency)
            {
                problem = MpText(enginetext::MpFrequency);
                char a[16], b[16];
                std::snprintf(a, sizeof a, "%d", settings.gameFrequency);
                std::snprintf(b, sizeof b, "%d", int(s.gameFrequency));
                if (auto at = problem.find("%d"); at != std::string::npos) problem.replace(at, 2, a);
                if (auto at = problem.find("%d"); at != std::string::npos) problem.replace(at, 2, b);
            }
            if (!problem.empty())
            {
                EndMatch(problem, true);
                Show(MpMessage(MpText(enginetext::gametext::JoinNetworkCampaign), problem));
                return;
            }
            SDL_Log("Network match: the host's is %s, from %s %s", s.name.c_str(), n.session->Peer().system.c_str(), n.session->Peer().version.c_str());
            if (n.acceptAtOnce) { Execute({ CmdMpAccept, 1 }); if (!netMatch) return; }
            else { Show(MpAcceptMenu()); return; }
        }
        // the host: the other player has taken the match; its own game now, then both start
        if (n.host && !n.built && n.session->PeerReady())
        {
            if (!StartMatchGame())
            {
                EndMatch("the host's game couldn't be built", true);
                Show(MpMessage(MpText(enginetext::MpEnded), "The match's start couldn't be read back from SaveGame."));
                return;
            }
            n.session->SendReady();
        }
        if (!n.playing && n.built && n.session->BothReady())
        {
            n.playing = true;
            n.lastRun = now;
            SDL_Log("Network match: both games ready, the first tick");
        }
        if (!n.playing) return;
        for (std::string& line : n.session->TakeChat()) NetNote("> " + line);
        NetQuestion();
        // (N3.4: a minute without a word from the other machine ends the match, saved)
        if (n.session->Silence(now) > (patientMatch ? 1800000u : 60000u))
        {
            EndMatch("the connection was lost", true);
            Show(MpMessage(MpText(enginetext::MpEnded), "The connection was lost: nothing came from the other player for a minute."));
            return;
        }
        // (update 283) out of step: the host's war map, sent to both
        if (!n.host)
            if (auto r = n.session->TakeResync()) { NetApplyResync(*r); return; }
        // (update 289: a request from a stage already sent again is spent: the host's war map went with it)
        if (n.host)
            if (auto ask = n.session->TakeResyncAsk(); ask && *ask >= n.stage) n.resyncWanted = true;
        if (n.host && n.resyncWanted && n.live != 0) { n.resyncWanted = false; NetStartResync(); return; }
        // between stages: on once both are through
        if (n.live == 0)
        {
            if (n.stageReady && n.session->PeerStage() >= n.stage) NetBeginStage();
            return;
        }
        Screen* sc = n.live == 1 ? static_cast<Screen*>(ActiveWarMap())
                                 : screen && screen->Id() == BattleMap::Id ? screen.get() : battleMap.get();
        if (!sc || !n.step) return;
        WarMap* wm = n.live == 1 ? static_cast<WarMap*>(sc) : nullptr;
        BattleMap* bm = n.live == 2 ? static_cast<BattleMap*>(sc) : nullptr;
        // (update 283) "View map" in a paused match: this player's look at the sector. (Update 291) Not paused: the
        // pause asked for (or made, by the option), and the sector's map opens once the match is paused; a match with
        // no pause can't go into a sector
        if (wm && wm->TakeVisitWanted() && !n.visiting)
        {
            if (n.match->Paused()) { StartVisit(); return; }
            if (n.setup.options.pause == game::PauseControl::Off)
            {
                wm->ClearBattleSector();
                NetNote(MpText(enginetext::MpVisitNoPause));
            }
            else
            {
                n.visitPending = true;
                if (n.setup.options.pause == game::PauseControl::Either) RequestMatchPause();
                else
                {
                    n.pending.push_back(game::Command{ game::MatchPause, 0, {}, { 1 } });
                    NetNote(MpText(enginetext::MpVisitPausing));
                }
            }
        }
        if (wm && n.visitPending && !n.visiting && n.match->Paused()) { n.visitPending = false; StartVisit(); return; }
        // (update 292) this player's look at a sector as the match has it: put right if it differs for a while (its
        // command lost to a recovery, say), else the match stays paused for a player who has left
        if (wm && n.match->Visiting(n.step->LocalPlayer()) != n.visiting)
        {
            if (++n.visitMismatch > 15)
            {
                n.pending.push_back(game::Command{ game::MatchVisit, 0, {}, { n.visiting ? 1 : 0 } });
                n.visitMismatch = -30;      // (then a second before it's tried again)
            }
        }
        else n.visitMismatch = 0;
        // (update 303) the match saved once this player's visit has ended on both machines (its places carried out),
        // as leaving a battle saves it
        if (wm && n.saveAfterVisit && !n.visiting && !n.match->Visiting(n.step->LocalPlayer())) { n.saveAfterVisit = false; SaveCampaign(); }
        // this player's orders, sent for a few ticks on; the other's taken in
        for (game::Command& c : wm ? wm->TakeIssued() : bm->TakeIssued()) n.pending.push_back(std::move(c));
        // (update 283) the building orders made on a paused look at a sector's battle map, for the war map
        if (wm && n.visiting)
            if (BattleMap* vm = VisitMap())
                for (game::Command& c : vm->TakeForwarded()) n.pending.push_back(std::move(c));
        if (n.step->Tick() + uint32_t(Delay) > n.submitted)
        {
            const uint32_t done = n.step->Tick() - 1;
            // (round 643) a battle's with its land's hash mixed in (BattleMap::LandHash): different maps show at once
            const uint64_t check = done > 0 && done % ChecksumEvery == 0 ? (wm ? wm->Checksum() : bm->Checksum() ^ bm->LandHash()) : 0;
            if (auto p = n.step->Submit(std::exchange(n.pending, {}), check))
            {
                n.submitted = p->tick;
                n.session->SendTick(*p, n.stage);
            }
        }
        for (game::Packet& p : n.session->TakeTicks(n.stage)) n.step->Receive(std::move(p));
        auto commands = n.step->Next();
        if (!commands)
        {
            n.waiting = now - n.lastRun > 3000;
            return;
        }
        n.waiting = false;
        n.lastRun = now;
        const uint32_t tick = n.step->Tick() - 1;
        n.ticksRun++;
        std::vector<game::Command> due = n.match->Process(*commands, tick);
        for (const game::Match::Notice& note : n.match->TakeNotices())
            if (note.to == n.step->LocalPlayer())
            {
                NetNote(MpText(note.asked ? enginetext::MpAsked : note.busy ? enginetext::MpBusy : note.ownBusy ? enginetext::MpOwnBusy : note.blocked ? enginetext::MpVisitBlocks :
                               note.accepted ? enginetext::MpAgreed : note.lapsed ? enginetext::MpLapsed : enginetext::MpDeclined));
                if (note.asked || note.ownBusy) continue;
                // (update 291) the pause a View map waited on, declined or lapsed: no look at the sector
                if (n.visitPending && note.kind == game::Match::Pause && !note.accepted)
                {
                    n.visitPending = false;
                    if (wm) wm->ClearBattleSector();
                }
            }
        // (a map under a menu: the mouse isn't on it, so it doesn't scroll by itself)
        if (sc != screen.get()) sc->OnMouseMove(-1, -1);
        // (a developers' aid for the recovery: WOWENGINE_FORCE_DESYNC=n puts the joining player's game out of step at
        // the match's tick n, one random number drawn that the host's doesn't)
        if (!n.host)
            if (const char* force = std::getenv("WOWENGINE_FORCE_DESYNC"); force && n.ticksRun == uint32_t(std::atoi(force))) random::Rand();
        if (wm)
        {
            wm->SetDue(std::move(due));
            if (n.match->Paused()) wm->PausedUpdate(); else wm->Update();
            wm->SetMatchPaused(n.match->Paused() && n.setup.options.pause != game::PauseControl::Off);
            // (update 283) the constructions this player placed on their look at a sector, now on the war map: on
            // the battle map they're on too
            std::vector<BattleGroup> placed = wm->TakeVisitPlaced();
            const std::vector<int> killed = wm->TakeVisitKilled();
            if (BattleMap* vm = n.visiting ? VisitMap() : nullptr)
            {
                const random::Saved game = random::Save();
                random::Restore(n.visitRandom);
                for (const BattleGroup& g : placed) vm->AddPlaced(g);
                for (int ref : killed) vm->KillPlaced(ref);
                n.visitRandom = random::Save();
                random::Restore(game);
            }
        }
        else { bm->SetDue(std::move(due)); if (n.match->Paused()) bm->PausedUpdate(); else bm->Update(); }
        if (n.step->Desync() && !n.desync)
        {
            // (update 283) the host's game is taken for both: the host sends its war map (a battle settled first),
            // the joining player's game stops and asks for it
            n.desync = n.step->Desync();
            SDL_Log("Network match: OUT OF STEP at stage %u tick %u", n.stage, *n.desync);
            NetNote(Format(MpText(enginetext::MpOutOfStep), (long long)*n.desync));
            if (n.host) { NetStartResync(); return; }
            n.session->SendResyncAsk(n.stage);
            n.live = 0;
            n.step.reset();
            n.awaitingResync = true;
            return;
        }
        if (checksumLog)
            std::fprintf(checksumLog, "N %u %u %016llx\n", n.stage, tick, static_cast<unsigned long long>(wm ? wm->Checksum() : bm->Checksum()));
        if (sc != screen.get()) for (int id : sc->TakeSounds()) sound.Play(id);
        // what the map sent: a battle, or the battle's end, ends the stage here, on the same tick on both machines
        if (auto c = sc->TakeCommand())
        {
            const bool ends = wm ? c->id == WarMap::BattleCommand || c->id == CmdGameOver
                                 : c->id == BattleMap::ReturnCommand || c->id == BattleMap::EndCommand || c->id == BattleMap::ResolveCommand;
            if (ends)
            {
                SDL_Log("Network match: stage %u ends at tick %u (command 0x%X)", n.stage, tick, c->id);
                n.live = 0;
                n.stage++;
                n.stageReady = false;
                n.step.reset();
                n.submitted = 0;
                n.pending.clear();
                n.waiting = false;
                // the war map back in front of its menus for the briefing's transition
                if (wm && warMap && screen.get() != wm) { std::unique_ptr<Screen> keep = std::move(warMap); Show(std::move(keep)); }
            }
            if (c->id == CmdGameOver) EndMatch({}, false);
            Dispatch(*c, true);
        }
    }

    // (update 285, the owner) the other player's question in the game's own box at the bottom of the map that's
    // showing (the war map's event box, the battle's end box): its button (or Enter) accepts, Escape declines. With
    // a menu up, or another box, it's a line at the top with the keys (Y, N or Escape). Gone (answered, lapsed),
    // its box closes.
    std::string FrontEnd::QuestionText(const game::Match::Request& q, bool keys) const
    {
        std::string what;
        switch (q.kind)
        {
        case game::Match::Speed: what = Format(MpText(enginetext::MpAskSpeed), (long long)(q.value < 0 ? -1 - q.value : q.value)); break;
        case game::Match::Time: what = MpText(q.value ? enginetext::MpAskTimeOn : enginetext::MpAskTimeOff); break;
        case game::Match::Advance: what = MpText(enginetext::MpAskAdvance); break;
        case game::Match::Pause: what = MpText(q.value ? enginetext::MpAskPause : enginetext::MpAskResume); break;
        case game::Match::Return: what = MpText(enginetext::MpAskReturn); break;
        case game::Match::Resolve: what = MpText(enginetext::MpAskResolve); break;
        default: break;
        }
        return Format(MpText(keys ? enginetext::MpAsks : enginetext::MpAsksBox), what);
    }

    void FrontEnd::NetQuestion()
    {
        NetMatch& n = *netMatch;
        WarMap* wm = screen && screen->Id() == WarMap::Id ? static_cast<WarMap*>(screen.get()) : nullptr;
        BattleMap* bm = screen && screen->Id() == BattleMap::Id ? static_cast<BattleMap*>(screen.get()) : nullptr;
        std::optional<game::Match::Request> q;
        if (n.match && n.step) q = n.match->AskedOf(n.step->LocalPlayer());
        else if (n.match) q = n.match->AskedOf(n.host ? 0 : 1);
        if (q && n.answered == q->since) q.reset();       // (answered: on its way to the other player)
        // the answer from a box
        std::optional<bool> answer;
        if (wm) answer = wm->TakeQuestionAnswer();
        if (bm && !answer) answer = bm->TakeQuestionAnswer();
        if (answer && q)
        {
            n.pending.push_back(game::Command{ game::MatchAnswer, 0, {}, { q->kind, *answer ? 1 : 0 } });
            n.answered = q->since;
            q.reset();
        }
        // the box: shown while there's a question and the map's box is free, closed once there isn't. (update 307) Not
        // opened while the player has a popup open or a drag under way: the box takes the mouse, and the popup's item
        // or the drag's end was lost to it (the question is on the line at the top meanwhile, and Y / N answer it)
        n.questionInBox = false;
        auto closeAll = [&] {
            if (WarMap* m = ActiveWarMap()) m->CloseQuestion();
            for (Screen* sc : { screen.get(), battleMap.get() })
                if (sc && sc->Id() == BattleMap::Id) static_cast<BattleMap*>(sc)->CloseQuestion();
        };
        if (!q) { closeAll(); return; }
        if (wm)
        {
            if (!wm->BoxShowing() && !wm->HandsBusy()) wm->ShowQuestion(QuestionText(*q, false));
            n.questionInBox = wm->QuestionShowing();
        }
        else if (bm)
        {
            if (!bm->BoxShowing() && !bm->HandsBusy()) bm->ShowQuestion(QuestionText(*q, false));
            n.questionInBox = bm->QuestionShowing();
        }
    }

    // This machine through its briefing (or its debriefing): the other told, and the wait shown until it is too
    void FrontEnd::NetStageReady()
    {
        if (!netMatch) return;
        NetMatch& n = *netMatch;
        n.stageReady = true;
        n.session->SendBattleReady(n.stage);
        SDL_Log("Network match: ready for stage %u", n.stage);
        if (n.session->PeerStage() >= n.stage) { NetBeginStage(); return; }
        auto m = std::make_unique<Menu>(CmdMpStageWait, res, settings.colours, 0x36F, res.Human() ? 0x2F6 : 0x2F7, 2);
        m->AddHeadingText(MpText(enginetext::MpWaitingPlayer));
        m->AddBottomButtonText(CmdMpLeave, MpText(enginetext::MpLeave));
        m->SetPrevious(CmdMpStageWait);
        Show(std::move(m));
    }

    // Both through: the next stage's map, from the same state and the same random stream on both machines
    void FrontEnd::NetBeginStage()
    {
        NetMatch& n = *netMatch;
        n.stageReady = false;
        random::StartMatch(n.setup.seed + n.stage);
        n.step = std::make_unique<game::Lockstep>(n.host ? 0 : 1, Delay);
        n.submitted = 0;
        n.pending.clear();
        n.lastRun = NowMs();
        SDL_Log("Network match: stage %u begins", n.stage);
        if (n.stage % 2 == 0)
        {
            if (n.skirmish) n.skirmishFought = true;     // (round 555)
            if (StartBattleMap()) { n.live = 2; return; }
            // (no battle map for the sector: settled at once, as in single player)
            n.step.reset();
            n.stage++;
            Execute({ BattleMap::EndCommand, 1 });
            return;
        }
        // (round 555) a network skirmish's battle fought: the match is over (both machines here at the same stage)
        if (n.skirmish && n.skirmish->kind == skirmish::Kind::Battle && n.skirmishFought)
        {
            WarMap* map = ActiveWarMap();
            const int sector = n.skirmish->sector;
            const bool mine = map && map->Mine(sector);
            const std::string where = res.String(warmap::NameText(sector));
            const std::string text = MpText(enginetext::MpSkirmishOver) + "\n" + enginetext::FillText(res.String(mine ? enginetext::SkHeld : enginetext::SkFell), where);
            SDL_Log("Network match: the skirmish is over, sector %d %s", sector, mine ? "this player's" : "the other's");
            const std::string heading = res.String(mine ? enginetext::SkVictory : enginetext::SkDefeat);
            EndMatch("the skirmish is over", false);
            Show(MpMessage(heading, text));
            return;
        }
        // (the war map built again from the host's after the games went out of step: it's already up)
        if (n.rebuilt) n.rebuilt = false;
        else ResumeWarMap();
        n.live = 1;
    }

    // ---- out of step (update 283) ----

    // The host: a battle is settled (as Auto Resolve, from the host's battle map), then the war map sent
    void FrontEnd::NetStartResync()
    {
        NetMatch& n = *netMatch;
        SDL_Log("Network match: sending the host's game (stage %u, live %d)", n.stage, n.live);
        if (n.live == 2)
        {
            n.live = 0;
            n.step.reset();
            n.resyncAfterSettle = true;
            Execute({ BattleMap::ResolveCommand, 1 });
            return;
        }
        NetSendResync();
    }

    void FrontEnd::NetSendResync()
    {
        NetMatch& n = *netMatch;
        WarMap* map = ActiveWarMap();
        auto data = map ? map->SaveData() : std::nullopt;
        if (!data)
        {
            EndMatch("the host's game couldn't be sent", true);
            Show(MpMessage(MpText(enginetext::MpEnded), "The games went out of step and the host's couldn't be sent."));
            return;
        }
        net::Session::Resync r;
        r.stage = n.stage % 2 ? n.stage + 2 : n.stage + 1;     // the next war map stage
        r.save = std::move(*data);
        r.bridges = map->BrokenBridgesText();
        n.session->SendResync(r);
        NetApplyResync(r);
    }

    // Both: the war map built again from the host's (what's showing, a battle too, left), then the next stage once
    // both are ready. The clock is stopped (the save doesn't keep it running).
    void FrontEnd::NetApplyResync(const net::Session::Resync& r)
    {
        NetMatch& n = *netMatch;
        SDL_Log("Network match: the war map built again from the host's, %zu bytes, stage %u", r.save.size(), r.stage);
        n.stage = r.stage;
        n.live = 0;
        n.step.reset();
        n.submitted = 0;
        n.pending.clear();
        n.desync.reset();
        n.awaitingResync = false;
        n.waiting = false;
        n.resyncs++;
        const bool wasVisiting = n.visiting;
        n.visiting = false;
        pendingBattle.reset();
        battleMap.reset();
        inBattle = false;
        battleMusicTimer = -1;
        if (!WriteSaveFile(SlotFile(n.slot), r.save))
        {
            EndMatch("the host's game couldn't be written", true);
            Show(MpMessage(MpText(enginetext::MpEnded), "The games went out of step and the host's couldn't be written to SaveGame."));
            return;
        }
        n.bridges = r.bridges;
        random::StartMatch(n.setup.seed ^ (r.stage * 2654435761u));
        std::optional<WarMap::OwnView> own;
        int foughtIn = 0;
        if (const WarMap* old = ActiveWarMap(); old && !n.host) { own = old->TakeOwnView(); foughtIn = old->BattleSector(); }
        StartWarMap(SlotGamePath(n.slot), n.setup.name, n.slot);
        if (WarMap* map = ActiveWarMap(); map && own)
        {
            map->RestoreOwnView(*own);
            // (update 306) a battle settled by the recovery has no debriefing on this machine: who holds its sector now
            if (foughtIn >= 1 && foughtIn <= warmap::Count())
            {
                std::string text = MpText(enginetext::MpBattleSettled);
                const std::string parts[2] = { res.String(warmap::NameText(foughtIn)),
                    MpText(map->Mine(foughtIn) ? enginetext::MpHeldByYou : map->Theirs(foughtIn) ? enginetext::MpHeldByThem : enginetext::MpHeldByNoOne) };
                for (const std::string& part : parts)
                    if (auto at = text.find("%s"); at != std::string::npos) text.replace(at, 2, part);
                map->Message(text);
            }
        }
        n.rebuilt = true;
        NetNote(MpText(enginetext::MpResynced));
        if (wasVisiting) n.pending.push_back(game::Command{ game::MatchVisit, 0, {}, { 0 } });
        n.stageReady = true;
        n.session->SendBattleReady(n.stage);
    }

    // ---- a paused match's look at a sector's battle map (update 283, the owner) ----

    BattleMap* FrontEnd::VisitMap() const
    {
        if (screen && screen->Id() == BattleMap::Id && static_cast<BattleMap*>(screen.get())->Visit()) return static_cast<BattleMap*>(screen.get());
        if (battleMap && static_cast<BattleMap*>(battleMap.get())->Visit()) return static_cast<BattleMap*>(battleMap.get());
        return nullptr;
    }

    // "View map" in a paused match: the sector's battle map on this machine alone, built and run with random numbers
    // of its own, nothing taken from the war map; what's built there is ordered through the war map's lockstep. The
    // other player is told (MatchVisit), and the match stays paused until both are back on the war map.
    void FrontEnd::StartVisit()
    {
        NetMatch& n = *netMatch;
        if (!n.match || !n.match->Paused()) return;
        n.visiting = true;
        n.pending.push_back(game::Command{ game::MatchVisit, 0, {}, { 1 } });
        BriefingTransition();
        sound.FadeOut(briefingSound, 60);
        briefingSound = 0;
        const random::Saved game = random::Save();
        random::Restore(n.visitRandom);
        std::unique_ptr<BattleMap> battle = BuildBattleMap();
        if (battle) battle->Begin();
        n.visitRandom = random::Save();
        random::Restore(game);
        if (!battle) { EndVisit(); return; }
        SDL_Log("Network match: a look at sector %d's battle map", ActiveWarMap() ? ActiveWarMap()->BattleSector() : 0);
        Show(std::move(battle));
        BattleMusicStep();
    }

    void FrontEnd::EndVisit()
    {
        NetMatch& n = *netMatch;
        n.visiting = false;
        // (update 303, the owner: "unit positions should always save on a map") where the look at the sector left
        // this player's vehicles, ordered for both machines (the look ran on this one alone), before the visit ends
        if (BattleMap* vm = VisitMap())
        {
            std::vector<int32_t> ids;
            auto flush = [&] { if (!ids.empty()) n.pending.push_back(game::Command{ game::MapPlaces, 0, std::exchange(ids, {}), {} }); };
            for (const BattleMap::UnitHealth& h : vm->UnitHealths())
            {
                if (!h.vehicle) continue;
                int32_t x, y;
                std::memcpy(&x, &h.x, 4);
                std::memcpy(&y, &h.y, 4);
                ids.insert(ids.end(), { h.ref, h.slot, x, y });
                // (round 628) and where it was still going: the slot as -1 - slot, after its place
                if (h.goal)
                {
                    std::memcpy(&x, &h.gx, 4);
                    std::memcpy(&y, &h.gy, 4);
                    ids.insert(ids.end(), { h.ref, -1 - h.slot, x, y });
                }
                if (ids.size() >= 240) flush();
            }
            flush();
        }
        n.pending.push_back(game::Command{ game::MatchVisit, 0, {}, { 0 } });
        n.saveAfterVisit = true;
        battleMap.reset();
        sound.FadeOutAll(30);
        if (battleMusicTimer >= 0) music.Stop();
        battleMusicTimer = -1;
        ResetCdPosition();
        inBattle = false;
        warAmbient = clockSound = 0;
        clockSpeed = -1;
        musicTimer = 30;
        if (warMap)
        {
            static_cast<WarMap*>(warMap.get())->ClearBattleSector();
            std::unique_ptr<Screen> keep = std::move(warMap);
            Show(std::move(keep));
        }
        SDL_Log("Network match: back on the war map");
    }

    // ---- what's shown over the game: the wait, the pause, the question, the notes, the chat line ----

    void FrontEnd::DrawNetOverlay(Canvas& canvas) const
    {
        if ((!netMatch || !netMatch->playing) && demoLines.empty()) return;
        std::vector<std::string> lines = demoLines;     // (round 400: the demo battle's lines)
        if (netMatch && netMatch->playing)
        {
        const NetMatch& n = *netMatch;
        if (n.waiting) lines.push_back(MpText(enginetext::MpWaitingPlayer));
        if (n.match && n.match->Paused())
            lines.push_back(MpText(screen && screen->Id() == WarMap::Id && !n.match->AnyVisiting() ? enginetext::MpPausedToBuild : enginetext::MpPaused));
        if (n.match && n.step && !n.questionInBox)
            if (auto q = n.match->AskedOf(n.step->LocalPlayer()); q && n.answered != q->since) lines.push_back(QuestionText(*q, true));
        if (n.match && n.step && n.match->Visiting(1 - n.step->LocalPlayer())) lines.push_back(MpText(enginetext::MpOtherVisiting));
        for (const NetMatch::Note& note : n.notes) lines.push_back(note.text);
        if (n.chatting) lines.push_back(Format(MpText(enginetext::MpSay), n.chatLine + "_"));
        }
        const Font* font = res.GetFont(0x6F);
        if (!font || lines.empty()) return;
        const uint32_t fill = res.Human() ? 0xC0C0C0 : 0;
        const uint32_t outline = res.Human() ? 0 : 0x30AA10;
        // (update 306, the agents' pilot: the "Paused" line ran into the calendar and over the messages) each note
        // wrapped to the room between them, under the war map's message lines
        int y = 6;
        if (const WarMap* map = ActiveWarMap(); map && screen && screen.get() == static_cast<const Screen*>(map)) y = std::max(y, map->MessageBottom() + 2);
        const int room = std::max(200, canvas.Width() - 2 * 140);
        std::vector<std::string> wrapped;
        for (const std::string& line : lines)
        {
            if (font->Measure(line) + 8 <= room) { wrapped.push_back(line); continue; }
            std::string cur;
            size_t at = 0;
            while (at < line.size())
            {
                size_t sp = line.find(' ', at);
                const std::string word = line.substr(at, sp == std::string::npos ? std::string::npos : sp - at);
                const std::string next = cur.empty() ? word : cur + " " + word;
                if (!cur.empty() && font->Measure(next) + 8 > room) { wrapped.push_back(cur); cur = word; }
                else cur = next;
                if (sp == std::string::npos) break;
                at = sp + 1;
            }
            if (!cur.empty()) wrapped.push_back(cur);
        }
        for (const std::string& line : wrapped)
        {
            const int w = font->Measure(line) + 8, h = font->Height() + 4;
            const Rect box{ (canvas.Width() - w) / 2, y, w, h };
            uint32_t* out = canvas.Pixels();
            for (int py = std::max(0, box.y); py < std::min(canvas.Height(), box.y + box.h); py++)
                for (int px = std::max(0, box.x); px < std::min(canvas.Width(), box.x + box.w); px++)
                {
                    const bool edge = px == box.x || py == box.y || px == box.x + box.w - 1 || py == box.y + box.h - 1;
                    out[size_t(py) * size_t(canvas.Width()) + size_t(px)] = edge ? outline : fill;
                }
            canvas.DrawString(0x6F, line, box, TextCentreX | TextCentreY);
            y += h + 2;
        }
    }

    // The keys a match takes first: the question's Y and N, and the chat line (Enter opens it on a map, Enter
    // sends it, Escape drops it)
    bool FrontEnd::NetKey(int key)
    {
        if (!netMatch || !netMatch->playing || !netMatch->step) return false;
        NetMatch& n = *netMatch;
        if (n.chatting)
        {
            if (key == int(SDLK_RETURN) || key == int(SDLK_KP_ENTER))
            {
                if (!n.chatLine.empty()) { n.session->SendChat(n.chatLine); NetNote(n.chatLine); }
                n.chatting = false;
                n.chatLine.clear();
            }
            else if (key == int(SDLK_ESCAPE)) { n.chatting = false; n.chatLine.clear(); }
            else if (key == int(SDLK_BACKSPACE) && !n.chatLine.empty()) n.chatLine.pop_back();
            return true;
        }
        if (n.match)
            if (auto q = n.match->AskedOf(n.step->LocalPlayer()); q && n.answered != q->since && !n.questionInBox)
                // (update 285) the question shown as a line (a menu or another box up): Y accepts, N or Escape declines
                if (key == int(SDLK_Y) || key == int(SDLK_N) || key == int(SDLK_ESCAPE))
                {
                    n.pending.push_back(game::Command{ game::MatchAnswer, 0, {}, { q->kind, key == int(SDLK_Y) ? 1 : 0 } });
                    n.answered = q->since;
                    return true;
                }
        // (update 292) P pauses or resumes too (by the pause option): many keyboards have no Pause key
        if (key == int(SDLK_P) && screen && (screen->Id() == WarMap::Id || screen->Id() == BattleMap::Id)) { RequestMatchPause(); return true; }
        const bool onMap = screen && ((screen->Id() == WarMap::Id && !static_cast<WarMap*>(screen.get())->BoxShowing()) ||
                                      (screen->Id() == BattleMap::Id && !static_cast<BattleMap*>(screen.get())->BoxShowing()));
        if (onMap && (key == int(SDLK_RETURN) || key == int(SDLK_KP_ENTER))) { n.chatting = true; return true; }
        return false;
    }

    bool FrontEnd::NetText(const char* utf8)
    {
        if (!netMatch || !netMatch->chatting) return false;
        for (const char* c = utf8; *c; c++)
            if (static_cast<unsigned char>(*c) >= 32 && netMatch->chatLine.size() < 80) netMatch->chatLine += *c;
        return true;
    }

    std::string FrontEnd::AgentState() const
    {
        std::string out;
        char line[256];
        std::snprintf(line, sizeof line, "screen: 0x%X\nside: %s\n", CurrentScreen(), res.Human() ? "Humans" : "Martians");
        out += line;
        if (netMatch)
        {
            const NetMatch& n = *netMatch;
            std::snprintf(line, sizeof line, "match: %s, %s, stage %u (%s), %u ticks run%s%s%s\n", n.host ? "hosting" : "joined",
                          n.playing ? "playing" : "not playing yet", n.stage, n.live == 1 ? "war map" : n.live == 2 ? "battle" : "between stages", n.ticksRun,
                          n.match && n.match->Paused() ? ", paused" : "", n.visiting ? ", you are visiting a sector" : "",
                          n.match && n.match->AnyVisiting() && !n.visiting ? ", the other player is visiting" : "");
            out += line;
            // (update 299) every note since the last turn: the shown ones go by the screen's updates, which race on
            // while a game waits for the other's turn
            for (const std::string& note : agentNotes) out += "note: " + note + "\n";
            agentNotes.clear();
            if (n.match && n.step)
                if (auto q = n.match->AskedOf(n.step->LocalPlayer()); q && n.answered != q->since)
                    out += "question from the other player: \"" + QuestionText(*q, false) + "\" (Enter or Y accepts, Escape or N declines)\n";
        }
        if (screen && screen->Id() == BattleMap::Id)
        {
            out += static_cast<const BattleMap*>(screen.get())->AgentSummary();
            if (const WarMap* map = ActiveWarMap()) out += map->AgentBuildList();
        }
        else if (const WarMap* map = ActiveWarMap(); map && screen && screen.get() == static_cast<const Screen*>(map)) out += map->AgentSummary();
        // a menu's (or any screen's) buttons
        if (screen) out += screen->AgentButtons();
        return out;
    }
}
