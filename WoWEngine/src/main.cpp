// WoW Engine - an SDL3 rebuild of the engine from Jeff Wayne's 'The War Of The Worlds' (Rage Software, 1998).
// Needs the original game files, which the installer copies from the two discs.
#include "Version.h"
#include "core/EngineText.h"
#include "core/Hooks.h"
#include "core/SaveBlocks.h"
#include "core/SaveSort.h"
#include "core/StateBrowser.h"
#include <fstream>
#include "core/SaveFile.h"
#include "core/Skirmish.h"
#include "warmap/Generate.h"
#include "warmap/DrawScript.h"
#include "core/InputNames.h"
#include "core/SettingsTable.h"
#include "platform/Launch.h"
#include "core/Bmp.h"
#include "core/GameFiles.h"
#include "core/Vfs.h"
#include "frontend/Canvas.h"
#include "core/Random.h"
#include "core/Crumb.h"
#include "core/Playback.h"
#include "platform/Discord.h"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <iterator>
#include "frontend/FrontEnd.h"
#include "frontend/SidesPreview.h"
#include "frontend/Resources.h"
#include "frontend/Settings.h"
#include "platform/Video.h"

// IniStore.h is shared with the patch DLLs (WoWPatches/Common), so the engine reads the same WoWRevived.ini.
// It includes <windows.h> on Windows, so keep that header's macros to a minimum.
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#endif
#include "IniStore.h"

#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <dbghelp.h>
#else
#include <csignal>
#endif

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <atomic>
#include <chrono>
#include <exception>
#include <thread>
#include <filesystem>
#include <memory>
#include <string>
#include <vector>

namespace fs = std::filesystem;

namespace
{
    constexpr int GameWidth = 640;
    constexpr int GameHeight = 480;
    // the timer's period (0x401CAA-0x401CBD): 1000 / "Game Frequency" ms in whole numbers, 33 ms at 30
    uint64_t TickNs = 33'000'000ull;
    constexpr int WaitKey = -100'000'000; // a "wait:n" in the screenshot keys, less n
    constexpr int SleepKey = -200'000'000;   // (round 543) "sleep:n": updates for n ms of wall time (an earth made on its thread), less n
    constexpr int NetTickKey = -300'000'000; // (update 282) "nett:n": updates until a network match has run n ticks, less n
    constexpr int MoveKey = -50'000'000;  // a "move:x:y", less x << 12 | y
    constexpr int DownKey = -60'000'000;  // "down:x:y"
    constexpr int UpKey = -70'000'000;    // "up:x:y"
    constexpr int RightDownKey = -80'000'000; // "rdown:x:y", the right button
    constexpr int TextKey = -40'000'000;      // (update 300) a character of "=text" only typed (spaces, capitals, punctuation), less it
    constexpr int HoldMark = -30'000'000;     // (round 633) "hold:name", the next key pressed and kept down; "let:name" let go
    constexpr int LetMark = -31'000'000;
    constexpr int RightUpKey = -90'000'000;   // "rup:x:y" // "Game Frequency" defaults to 30 updates a second

    // Command line: [game folder] [--human | --martian] [--open command] [--screenshot file.bmp [keys]]
    // --human / --martian pick the side (WoWLauncher passes one); without either it's Human.
    // --open starts on the screen a menu command opens (0x8E Game Options, 0x6E Save Game...).
    // --ticks N runs N game updates (30 a second) after the keys, before the screenshot.
    // --mouse x,y moves the mouse there first (game coordinates), for screenshots of the cursor and highlights.
    // --frames <folder> saves the picture after every update of a --screenshot run, as numbered BMPs (for videos).
    // --screenshot presses the comma separated keys (up, down, enter, escape, f1-f9, 0-9, click:x:y, move:x:y, down:x:y, up:x:y, rdown:x:y, rup:x:y, wait:n updates), saves the frame and exits.
    struct Options
    {
        fs::path gameFolder;
        fs::path screenshot;
        std::vector<int> keys;
        int open = 0;
        int openParam = 0;   // --load: the slot
        int then = 0;        // --then: a command after the ticks (before the screenshot)
        int thenTicks = 10;  // --then-ticks: the updates run after it (update 344: a mode started from a mode, played)
        int ticks = 0;
        int mouseX = -1, mouseY = -1;
        int side = -1; // 1 Human, 0 Martian, -1 not given
        bool record = false, playback = false;  // --record / --playback: the game's playback recordings (core/Playback.h)
        bool noLoose = false;                   // --no-loose: the engine's own DAT and MAPS files aren't used (the game's files only)
        fs::path frames;                        // --frames <folder>: with --screenshot, every update's picture saved there
        fs::path checksums;                     // --checksums <file>: each update's map state checksum (docs/NETWORK.md N0.7)
        std::optional<fs::path> makeIcons;       // (round 512) --make-icons [folder]: icons for the types with none
        fs::path sidesPreview;                  // (round 361) --sides-preview <folder>: the war map with many sides' colours
        std::vector<std::string> mods;          // (round 367) --mod <folder>, any number: these mods for this run, in place of the menu's
        // (update 282, docs/NETWORK.md N7.2) a network match from the command line: hosted on a port (direct), or
        // joined at an address (the host's match taken without the question), for the two-process test
        int hostMatch = 0;
        std::string joinMatch;
        std::string matchPassword;      // (round 624) --match-password: the host's, or the one typed to join
        // (update 298, docs/PLAYTEST.md) headless play in turns, by an agent: each turn's picture and state written
        // to the folder (step-NNNN.png, step-NNNN.txt), then its keys read from keys-NNNN.txt; the game runs on
        // agentStep updates after each turn's keys (in a match, until the match has run that many more ticks)
        fs::path agent;
        int agentStep = 30;
        std::string skirmish;                   // --skirmish "<settings line>"
        fs::path replay;                        // --replay <record>: a skirmish record played back (update 324)
        bool verify = false;                    // --verify: headless, exit 0 if every checksum agrees, 1 if not, 2 if unplayable
        int arena = 0;                          // --arena <ticks>: the skirmish played by the AI on both sides (update 329)
        int arenaDepth[2] = { 0, 0 };           // --arena-depth a,b: each side's AI depth (update 341)
    };

    // (update 316, docs/HOOKS.md) the hooks' commands, answered before anything starts and without the game's files:
    // --hooks (this build's manifest), --check-save <file>, --padmap <file>, --export-canonical <file> <out>,
    // --expand-canonical <content> <padmap> <out>, --check-manifest <file>. -1 when the arguments are none of them.
    std::vector<uint8_t> ReadAllBytes(const fs::path& p, bool* ok = nullptr)
    {
        std::ifstream in(p, std::ios::binary);
        if (ok) *ok = bool(in) && fs::is_regular_file(p);
        return std::vector<uint8_t>((std::istreambuf_iterator<char>(in)), {});
    }
    bool WriteAllBytes(const fs::path& p, const std::vector<uint8_t>& b)
    {
        std::ofstream out(p, std::ios::binary);
        out.write(reinterpret_cast<const char*>(b.data()), std::streamsize(b.size()));
        return bool(out);
    }
    wow::hooks::PadMap MapFor(const fs::path& p, const std::vector<uint8_t>& b)
    {
        const std::string name = p.filename().string();
        return b.size() >= 4 && std::memcmp(b.data(), "KAT!", 4) == 0 ? wow::hooks::MapKat(name, b) : wow::hooks::MapSave(name, b);
    }
    int RunHooksCommand(int argc, char** argv)
    {
        if (argc < 2) return -1;
        const std::string cmd = argv[1];
        const wow::hooks::Manifest ours = wow::hooks::CurrentManifest(WOWENGINE_VERSION, WOWENGINE_UPDATE);
        if (cmd == "--hooks") { std::fputs(ours.Text().c_str(), stdout); return 0; }
        // (update 324, wave 1) a command without its files, or a file that can't be read, says so (exit 3)
        static const std::pair<const char*, int> needs[] = { { "--check-save", 3 }, { "--convert-save", 4 }, { "--padmap", 3 }, { "--export-canonical", 4 },
                                                             { "--expand-canonical", 5 }, { "--check-manifest", 3 } };
        for (const auto& [name, n] : needs)
        {
            if (cmd != name) continue;
            if (argc < n) { std::printf("%s: missing its file name(s) (docs/HOOKS.md)\n", name); return 3; }
            const int inputs = cmd == "--expand-canonical" ? 2 : 1;
            for (int i = 2; i < 2 + inputs; i++)
            {
                bool ok = false;
                ReadAllBytes(argv[i], &ok);
                if (!ok) { std::printf("%s: can't read %s\n", name, argv[i]); return 3; }
            }
        }
        // (round 518, V034-PLAN.md 2.15) --scan-saves <folder> [--fix]: every save in a folder, what it is and what's
        // wrong with it, sorted by game, campaign, earth and date; --fix puts right what can be and writes each in the
        // current form, the old kept beside it (<save>.old)
        // (round 520, V034-PLAN.md 2.11) --state <save> [filter]: every value of the game in the save, where it's kept
        // and what moves it; --state <save> --set path=value ... --out <file>: values set, written to <file> (never over
        // the save itself)
        if (cmd == "--state" && argc >= 3)
        {
            const std::vector<uint8_t> b = ReadAllBytes(argv[2]);
            wow::SaveFile save;
            try { save = wow::SaveFile::Parse(b); }
            catch (const std::exception& e) { std::printf("--state: %s: %s\n", argv[2], e.what()); return 3; }
            std::vector<std::pair<std::string, std::string>> sets;
            std::string out, filter;
            for (int i = 3; i < argc; i++)
            {
                const std::string a = argv[i];
                if (a == "--set" && i + 1 < argc)
                {
                    const std::string kv = argv[++i];
                    const size_t eq = kv.find('=');
                    if (eq == std::string::npos) { std::printf("--state: --set wants path=value\n"); return 3; }
                    sets.push_back({ kv.substr(0, eq), kv.substr(eq + 1) });
                }
                else if (a == "--out" && i + 1 < argc) out = argv[++i];
                else filter = a;
            }
            if (!sets.empty())
            {
                if (out.empty()) { std::printf("--state: --set needs --out <file> (the save itself is never written over)\n"); return 3; }
                if (std::filesystem::exists(out)) { std::printf("--state: %s is there already\n", out.c_str()); return 3; }
                for (const auto& [path, value] : sets)
                    if (const std::string why = wow::SetStateValue(save, path, value); !why.empty())
                    { std::printf("%s: %s\n", path.c_str(), why.c_str()); return 1; }
                const std::vector<uint8_t> bytes = save.Write();
                std::ofstream o(out, std::ios::binary);
                o.write(reinterpret_cast<const char*>(bytes.data()), std::streamsize(bytes.size()));
                std::printf("%zu value(s) set, written to %s\n", sets.size(), out.c_str());
                return 0;
            }
            for (const wow::StateValue& v : wow::StateValues(save))
            {
                if (!filter.empty() && v.path.find(filter) == std::string::npos) continue;
                std::printf("%-40s %-12s %s  [%s]%s\n", v.path.c_str(), v.value.c_str(), v.editable ? "set" : "kept", v.where.c_str(),
                    v.rule.empty() ? "" : ("  " + v.rule).c_str());
            }
            return 0;
        }
        if (cmd == "--scan-saves" && argc >= 3)
        {
            if (!std::filesystem::is_directory(argv[2])) { std::printf("--scan-saves: %s isn't a folder\n", argv[2]); return 3; }
            const bool fix = argc >= 4 && std::string(argv[3]) == "--fix";
            std::vector<std::string> log;
            const auto saves = wow::ScanSaves(argv[2], fix, log);
            std::string group;
            for (const wow::SaveIdentity& s : saves)
            {
                const std::string g = s.game + " / " + s.campaign + " / " + s.earth;
                if (g != group) { std::printf("%s\n", g.c_str()); group = g; }
                std::printf("  %-18s %02d/%02d/%04d  %-8s %s%s\n", s.file.c_str(), s.day, s.month, s.year, s.side.c_str(), s.name.c_str(),
                    s.upToDate ? "" : "  (an older form)");
                for (const std::string& f : s.fixable) std::printf("    fixable: %s\n", f.c_str());
                for (const std::string& n : s.notes) std::printf("    note: %s\n", n.c_str());
            }
            for (const std::string& l : log) std::printf("%s\n", l.c_str());
            std::printf("%zu saves\n", saves.size());
            return 0;
        }
        if (cmd == "--check-save" && argc >= 3)
        {
            const std::vector<uint8_t> b = ReadAllBytes(argv[2]);
            const wow::hooks::SaveCheck c = wow::hooks::CheckSave(argv[2], b);
            std::printf("%s: %s\n  %s\n", argv[2], wow::hooks::VerdictName(c.verdict), c.reason.c_str());
            if (!c.renameTo.empty()) std::printf("  rename to: %s\n", c.renameTo.c_str());
            for (const std::string& w : c.cautions) std::printf("  caution: %s\n", w.c_str());
            // (round 517, V034-PLAN.md 2.16) each block's version: the width its largest count needs
            try
            {
                const wow::SaveFile save = wow::SaveFile::Parse(b);
                std::printf("  blocks: %s\n", wow::SaveBlocksLine(wow::SaveBlocks(save)).c_str());
            }
            catch (...) {}
            // (update 327, docs/SAVES.md) each target game, as the launchers would ask it
            if (c.verdict != wow::hooks::Verdict::NotASave)
            {
                const auto o = wow::hooks::ConvertForOriginal(argv[2], b);
                std::printf("  for WoW.exe and WoW_patched.exe: %s\n", c.verdict == wow::hooks::Verdict::Original ? "loads as it is"
                            : o.ok ? ("--convert-save makes it " + o.name).c_str() : "no");
                std::printf("  for WoWEngine: loads as it is\n");
            }
            return c.verdict == wow::hooks::Verdict::NotASave ? 1 : 0;
        }
        // (update 327, docs/SAVES.md) --convert-save <save> <out> [--slot n]: the save in the original's form, written
        // to <out> (a folder: under the name the original loads it by); never over a file that's there
        if (cmd == "--convert-save" && argc >= 4)
        {
            const std::vector<uint8_t> b = ReadAllBytes(argv[2]);
            int slot = 0, most = 5;
            for (int i = 4; i + 1 < argc; i++)
            {
                if (std::string(argv[i]) == "--slot") slot = std::atoi(argv[i + 1]);
                // (round 386) the most units to a group for the original (5 its own most; 0 leaves groups as they are)
                if (std::string(argv[i]) == "--group-most") most = std::max(0, std::atoi(argv[i + 1]));
            }
            const auto o = wow::hooks::ConvertForOriginal(argv[2], b, slot, most);
            if (!o.ok) { std::printf("%s: not made for the original: %s\n", argv[2], o.reason.c_str()); return 1; }
            fs::path out = argv[3];
            if (fs::is_directory(out)) out /= o.name;
            if (fs::exists(out)) { std::printf("%s: %s is already there: not written over\n", argv[2], out.string().c_str()); return 1; }
            if (!WriteAllBytes(out, o.bytes)) { std::printf("%s: couldn't write %s\n", argv[2], out.string().c_str()); return 1; }
            std::printf("%s: written as %s (%s)\n", argv[2], out.string().c_str(), o.reason.c_str());
            for (const std::string& w : o.cautions) std::printf("  caution: %s\n", w.c_str());
            return 0;
        }
        // (round 455, V034-PLAN.md 1.11) --draw-script <script> <out.png> ["<seed line>"]: a drawing script run on the
        // earth a seed line makes (a made earth of 12 sectors without one), the drawing written as a picture in the
        // drawing's colours (one a drawn earth reads: MULTIVERSE.md "Drawing scripts"); exit 0 when every line ran, 1
        // when one didn't (its numbers printed), 3 when the script can't be read or the picture written
        if (cmd == "--draw-script")
        {
            if (argc < 4) { std::printf("--draw-script <script> <out.png> [\"<seed line>\"]\n%s", wow::warmap::draw::ScriptWords()); return 3; }
            bool ok = false;
            const std::vector<uint8_t> text = ReadAllBytes(argv[2], &ok);
            if (!ok) { std::printf("--draw-script: can't read %s\n", argv[2]); return 3; }
            auto parsed = wow::skirmish::Parse(argc >= 5 ? argv[4] : "v3 seed=1 kind=multiverse sectors=12");
            if (!parsed || !parsed->Multiverse()) { std::printf("--draw-script: not a Multiverse earth's line\n"); return 3; }
            wow::skirmish::Settings t = *parsed;
            if (t.sectors < 0) t.sectors = 12;
            const auto g = wow::warmap::GenerateEarth(wow::warmap::EarthOf(t));
            wow::warmap::draw::Picture pic;
            pic.w = g->width; pic.h = g->height;
            pic.labels.assign(size_t(pic.w) * size_t(pic.h), 0);
            for (size_t i = 0; i < pic.labels.size() && i < g->labels.size(); i++) pic.labels[i] = g->labels[i] <= wow::warmap::draw::MostSectors ? g->labels[i] : 0;
            pic.homes = { uint8_t(std::clamp(g->humanHome, 0, wow::warmap::SectorCapacity)), uint8_t(std::clamp(g->martianHome, 0, wow::warmap::SectorCapacity)) };
            const auto r = wow::warmap::draw::RunScript(pic, std::string(text.begin(), text.end()), t.seed ? uint32_t(t.seed) : 1u);
            std::vector<uint32_t> px(pic.labels.size());
            for (size_t i = 0; i < px.size(); i++) px[i] = wow::warmap::DrawnColour(pic.labels[i]);
            wow::WritePng(argv[3], px.data(), pic.w, pic.h);
            if (!fs::exists(argv[3])) { std::printf("--draw-script: couldn't write %s\n", argv[3]); return 3; }
            std::printf("%s: %d lines run, %d sectors, homes %d:%d; written %s (%d x %d)\n", argv[2], r.run, pic.Count(), pic.homes[0], pic.homes[1], argv[3], pic.w, pic.h);
            for (int b : r.bad) std::printf("  line %d not understood or couldn't be done\n", b);
            return r.bad.empty() ? 0 : 1;
        }
        if (cmd == "--padmap" && argc >= 3)
        {
            const std::vector<uint8_t> b = ReadAllBytes(argv[2]);
            const wow::hooks::PadMap m = MapFor(argv[2], b);
            std::fputs(m.Text().c_str(), stdout);
            std::fprintf(stderr, "%zu of %zu bytes are padding\n", m.Padding(), b.size());
            return 0;
        }
        if (cmd == "--export-canonical" && argc >= 4)
        {
            const std::vector<uint8_t> b = ReadAllBytes(argv[2]);
            const wow::hooks::PadMap m = MapFor(argv[2], b);
            const std::string text = m.Text();
            const bool ok = WriteAllBytes(argv[3], wow::hooks::Trim(b, m)) &&
                            WriteAllBytes(fs::path(argv[3]).string() + ".padmap", std::vector<uint8_t>(text.begin(), text.end()));
            if (ok) std::printf("%s: %zu bytes, %zu of them padding: content and map written\n", argv[2], b.size(), m.Padding());
            else std::printf("%s: couldn't write %s or its .padmap\n", argv[2], argv[3]);
            return ok ? 0 : 1;
        }
        if (cmd == "--expand-canonical" && argc >= 5)
        {
            const std::vector<uint8_t> content = ReadAllBytes(argv[2]), mapBytes = ReadAllBytes(argv[3]);
            const auto m = wow::hooks::PadMap::Parse(std::string(mapBytes.begin(), mapBytes.end()));
            const auto back = m ? wow::hooks::Expand(content, *m) : std::nullopt;
            if (!back) { std::printf("the content and its map don't make the file back (wrong pair, or changed)\n"); return 1; }
            return WriteAllBytes(argv[4], *back) ? 0 : 1;
        }
        if (cmd == "--check-manifest" && argc >= 3)
        {
            const std::vector<uint8_t> b = ReadAllBytes(argv[2]);
            const auto theirs = wow::hooks::Manifest::Parse(std::string(b.begin(), b.end()));
            if (!theirs) { std::printf("not a manifest\n"); return 1; }
            const auto why = wow::hooks::Beyond(*theirs, ours);
            if (why.empty()) std::printf("within this build (update %d)\n", WOWENGINE_UPDATE);
            for (const std::string& w : why) std::printf("beyond this build: %s\n", w.c_str());
            return why.empty() ? 0 : 2;
        }
        return -1;
    }

    // The script's keys (--screenshot's list, an agent's turn): comma separated, newlines taken as commas. The
    // words not understood are kept for the agent's next state file (update 299: "click:313,211" read as two keys)
    std::vector<std::string> unknownKeys;
    std::vector<int> ParseKeys(std::string text)
    {
        for (char& c : text) if (c == '\n' || c == '\r') c = ',';
        std::vector<int> keys;
        size_t start = 0;
        while (start <= text.size())
        {
            size_t end = text.find(',', start);
            std::string k = text.substr(start, end == std::string::npos ? std::string::npos : end - start);
            while (!k.empty() && (k.front() == ' ' || k.front() == '\t')) k.erase(k.begin());
            while (!k.empty() && (k.back() == ' ' || k.back() == '\t')) k.pop_back();
            if (k == "up") keys.push_back(SDLK_UP);
            else if (k == "down") keys.push_back(SDLK_DOWN);
            else if (k == "enter") keys.push_back(SDLK_RETURN);
            else if (k == "escape") keys.push_back(SDLK_ESCAPE);
            else if (k == "left") keys.push_back(SDLK_LEFT);
            else if (k == "right") keys.push_back(SDLK_RIGHT);
            else if (k == "backspace") keys.push_back(SDLK_BACKSPACE);
            else if (k == "insert") keys.push_back(SDLK_INSERT);          // (update 353, the editor's battle map keys)
            else if (k == "delete") keys.push_back(SDLK_DELETE);
            else if (k == "home") keys.push_back(SDLK_HOME);
            else if (k == "plus") keys.push_back(SDLK_EQUALS);
            else if (k == "minus") keys.push_back(SDLK_MINUS);
            // shift / ctrl hold that key for the steps after it, nomods lets go
            else if (k == "shift") keys.push_back(SDLK_LSHIFT);
            else if (k == "ctrl") keys.push_back(SDLK_LCTRL);
            else if (k == "nomods") keys.push_back(SDLK_LALT);
            else if (k == "ctrlshift") keys.push_back(SDLK_RCTRL);     // (round 461) both held
            else if (k == "comma") keys.push_back(SDLK_COMMA);
            else if (k == "pause") keys.push_back(SDLK_PAUSE);   // (update 283: a network match's pause)
            else if (k == "period") keys.push_back(SDLK_PERIOD);
            else if (k == "space") keys.push_back(SDLK_SPACE);         // (update 298, for the agents)
            else if (k == "tab") keys.push_back(SDLK_TAB);
            else if (k == "wheelup") keys.push_back(int(SDLK_F24));     // (round 455) the mouse wheel, a step up or down
            else if (k == "wheeldown") keys.push_back(int(SDLK_F23));
            else if (k == "pageup") keys.push_back(SDLK_PAGEUP);
            else if (k == "pagedown") keys.push_back(SDLK_PAGEDOWN);
            else if (k.size() == 2 && k[0] == 'f' && k[1] >= '1' && k[1] <= '9') keys.push_back(int(SDLK_F1) + (k[1] - '1'));
            else if (k == "f10" || k == "f11" || k == "f12") keys.push_back(int(SDLK_F10) + (k[2] - '0'));     // (round 491)
            else if (k.size() == 1 && k[0] >= '0' && k[0] <= '9') keys.push_back(int(SDLK_0) + (k[0] - '0'));
            else if (k.size() == 1 && k[0] >= 'a' && k[0] <= 'z') keys.push_back(int(SDLK_A) + (k[0] - 'a'));   // (update 282)
            else if (k == "click") keys.push_back(-1); // a left click where --mouse put the mouse
            else if (k.rfind("hold:", 0) == 0 || k.rfind("let:", 0) == 0)   // (round 633) a key by SDL's name held, or let go
            {
                const bool hold = k[0] == 'h';
                const int code = wow::input::KeyFromName(k.substr(hold ? 5 : 4));
                if (code) { keys.push_back(hold ? HoldMark : LetMark); keys.push_back(code); }
                else unknownKeys.push_back(k);
            }
            else if (k.rfind("nett:", 0) == 0)   // nett:n: on until the network match has run n ticks
                keys.push_back(NetTickKey - std::max(0, std::atoi(k.c_str() + 5)));
            else if (k == "netwait")             // until the network match is playing
                keys.push_back(NetTickKey);
            else if (k.rfind("sleep:", 0) == 0)  // sleep:n updates for n milliseconds (work on other threads finishing)
                keys.push_back(SleepKey - std::clamp(std::atoi(k.c_str() + 6), 0, 50'000'000));
            else if (k.rfind("wait:", 0) == 0)   // wait:n runs n updates
                keys.push_back(WaitKey - std::max(0, std::atoi(k.c_str() + 5)));
            else if (k.rfind("move:", 0) == 0 || k.rfind("down:", 0) == 0 || k.rfind("up:", 0) == 0 ||
                     k.rfind("rdown:", 0) == 0 || k.rfind("rup:", 0) == 0)
            {
                // move:x:y moves the mouse there; down:x:y and up:x:y press and let go the left button there
                size_t at = k.find(':') + 1;
                int mx = std::atoi(k.c_str() + at), my = 0;
                if (auto colon = k.find(':', at); colon != std::string::npos) my = std::atoi(k.c_str() + colon + 1);
                int base = k[0] == 'm' ? MoveKey : k[0] == 'd' ? DownKey : k[0] == 'u' ? UpKey : k[1] == 'd' ? RightDownKey : RightUpKey;
                keys.push_back(base - (mx << 12 | my));
            }
            else if (k.rfind("click:", 0) == 0)   // click:x:y clicks there
            {
                int cx = std::atoi(k.c_str() + 6), cy = 0;
                if (auto colon = k.find(':', 6); colon != std::string::npos) cy = std::atoi(k.c_str() + colon + 1);
                keys.push_back(-2 - (cx << 12 | cy)); // packed into a negative "key"
            }
            else if (k.size() > 1 && k[0] == '=') // =text types the letters
                for (char c : k.substr(1))
                {
                    if (c >= 'a' && c <= 'z') keys.push_back(int(SDLK_A + (c - 'a')));
                    else if (c >= '0' && c <= '9') keys.push_back(int(SDLK_0 + (c - '0')));    // (and digits, update 280)
                    else if (c >= 32 && c < 127) keys.push_back(TextKey - int(uint8_t(c)));     // (the rest typed only, update 300)
                }
            else if (!k.empty()) unknownKeys.push_back(k);
            if (end == std::string::npos) break;
            start = end + 1;
        }
        return keys;
    }

    Options ParseOptions(int argc, char** argv)
    {
        Options o;
        for (int i = 1; i < argc; i++)
        {
            std::string arg = argv[i];
            if (arg == "--human") o.side = 1;
            else if (arg == "--martian") o.side = 0;
            else if (arg == "--open" && i + 1 < argc) o.open = int(std::strtol(argv[++i], nullptr, 0));
            // (round 425, the owner: "every avenue should lead somewhere") the editors by name, so WoWViewer, a
            // shortcut or a script can go straight to them: the earth editor (and its war map and battle map editors
            // from there), and the save editor
            else if (arg == "--earth-editor" || arg == "--map-editor") o.open = 0x9054;
            else if (arg == "--save-editor") o.open = 0x9028;
            // (update 316, docs/SKIRMISH.md) a skirmish from its settings line, started at once
            else if (arg == "--skirmish" && i + 1 < argc) { o.skirmish = argv[++i]; o.open = 0x902A; }   // (0x902A: the command line chose its numbers, no warning)
            // (update 324, docs/SKIRMISH.md "Checking a record") a record played back from a file; --verify checks it
            else if (arg == "--replay" && i + 1 < argc) { o.replay = argv[++i]; o.open = 0x9025; }
            else if (arg == "--verify") o.verify = true;
            else if (arg == "--arena" && i + 1 < argc) o.arena = std::max(1, std::atoi(argv[++i]));
            else if (arg == "--arena-depth" && i + 1 < argc)        // (update 341) "a,b": each side's AI depth
            {
                const std::string v = argv[++i];
                o.arenaDepth[0] = std::atoi(v.c_str());
                if (auto c = v.find(','); c != std::string::npos) o.arenaDepth[1] = std::atoi(v.c_str() + c + 1);
            }
            else if (arg == "--ticks" && i + 1 < argc) o.ticks = std::atoi(argv[++i]);
            else if (arg == "--record") o.record = true;
            else if (arg == "--no-loose") o.noLoose = true;
            else if (arg == "--frames" && i + 1 < argc) o.frames = argv[++i];
            else if (arg == "--checksums" && i + 1 < argc) o.checksums = argv[++i];
            else if (arg == "--sides-preview" && i + 1 < argc) o.sidesPreview = argv[++i];
            else if (arg == "--make-icons") o.makeIcons = i + 1 < argc && argv[i + 1][0] != '-' ? fs::path(argv[++i]) : fs::path();
            else if (arg == "--mod" && i + 1 < argc) o.mods.push_back(argv[++i]);
            // (--host-match relay: through the relay [Multiplayer] "Relay server" names)
            else if (arg == "--host-match") o.hostMatch = i + 1 < argc && argv[i + 1][0] != '-' ? (std::string(argv[++i]) == "relay" ? -1 : std::atoi(argv[i])) : 29898;
            else if (arg == "--join-match" && i + 1 < argc) o.joinMatch = argv[++i];
            else if (arg == "--match-password" && i + 1 < argc) o.matchPassword = argv[++i];
            else if (arg == "--playback") o.playback = true;
            else if (arg == "--load" && i + 1 < argc) { o.open = 0x80B3; o.openParam = std::atoi(argv[++i]); }
            else if (arg == "--then" && i + 1 < argc) o.then = int(std::strtol(argv[++i], nullptr, 0));
            else if (arg == "--then-ticks" && i + 1 < argc) o.thenTicks = std::max(0, std::atoi(argv[++i]));
            else if (arg == "--mouse" && i + 1 < argc)
            {
                std::string at = argv[++i];
                o.mouseX = std::atoi(at.c_str());
                if (auto comma = at.find(','); comma != std::string::npos) o.mouseY = std::atoi(at.c_str() + comma + 1);
            }
            else if (arg == "--agent" && i + 1 < argc) o.agent = argv[++i];
            else if (arg == "--agent-step" && i + 1 < argc) o.agentStep = std::max(0, std::atoi(argv[++i]));
            else if (arg == "--screenshot" && i + 1 < argc)
            {
                o.screenshot = argv[++i];
                if (i + 1 < argc && argv[i + 1][0] != '-')
                {
                    o.keys = ParseKeys(argv[++i]);
                }
            }
            else o.gameFolder = arg;
        }
        if (!o.agent.empty() && o.screenshot.empty()) o.screenshot = o.agent / "last.bmp";   // (headless, as a script)
        return o;
    }

    std::vector<fs::path> CandidateFolders(const Options& options)
    {
        std::vector<fs::path> folders;
        if (!options.gameFolder.empty()) folders.push_back(options.gameFolder);
        std::error_code ec;
        folders.push_back(fs::current_path(ec));
        if (const char* base = SDL_GetBasePath())
        {
            folders.emplace_back(base);
            folders.push_back(fs::path(base) / "game");
        }
        return folders;
    }

    wow::FrontEndSettings ReadSettings(const wow::GameFiles& files)
    {
        wow::FrontEndSettings settings;
        wow::IniStore ini;
        auto path = files.Resolve(wow::IniStore::FileName());
        if (path && ini.Load(path->string()))
        {
            std::string value;
            if (ini.Get(wow::IniStore::RootSection(), "Enable Network Version", value)) settings.networkEnabled = std::atoi(value.c_str()) != 0;
            if (ini.Get(wow::IniStore::RootSection(), "Game Frequency", value)) settings.gameFrequency = std::max(1, std::atoi(value.c_str()));
            if (ini.Get("Colours", "Menu Heading", value)) settings.colours.heading = std::atoi(value.c_str());
            if (ini.Get("Colours", "Menu Items", value)) settings.colours.items = std::atoi(value.c_str());
            if (ini.Get("Colours", "Menu Static Text", value)) settings.colours.staticText = std::atoi(value.c_str());
            if (ini.Get("Colours", "Menu Glow First", value)) settings.colours.glowFirst = std::atoi(value.c_str());
            if (ini.Get("Colours", "Menu Glow Last", value)) settings.colours.glowLast = std::atoi(value.c_str());
            if (ini.Get("Tweak", "Text Line Spacing", value)) settings.colours.lineSpacing = std::atoi(value.c_str());
            if (ini.Get("Colours", "Message Text", value)) settings.colours.messageText = std::atoi(value.c_str());
        }
        return settings;
    }

    void Fail(const std::string& message)
    {
        SDL_Log("%s", message.c_str());
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "WoW Engine", message.c_str(), nullptr);
    }
}

namespace
{
    // Everything SDL_Log says also goes to WoWEngine.log next to the engine (a Windows build has no console to see
    // it in), started afresh each run (the run before's kept as WoWEngine.previous.log).
    std::FILE* logFile = nullptr;
    SDL_LogOutputFunction defaultLog = nullptr;
    void* defaultLogData = nullptr;
    void LogToFile(void* userdata, int category, SDL_LogPriority priority, const char* message)
    {
        if (logFile) { std::fprintf(logFile, "%8.3f %s\n", double(SDL_GetTicks()) / 1000.0, message); std::fflush(logFile); }
        if (defaultLog) defaultLog(defaultLogData, category, priority, message);
        (void)userdata;
    }
    // A fault that isn't a C++ exception (an access violation, a stack overflow, an abort) closes the window with
    // nothing said. These put a line in WoWEngine.log first: what it was, where, and what the engine was doing
    // (wow::crumb), then let the fault go on as it would have.
#ifdef _WIN32
    // The calls that led to a fault (update 258), walked from the fault's registers: each as its module and the offset
    // in it, and with WoWEngine.pdb beside the program (a release has it) the routine's name and its file and line,
    // through DbgHelp (loaded here, not linked). An offset alone needs the same build's .pdb to be read.
    void LogStack(const CONTEXT& start)
    {
#if defined(_M_X64) || defined(__x86_64__)
        HMODULE help = LoadLibraryW(L"dbghelp.dll");
        using InitFn = BOOL(WINAPI*)(HANDLE, PCSTR, BOOL);
        using OptionsFn = DWORD(WINAPI*)(DWORD);
        using FromAddrFn = BOOL(WINAPI*)(HANDLE, DWORD64, PDWORD64, PSYMBOL_INFO);
        using LineFn = BOOL(WINAPI*)(HANDLE, DWORD64, PDWORD, PIMAGEHLP_LINE64);
        const auto symInit = help ? reinterpret_cast<InitFn>(reinterpret_cast<void*>(GetProcAddress(help, "SymInitialize"))) : nullptr;
        const auto symOptions = help ? reinterpret_cast<OptionsFn>(reinterpret_cast<void*>(GetProcAddress(help, "SymSetOptions"))) : nullptr;
        const auto symFrom = help ? reinterpret_cast<FromAddrFn>(reinterpret_cast<void*>(GetProcAddress(help, "SymFromAddr"))) : nullptr;
        const auto symLine = help ? reinterpret_cast<LineFn>(reinterpret_cast<void*>(GetProcAddress(help, "SymGetLineFromAddr64"))) : nullptr;
        const HANDLE process = GetCurrentProcess();
        // the .pdb is looked for beside the program
        char folder[MAX_PATH] = "";
        GetModuleFileNameA(nullptr, folder, MAX_PATH);
        if (char* slash = std::strrchr(folder, '\\')) *slash = 0;
        if (symOptions) symOptions(SYMOPT_UNDNAME | SYMOPT_DEFERRED_LOADS | SYMOPT_LOAD_LINES | SYMOPT_FAIL_CRITICAL_ERRORS);
        const bool names = symInit && symFrom && symInit(process, folder, TRUE);
        std::fprintf(logFile, "CRASH: the calls%s:\n", names ? "" : " (no names: dbghelp.dll can't be used)");
        CONTEXT c = start;
        for (int frame = 0; frame < 40 && c.Rip; frame++)
        {
            const DWORD64 pc = c.Rip;
            HMODULE module = nullptr;
            char path[MAX_PATH] = "?";
            if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                                   reinterpret_cast<LPCSTR>(pc), &module))
                GetModuleFileNameA(module, path, MAX_PATH);
            const char* file = std::strrchr(path, '\\');
            file = file ? file + 1 : path;
            std::fprintf(logFile, "CRASH:   %2d %s+0x%llX", frame, file, static_cast<unsigned long long>(pc - reinterpret_cast<DWORD64>(module)));
            // (a return address is the instruction after the call: one back is in the calling line)
            const DWORD64 look = frame ? pc - 1 : pc;
            if (names)
            {
                alignas(SYMBOL_INFO) char buffer[sizeof(SYMBOL_INFO) + 256] = {};
                SYMBOL_INFO* symbol = reinterpret_cast<SYMBOL_INFO*>(buffer);
                symbol->SizeOfStruct = sizeof(SYMBOL_INFO);
                symbol->MaxNameLen = 255;
                DWORD64 displacement = 0;
                if (symFrom(process, look, &displacement, symbol)) std::fprintf(logFile, " %s", symbol->Name);
                IMAGEHLP_LINE64 line = {};
                line.SizeOfStruct = sizeof(line);
                DWORD column = 0;
                if (symLine && symLine(process, look, &column, &line) && line.FileName)
                {
                    const char* source = std::strrchr(line.FileName, '\\');
                    std::fprintf(logFile, " (%s:%lu)", source ? source + 1 : line.FileName, static_cast<unsigned long>(line.LineNumber));
                }
            }
            std::fprintf(logFile, "\n");
            std::fflush(logFile);
            // the caller's registers: through the routine's unwind data, or for a leaf routine (none) its return
            // address at the top of the stack
            DWORD64 imageBase = 0;
            PRUNTIME_FUNCTION function = RtlLookupFunctionEntry(pc, &imageBase, nullptr);
            if (function)
            {
                void* handlerData = nullptr;
                DWORD64 establisher = 0;
                RtlVirtualUnwind(UNW_FLAG_NHANDLER, imageBase, pc, function, &c, &handlerData, &establisher, nullptr);
            }
            else
            {
                if (IsBadReadPtr(reinterpret_cast<const void*>(c.Rsp), sizeof(DWORD64))) break;
                c.Rip = *reinterpret_cast<const DWORD64*>(c.Rsp);
                c.Rsp += sizeof(DWORD64);
            }
        }
#else
        (void)start;
#endif
    }

    LONG WINAPI CrashFilter(EXCEPTION_POINTERS* e)
    {
        if (logFile && e && e->ExceptionRecord)
        {
            const EXCEPTION_RECORD& r = *e->ExceptionRecord;
            const auto base = reinterpret_cast<unsigned long long>(GetModuleHandleW(nullptr));
            const auto at = reinterpret_cast<unsigned long long>(r.ExceptionAddress);
            std::fprintf(logFile, "CRASH: exception 0x%08lX at 0x%llX (the engine's base 0x%llX, offset 0x%llX) while: %s\n",
                         static_cast<unsigned long>(r.ExceptionCode), at, base, at - base, wow::crumb.load());
            if (r.ExceptionCode == EXCEPTION_ACCESS_VIOLATION && r.NumberParameters >= 2)
                std::fprintf(logFile, "CRASH: %s address 0x%llX\n", r.ExceptionInformation[0] ? "writing" : "reading",
                             static_cast<unsigned long long>(r.ExceptionInformation[1]));
            if (r.ExceptionCode == EXCEPTION_STACK_OVERFLOW) std::fprintf(logFile, "CRASH: the stack ran out (a routine calling itself without end)\n");
            std::fflush(logFile);
            // once: a fault while the stack is being walked (or a second fault after) only gets the lines above
            static LONG walked = 0;
            if (e->ContextRecord && r.ExceptionCode != EXCEPTION_STACK_OVERFLOW && InterlockedExchange(&walked, 1) == 0)
                LogStack(*e->ContextRecord);
        }
        return EXCEPTION_CONTINUE_SEARCH;
    }
#else
    void CrashSignal(int sig)
    {
        if (logFile) { std::fprintf(logFile, "CRASH: signal %d while: %s\n", sig, wow::crumb.load()); std::fflush(logFile); }
        std::signal(sig, SIG_DFL);
        std::raise(sig);
    }
#endif
    // A recording keeps keys as the window's virtual keys (wParam of 0x100 / 0x101). The keys the game uses, both
    // ways; any other key is kept as its SDL code with the top bit set, which no virtual key has.
    struct KeyPair { int sdl; uint32_t vk; };
    constexpr KeyPair KeyPairs[] = {
        { SDLK_RETURN, 0x0D }, { SDLK_ESCAPE, 0x1B }, { SDLK_BACKSPACE, 0x08 }, { SDLK_TAB, 0x09 }, { SDLK_SPACE, 0x20 },
        { SDLK_LEFT, 0x25 }, { SDLK_UP, 0x26 }, { SDLK_RIGHT, 0x27 }, { SDLK_DOWN, 0x28 }, { SDLK_HOME, 0x24 }, { SDLK_END, 0x23 },
        { SDLK_PAGEUP, 0x21 }, { SDLK_PAGEDOWN, 0x22 }, { SDLK_INSERT, 0x2D }, { SDLK_DELETE, 0x2E }, { SDLK_PAUSE, 0x13 },
        { SDLK_LSHIFT, 0x10 }, { SDLK_RSHIFT, 0x10 }, { SDLK_LCTRL, 0x11 }, { SDLK_RCTRL, 0x11 }, { SDLK_LALT, 0x12 }, { SDLK_RALT, 0x12 },
        { SDLK_COMMA, 0xBC }, { SDLK_PERIOD, 0xBE }, { SDLK_MINUS, 0xBD }, { SDLK_EQUALS, 0xBB }, { SDLK_KP_PLUS, 0x6B }, { SDLK_KP_MINUS, 0x6D },
    };
    uint32_t VirtualFromKey(int key)
    {
        if (key >= int(SDLK_A) && key <= int(SDLK_Z)) return uint32_t('A' + (key - int(SDLK_A)));
        if (key >= int(SDLK_0) && key <= int(SDLK_9)) return uint32_t('0' + (key - int(SDLK_0)));
        if (key >= int(SDLK_F1) && key <= int(SDLK_F12)) return uint32_t(0x70 + (key - int(SDLK_F1)));
        for (const KeyPair& p : KeyPairs) if (p.sdl == key) return p.vk;
        return uint32_t(key) | 0x80000000u;
    }
    int KeyFromVirtual(uint32_t vk)
    {
        if (vk & 0x80000000u) return int(vk & 0x7FFFFFFFu);
        if (vk >= 'A' && vk <= 'Z') return int(SDLK_A) + int(vk - 'A');
        if (vk >= '0' && vk <= '9') return int(SDLK_0) + int(vk - '0');
        if (vk >= 0x70 && vk <= 0x7B) return int(SDLK_F1) + int(vk - 0x70);
        for (const KeyPair& p : KeyPairs) if (p.vk == vk) return p.sdl;
        return 0;
    }

    // The watchdog: a thread that looks at the main loop's heartbeat once a second. Five seconds with no pass puts a
    // STALL line in the log with what the engine was doing; a pass after that, a line saying how long it was.
    void Watch()
    {
        unsigned last = wow::heartbeat.load();
        int still = 0;
        bool said = false;
        for (;;)
        {
            std::this_thread::sleep_for(std::chrono::seconds(1));
            const unsigned now = wow::heartbeat.load();
            if (now != last)
            {
                if (said && logFile) { std::fprintf(logFile, "%8.3f STALL over after %d s\n", double(SDL_GetTicks()) / 1000.0, still); std::fflush(logFile); }
                last = now;
                still = 0;
                said = false;
                continue;
            }
            if (++still == 5 && logFile)
            {
                std::fprintf(logFile, "%8.3f STALL: the main loop hasn't run for 5 s, while: %s\n", double(SDL_GetTicks()) / 1000.0, wow::crumb.load());
                std::fflush(logFile);
                said = true;
            }
        }
    }
    void StartLogFile()
    {
        std::string path = std::string(SDL_GetBasePath() ? SDL_GetBasePath() : "") + "WoWEngine.log";
        // the run before's log is kept as WoWEngine.previous.log: a player who starts the game again after a crash
        // still has the log that says what happened
        {
            std::error_code ec;
            if (fs::exists(path, ec)) fs::rename(path, std::string(SDL_GetBasePath() ? SDL_GetBasePath() : "") + "WoWEngine.previous.log", ec);
        }
        logFile = std::fopen(path.c_str(), "w");
        SDL_GetLogOutputFunction(&defaultLog, &defaultLogData);
        SDL_SetLogOutputFunction(LogToFile, nullptr);
#ifdef _WIN32
        SetUnhandledExceptionFilter(CrashFilter);
        ULONG reserve = 64 * 1024;          // room for the filter to run when the stack itself has run out
        SetThreadStackGuarantee(&reserve);
#else
        for (int sig : { SIGSEGV, SIGABRT, SIGFPE, SIGILL, SIGBUS }) std::signal(sig, CrashSignal);
#endif
    }
}

int main(int argc, char** argv)
{
    if (const int r = RunHooksCommand(argc, argv); r >= 0) return r;   // (update 316: the hooks' commands, no window)
    StartLogFile();
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_EVENTS | SDL_INIT_GAMEPAD))
    {
        SDL_Log("SDL_Init failed: %s", SDL_GetError());
        return 1;
    }
    // srand(timeGetTime()) and the table of 1024 rand() values (WinMain 0x401AE8, WGame 0x402630)
    wow::random::Seed(uint32_t(SDL_GetTicks()));
    wow::random::FillTable();

    Options options = ParseOptions(argc, argv);
    // (the engine's own: with a recording being made or played the random numbers start from 1, as the world's do
    // (0x417DA3), so that what was recorded meets the same game when it's played)
    if (options.record || options.playback)
    {
        wow::random::Seed(1);
        wow::random::FillTable();
    }
    auto files = wow::GameFiles::Locate(CandidateFolders(options));
    if (!files)
    {
        // offer to run WoWLauncher from the same folder
        std::string installer = std::string(SDL_GetBasePath() ? SDL_GetBasePath() : "") +
#ifdef _WIN32
            "WoWLauncher.exe";
#else
            "WoWLauncher";
#endif
        std::error_code ec;
        bool haveInstaller = fs::exists(installer, ec);
        const SDL_MessageBoxButtonData buttons[] = {
            { SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT, 1, "Install from the discs" },
            { SDL_MESSAGEBOX_BUTTON_ESCAPEKEY_DEFAULT, 0, "Quit" },
        };
        SDL_MessageBoxData box{};
        box.flags = SDL_MESSAGEBOX_WARNING;
        box.title = "WoW Engine " WOWENGINE_VERSION;
        box.message = "The original game files weren't found.\n\n"
                      "Install them from the Human and Martian discs (or their images) with WoWLauncher, "
                      "or start the engine with the game folder as its first argument.";
        box.numbuttons = haveInstaller ? 2 : 1;
        box.buttons = haveInstaller ? buttons : buttons + 1;
        int choice = 0;
        SDL_ShowMessageBox(&box, &choice);
        if (choice == 1)
        {
            if (!wow::LaunchDetached({ installer }))
                SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "WoW Engine " WOWENGINE_VERSION, SDL_GetError(), nullptr);
        }
        SDL_Quit();
        return 1;
    }
    SDL_Log("Game files: %s", files->Root().string().c_str());
    // (round 420) the original's screen backgrounds, if the launcher put them in DAT for it (WoWLauncher-sizes.txt) and
    // it ran last: taken out again, the kept ones put back, so WoW Engine reads the game's own (it has its sizes'
    // in dat\extra\, never moved); not in a screenshot or test run, which leave the install as it is
    if (options.screenshot.empty() && options.agent.empty())
    {
        std::error_code ec;
        const fs::path list = files->Root() / "DAT" / "WoWLauncher-sizes.txt";
        if (std::ifstream in{ list })
        {
            std::string name;
            while (std::getline(in, name))
            {
                while (!name.empty() && (name.back() == '\r' || name.back() == ' ')) name.pop_back();
                if (name.empty() || name.find('/') != std::string::npos || name.find('\\') != std::string::npos) continue;
                const fs::path file = files->Root() / "DAT" / name;
                fs::remove(file, ec);
                fs::path kept = file;
                kept += ".previous";
                if (fs::exists(kept, ec)) fs::rename(kept, file, ec);
            }
            in.close();
            fs::remove(list, ec);
            SDL_Log("The original's screen backgrounds (put in DAT by the launcher) taken out again");
        }
    }
    // MODERN (docs/MODERN.md "Files"): the engine's own loose files, in "dat" and "maps" beside the program (a
    // release) or in the source folder it was built from (a build run where it was made), are used before the
    // game's. --no-loose leaves them out.
    if (!options.noLoose)
    {
        std::vector<fs::path> places;
        if (const char* base = SDL_GetBasePath()) places.emplace_back(base);
#ifdef WOWENGINE_SOURCE_DIR
        places.emplace_back(WOWENGINE_SOURCE_DIR);
#endif
        for (const fs::path& place : places)
        {
            std::error_code ec;
            if (fs::equivalent(place, files->Root(), ec)) break;      // the game is installed there: its DAT is the one
            bool any = false;
            for (const char* folder : { "dat", "maps", "sfx", "vox", "DAT", "MAPS", "SFX", "VOX" }) any |= fs::is_directory(place / folder, ec);
            if (!any) continue;
            files->AddOverlay(place);
            SDL_Log("Loose files: %s", place.string().c_str());
            break;
        }
    }

    int exitCode = 0;
    try
    {
        // the side: as WoWLauncher says (--human / --martian), Human without either. (The game itself, 0x402630,
        // looks for Human.cd; the install doesn't copy the side markers.)
        bool human = options.side != 0;
        // (round 384) the command line and the side it gave, so a report's log says how the game was started
        {
            std::string line;
            for (int i = 1; i < argc; i++)
                // (round 624) a match's password isn't written to the log
                line += std::string(i > 1 ? " " : "") + (i > 1 && std::string(argv[i - 1]) == "--match-password" ? std::string("(hidden)") : std::string(argv[i]));
            SDL_Log("Started with: %s", line.empty() ? "(nothing)" : line.c_str());
            SDL_Log("Side at the start: %s%s", human ? "Humans" : "Martians", options.side < 0 ? " (no --human or --martian given)" : "");
        }
        // (round 366, frontend/Mods.cpp) the mods turned on ([Mods] "Enabled", read from the ini here as the files are
        // set up before the settings are): each mod's folder looked in before every other, the first listed first;
        // the Mods menu's changes take effect at the next start
        std::vector<fs::path> mods;
        if (!options.noLoose)
        {
            std::string enabled;
            if (auto iniPath = files->Resolve("WoWRevived.ini"))
            {
                std::ifstream in(*iniPath);
                std::string line;
                bool section = false;
                while (std::getline(in, line))
                {
                    while (!line.empty() && (line.back() == '\r' || line.back() == ' ')) line.pop_back();
                    if (!line.empty() && line[0] == '[') { section = line == "[Mods]"; continue; }
                    if (section && line.rfind("Enabled=", 0) == 0) enabled = line.substr(8);
                }
            }
            // (round 367) --mod: the mods named for this run (a shortcut's), in place of the menu's
            if (!options.mods.empty())
            {
                enabled.clear();
                for (const std::string& m : options.mods) enabled += (enabled.empty() ? "" : "|") + m;
            }
            mods = wow::FrontEnd::EnabledMods(files->Root(), enabled);
            for (const std::string& m : options.mods)
                if (std::none_of(mods.begin(), mods.end(), [&](const fs::path& p) { return p.filename().string() == m; }))
                    SDL_Log("Mod: no folder %s in Mods", m.c_str());
            for (size_t i = 0; i < mods.size(); i++)
            {
                files->AddOverlayFirst(mods[i], i);
                SDL_Log("Mod: %s", mods[i].string().c_str());
            }
        }
        wow::Vfs vfs(*files);
        wow::Settings ini(vfs.Files());
        // (round 426, TASKLIST R10, the owner: "log files are always useful") what a fixer needs first: the build, and
        // every setting that isn't its default (the players' names and relay addresses left out)
        {
            SDL_Log("WoW Engine v%s (update %d) on %s", WOWENGINE_VERSION, WOWENGINE_UPDATE, SDL_GetPlatform());
            // (round 590, TASKLIST R10b) what was loaded from where: the game's folder (its WoWRevived.ini, SaveGame,
            // Mods, Presets), the programs' own, and how many preset files and mods are there to pick
            {
                std::error_code ec;
                auto count = [&](const fs::path& folder, const char* ext) {
                    int n = 0;
                    for (const auto& e : fs::directory_iterator(folder, ec))
                    {
                        std::string x = e.path().extension().string(), stem = e.path().stem().string();
                        for (char& c : x) c = char(std::tolower(static_cast<unsigned char>(c)));
                        for (char& c : stem) c = char(std::tolower(static_cast<unsigned char>(c)));
                        if (stem != "readme" && (ext ? x == ext : e.is_directory(ec))) n++;
                    }
                    return n;
                };
                SDL_Log("Folders: the game %s; the programs %s; %d preset files in Presets, %d mods in Mods (%zu on)", files->Root().string().c_str(),
                        SDL_GetBasePath() ? SDL_GetBasePath() : "?", count(files->Root() / "Presets", ".txt"), count(files->Root() / "Mods", nullptr), mods.size());
            }
            std::string changed;
            int count = 0;
            for (const wow::settingstable::Setting& s : wow::settingstable::Settings)
            {
                if (std::strcmp(s.section, "Multiplayer") == 0) continue;
                const std::string value = ini.GetString(s.section, s.name, s.example);
                if (value == s.example) continue;
                changed += std::string(count ? "; " : "") + "[" + s.section + "] " + s.name + "=" + value;
                count++;
            }
            SDL_Log("Settings not at their defaults: %s", count ? changed.c_str() : "none");
        }
        // (round 390, the owner: "startup should startup without access to anything new") a player's first start, the
        // ini holding nothing of WoW Engine's own yet: the original game only, its values and its menus, with H on the
        // main menu and the one button in Game Options that turns everything on. An install played before keeps what
        // it has. Never in the tools' runs (screenshots, agents, the arena, records, matches, a menu opened by --open).
        if (options.screenshot.empty() && options.agent.empty() && options.arena == 0 && options.replay.empty() && options.skirmish.empty() &&
            options.hostMatch == 0 && options.joinMatch.empty() && options.open == 0 && ini.GetString("WoW Engine", "Started", "").empty())
        {
            // (round 485: the launcher writes the settings as live lines now, so a [Modern] holding nothing but the
            // defaults is as untouched as an empty one)
            if (!ini.HasValues("Modern") || ini.OnlyDefaults("Modern"))
            {
                for (const wow::settingstable::Setting& st : wow::settingstable::Settings)
                    if (const char* v = wow::settingstable::PresetValue(0, st)) ini.SetString(st.section, st.name, v);
                ini.SetBool("Modern", "Modern options", false);
                SDL_Log("First start: the original game only (Game Options has the button that turns WoW Engine's options on)");
            }
            ini.SetString("WoW Engine", "Started", "1");
        }
        // The install's language is a setting ([WoW Engine] "Language"). An install made before that has it in
        // language.txt: it is taken into the ini and the file removed.
        // (not in a screenshot run: those leave the install as it is)
        if (auto old = options.screenshot.empty() ? files->Resolve("language.txt") : std::nullopt)
        {
            if (ini.GetString("WoW Engine", "Language", "").empty())
            {
                std::ifstream in(*old);
                std::string language;
                std::getline(in, language);
                while (!language.empty() && (language.back() == '\r' || language.back() == ' ')) language.pop_back();
                if (!language.empty()) ini.SetString("WoW Engine", "Language", language);
            }
            std::error_code ec;
            if (!ini.GetString("WoW Engine", "Language", "").empty()) fs::remove(*old, ec);
        }
        // (round 381; round 485: after the first start's and the language's, which read what's unset) WoWRevived.ini made and documented if it's missing or a setting is new (not in a screenshot or
        // agent run: those leave the install as it is), so no default copy is shipped
        if (options.screenshot.empty() && options.agent.empty() && !ini.Document()) SDL_Log("WoWRevived.ini: couldn't be written");

        wow::Resources resources(vfs, human);
        {
            // (round 415) the engine's own words in the install's language where TEXT.ojd hasn't them
            std::string l = ini.GetString("WoW Engine", "Language", "English");
            for (char& c : l) c = char(std::tolower(static_cast<unsigned char>(c)));
            resources.SetEngineLanguage(l.rfind("fr", 0) == 0 ? wow::enginetext::French : l.rfind("ge", 0) == 0 || l.rfind("de", 0) == 0 ? wow::enginetext::German
                                        : l.rfind("it", 0) == 0 ? wow::enginetext::Italian : l.rfind("sp", 0) == 0 || l.rfind("es", 0) == 0 ? wow::enginetext::Spanish
                                        : wow::enginetext::English);
        }
        resources.SetModsActive(!mods.empty());
        // MODERN: WoWRevived's enhanced interface sprites, from the start (docs/MODERN.md "Enhanced assets")
        resources.AllowEnhancedAssets(!options.noLoose);
        resources.SetEnhancedAssets(ini.GetBool("Modern", "Enhanced assets", false));
        if (!options.sidesPreview.empty()) return wow::WriteSidesPreview(resources, options.sidesPreview) > 0 ? 0 : 1;
        const wow::FrontEndSettings settings = ReadSettings(*files);
        TickNs = uint64_t(1000 / settings.gameFrequency) * 1'000'000ull;
        wow::FrontEnd frontEnd(resources, settings, ini, vfs.Files());
        frontEnd.SetMods(mods);
        if (!options.checksums.empty()) frontEnd.SetChecksumLog(options.checksums.string());
        if (options.makeIcons) { const int n = frontEnd.MakeIcons(*options.makeIcons); std::printf("Made icons: %d written\n", n); return n > 0 ? 0 : 1; }

        // MODERN FIX: the first start takes the desktop's resolution (docs/MODERN.md "Resolution"). With no [Screen]
        // "Size" yet, the view size is worked out from the desktop's and kept; after that the setting is the
        // player's. (Not when a screenshot is asked for: those runs leave the settings alone.)
        if (options.screenshot.empty() && ini.GetString("Screen", "Size", "").empty())
        {
            const SDL_DisplayID display = SDL_GetPrimaryDisplay();
            const SDL_DisplayMode* desktop = display ? SDL_GetDesktopDisplayMode(display) : nullptr;
            int w = GameWidth, h = GameHeight;
            if (desktop) wow::FrontEnd::ViewSizeFor(desktop->w, desktop->h, w, h);
            ini.SetString("Screen", "Size", std::to_string(w) + "," + std::to_string(h));
            SDL_Log("First start: the desktop is %d x %d, the view size %d x %d", desktop ? desktop->w : 0, desktop ? desktop->h : 0, w, h);
        }
        wow::Video video;
        std::string error;
        // the picture fills the screen unless [WoW Engine] "Windowed" = 1 (Alt + Enter changes it while playing)
        const bool windowed = !options.screenshot.empty() || ini.GetBool("WoW Engine", "Windowed", false);
        if (!video.Open("Jeff Wayne's 'The War Of The Worlds' - WoW Engine v" WOWENGINE_VERSION, GameWidth, GameHeight, !windowed, error))
            throw std::runtime_error(error);
        wow::Screen::windowed = windowed;
        // MODERN: the window's size. The one the player last gave it ([WoW Engine] "Window Size", kept as the
        // window is resized); with none yet, the view size, or as much of it as the desktop has room for at the
        // same shape. Used whenever the game is in a window, at the start or after Alt + Enter.
        int setW = 0, setH = 0;         // the size the engine gave the window itself (not kept as the player's)
        auto sizeWindow = [&]() {
            if (!options.screenshot.empty()) return;
            int w = 0, h = 0;
            const std::string kept = ini.GetString("WoW Engine", "Window Size", "");
            if (std::sscanf(kept.c_str(), "%d,%d", &w, &h) != 2 || w < 320 || h < 240)
            {
                const std::string size = ini.GetString("Screen", "Size", "640,480");
                if (std::sscanf(size.c_str(), "%d,%d", &w, &h) != 2 || w < 640 || h < 480) { w = GameWidth; h = GameHeight; }
                SDL_Rect room{};
                const SDL_DisplayID display = SDL_GetDisplayForWindow(video.Window());
                if (display && SDL_GetDisplayUsableBounds(display, &room) && room.w > 0 && room.h > 0)
                {
                    // (a little less than the room, for the window's own frame)
                    const double fit = std::min({ 1.0, room.w * 0.92 / w, room.h * 0.92 / h });
                    w = int(w * fit);
                    h = int(h * fit);
                }
            }
            setW = w;
            setH = h;
            SDL_SetWindowSize(video.Window(), w, h);
            SDL_SetWindowPosition(video.Window(), SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED);
        };
        if (windowed) sizeWindow();
        bool windowSized = false;       // the window has had its size set for windowed play
        windowSized = windowed;
        video.SetStretch(ini.GetBool("WoW Engine", "Stretch", false));
        wow::Canvas canvas(video.Pixels(), video.Width(), video.Height(), resources);
        // the picture is the size the front end asks for (the view size for the menus, 640 x 480 for the maps and
        // movies until their views take the size too); it changes with the screen and with the setting, at once
        bool windowSetting = frontEnd.WindowedSetting(), cursorSetting = frontEnd.GameCursor();
        std::string sizeSetting = ini.GetString("Screen", "Size", "");
        bool mouseLocked = false;
        auto fitPicture = [&]() {
            // a new resolution from Game Options: the window takes its size at once, as it would at the next start (the
            // player's kept window size dropped; update 254, the owner's report: the window stayed as it was, the
            // smaller picture stretched in it, until a restart). Filling the screen, it's sized when next windowed.
            if (options.screenshot.empty())
                if (std::string now = ini.GetString("Screen", "Size", ""); now != sizeSetting)
                {
                    sizeSetting = now;
                    ini.SetString("WoW Engine", "Window Size", "");
                    if (SDL_GetWindowFlags(video.Window()) & SDL_WINDOW_FULLSCREEN) windowSized = false;
                    else
                    {
                        SDL_RestoreWindow(video.Window());
                        sizeWindow();
                        windowSized = true;
                    }
                }
            // the Modern Options menu's window switches, taken as they change
            if (options.screenshot.empty() && frontEnd.WindowedSetting() != windowSetting)
            {
                windowSetting = frontEnd.WindowedSetting();
                video.SetFullScreen(!windowSetting);
                SDL_SyncWindow(video.Window());     // (the change made before the window is sized: some systems make it later)
                wow::Screen::windowed = windowSetting;
                if (windowSetting && !windowSized) { sizeWindow(); windowSized = true; }
            }
            video.SetStretch(frontEnd.StretchSetting());
            // (round 629) [Modern] "Lock mouse": the pointer kept in the window
            if (const bool lock = frontEnd.MouseLockWanted() && options.screenshot.empty(); lock != mouseLocked)
            {
                mouseLocked = lock;
                SDL_SetWindowMouseGrab(video.Window(), lock);
            }
            if (frontEnd.GameCursor() != cursorSetting)
            {
                cursorSetting = frontEnd.GameCursor();
                if (cursorSetting) SDL_HideCursor(); else SDL_ShowCursor();
            }
            int w = GameWidth, h = GameHeight;
            frontEnd.ViewSize(w, h);
            if (w == video.Width() && h == video.Height()) return;
            if (video.Resize(w, h)) canvas.Rebind(video.Pixels(), video.Width(), video.Height());
        };

        // typed text for the campaign name field (Edit Campaign)
        SDL_StartTextInput(video.Window());
        // the game draws its own cursor over the picture
        if (frontEnd.GameCursor()) SDL_HideCursor();
        if (!options.skirmish.empty()) frontEnd.SetSkirmishChoices(options.skirmish);
        bool done = false;
        if (!options.replay.empty()) frontEnd.SetReplayFile(options.replay);
        if (options.arena) { frontEnd.SetArena(); frontEnd.SetArenaDepth(options.arenaDepth[0], options.arenaDepth[1]); }
        if (options.open) frontEnd.Open(options.open, options.openParam);
        // (update 324) --replay <record> --verify: played headless to its end; the exit code says whether every one
        // of the record's checksums agreed (0), the first tick that differed (1), or that it couldn't be played (2)
        // (update 329, docs/ARENA.md) --skirmish "<line>" --arena <ticks>: played headless until the battle is decided or
        // has run that many ticks; one line: the settings, the tick, who stands, each side's units
        // (round 449, the trailer) with --frames the battle is drawn instead: the screenshot run below plays it, the
        // computer still on both sides, so the arena can be filmed
        if (options.arena && !options.skirmish.empty() && options.frames.empty())
        {
            bool stopped = false, seen = false;
            wow::FrontEnd::ArenaStatus a;
            for (int t = 0; t < options.arena + 30 * 60 * 5; t++)
            {
                SDL_Event e;
                while (SDL_PollEvent(&e)) if (e.type == SDL_EVENT_QUIT) stopped = true;
                if (stopped) break;
                frontEnd.Update();
                const auto now = frontEnd.Arena();
                if (now.inBattle) { a = now; seen = true; }
                if (seen && (a.decided || a.tick >= options.arena || !now.inBattle)) break;
                if (!seen && t > 30 * 60 * 5) break;
            }
            const char* how = !seen ? "not played" : stopped ? "stopped" : a.decided ? "decided" : "undecided";
            const char* standing = !seen ? "-" : a.counts[0] && !a.counts[1] ? "player-side" : a.counts[1] && !a.counts[0] ? "computer-side" : "both";
            std::printf("arena %s tick=%d %s stands=%s units=%d,%d\n", how, a.tick, frontEnd.LastSkirmishLine().c_str(), standing, a.counts[0], a.counts[1]);
            if (seen && !a.decided && !a.few.empty()) std::printf("arena last units: %s\n", a.few.c_str());   // (round 641: where an undecided battle's few are)
            std::fflush(stdout);
            exitCode = seen ? 0 : 2;
            done = true;
        }
        if (!done && !options.replay.empty() && options.verify)
        {
            const auto& r = frontEnd.Replay();
            bool stopped = false;
            for (int t = 0; t < 30 * 60 * 120 && !r.over && !(r.started && r.expected && r.compared >= r.expected && r.firstDifference >= 0); t++)
            {
                // (update 326, wave 1: a signal to stop, as timeout sends, is heard)
                SDL_Event e;
                while (SDL_PollEvent(&e)) if (e.type == SDL_EVENT_QUIT) stopped = true;
                if (stopped) break;
                if (r.started && r.expected == 0) break;        // (nothing to check it against)
                frontEnd.Update();
                if (t > 30 * 60 && !r.started) break;       // a minute of the game's time and no battle: not playable
            }
            int code = 0;
            if (stopped) { std::printf("replay %s: stopped\n", options.replay.string().c_str()); code = 2; }
            else if (!r.started) { std::printf("replay %s: not played (the log says why)\n", options.replay.string().c_str()); code = 2; }
            else if (r.expected == 0) { std::printf("replay %s: the record has no checksums to check\n", options.replay.string().c_str()); code = 2; }
            else if (frontEnd.ReplayDataDiffers()) { std::printf("replay %s: made with data %s, this game's is %s: not judged\n", options.replay.string().c_str(), frontEnd.ReplayData().c_str(), frontEnd.RecordData().c_str()); code = 2; }
            else if (frontEnd.ReplayRulesDiffer()) { std::printf("replay %s: made under rules %s, this game's are %s: not judged\n", options.replay.string().c_str(), frontEnd.ReplayRules().c_str(), frontEnd.GameRules().c_str()); code = 2; }
            else if (r.firstDifference >= 0) { std::printf("replay %s: differs from tick %d (%zu of %zu checksums compared)\n", options.replay.string().c_str(), r.firstDifference, r.compared, r.expected); code = 1; }
            else if (r.compared < r.expected) { std::printf("replay %s: ended at tick %d with %zu of %zu checksums compared\n", options.replay.string().c_str(), r.lastTick, r.compared, r.expected); code = 1; }
            else std::printf("replay %s: every checksum agrees (%zu, to tick %d)\n", options.replay.string().c_str(), r.compared, r.lastTick);
            std::fflush(stdout);
            exitCode = code;
            done = true;        // (left the normal way, below: the game's objects closed before SDL)
        }
        if (!options.matchPassword.empty()) frontEnd.SetMatchPassword(options.matchPassword);
        if (options.hostMatch) frontEnd.HostMatch(options.hostMatch > 0 ? std::optional<uint16_t>(uint16_t(options.hostMatch)) : std::nullopt);
        if (!options.joinMatch.empty()) frontEnd.JoinMatch(options.joinMatch, true);
        if (!done && !options.screenshot.empty())
        {
            if (options.mouseX >= 0) frontEnd.OnMouseMove(options.mouseX, options.mouseY);
            // --frames: each update's picture is saved as a numbered BMP (000000.bmp ...), 30 to the second of the
            // game's time, for making videos (the trailer, docs/TRAILER.md). Not the game's; a developer's option.
            int frameNumber = 0;
            if (!options.frames.empty()) { std::error_code ec; fs::create_directories(options.frames, ec); }
            auto update = [&]() {
                frontEnd.Update();
                if (options.frames.empty()) return;
                fitPicture();
                frontEnd.Draw(canvas);
                char name[32];
                std::snprintf(name, sizeof name, "%06d.bmp", frameNumber++);
                wow::WriteBmp(options.frames / name, video.Pixels(), video.Width(), video.Height());
            };
            // the front end learns the picture's size when it is drawn (the menus' place in it, a scaled menu's);
            // a script draws nothing until its end, so it is drawn before each mouse step, as a running game would
            // have drawn it, or a click at 1920 x 1080 would land where a 640 x 480 picture's controls are
            auto sync = [&]() { if (options.frames.empty()) { fitPicture(); frontEnd.Draw(canvas); } };
            auto runKeys = [&](const std::vector<int>& keyList) {
            for (size_t at = 0; at < keyList.size(); at++)
            {
                int key = keyList[at];
                // (round 633) a key held or let go, as a player's would be: noted as held, and pressed through "Every key"
                if ((key == HoldMark || key == LetMark) && at + 1 < keyList.size())
                {
                    const int pressed = keyList[++at];
                    const bool down = key == HoldMark;
                    frontEnd.NoteHeld(pressed, down);
                    if (const int k = frontEnd.RemapKey(pressed); down && k && !wow::input::IsClick(k)) frontEnd.OnKey(k);
                    continue;
                }
                if (key <= NetTickKey)
                {
                    // (a network match runs at the other machine's pace: real time passes, a millisecond an update)
                    const uint32_t want = uint32_t(NetTickKey - key);
                    const uint64_t until = SDL_GetTicks() + 180000;
                    while (frontEnd.InMatch() && SDL_GetTicks() < until && !(frontEnd.MatchPlaying() && frontEnd.MatchTicksRun() >= want))
                    {
                        update();
                        SDL_Delay(1);
                    }
                    SDL_Log("Script: the match %s, %u ticks run", frontEnd.MatchPlaying() ? "playing" : "not playing", frontEnd.MatchTicksRun());
                    continue;
                }
                if (key <= SleepKey && key > NetTickKey)
                {
                    const uint64_t until = SDL_GetTicks() + uint64_t(SleepKey - key);
                    while (SDL_GetTicks() < until) { update(); SDL_Delay(5); }
                    continue;
                }
                if (key < 0 && key > WaitKey) sync();
                if (key == int(SDLK_LSHIFT)) { SDL_SetModState(SDL_KMOD_LSHIFT); continue; }
                if (key == int(SDLK_LCTRL)) { SDL_SetModState(SDL_KMOD_LCTRL); continue; }
                if (key == int(SDLK_RCTRL)) { SDL_SetModState(SDL_Keymod(SDL_KMOD_LCTRL | SDL_KMOD_LSHIFT)); continue; }
                if (key == int(SDLK_LALT)) { SDL_SetModState(SDL_KMOD_NONE); continue; }
                if (key <= MoveKey && key > WaitKey)
                {
                    int base = key <= RightUpKey ? RightUpKey : key <= RightDownKey ? RightDownKey : key <= UpKey ? UpKey : key <= DownKey ? DownKey : MoveKey;
                    int packed = base - key, px = packed >> 12, py = packed & 0xFFF;
                    frontEnd.OnMouseMove(px, py);
                    if (base == DownKey || base == UpKey) frontEnd.OnMouseButton(px, py, base == DownKey);
                    if (base == RightDownKey || base == RightUpKey) frontEnd.OnRightButton(px, py, base == RightDownKey);
                    continue;
                }
                if (key <= WaitKey) { for (int t = 0; t < WaitKey - key; t++) update(); continue; }
                if (key <= TextKey && key > TextKey - 256) { const char text[2] = { char(TextKey - key), 0 }; frontEnd.OnText(text); continue; }
                if (key == -1) { frontEnd.OnMouseButton(options.mouseX, options.mouseY, true); frontEnd.OnMouseButton(options.mouseX, options.mouseY, false); continue; }
                if (key <= -2)
                {
                    int packed = -2 - key, cx = packed >> 12, cy = packed & 0xFFF;
                    frontEnd.OnMouseMove(cx, cy);
                    frontEnd.OnMouseButton(cx, cy, true);
                    frontEnd.OnMouseButton(cx, cy, false);
                    continue;
                }
                if (key == int(SDLK_PAUSE)) { frontEnd.RequestMatchPause(); continue; }
                if (key == int(SDLK_F24) || key == int(SDLK_F23)) { frontEnd.OnWheel(key == int(SDLK_F24) ? 1 : -1); continue; }
                // (round 633) as "Every key" moves it, as a player's press is
                if (key > 0) { const int k = frontEnd.RemapKey(key); if (!k || wow::input::IsClick(k)) continue; if (k != key) { frontEnd.OnKey(k); continue; } }
                frontEnd.OnKey(key);
                // letters are typed too, as SDL's text input would send them
                if (key >= int(SDLK_A) && key <= int(SDLK_Z)) { char text[2] = { char('a' + (key - int(SDLK_A))), 0 }; frontEnd.OnText(text); }
                if (key >= int(SDLK_0) && key <= int(SDLK_9)) { char text[2] = { char('0' + (key - int(SDLK_0))), 0 }; frontEnd.OnText(text); }
            }
            };
            runKeys(options.keys);
            for (int t = 0; t < options.ticks; t++) update();
            // (update 298, docs/PLAYTEST.md) the agent's turns. In a match the two games only go on together, so
            // the wait for a turn's ticks is also the wait for the other player's agent; the match waits half an
            // hour for a quiet player rather than a minute.
            if (!options.agent.empty())
            {
                std::error_code ec;
                fs::create_directories(options.agent, ec);
                frontEnd.SetPatientMatch(true);
                for (int step = 0;; step++)
                {
                    char base[32];
                    std::snprintf(base, sizeof base, "step-%04d", step);
                    fitPicture();
                    frontEnd.Draw(canvas);
                    wow::WritePng(options.agent / (std::string(base) + ".png"), video.Pixels(), video.Width(), video.Height());
                    {
                        std::ofstream state(options.agent / (std::string(base) + ".tmp"));
                        state << "step: " << step << "\n";
                        if (!unknownKeys.empty())
                        {
                            state << "keys not understood last turn (coordinates are x:y):";
                            for (const std::string& k : unknownKeys) state << " " << k;
                            state << "\n";
                            unknownKeys.clear();
                        }
                        state << frontEnd.AgentState();
                        char next[32];
                        std::snprintf(next, sizeof next, "keys-%04d.txt", step);
                        state << "next: write " << next << " (\"quit\" to stop)\n";
                    }
                    fs::rename(options.agent / (std::string(base) + ".tmp"), options.agent / (std::string(base) + ".txt"), ec);
                    SDL_Log("Agent: turn %d written; waiting for its keys", step);
                    char keysName[32];
                    std::snprintf(keysName, sizeof keysName, "keys-%04d.txt", step);
                    const fs::path keysFile = options.agent / keysName;
                    while (!fs::exists(keysFile)) SDL_Delay(100);
                    SDL_Delay(50);   // (a file being written)
                    std::string text;
                    {
                        std::ifstream in(keysFile);
                        text.assign(std::istreambuf_iterator<char>(in), {});
                    }
                    SDL_Log("Agent: turn %d's keys: %s", step, text.c_str());
                    if (text.find("quit") != std::string::npos) break;
                    runKeys(ParseKeys(text));
                    if (frontEnd.MatchPlaying())
                    {
                        // the next of the ticks 1 + k x the step: the same for both games, whatever a turn's own
                        // keys ran (a wait:n while the other game was running too), so their turns stay paired
                        const uint32_t stepTicks = uint32_t(std::max(1, options.agentStep));
                        const uint32_t now = frontEnd.MatchTicksRun();
                        const uint32_t want = (now == 0 ? 0 : (now - 1) / stepTicks + 1) * stepTicks + 1;
                        const uint64_t until = SDL_GetTicks() + 1800000;
                        uint64_t told = SDL_GetTicks();
                        while (frontEnd.InMatch() && frontEnd.MatchPlaying() && frontEnd.MatchTicksRun() < want && SDL_GetTicks() < until)
                        {
                            update();
                            SDL_Delay(1);
                            if (SDL_GetTicks() - told > 10000)
                            {
                                told = SDL_GetTicks();
                                SDL_Log("Agent: turn %d waits for the match: %u of %u ticks (the other player's turn?)", step, frontEnd.MatchTicksRun(), want);
                            }
                        }
                    }
                    else for (int t = 0; t < options.agentStep; t++) update();
                }
            }
            if (options.then) { frontEnd.Open(options.then); for (int t = 0; t < options.thenTicks; t++) update(); }
            fitPicture();
            frontEnd.Draw(canvas);
            wow::WriteBmp(options.screenshot, video.Pixels(), video.Width(), video.Height());
            SDL_Log("Saved %s", options.screenshot.string().c_str());
            done = true;
        }

        // fixed rate game updates, drawing as often as the display allows
        uint64_t previous = SDL_GetTicksNS();
        uint64_t lag = 0;
        // byte_4EA3E0: the game is active; the window losing the focus or the Pause key stops it (0x42CD40)
        bool active = true;
        auto setActive = [&](bool on) {
            if (on == active) return;
            active = on;
            frontEnd.SetPaused(!on);
            SDL_Log("OnActivateApp %s", on ? "On" : "Off");
        };
        std::thread(Watch).detach();    // it only reads the heartbeat and writes the log; it ends with the process
        // MODERN: Discord's rich presence (platform/Discord.h), unless [Modern] "Discord rich presence" = 0
        wow::Discord discord;
        if (frontEnd.DiscordSetting())
        {
            discord.Start(ini.GetString("WoW Engine", "Language", "English"));
        }
        // The playback recordings (0x42D2D0 / 0x42D520): input reaches the game as the window's messages, through
        // Record; played back, the same messages come from the file
        wow::Playback playback;
        playback.SetFiles(files->Root(), [&](const std::string& name) { return files->Resolve(name); }, frontEnd.PlaybackFiles());
        playback.SetRecording(options.record);
        playback.SetPlaying(options.playback);
        frontEnd.SetPlaybackState(options.record, options.playback);
        // the Modern Options menu's switches: a recording or a playback started there starts the random numbers
        // from 1 as the command line's do, so a recording made from the menu meets the same game when it is
        // played from the menu in the same place
        auto followMenu = [&]() {
            if (frontEnd.RecordWanted() != playback.Recording())
            {
                playback.SetRecording(frontEnd.RecordWanted());
                if (playback.Recording()) { wow::random::Seed(1); wow::random::FillTable(); }
                SDL_Log(playback.Recording() ? "Recording input to Playback.1" : "Recording stopped");
            }
            if (frontEnd.PlayWanted() != playback.Playing())
            {
                playback.SetPlaying(frontEnd.PlayWanted());
                if (playback.Playing()) { wow::random::Seed(1); wow::random::FillTable(); }
                SDL_Log(playback.Playing() ? "Playing back recorded input" : "Playback stopped");
            }
        };
        if (options.record) SDL_Log("Recording input to Playback.1");
        if (options.playback) SDL_Log("Playing back recorded input (playback.1 to playback.%d)", frontEnd.PlaybackFiles());
        auto act = [&](const wow::Playback::Message& m) {
            const int x = int(int16_t(m.lParam & 0xFFFF)), y = int(int16_t(m.lParam >> 16));
            switch (m.msg)
            {
            case 0x100: frontEnd.OnKey(KeyFromVirtual(m.wParam)); break;
            case 0x101: frontEnd.OnKeyUp(KeyFromVirtual(m.wParam)); break;
            case 0x102: { const char text[3] = { m.wParam < 0x80 ? char(m.wParam) : char(0xC0 | (m.wParam >> 6)), m.wParam < 0x80 ? char(0) : char(0x80 | (m.wParam & 0x3F)), 0 }; frontEnd.OnText(text); break; }
            case 0x200: frontEnd.OnMouseMove(x, y); break;
            case 0x201: case 0x202: frontEnd.OnMouseButton(x, y, m.msg == 0x201); break;
            case 0x204: case 0x205: frontEnd.OnRightButton(x, y, m.msg == 0x204); break;
            default: break;
            }
        };
        auto input = [&](uint32_t msg, uint32_t wParam, int x, int y) {
            const wow::Playback::Message m{ msg, wParam, uint32_t(uint16_t(x)) | uint32_t(uint16_t(y)) << 16 };
            if (playback.Record(frontEnd.Frames(), m)) act(m);
        };
        // (round 633) a key or button as "Every key" moves it. A key moved to Ctrl, Shift or Alt holds that modifier
        // while it's held, and a Ctrl, Shift or Alt key moved to something else doesn't, so the game's modifier
        // checks (SDL_GetModState) follow the move
        auto modOf = [](int key) -> SDL_Keymod {
            switch (key)
            {
            case SDLK_LCTRL: return SDL_KMOD_LCTRL; case SDLK_RCTRL: return SDL_KMOD_RCTRL;
            case SDLK_LSHIFT: return SDL_KMOD_LSHIFT; case SDLK_RSHIFT: return SDL_KMOD_RSHIFT;
            case SDLK_LALT: return SDL_KMOD_LALT; case SDLK_RALT: return SDL_KMOD_RALT;
            default: return SDL_KMOD_NONE;
            }
        };
        auto remapped = [&](int pressed, bool down) {
            const int key = frontEnd.RemapKey(pressed);
            if (key == pressed) return key;
            SDL_Keymod mods = SDL_GetModState();
            if (modOf(pressed)) mods = SDL_Keymod(mods & ~modOf(pressed));
            if (modOf(key)) mods = down ? SDL_Keymod(mods | modOf(key)) : SDL_Keymod(mods & ~modOf(key));
            SDL_SetModState(mods);
            return key;
        };
        // (round 633) a key moved to Left click or Right click clicks where the pointer is
        auto click = [&](int key, bool down) {
            if (!active && down) return;
            float wx = 0, wy = 0;
            SDL_GetMouseState(&wx, &wy);
            int cx = -1, cy = -1;
            if (!video.ToGame(wx, wy, cx, cy)) { if (down) return; cx = cy = -1; }
            if (key == wow::input::ClickLeft) input(down ? 0x201 : 0x202, 0, cx, cy);
            else input(down ? 0x204 : 0x205, 0, cx, cy);
        };
        while (!done && !frontEnd.QuitRequested())
        {
            wow::Beat();
            SDL_Event event;
            bool closed = false;
            while (SDL_PollEvent(&event))
            {
                int x = 0, y = 0;
                switch (event.type)
                {
                case SDL_EVENT_QUIT: closed = true; break;
                case SDL_EVENT_KEY_DOWN:
                {
                    // (round 633, the owner: "everything should always be rebindable because of accessibility
                    // generally") the key as [Keys] "Every key" moves it, before anything else sees it (0: a key
                    // that has been moved away and given nothing); records keep the key it acts as
                    if (!event.key.repeat) frontEnd.NoteHeld(int(event.key.key), true);
                    const int key = remapped(int(event.key.key), true);
                    if (!key) break;
                    if (wow::input::IsClick(key)) { if (!event.key.repeat) click(key, true); break; }
                    if (key == SDLK_RETURN && (SDL_GetModState() & SDL_KMOD_ALT))
                    {
                        if (!event.key.repeat)
                        {
                            video.ToggleFullScreen();
                            SDL_SyncWindow(video.Window());
                            wow::Screen::windowed = !(SDL_GetWindowFlags(video.Window()) & SDL_WINDOW_FULLSCREEN);
                            if (wow::Screen::windowed && !windowSized) { sizeWindow(); windowSized = true; }
                        }
                    }
                    // (a network match: the match's pause, by its option, not the window's, update 282)
                    else if (key == SDLK_PAUSE) { if (!event.key.repeat) { if (frontEnd.MatchPlaying()) frontEnd.RequestMatchPause(); else setActive(!active); } }
                    // (the engine's own: Escape ends a playback; the game drops all input until the file ends)
                    else if (playback.Playing() && key == SDLK_ESCAPE) frontEnd.SetPlaybackState(playback.Recording(), false);
                    else if (active) input(0x100, VirtualFromKey(key), 0, 0);
                    break;
                }
                // MODERN: the window's size is kept as the player changes it (not while it fills the screen)
                case SDL_EVENT_WINDOW_RESIZED:
                    if (windowSized && !(SDL_GetWindowFlags(video.Window()) & (SDL_WINDOW_FULLSCREEN | SDL_WINDOW_MAXIMIZED | SDL_WINDOW_MINIMIZED)) &&
                        event.window.data1 >= 320 && event.window.data2 >= 240 && (event.window.data1 != setW || event.window.data2 != setH))
                        ini.SetString("WoW Engine", "Window Size", std::to_string(event.window.data1) + "," + std::to_string(event.window.data2));
                    break;
                case SDL_EVENT_WINDOW_FOCUS_LOST: setActive(false); frontEnd.ClearHeld(); break;
                case SDL_EVENT_WINDOW_FOCUS_GAINED: setActive(true); break;
                case SDL_EVENT_KEY_UP:
                {
                    frontEnd.NoteHeld(int(event.key.key), false);
                    const int key = remapped(int(event.key.key), false);
                    if (wow::input::IsClick(key)) click(key, false);
                    else if (key) input(0x101, VirtualFromKey(key), 0, 0);
                    break;
                }
                case SDL_EVENT_TEXT_INPUT:
                    // 0x102, a character at a time (the game's text is Latin-1; anything past it isn't recorded)
                    if (active)
                        for (const unsigned char* c = reinterpret_cast<const unsigned char*>(event.text.text); *c; c++)
                        {
                            uint32_t ch = *c;
                            if (ch >= 0xC0 && ch < 0xE0 && c[1]) { ch = (ch & 0x1F) << 6 | (c[1] & 0x3F); c++; }
                            else if (ch >= 0x80) continue;
                            if (ch < 0x100) input(0x102, ch, 0, 0);
                        }
                    break;
                case SDL_EVENT_MOUSE_MOTION:
                    if (video.ToGame(event.motion.x, event.motion.y, x, y)) input(0x200, 0, x, y);
                    else if (!playback.Playing()) frontEnd.OnMouseLeave();
                    break;
                case SDL_EVENT_WINDOW_MOUSE_LEAVE: if (!playback.Playing()) frontEnd.OnMouseLeave();
                    break;
                // MODERN: the wheel zooms the battle map (the game has no use for the wheel; it isn't recorded)
                case SDL_EVENT_MOUSE_WHEEL:
                    if (active && !playback.Playing()) frontEnd.OnWheel(event.wheel.y > 0 ? 1 : event.wheel.y < 0 ? -1 : 0);
                    break;
                case SDL_EVENT_MOUSE_BUTTON_DOWN:
                case SDL_EVENT_MOUSE_BUTTON_UP:
                {
                    // a press counts only inside the game's picture and while the game is active; a release always
                    // does (off the picture it's at -1, -1, over nothing), so nothing is left held
                    bool down = event.type == SDL_EVENT_MOUSE_BUTTON_DOWN;
                    bool inside = video.ToGame(event.button.x, event.button.y, x, y);
                    if (!inside) x = y = -1;
                    if (down && (!inside || !active)) break;
                    if (event.button.button == SDL_BUTTON_LEFT) input(down ? 0x201 : 0x202, 0, x, y);
                    else if (event.button.button == SDL_BUTTON_RIGHT) input(down ? 0x204 : 0x205, 0, x, y);
                    // (round 385) the middle and side buttons are keys the Keys screen can bind (core/InputNames.h)
                    else if (event.button.button == SDL_BUTTON_MIDDLE || event.button.button == SDL_BUTTON_X1 || event.button.button == SDL_BUTTON_X2)
                    {
                        const int button = wow::input::MouseBase + (event.button.button == SDL_BUTTON_MIDDLE ? 0 : event.button.button == SDL_BUTTON_X1 ? 1 : 2);
                        frontEnd.NoteHeld(button, down);
                        const int key = remapped(button, down);         // (round 633)
                        if (wow::input::IsClick(key)) click(key, down);
                        else if (key) input(down ? 0x100 : 0x101, VirtualFromKey(key), 0, 0);
                    }
                }
                    break;
                // (round 385) a game pad: opened as it's plugged in, its buttons keys the Keys screen can bind
                case SDL_EVENT_GAMEPAD_ADDED:
                    if (SDL_Gamepad* pad = SDL_OpenGamepad(event.gdevice.which)) SDL_Log("Game pad: %s", SDL_GetGamepadName(pad));
                    break;
                case SDL_EVENT_GAMEPAD_BUTTON_DOWN:
                case SDL_EVENT_GAMEPAD_BUTTON_UP:
                    if (active || event.type == SDL_EVENT_GAMEPAD_BUTTON_UP)
                    {
                        const bool down = event.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN;
                        const int button = wow::input::PadBase + int(event.gbutton.button);
                        frontEnd.NoteHeld(button, down);
                        const int key = remapped(button, down);         // (round 633)
                        if (wow::input::IsClick(key)) click(key, down);
                        else if (key) input(down ? 0x100 : 0x101, VirtualFromKey(key), 0, 0);
                    }
                    break;
                default: break;
                }
            }
            if (closed) { frontEnd.SaveOnClose(); break; }

            uint64_t now = SDL_GetTicksNS();
            lag += now - previous;
            previous = now;
            if (lag > TickNs * 5) lag = TickNs * 5; // don't try to catch up after a long stall
            while (lag >= TickNs)
            {
                // (a network match goes on with the window in the background: the other player is still playing)
                if (active || frontEnd.InMatch())
                {
                    // 0x403680: the playback's messages for this frame, then the frame
                    followMenu();
                    if (discord.Active())
                    {
                        const int where = frontEnd.PresenceState();
                        discord.Update(where == 4 ? wow::Discord::State::CdPlayer : where == 1 ? wow::Discord::State::Human :
                                       where == 2 ? wow::Discord::State::Martian : wow::Discord::State::Menu,
                                       frontEnd.PresenceTrack(), frontEnd.Human());
                    }
                    const bool was = playback.Playing();
                    for (const wow::Playback::Message& m : playback.Pump(frontEnd.Frames())) act(m);
                    if (was && !playback.Playing()) { SDL_Log("Playback finished"); frontEnd.SetPlaybackState(playback.Recording(), false); }
                    frontEnd.Update();
                }
                lag -= TickNs;
            }

            fitPicture();
            frontEnd.Draw(canvas);
            video.Present();
        }
    }
    catch (const std::exception& ex)
    {
        Fail(std::string("The engine stopped: ") + ex.what());
        exitCode = 1;
    }
    SDL_Quit();
    return exitCode;
}
