// WoWLauncher - the one program players start. Laid out like WoWRevived's WoWLauncher (and the original game's
// launcher): the fighting machine picture with the controls underneath.
//
// If the game folder is complete it offers Start Human Game / Start Martian Game, which run WoWEngine with
// --human or --martian (no Human.cd / MARTIAN.cd side marker is needed). Otherwise, or with "Install from
// Discs", it's the installer: it watches the drives (and any disc images picked with "Use Disc Images") for
// the Human and Martian discs, copies whichever are found and rips their music, and if only one is in, asks for
// the other and carries on by itself when it appears, whichever order they come in and whether they're in one
// drive or two. The copying is the wowinstall library's (src/install), the same as wowinstall-cli.
//
// Options, mainly for testing: --target <folder>, --install (open on the install screen), --image <.cue or
// .iso> (repeatable), --start (begin installing straight away), --options (open on the Options page), --tidy (open on its Tidy or shrink page, round 598), --screenshot <file.bmp> <seconds> (save the
// window after that long and close).
#include "Version.h"
#include "core/Bmp.h"
#include "core/GameFiles.h"
#include "core/TextOjd.h"
#include "core/Tidy.h"
#include "core/Zip.h"
#include "install/Installer.h"
#include "install/Shrink.h"
#include "launcher/OriginalOptions.h"
#include "launcher/Ui.h"
#include "platform/Launch.h"
#include "platform/Video.h"

#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include <algorithm>
#include <atomic>
#include <cctype>
#include <chrono>
#include <condition_variable>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <mutex>
#include <optional>
#include <string>
#include <thread>
#include <vector>

namespace fs = std::filesystem;
using namespace wow;
using namespace wow::install;

namespace
{
    // (round 424, the review) a path as UTF-8, whatever the system's code page (path::string() is the code page's on
    // Windows and throws on a name outside it)
    std::string Utf8(const fs::path& p)
    {
        const std::u8string u = p.u8string();
        return std::string(u.begin(), u.end());
    }

    // (round 427, the owner: "users can drop this over old installations with just the old wowrevived and it work")
    // an install made by WoWRevived's own launcher or the original installer has no [WoW Engine] "Language": it's
    // found the way WoWRevived found it (language.txt, which its language packs leave), then from the game's own
    // TEXT.ojd (its first sector's name against each of the release's five), then from the size of WoWRevived's
    // credits.png, and written into WoWRevived.ini, so the text, the manual and the engine's own words are the
    // install's language from the first start. Nothing else needs changing: the game's files are where the engine
    // reads them, and the original's WoW.exe and its DLLs are put in when "Play with" chooses it.
    std::vector<char> ReadAll(const fs::path& p);
    void AdoptOlderInstall(const fs::path& game)
    {
        if (!ReadSetting(game, "WoW Engine", "Language", "").empty()) return;
        static const char* const Names[] = { "English", "French", "German", "Italian", "Spanish" };
        static const char* const Codes[] = { "EN", "FR", "DE", "IT", "ES" };
        std::string found;
        std::error_code ec;
        {
            std::ifstream in(game / "language.txt");
            std::string line;
            if (in && std::getline(in, line))
            {
                while (!line.empty() && (line.back() == '\r' || line.back() == ' ')) line.pop_back();
                if (line.size() >= 3 && uint8_t(line[0]) == 0xEF) line.erase(0, 3);
                for (const char* n : Names)
                    if (SDL_strcasecmp(line.c_str(), n) == 0) found = n;
            }
        }
        if (found.empty())
            if (auto text = GameFiles(game).Resolve("TEXT.ojd"))
            {
                const fs::path base = SDL_GetBasePath() ? fs::path(SDL_GetBasePath()) : fs::path(".");
                try
                {
                    const std::vector<char> mine = ReadAll(*text);
                    const TextTable own = TextTable::Load(std::span<const uint8_t>(reinterpret_cast<const uint8_t*>(mine.data()), mine.size()), true);
                    for (size_t i = 0; i < std::size(Codes) && found.empty(); i++)
                        for (const fs::path& place : { base / "resources", base })
                        {
                            const std::vector<char> theirs = ReadAll(place / (std::string("TEXT-") + Codes[i] + ".ojd"));
                            if (theirs.empty()) continue;
                            const TextTable t = TextTable::Load(std::span<const uint8_t>(reinterpret_cast<const uint8_t*>(theirs.data()), theirs.size()), true);
                            if (!own.Get(2).empty() && own.Get(2) == t.Get(2)) { found = Names[i]; break; }
                        }
                }
                catch (const std::exception&) {}
            }
        if (found.empty())
            switch (fs::file_size(game / "credits.png", ec))
            {
            case 258221: found = "English"; break;
            case 292567: found = "French"; break;
            case 294349: found = "German"; break;
            case 258919: found = "Italian"; break;
            case 268939: found = "Spanish"; break;
            default: break;
            }
        if (found.empty()) return;
        WriteSetting(game, "WoW Engine", "Language", found);
        SDL_Log("An older install: its language, %s, taken into WoWRevived.ini", found.c_str());
    }

    // (round 428, the docs review) whether this system plays the HD .mp4 movies: Windows always (Media Foundation);
    // Linux and macOS through the ffmpeg and ffprobe programs where they're installed (platform/FfmpegMovie.cpp looks
    // in the PATH and the usual Homebrew and MacPorts places), and without them the .smk is played, so it mustn't go
    bool Mp4Playable()
    {
#ifdef _WIN32
        return true;
#else
        std::string dirs = SDL_getenv("PATH") ? SDL_getenv("PATH") : "";
        dirs += ":/opt/homebrew/bin:/usr/local/bin:/opt/local/bin:/usr/bin";
        auto found = [&](const char* program) {
            std::error_code ec;
            for (size_t at = 0; at <= dirs.size();)
            {
                const size_t end = std::min(dirs.find(':', at), dirs.size());
                if (end > at && fs::exists(fs::path(dirs.substr(at, end - at)) / program, ec)) return true;
                at = end + 1;
            }
            return false;
        };
        return found("ffmpeg") && found("ffprobe");
#endif
    }

    // (round 427) the original .smk movies that have WoWRevived's HD .mp4 beside them (FMV, FMV-Human, FMV-Martian),
    // counted, and with remove, taken away; their count and size
    std::pair<int, uint64_t> SmkWithMp4(const fs::path& game, bool remove)
    {
        int count = 0;
        uint64_t bytes = 0;
        std::error_code ec;
        for (const char* folder : { "FMV", "FMV-Human", "FMV-Martian" })
            for (const auto& e : fs::directory_iterator(game / folder, ec))
            {
                std::string ext = Utf8(e.path().extension());
                for (char& c : ext) c = char(std::tolower(static_cast<unsigned char>(c)));
                if (ext != ".smk" || !e.is_regular_file(ec)) continue;
                bool hd = false;
                for (const char* mp4 : { ".mp4", ".MP4" })
                {
                    fs::path m = e.path();
                    m.replace_extension(mp4);
                    if (fs::exists(m, ec)) hd = true;
                }
                if (!hd) continue;
                const uint64_t size = fs::file_size(e.path(), ec);
                if (remove && !fs::remove(e.path(), ec)) continue;
                count++;
                bytes += size;
            }
        return { count, bytes };
    }

    // (round 412) a file's bytes, to tell whether the release's copy of a file differs from the one in place
    std::vector<char> ReadAll(const fs::path& p)
    {
        std::ifstream in(p, std::ios::binary);
        return std::vector<char>(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
    }

    // (round 420, the owner) the install's language when its manual has no scan yet (German, Spanish), else ""
    std::string MissingManual(const fs::path& game)
    {
        std::string language = ReadSetting(game, "WoW Engine", "Language", "English");
        std::string lower = language;
        for (char& c : lower) c = char(std::tolower(static_cast<unsigned char>(c)));
        std::error_code ec;
        if ((lower == "german" || lower == "spanish") && !fs::exists(game / ("wotw-man-" + lower + "-v1.pdf"), ec)) return language;
        return {};
    }

    // (round 419) the game's manual as the install laid it out (wotw-man-<language>-v1.pdf in the game's folder): the
    // install's language first, else any; "" with none
    fs::path ManualPath(const fs::path& game)
    {
        std::error_code ec;
        std::string language = ReadSetting(game, "WoW Engine", "Language", "English");
        for (char& c : language) c = char(std::tolower(static_cast<unsigned char>(c)));
        const fs::path own = game / ("wotw-man-" + language + "-v1.pdf");
        if (fs::exists(own, ec)) return own;
        // (round 420) the German and Spanish manuals have never been scanned (README: "WANTED: Regional Manuals"): for
        // those installs the launcher says so (MissingManual) rather than opening another language's
        if (!MissingManual(game).empty()) return {};
        for (const auto& e : fs::directory_iterator(game, ec))
        {
            const std::string name = Utf8(e.path().filename());
            if (name.rfind("wotw-man-", 0) == 0 && e.path().extension() == ".pdf") return e.path();
        }
        return {};
    }

    // (round 419, the owner: "all the readmes and documentation in general for customising the game in infinite
    // ways") every guide a release carries beside the launcher: the README and the patch notes first, then the players'
    // and modders' guides (README-*.txt), WoWRevived's engine limits and language pack tutorial, and the folders'
    // own readmes (Mods, Icons, Fractals, Campaigns), each with a title; a build run's readme folder stands in
    std::vector<std::pair<std::string, fs::path>> Guides()
    {
        const fs::path base = SDL_GetBasePath() ? fs::path(SDL_GetBasePath()) : fs::path(".");
        std::vector<std::pair<std::string, fs::path>> out;
        std::error_code ec;
        auto add = [&](const std::string& title, const fs::path& p) {
            if (!fs::exists(p, ec)) return;
            for (const auto& [t, q] : out) if (fs::equivalent(q, p, ec)) return;
            out.push_back({ title, p });
        };
        add("Building WoW Engine (its README)", base / "README.md");
        add("Patch notes", base / "PATCHNOTES.md");
        std::vector<fs::path> readmes;
        for (const fs::path& folder : { base, base / "readme", base / ".." / "WoWEngine" / "readme" })
            for (const auto& e : fs::directory_iterator(folder, ec))
            {
                const std::string name = Utf8(e.path().filename());
                if (name.rfind("README-", 0) == 0 && e.path().extension() == ".txt") readmes.push_back(e.path());
            }
        // each by its title, in the order a player would want them (the questions and answers first); one with no title
        // here (a mod's own) by its name
        static const std::pair<const char*, const char*> Titles[] = {
            { "FAQ", "Questions and answers" }, { "SKIRMISH", "Skirmishes, seeds and replays" }, { "MULTIPLAYER", "Multiplayer" },
            { "RELAY", "Running a relay server" }, { "CUSTOM-CAMPAIGNS", "Custom campaigns" }, { "MODS", "Mods" },
            { "OVERRIDE", "Replacing pictures (overrides)" }, { "TEXTURE-PACKS", "Texture packs" }, { "SOUNDS", "Sounds and music" },
            { "WALKABOUT", "Walk about" }, { "MACOS", "macOS" } };
        auto rank = [&](const fs::path& p) {
            const std::string key = Utf8(p.stem()).substr(7);
            for (size_t i = 0; i < std::size(Titles); i++) if (key == Titles[i].first) return int(i);
            return int(std::size(Titles));
        };
        std::sort(readmes.begin(), readmes.end(), [&](const fs::path& a, const fs::path& b) {
            return rank(a) != rank(b) ? rank(a) < rank(b) : a.filename() < b.filename(); });
        for (const fs::path& p : readmes)
        {
            const std::string key = Utf8(p.stem()).substr(7);
            std::string t = key;
            for (char& c : t) if (c == '-') c = ' ';
            for (const auto& [k, title] : Titles) if (key == k) t = title;
            bool seen = false;
            for (const auto& [title, q] : out) if (q.filename() == p.filename()) seen = true;
            if (!seen) out.push_back({ t, p });
        }
        add("The original engine's limits (WoWRevived)", base / "ENGINE_LIMITS.md");
        add("Language packs (WoWRevived)", base / "LANGUAGE-PACK-TUTORIAL.md");
        for (const char* folder : { "Mods", "Icons", "Fractals", "Campaigns" })
            for (const char* name : { "README.txt", "README.md" })
                add(std::string("The ") + folder + " folder", base / folder / name);
        add("Third-party licences", base / "THIRD-PARTY.txt");
        return out;
    }

    // a file opened by the system's own program for it (SDL_OpenURL: the browser, a PDF reader), on every platform
    void OpenFile(const fs::path& file)
    {
        if (file.empty()) return;
        std::error_code ec;
        // (round 424, the review) UTF-8, every byte but the unreserved ones and the separators percent-encoded, so a
        // folder with accents, spaces, '%', '#' or '?' in its name opens
        const std::u8string u = fs::absolute(file, ec).generic_u8string();
        const std::string path(u.begin(), u.end());
        std::string url = "file://";
        if (!path.empty() && path[0] != '/') url += '/';
        for (char c : path)
        {
            const unsigned char b = static_cast<unsigned char>(c);
            if (std::isalnum(b) || c == '/' || c == ':' || c == '-' || c == '_' || c == '.' || c == '~') url += c;
            else { char hex[4]; std::snprintf(hex, sizeof hex, "%%%02X", b); url += hex; }
        }
        if (!SDL_OpenURL(url.c_str())) SDL_Log("Couldn't open %s: %s", url.c_str(), SDL_GetError());
    }

    constexpr int Width = 424, Height = 504; // WoWLauncher's client size

    struct FoundDisc
    {
        std::string source;
        Side side = Side::Unknown;
        std::string language;
        size_t tracks = 0;
    };

    enum class Phase { Ready, Waiting, Copying, NeedOtherDisc, Done, Failed, Downloading, Shrinking };  // (Shrinking: round 597) // Ready: installed, the launcher screen

    struct Cancelled {};

    // Everything the worker thread and the window share, behind one lock.
    struct State
    {
        std::mutex lock;
        std::vector<FoundDisc> discs;          // last scan of the drives and picked images
        std::vector<std::string> images;       // .cue / .iso files picked by hand
        fs::path target;
        Phase phase = Phase::Waiting;
        std::string message;
        double progress = 0;
        InstallResult result;
        bool startRequested = false, skipRequested = false;
        std::string hdUrl, hdLanguage;          // (round 430) the HD movies' zip being fetched, and for which release
        std::string hdDone;                     // what the fetch came to, said when the launcher screen comes back
        bool hdPaused = false, hdCancel = false; // (round 431) the download's Pause / Resume and Cancel
        std::string shrinkDone;                 // (round 597) what Tidy or shrink the install's shrinking came to
        std::atomic<bool> quit{ false };
        std::condition_variable wake;
    };

    std::string SideName(Side s) { return s == Side::Human ? "Human" : s == Side::Martian ? "Martian" : "?"; }

    std::vector<FoundDisc> Scan(const std::vector<std::string>& images)
    {
        std::vector<FoundDisc> found;
        std::vector<std::string> sources = images;
        for (const auto& drive : FindDrives()) sources.push_back(drive.string());
        for (const std::string& source : sources)
        {
            try
            {
                auto disc = OpenDisc(source);
                DiscInfo info = Identify(*disc);
                if (info.side == Side::Unknown) continue;
                found.push_back({ source, info.side, info.language, disc->Tracks().size() });
            }
            catch (const std::exception&) {} // an empty drive or something that isn't one of the discs
        }
        return found;
    }

    // (round 430, TASKLIST C0i, the owner: WoWRevived's HD movies, one zip a region, "download unpack and work")
    // HD-MOVIES.txt beside the launcher: a line for each region's zip, "English = <link>" (the five releases'
    // names); the updater may bring a newer list. The install's region is the release its speech and movies came
    // from ([WoW Engine] "Human disc language", which the installer writes), its text's language standing in.
    std::string HdMoviesUrl(const fs::path& game, std::string& language)
    {
        language = ReadSetting(game, "WoW Engine", "Human disc language", "");
        if (language.empty()) language = ReadSetting(game, "WoW Engine", "Language", "English");
        const fs::path base = SDL_GetBasePath() ? fs::path(SDL_GetBasePath()) : fs::path(".");
        std::ifstream in(base / "HD-MOVIES.txt");
        std::string line;
        while (std::getline(in, line))
        {
            while (!line.empty() && (line.back() == '\r' || line.back() == ' ')) line.pop_back();
            const size_t eq = line.find('=');
            if (line.empty() || line[0] == '#' || line[0] == ';' || eq == std::string::npos) continue;
            std::string key = line.substr(0, eq), value = line.substr(eq + 1);
            while (!key.empty() && key.back() == ' ') key.pop_back();
            while (!value.empty() && value.front() == ' ') value.erase(value.begin());
            if (SDL_strcasecmp(key.c_str(), language.c_str()) == 0 && (value.rfind("https://", 0) == 0 || value.rfind("http://", 0) == 0)) return value;
        }
        return {};
    }

    // whether the HD movies are in: an .mp4 in FMV-Human or FMV-Martian
    bool HdMoviesThere(const fs::path& game)
    {
        std::error_code ec;
        for (const char* folder : { "FMV-Human", "FMV-Martian" })
            for (const auto& e : fs::directory_iterator(game / folder, ec))
            {
                std::string ext = e.path().extension().string();
                for (char& c : ext) c = char(std::tolower(static_cast<unsigned char>(c)));
                if (ext == ".mp4") return true;
            }
        return false;
    }

    // a program run to its end, its output kept (SDL's process functions: curl is on Windows 10 and later, macOS and
    // Linux); -1 if it couldn't be started
    int RunCaptured(const std::vector<std::string>& args, std::string& output)
    {
        std::vector<const char*> argv;
        for (const std::string& a : args) argv.push_back(a.c_str());
        argv.push_back(nullptr);
        SDL_Process* p = SDL_CreateProcess(argv.data(), true);
        if (!p) return -1;
        size_t size = 0;
        int code = -1;
        if (void* data = SDL_ReadProcess(p, &size, &code)) { output.assign(static_cast<const char*>(data), size); SDL_free(data); }
        SDL_DestroyProcess(p);
        return code;
    }

    // the zip fetched with curl into the game's folder (its size first, from the server, for the bar and the time
    // left), its FMV, FMV-Human and FMV-Martian folders taken out over the game's (a zip with them one folder down is
    // read the same), then the zip removed
    void FetchHdMovies(State& s, const fs::path& game, const std::string& url, const std::string& language)
    {
        auto say = [&](const std::string& m, double fraction) {
            std::lock_guard<std::mutex> l(s.lock);
            s.message = m;
            s.progress = fraction;
        };
        say("Asking how large the HD movies are...", 0);
        uint64_t total = 0;
        {
            std::string head;
            RunCaptured({ "curl", "-sIL", "--max-time", "30", url }, head);
            for (size_t at = 0; at < head.size();)
            {
                const size_t end = std::min(head.find('\n', at), head.size());
                std::string line = head.substr(at, end - at);
                at = end + 1;
                if (SDL_strncasecmp(line.c_str(), "content-length:", 15) == 0) total = std::strtoull(line.c_str() + 15, nullptr, 10);
            }
        }
        // (round 435) a link that redirects to storage signed for downloads (GitHub's releases) may refuse a header-only
        // request: then its first byte is asked for, and the whole size read from Content-Range ("bytes 0-0/<size>")
        if (total < 1024)
        {
            std::string head;
            total = 0;
#ifdef _WIN32
            const char* nowhere = "NUL";
#else
            const char* nowhere = "/dev/null";
#endif
            RunCaptured({ "curl", "-sL", "--max-time", "30", "-r", "0-0", "-D", "-", "-o", nowhere, url }, head);
            for (size_t at = 0; at < head.size();)
            {
                const size_t end = std::min(head.find('\n', at), head.size());
                std::string line = head.substr(at, end - at);
                at = end + 1;
                if (SDL_strncasecmp(line.c_str(), "content-range:", 14) == 0)
                    if (const size_t slash = line.rfind('/'); slash != std::string::npos) total = std::strtoull(line.c_str() + slash + 1, nullptr, 10);
            }
        }
        const fs::path zipFile = game / ("WoWRevived-HD-movies-" + language + ".zip"), part = game / ("WoWRevived-HD-movies-" + language + ".zip.part");
        std::error_code ec;
        const std::string partName = part.string();
        // (round 431, the owner: "you should be able to pause the download or cancel it") curl run until the file is
        // whole; Pause stops it and keeps what's come (Resume, or the next time, carries on from there with curl's
        // -C -), Cancel stops it and throws the part away. A server that won't resume starts it again from nothing.
        bool fresh = !fs::exists(part, ec);
        uint64_t startedAt = fs::exists(part, ec) ? fs::file_size(part, ec) : 0;
        uint64_t started = SDL_GetTicks();
        for (;;)
        {
            std::vector<const char*> argv = { "curl", "-sSfL", "--retry", "3" };
            if (!fresh) { argv.push_back("-C"); argv.push_back("-"); }
            argv.insert(argv.end(), { "-o", partName.c_str(), url.c_str(), nullptr });
            SDL_Process* p = SDL_CreateProcess(argv.data(), false);
            if (!p) throw std::runtime_error("curl couldn't be started (it comes with Windows 10 and later, macOS and Linux)");
            int code = -1;
            bool paused = false, cancelled = false;
            while (!SDL_WaitProcess(p, false, &code))
            {
                {
                    std::lock_guard<std::mutex> l(s.lock);
                    paused = s.hdPaused;
                    cancelled = s.hdCancel;
                }
                if (s.quit || paused || cancelled) { SDL_KillProcess(p, true); SDL_WaitProcess(p, true, &code); break; }
                SDL_Delay(250);
                const uint64_t got = fs::exists(part, ec) ? fs::file_size(part, ec) : 0;
                const double seconds = double(SDL_GetTicks() - started) / 1000.0;
                const double rate = seconds > 0.5 ? double(got - std::min(got, startedAt)) / seconds : 0.0;
                char text[200];
                if (total)
                {
                    const double left = rate > 1 ? double(total - std::min(total, got)) / rate : 0;
                    std::snprintf(text, sizeof text, "Downloading the HD movies (%s): %llu of %llu MB, %.1f MB/s, %s left", language.c_str(),
                                  (unsigned long long)(got >> 20), (unsigned long long)(total >> 20), rate / 1048576.0,
                                  left <= 0 ? "a moment" : left < 90 ? (std::to_string(int(left)) + " s").c_str() : (std::to_string(int(left / 60 + 0.5)) + " min").c_str());
                }
                else std::snprintf(text, sizeof text, "Downloading the HD movies (%s): %llu MB, %.1f MB/s", language.c_str(), (unsigned long long)(got >> 20), rate / 1048576.0);
                say(text, total ? 0.8 * double(got) / double(total) : 0);
            }
            SDL_DestroyProcess(p);
            if (s.quit) throw Cancelled{};      // (the part kept: the next time carries on from it)
            if (cancelled) { fs::remove(part, ec); throw std::runtime_error("the download was cancelled"); }
            if (paused)
            {
                const uint64_t got = fs::exists(part, ec) ? fs::file_size(part, ec) : 0;
                say("Paused at " + std::to_string(got >> 20) + (total ? " of " + std::to_string(total >> 20) : std::string()) + " MB: Resume carries on from there",
                    total ? 0.8 * double(got) / double(total) : 0);
                for (;;)
                {
                    SDL_Delay(200);
                    std::lock_guard<std::mutex> l(s.lock);
                    if (s.quit) throw Cancelled{};
                    if (s.hdCancel) { fs::remove(part, ec); throw std::runtime_error("the download was cancelled"); }
                    if (!s.hdPaused) break;
                }
                fresh = false;
                startedAt = fs::exists(part, ec) ? fs::file_size(part, ec) : 0;
                started = SDL_GetTicks();
                continue;
            }
            if (code == 33 && !fresh) { fs::remove(part, ec); fresh = true; startedAt = 0; continue; }   // (no resuming there)
            if (code != 0) throw std::runtime_error("the download stopped (curl " + std::to_string(code) + "); start it again to carry on");
            break;
        }
        fs::rename(part, zipFile, ec);
        if (ec) throw std::runtime_error("the download couldn't be put in place");
        // only the movies' folders, whatever their case; one folder above them in the zip is taken off
        auto keep = [](const std::string& name) {
            std::string lower = name;
            for (char& c : lower) c = char(std::tolower(static_cast<unsigned char>(c)));
            for (const char* f : { "fmv/", "fmv-human/", "fmv-martian/" })
                if (lower.rfind(f, 0) == 0) return true;
            return false;
        };
        std::string prefix;
        for (const auto& e : zip::List(zipFile))
        {
            const std::string n = zip::SafeName(e.name);
            if (keep(n)) { prefix.clear(); break; }
            if (const size_t slash = n.find('/'); slash != std::string::npos && keep(n.substr(slash + 1))) prefix = n.substr(0, slash + 1);
        }
        const fs::path into = prefix.empty() ? game : game / "WoWLauncher-unpack";
        const size_t written = zip::Extract(zipFile, into, [&](const std::string& n) {
            return prefix.empty() ? keep(n) : n.rfind(prefix, 0) == 0 && keep(n.substr(prefix.size()));
        }, [&](uint64_t done, uint64_t all) {
            say("Unpacking the HD movies: " + std::to_string(done >> 20) + " of " + std::to_string(all >> 20) + " MB", 0.8 + (all ? 0.2 * double(done) / double(all) : 0));
        });
        if (!prefix.empty())
        {
            // the movies' folders moved up from the one the zip had them in
            for (const char* f : { "FMV", "FMV-Human", "FMV-Martian" })
                for (const auto& e : fs::recursive_directory_iterator(into / prefix / f, ec))
                    if (e.is_regular_file(ec))
                    {
                        const fs::path to = game / f / fs::relative(e.path(), into / prefix / f, ec);
                        fs::create_directories(to.parent_path(), ec);
                        fs::remove(to, ec);
                        fs::rename(e.path(), to, ec);
                    }
            fs::remove_all(into, ec);
        }
        fs::remove(zipFile, ec);
        std::lock_guard<std::mutex> l(s.lock);
        s.hdDone = std::to_string(written) + " HD movies (" + language + ") installed. The launcher's Install again or repair can now remove "
                   "the original movies they replace.";
        SDL_Log("HD movies: %zu files from %s", written, url.c_str());
    }

    void Worker(State& s)
    {
        while (!s.quit)
        {
            std::vector<std::string> images;
            bool start = false, skip = false;
            Phase phase;
            {
                std::lock_guard<std::mutex> l(s.lock);
                images = s.images;
                phase = s.phase;
                start = s.startRequested;
                skip = s.skipRequested;
                s.startRequested = s.skipRequested = false;
            }

            if (phase == Phase::Downloading)
            {
                std::string url, language;
                fs::path game;
                {
                    std::lock_guard<std::mutex> l(s.lock);
                    url = s.hdUrl;
                    language = s.hdLanguage;
                    game = s.target;
                }
                try { FetchHdMovies(s, game, url, language); }
                catch (const Cancelled&) { return; }
                catch (const std::exception& ex)
                {
                    std::lock_guard<std::mutex> l(s.lock);
                    s.hdDone = std::string("The HD movies weren't installed: ") + ex.what();
                    SDL_Log("HD movies: %s", ex.what());
                }
                std::lock_guard<std::mutex> l(s.lock);
                s.phase = Phase::Ready;
                continue;
            }
            if (phase == Phase::Shrinking)
            {
                // (round 597, V034-PLAN 7.9) the install made smaller (install/Shrink): Options, Tidy or shrink
                fs::path game;
                {
                    std::lock_guard<std::mutex> l(s.lock);
                    game = s.target;
                }
                std::string said;
                try
                {
                    const ShrinkResult r = Shrink(game, ShrinkSettings(game), [&](const std::string& message, double fraction) {
                        if (s.quit) throw Cancelled{};
                        std::lock_guard<std::mutex> l(s.lock);
                        s.message = ui::ToLatin1(message);
                        s.progress = fraction;
                    });
                    for (const std::string& line : r.lines) SDL_Log("Shrink: %s", line.c_str());
                    said = "The install is " + std::to_string(r.saved / (1024 * 1024)) + " MB smaller" +
                           (r.failed ? std::string(" (some files left as they were: see the log)") : std::string(" (each file in the log)"));
                }
                catch (const Cancelled&) { return; }
                catch (const std::exception& ex) { said = std::string("The install wasn't made smaller: ") + ex.what(); }
                std::lock_guard<std::mutex> l(s.lock);
                s.shrinkDone = ui::ToLatin1(said);
                s.phase = Phase::Ready;
                continue;
            }
            if (phase == Phase::Waiting || phase == Phase::NeedOtherDisc)
            {
                std::vector<FoundDisc> found = Scan(images);
                std::lock_guard<std::mutex> l(s.lock);
                s.discs = found;
                if (phase == Phase::NeedOtherDisc && skip)
                {
                    Finish(InstallOptions{ s.target, true }, s.result);
                    s.phase = Phase::Done;
                    continue;
                }
                // start when asked, or carry on by itself once the missing disc turns up
                bool missingArrived = false;
                if (phase == Phase::NeedOtherDisc)
                    for (const FoundDisc& d : found)
                        missingArrived |= (d.side == Side::Human && !s.result.humanDisc) || (d.side == Side::Martian && !s.result.martianDisc);
                if ((start && !found.empty()) || missingArrived) s.phase = Phase::Copying;
            }

            Phase now;
            {
                std::lock_guard<std::mutex> l(s.lock);
                now = s.phase;
            }
            if (now == Phase::Copying)
            {
                InstallOptions options;
                std::vector<FoundDisc> discs;
                InstallResult result;
                {
                    std::lock_guard<std::mutex> l(s.lock);
                    options = { s.target, true };
                    discs = s.discs;
                    result = s.result;
                }
                try
                {
                    for (const FoundDisc& d : discs)
                    {
                        if ((d.side == Side::Human && result.humanDisc) || (d.side == Side::Martian && result.martianDisc)) continue;
                        auto disc = OpenDisc(d.source);
                        CopyDisc(*disc, options, [&](const std::string& message, double fraction) {
                            if (s.quit) throw Cancelled{};
                            std::lock_guard<std::mutex> l(s.lock);
                            s.message = ui::ToLatin1(message);
                            s.progress = fraction;
                        }, result);
                    }
                    bool both = false;
                    {
                        std::lock_guard<std::mutex> l(s.lock);
                        s.result = result;
                        both = result.humanDisc && result.martianDisc;
                        if (both) Finish(options, s.result);
                        else s.phase = Phase::NeedOtherDisc;
                    }
                    if (both)
                    {
                        // (round 597, V034-PLAN 7.9) [Install] "Smaller archives" and "Music as FLAC": the install
                        // made smaller as it ends (install/Shrink), every file checked first
                        const ShrinkOptions shrink = ShrinkSettings(options.target);
                        if (shrink.archives || shrink.music)
                        {
                            const ShrinkResult r = Shrink(options.target, shrink, [&](const std::string& message, double fraction) {
                                if (s.quit) throw Cancelled{};
                                std::lock_guard<std::mutex> l(s.lock);
                                s.message = ui::ToLatin1(message);
                                s.progress = fraction;
                            });
                            for (const std::string& line : r.lines) SDL_Log("Shrink: %s", line.c_str());
                        }
                        std::lock_guard<std::mutex> l(s.lock);
                        s.phase = Phase::Done;
                    }
                }
                catch (const Cancelled&) { return; }
                catch (const std::exception& ex)
                {
                    std::lock_guard<std::mutex> l(s.lock);
                    s.phase = Phase::Failed;
                    s.message = ui::ToLatin1(ex.what());
                }
                continue;
            }

            std::unique_lock<std::mutex> l(s.lock);
            s.wake.wait_for(l, std::chrono::milliseconds(1500), [&] { return s.quit.load() || s.startRequested || s.skipRequested; });
        }
    }

    // SDL's file dialogs answer on their own schedule (and thread); the answer is picked up by the main loop.
    struct DialogAnswer
    {
        std::mutex lock;
        std::optional<std::string> folder;
        std::vector<std::string> images;
    };

    void SDLCALL FolderPicked(void* userdata, const char* const* files, int)
    {
        auto* answer = static_cast<DialogAnswer*>(userdata);
        if (!files || !files[0]) return;
        std::lock_guard<std::mutex> l(answer->lock);
        answer->folder = files[0];
    }

    void SDLCALL ImagesPicked(void* userdata, const char* const* files, int)
    {
        auto* answer = static_cast<DialogAnswer*>(userdata);
        if (!files) return;
        std::lock_guard<std::mutex> l(answer->lock);
        for (int i = 0; files[i]; i++) answer->images.push_back(files[i]);
    }

    struct Picture
    {
        std::vector<uint32_t> pixels;
        int w = 0, h = 0;
    };

    Picture LoadPicture()
    {
        Picture p;
        std::string path = std::string(SDL_GetBasePath() ? SDL_GetBasePath() : "") + "launcher.bmp";
        SDL_Surface* loaded = SDL_LoadBMP(path.c_str());
        if (!loaded) return p;
        SDL_Surface* rgb = SDL_ConvertSurface(loaded, SDL_PIXELFORMAT_XRGB8888);
        SDL_DestroySurface(loaded);
        if (!rgb) return p;
        p.w = rgb->w;
        p.h = rgb->h;
        p.pixels.resize(size_t(p.w) * p.h);
        for (int y = 0; y < p.h; y++)
            std::memcpy(p.pixels.data() + size_t(y) * p.w, static_cast<uint8_t*>(rgb->pixels) + size_t(y) * rgb->pitch, size_t(p.w) * 4);
        SDL_DestroySurface(rgb);
        return p;
    }

    fs::path EnginePath()
    {
        fs::path base = SDL_GetBasePath() ? SDL_GetBasePath() : "";
#ifdef _WIN32
        return base / "WoWEngine.exe";
#else
        return base / "WoWEngine";
#endif
    }

    bool HasMusic(const fs::path& target, const char* folder)
    {
        std::error_code ec;
        auto dir = GameFiles(target).Resolve(folder);
        if (!dir) return false;
        for (const auto& entry : fs::directory_iterator(*dir, ec))
        {
            std::string ext = entry.path().extension().string();
            for (char& c : ext) c = char(std::tolower(static_cast<unsigned char>(c)));
            if (ext == ".wav" || ext == ".flac") return true;    // (round 597: FLAC, install/Shrink)
        }
        return false;
    }

    // The launcher screen's notice when music is missing: what's wrong, why, and what it means for the game.
    std::string MusicNotice(const fs::path& target)
    {
        bool human = HasMusic(target, "Music-Human"), martian = HasMusic(target, "Music-Martian");
        if (human && martian) return {};
        std::string which = !human && !martian ? "Human or Martian" : !human ? "Human" : "Martian";
        return "No " + which + " music was found, so the game will play without it. Options, Install again or repair, "
               "with the real disc or a .bin/.cue image (not an .iso), adds it and copies nothing else again.";
    }

    bool Installed(const fs::path& target) { return GameFiles(target).IsComplete(); }

    // (round 420, the owner: the original executable "doesn't work with the new layouts ... figure out the best there")
    // The original reads its four screen backgrounds (humanbd, martbd, legal1, legal2) from DAT, made for 640 x 480;
    // WoWRevived's launcher moved the right size's in from DAT-EXTRA. WoW Engine keeps them in dat\extra\<size>\ and
    // never moves anything. So before the original starts, the size its WoWRevived.ini names ([Screen] "Size") has
    // its four copied into DAT (a file there kept as .previous once), the copies listed in DAT\WoWLauncher-sizes.txt;
    // before WoW Engine starts they're taken away again and the kept ones put back, so each executable sees its own.
    // (round 623: the files themselves listed by launcher/OriginalOptions' FilesForOriginal)

    void UndoOriginalSizes(const fs::path& game)
    {
        std::error_code ec;
        const fs::path list = game / "DAT" / "WoWLauncher-sizes.txt";
        std::ifstream in(list);
        if (!in) return;
        std::string name;
        while (std::getline(in, name))
        {
            if (name.empty()) continue;
            const fs::path file = game / "DAT" / name;
            fs::remove(file, ec);
            fs::path kept = file;
            kept += ".previous";
            if (fs::exists(kept, ec)) fs::rename(kept, file, ec);
        }
        in.close();
        fs::remove(list, ec);
        SDL_Log("The original's screen backgrounds taken out of DAT");
    }

    void PrepareOriginalSizes(const fs::path& game)
    {
        UndoOriginalSizes(game);
        std::error_code ec;
        const fs::path base = SDL_GetBasePath() ? fs::path(SDL_GetBasePath()) : fs::path(".");
        // (round 623) everything the original needs in DAT for this start (launcher/OriginalOptions: the resolution's
        // backgrounds and war map, Enhanced Assets, the larger minimaps' counters), each one already there kept as
        // .previous once, listed for UndoOriginalSizes
        const std::vector<wow::launcher::original::Put> files = wow::launcher::original::FilesForOriginal(game, base);
        if (files.empty()) return;
        std::ofstream list(game / "DAT" / "WoWLauncher-sizes.txt");
        for (const auto& f : files)
        {
            const fs::path to = game / "DAT" / f.as;
            if (fs::exists(to, ec))
            {
                fs::path kept = to;
                kept += ".previous";
                if (!fs::exists(kept, ec)) fs::rename(to, kept, ec);
            }
            fs::copy_file(f.from / f.name, to, fs::copy_options::overwrite_existing, ec);
            list << f.as << "\n";
        }
        SDL_Log("The original's files put in DAT: %zu (its resolution's, Enhanced Assets, the larger minimaps' counters)", files.size());
    }

    // (round 420, the owner: "extract the new launcher into the old installations" and have it update the install) a
    // release extracted over an older one: the launcher sees the update number change ([Launcher] "Installed update")
    // and brings the install up to date. The game's text (the engine's new words) and the extras are merged at every
    // start already, and each new setting is added to WoWRevived.ini with its description when the game next reads it;
    // nothing needs the discs again. What it did is said on the launcher's screen once.
    std::string UpdateInstall(const fs::path& game)
    {
        const std::string was = ReadSetting(game, "Launcher", "Installed update", "");
        const std::string now = std::to_string(WOWENGINE_UPDATE);
        if (was == now) return {};
        WriteSetting(game, "Launcher", "Installed update", now);
        UndoOriginalSizes(game);    // (made again for the original's next start, from the new release's files)
        // (round 620) a release dropped over an older install: the original's map mistakes put right in its
        // MAPS\MAPS.WoW (core/MapRepairs) as a fresh install does, for the original game too; a map already right is
        // left as it is, so each new update can run it again
        {
            wow::install::InstallResult repaired;
            RepairMaps(game, repaired);
            for (const std::string& n : repaired.repaired) SDL_Log("Maps: %s", n.c_str());
            for (const std::string& w : repaired.warnings) SDL_Log("Maps: %s", w.c_str());
        }
        if (was.empty()) return {};
        SDL_Log("The install brought up to date: update %s to %s", was.c_str(), now.c_str());
        return "Updated to v" + std::string(WOWENGINE_VERSION) + " (update " + now + ", from update " + was +
               "): the game's text and files brought up to date; the patch notes are in Options.";
    }
}

int main(int argc, char** argv)
{
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS))
    {
        SDL_Log("SDL_Init failed: %s", SDL_GetError());
        return 1;
    }

    State state;
    state.target = SDL_GetBasePath() ? fs::path(SDL_GetBasePath()) : fs::current_path();
    fs::path screenshot;
    double screenshotSeconds = 0;
    bool openOptions = false;
    bool openTidy = false;
    bool openNotes = false;
    bool openGuides = false, getHdMovies = false;
    int openOriginal = 0;       // (round 623) 1 the original game's options, 2 its Advanced page
    bool installScreen = false;
    for (int i = 1; i < argc; i++)
    {
        std::string arg = argv[i];
        if (arg == "--target" && i + 1 < argc) state.target = argv[++i];
        else if (arg == "--install") installScreen = true;
        else if (arg == "--image" && i + 1 < argc) state.images.push_back(argv[++i]);
        else if (arg == "--start") { state.startRequested = true; installScreen = true; }
        else if (arg == "--screenshot" && i + 2 < argc) { screenshot = argv[++i]; screenshotSeconds = std::atof(argv[++i]); }
        else if (arg == "--tidy") { openOptions = true; openTidy = true; }   // (round 598: open on Tidy or shrink)
        else if (arg == "--options") openOptions = true;      // (round 399: open on the Options page)
        else if (arg == "--notes") { openOptions = true; openNotes = true; }   // (round 419: open on the patch notes)
        else if (arg == "--guides") { openOptions = true; openGuides = true; } // (round 419: open on the guides)
        else if (arg == "--original-options") { openOptions = true; openOriginal = 1; }   // (round 623)
        else if (arg == "--original-advanced") { openOptions = true; openOriginal = 2; }
        else if (arg == "--get-hd-movies") getHdMovies = true;   // (round 430: the HD movies fetched at once, for scripts)
    }
    // WoWRevived's updated text for each language is in "resources" beside the programs (a build run where it was
    // made: the source's). The install puts the one for the discs' language in as the game's TEXT.ojd; a game
    // that is installed already gets it now.
    {
        // (a release's folder beside the programs is deleted once its file has been copied in; the source's,
        // which a build run where it was made uses, never is)
        std::vector<std::pair<fs::path, bool>> places;
        if (const char* base = SDL_GetBasePath()) places.emplace_back(fs::path(base) / "resources", true);
#ifdef WOWENGINE_SOURCE_DIR
        places.emplace_back(fs::path(WOWENGINE_SOURCE_DIR) / "resources", false);
#endif
        for (const auto& [place, remove] : places)
        {
            std::error_code ec;
            if (!fs::is_regular_file(place / "TEXT-EN.ojd", ec)) continue;
            // (never the source folder, even if the program was built into it)
            bool source = false;
#ifdef WOWENGINE_SOURCE_DIR
            source = fs::equivalent(place, fs::path(WOWENGINE_SOURCE_DIR) / "resources", ec);
#endif
            // (round 421: the five kept, about 70 KB each, so the launcher's Language row can change the game's text
            // whenever it's asked; they were taken away once copied)
            (void)remove; (void)source;
            SetTextFolder(place, false);
            break;
        }
    }
    std::string updated;
    if (screenshot.empty() && Installed(state.target)) AdoptOlderInstall(state.target);
    if (screenshot.empty() && Installed(state.target)) { CopyExtras(state.target); CopyLanguageText(state.target); updated = UpdateInstall(state.target); }
    // (update 248) the install's WoWRevived.ini documented: each setting's description and default, once
    if (screenshot.empty() && Installed(state.target)) DocumentSettings(state.target);
    // (round 381) the WoWInstaller shortcut beside the programs gone once the game's installed (here, and in the
    // program's own folder when the game went elsewhere)
    if (screenshot.empty() && Installed(state.target))
    {
        RemoveInstallerShortcut(state.target);
        if (const char* base = SDL_GetBasePath()) RemoveInstallerShortcut(fs::path(base));
    }
    state.phase = !installScreen && Installed(state.target) ? Phase::Ready : Phase::Waiting;
    if (getHdMovies && state.phase == Phase::Ready)
    {
        state.hdUrl = HdMoviesUrl(state.target, state.hdLanguage);
        if (!state.hdUrl.empty()) state.phase = Phase::Downloading;
        else SDL_Log("HD movies: HD-MOVIES.txt has no link for %s", state.hdLanguage.c_str());
    }
    const uint64_t startedAt = SDL_GetTicks();
    std::thread worker(Worker, std::ref(state));
    DialogAnswer answer;

    int exitCode = 0;
    {
        Video video;
        std::string error;
        std::string title = std::string("Jeff Wayne's 'The War Of The Worlds' - WoW Engine v") + WOWENGINE_VERSION;
        if (!video.Open(title.c_str(), Width, Height, false, error))
        {
            SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "WoWLauncher", error.c_str(), nullptr);
            exitCode = 1;
        }
        else
        {
            Picture picture = LoadPicture();
            const ui::Box pictureBox{ 12, 12, 400, 300 };
            // the launcher screen, where WoWRevived's launcher has its buttons
            const ui::Box humanButton{ 122, 325, 195, 23 }, martianButton{ 122, 354, 195, 23 }, quitButton{ 122, 470, 195, 23 };
            // (round 399, the owner: "the launchers new and long required options menu ... pages of options in an
            // orderly form") Options, a page of rows at a time; its first: which executable the game starts with
            const ui::Box optionsButton{ 122, 383, 195, 23 };
            // (round 590: seven rows, 20 apart, with Tidy the install; round 622: eight, 18 apart, with the original
            // game's options)
            const ui::Box optionRows[8] = { { 12, 327, 400, 17 }, { 12, 345, 400, 17 }, { 12, 363, 400, 17 }, { 12, 381, 400, 17 },
                                            { 12, 399, 400, 17 }, { 12, 417, 400, 17 }, { 12, 435, 400, 17 }, { 12, 453, 400, 17 } };
            // (round 622, the owner: "the original game page should bring across all of the old launchers options") the
            // original game's options, a page over the picture: up to 21 rows, 20 apart, under its heading
            ui::Box originalRows[21];
            for (int i = 0; i < 21; i++) originalRows[i] = { 12, 32 + i * 20, 400, 19 };
            bool originalScreen = openOriginal != 0;
            wow::launcher::original::Page originalPage = openOriginal == 2 ? wow::launcher::original::Page::Advanced : wow::launcher::original::Page::Main;
            int stepDir = 1;            // (round 623) 1 the left button or the wheel up, -1 the right button or down
            bool stepBig = false;       // Shift: ten steps
            // the resolutions the original can be given: the old launcher's that this display has, then its larger
            std::vector<std::string> originalResolutions;
            {
                std::vector<std::pair<int, int>> modes;
                int count = 0;
                if (SDL_DisplayMode** list = SDL_GetFullscreenDisplayModes(SDL_GetPrimaryDisplay(), &count))
                {
                    for (int i = 0; i < count; i++) modes.emplace_back(list[i]->w, list[i]->h);
                    SDL_free(list);
                }
                originalResolutions = wow::launcher::original::Resolutions(modes);
            }
            // WoWViewer, the old launcher's Tools button: in the game's folder or beside the launcher
            auto toolsPath = [&](const fs::path& game) {
                std::error_code ec;
                for (const fs::path& p : { game / "WoWViewer.exe", fs::path(SDL_GetBasePath() ? SDL_GetBasePath() : ".") / "WoWViewer.exe" })
                    if (fs::exists(p, ec)) return p;
                return fs::path();
            };
            std::string tidied;     // (round 590) what Tidy the install did, in place of the page's heading
            bool optionsScreen = openOptions;
            // (round 598, the owner: the Tidy or shrink box "is so large I can't see all of the text or even the buttons
            // even on 1080p"; "I don't think we should show tidy or shrink if it has been done") the choice is a page of
            // rows like Options', each one there only while it has something to do (install/Shrink's LeftToShrink)
            bool tidyScreen = openTidy;
            ShrinkLeft shrinkLeft = Installed(state.target) ? LeftToShrink(state.target) : ShrinkLeft{};
            // (round 601, the owner: "if all tidy operations are complete, we shouldn't show the "Tidy the install" button
            // at all") the Options row is there only while there's something to shrink or to tidy. Whether there's
            // anything to tidy is looked for only while the install's [Install] "Tidied" is older than tidy::Version
            // (a new kind of leftover added); found tidy, the version is written and the row goes until the next one
            auto tidyFolders = [&](const fs::path& game) {
                return tidy::Folders(game, SDL_GetBasePath() ? fs::path(SDL_GetBasePath()) : fs::path("."), game / "SaveGame");
            };
            auto tidyDone = [&](const fs::path& game) {
                if (!Installed(game)) return true;
                if (std::atoi(ReadSetting(game, "Install", "Tidied", "0").c_str()) >= tidy::Version) return true;
                // (the log and record before last don't count: the programs keep one of each on purpose and replace it
                // each run, so they'd bring the row back after every game; half-written files are what's left over)
                for (const tidy::Item& it : tidy::Find(tidyFolders(game)))
                    if (it.kind == tidy::Kind::HalfWritten) return false;
                WriteSetting(game, "Install", "Tidied", std::to_string(tidy::Version));
                SDL_Log("Tidy: nothing to tidy, [Install] \"Tidied\" = %d", tidy::Version);
                return true;
            };
            bool tidyLeft = !tidyDone(state.target);
            auto tidyRowShown = [&] { return tidyLeft || shrinkLeft.archives || shrinkLeft.wavs > 0; };
            // (round 419, TASKLIST C0a, the owner: "the version ship with patch notes") Options, Patch notes: the
            // PATCHNOTES.md the release carries beside the launcher, newest first, a page that scrolls
            bool notesScreen = false;
            bool notesFirst = openNotes;     // (opened by --notes: loaded on the first frame)
            int notesScroll = 0;
            std::vector<std::string> notesLines;
            auto loadNotes = [&]() {
                if (!notesLines.empty()) return;
                const fs::path base = SDL_GetBasePath() ? fs::path(SDL_GetBasePath()) : fs::path(".");
                for (const fs::path& at : { base / "PATCHNOTES.md", base / "docs" / "PATCHNOTES.md", base / ".." / "WoWEngine" / "docs" / "PATCHNOTES.md" })
                {
                    std::ifstream in(at, std::ios::binary);
                    if (!in) continue;
                    // the file's lines joined into its paragraphs and list items (the file is wrapped at 120 columns),
                    // then each wrapped to the page: headings as they read, a list item's later lines indented
                    std::string line, block;
                    bool blockItem = false;
                    auto flush = [&]() {
                        if (block.empty()) return;
                        const std::string text = ui::ToLatin1(block);
                        std::vector<std::string> wrapped = ui::Painter::Wrap(text, blockItem ? 388 : 400);
                        for (size_t i = 0; i < wrapped.size(); i++) notesLines.push_back(blockItem && i ? "  " + wrapped[i] : wrapped[i]);
                        block.clear();
                    };
                    while (std::getline(in, line))
                    {
                        while (!line.empty() && (line.back() == '\r' || line.back() == ' ')) line.pop_back();
                        size_t lead = 0;
                        while (lead < line.size() && line[lead] == ' ') lead++;
                        const std::string body = line.substr(lead);
                        if (body.empty()) { flush(); if (!notesLines.empty() && !notesLines.back().empty()) notesLines.push_back(""); continue; }
                        if (body[0] == '#')
                        {
                            flush();
                            size_t h = 0;
                            while (h < body.size() && body[h] == '#') h++;
                            if (!notesLines.empty() && !notesLines.back().empty()) notesLines.push_back("");
                            block = body.substr(std::min(body.size(), h + 1));
                            blockItem = false;
                            flush();
                            continue;
                        }
                        if (body.rfind("- ", 0) == 0) { flush(); block = body; blockItem = true; continue; }
                        block += block.empty() ? body : " " + body;
                    }
                    flush();
                    break;
                }
                if (notesLines.empty()) notesLines.push_back("No patch notes (PATCHNOTES.md) beside the launcher.");
            };
            constexpr int NotesShown = 24;
            // (round 419) the guides: a row each over the picture, opened by the system's viewer
            bool guidesScreen = false;
            int guidesScroll = 0;
            std::vector<std::pair<std::string, fs::path>> guides;
            constexpr int GuidesShown = 15;
            ui::Box guideRows[GuidesShown];
            for (int i = 0; i < GuidesShown; i++) guideRows[i] = { 12, 12 + i * 29, 400, 25 };
            auto scrollNotes = [&](int by) {
                notesScroll = std::clamp(notesScroll + by, 0, std::max(0, int(notesLines.size()) - NotesShown));
            };
            fs::path playWithOf;                    // the install the setting below was read from
            std::string playWith;
            // the install screen
            const ui::Box installButton{ 12, 420, 270, 23 }, imagesButton{ 12, 449, 270, 23 }, folderButton{ 12, 478, 270, 23 };
            const ui::Box backButton{ 296, 449, 116, 23 }, exitButton{ 296, 478, 116, 23 };
            int mouseX = -1, mouseY = -1, pressed = -1;
            bool running = true;
            Phase shown = Phase::Failed; // the phase last drawn, to notice an install finishing
            std::string notice;          // the launcher screen's music notice

            while (running)
            {
                // what the window shows comes from a snapshot of the shared state
                Phase phase;
                std::vector<FoundDisc> discs;
                std::string message;
                double progress;
                InstallResult result;
                fs::path target;
                {
                    std::lock_guard<std::mutex> l(state.lock);
                    // a finished install with every file in place goes straight to the launcher screen
                    if (state.phase == Phase::Done && state.result.missing.empty()) state.phase = Phase::Ready;
                    phase = state.phase;
                    discs = state.discs;
                    message = state.message;
                    progress = state.progress;
                    result = state.result;
                    target = state.target;
                }
                if (phase != shown)
                {
                    if (phase == Phase::Ready)
                    {
                        notice = MusicNotice(target);
                        // (round 430) the HD movies' download, done or not
                        if (shown == Phase::Downloading)
                        {
                            std::string done;
                            {
                                std::lock_guard<std::mutex> l(state.lock);
                                done = state.hdDone;
                            }
                            if (!done.empty() && screenshot.empty())
                                SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_INFORMATION, "WoWLauncher", done.c_str(), video.Window());
                        }
                        // (round 597) Tidy or shrink the install's shrinking, done
                        if (shown == Phase::Shrinking)
                        {
                            std::string done;
                            {
                                std::lock_guard<std::mutex> l(state.lock);
                                done = state.shrinkDone;
                            }
                            // (round 598) one line at the head of the Options page, each file's in the log
                            tidied = done;
                            shrinkLeft = LeftToShrink(target);
                            tidyLeft = !tidyDone(target);
                            optionsScreen = true;
                        }
                        if (!updated.empty()) notice = updated + (notice.empty() ? "" : " " + notice);
                        // the install has just finished: tell the player about anything that went wrong with it
                        if (shown == Phase::Copying || shown == Phase::NeedOtherDisc)
                        {
                            if (!result.warnings.empty())
                            {
                                std::string text = "The game is installed, with ";
                                text += result.warnings.size() == 1 ? "one problem:\n" : "these problems:\n";
                                for (const std::string& w : result.warnings) text += "\n- " + w;
                                if (screenshot.empty())
                                    SDL_ShowSimpleMessageBox(result.musicMissing ? SDL_MESSAGEBOX_WARNING : SDL_MESSAGEBOX_INFORMATION,
                                                             "WoWLauncher", text.c_str(), video.Window());
                            }
                            // (round 422) installed again from another language's discs: what changed, the files the
                            // releases don't share, said and kept in a list beside the game (the rest were left alone)
                            if (!result.changed.empty())
                            {
                                std::ofstream list(target / "DAT" / "WoWLauncher-language.txt", std::ios::binary | std::ios::trunc);
                                for (const std::string& f : result.changed) list << f << "\r\n";
                                std::string text = std::to_string(result.changed.size()) + (result.changed.size() == 1 ? " file" : " files") +
                                    " of the new language's release replaced the install's (its text, speech, sounds and movies); every "
                                    "other file was the same and was left as it was:\n";
                                for (size_t i = 0; i < result.changed.size() && i < 12; i++) text += "\n" + result.changed[i];
                                if (result.changed.size() > 12) text += "\n... (the whole list is in DAT\\WoWLauncher-language.txt)";
                                if (screenshot.empty())
                                    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_INFORMATION, "WoWLauncher", text.c_str(), video.Window());
                            }
                        }
                    }
                    shown = phase;
                }
                bool launcher = phase == Phase::Ready;
                bool busy = phase == Phase::Copying || phase == Phase::Downloading || phase == Phase::Shrinking;
                bool engineThere = fs::exists(EnginePath());
                bool installed = !launcher && !busy && Installed(target);
                std::string installLabel = phase == Phase::NeedOtherDisc ? "Skip the Other Disc" : "Install The War Of The Worlds";
                bool installEnabled = phase == Phase::NeedOtherDisc || ((phase == Phase::Waiting || phase == Phase::Failed || phase == Phase::Done) && !discs.empty());

                // launcher screen: 0 human, 1 martian, 2 exit
                // install screen:  0 install, 1 images, 2 folder, 3 back, 4 exit
                std::vector<const ui::Box*> boxes;
                std::vector<bool> enabled;
                std::vector<std::string> labels;
                // (round 399) the original executable, WoWRevived's patched WoW.exe: Windows only, in the game's folder or
                // in the release's resources/original (copied into the game's folder when chosen)
#ifdef _WIN32
                const fs::path originalSource = fs::path(SDL_GetBasePath() ? SDL_GetBasePath() : ".") / "resources" / "original";
                const bool originalThere = fs::exists(target / "WoW_patched.exe") || fs::exists(originalSource / "WoW_patched.exe");
#else
                const fs::path originalSource;
                const bool originalThere = false;
#endif
                if (playWithOf != target) { playWith = ReadSetting(target, "Launcher", "Play with", "WoW Engine"); playWithOf = target; }
                const bool playOriginal = originalThere && playWith == "The original game";
                // (round 557) the release's copy and its two DLLs (WoWRevived's Smackw32.dll and _inmm.dll, built by the
                // workflow from WoWPatches) into the game's folder, where it runs from: when the original is chosen and
                // before every start of it (an ini that already chose it, from an earlier install, never copied them).
                // (Round 412: over a file of the same name that differs, kept beside it as .previous the first time;
                // round 413: the disc's SMACKW32.DLL kept as smackw32_original.dll.)
                auto syncOriginal = [&]() {
                    std::error_code ec;
                    for (const auto& f : fs::directory_iterator(originalSource, ec))
                    {
                        const fs::path to = target / f.path().filename();
                        std::error_code e2;
                        if (fs::exists(to, e2))
                        {
                            const std::vector<char> there = ReadAll(to);
                            if (there == ReadAll(f.path())) continue;
                            // (round 413) the disc's own Smacker library, kept as smackw32_original.dll for
                            // WoWRevived's Smackw32 to hand the .smk movies to (no .mp4 beside them); a
                            // WoWRevived Smackw32 of any version (it names Smackw32_log.txt) isn't the disc's
                            std::string lower = f.path().filename().string();
                            for (char& c : lower) c = char(std::tolower(static_cast<unsigned char>(c)));
                            const std::string mark = "Smackw32_log.txt";
                            const bool revived = std::search(there.begin(), there.end(), mark.begin(), mark.end()) != there.end();
                            const fs::path disc = target / "smackw32_original.dll";
                            if (lower == "smackw32.dll" && !revived && !fs::exists(disc, e2)) fs::rename(to, disc, e2);
                            else
                            {
                                fs::path kept = to;
                                kept += ".previous";
                                if (!fs::exists(kept, e2)) fs::rename(to, kept, e2);
                            }
                        }
                        fs::copy_file(f.path(), to, fs::copy_options::overwrite_existing, e2);
                    }
                };
                if (notesFirst) { notesFirst = false; loadNotes(); notesScreen = true; }
                if (openGuides) { openGuides = false; guides = Guides(); guidesScreen = true; }
                if (launcher && guidesScreen)
                {
                    boxes.clear(); enabled.clear(); labels.clear();
                    for (int i = 0; i < GuidesShown && guidesScroll + i < int(guides.size()); i++)
                    {
                        boxes.push_back(&guideRows[i]);
                        enabled.push_back(true);
                        labels.push_back(guides[size_t(guidesScroll + i)].first);
                    }
                    boxes.push_back(&quitButton); enabled.push_back(true); labels.push_back("Back");
                }
                else if (launcher && notesScreen)
                {
                    boxes = { &quitButton };
                    enabled = { true };
                    labels = { "Back" };
                }
                else if (launcher && optionsScreen && originalScreen)
                {
                    // (round 622) the original game's options: each row says what it is, a click changes it (round
                    // 623: all of the old launcher's, launcher/OriginalOptions, and its Advanced page)
                    const fs::path manual = MissingManual(target).empty() ? ManualPath(target) : fs::path();
                    const auto rows = wow::launcher::original::Rows(target, originalPage, originalResolutions, toolsPath(target), manual);
                    boxes.clear(); enabled.clear(); labels.clear();
                    for (size_t i = 0; i < rows.size() && i < 21; i++)
                    {
                        boxes.push_back(&originalRows[i]);
                        enabled.push_back(rows[i].enabled);
                        labels.push_back(rows[i].label);
                    }
                    boxes.push_back(&quitButton); enabled.push_back(true); labels.push_back("Back");
                }
                else if (launcher && optionsScreen && tidyScreen)
                {
                    // (round 598) Tidy or shrink: Tidy, then what's left to make smaller, then Back
                    boxes = { &optionRows[0] };
                    enabled = { true };
                    labels = { "Tidy: the log before last and half-written files" };
                    if (shrinkLeft.archives || shrinkLeft.wavs > 0)
                    {
                        std::string what = shrinkLeft.archives ? std::string("Dat.wow packed tighter") : std::string();
                        if (shrinkLeft.wavs > 0) what += (what.empty() ? "" : ", ") + std::to_string(shrinkLeft.wavs) + " tracks as FLAC";
                        boxes.push_back(&optionRows[1]); enabled.push_back(true); labels.push_back("Smaller: " + what);
                    }
                    if (shrinkLeft.archives && shrinkLeft.wavs > 0)
                    {
                        boxes.push_back(&optionRows[2]); enabled.push_back(true); labels.push_back("Smaller: Dat.wow only (the music stays WAV)");
                    }
                    boxes.push_back(&quitButton); enabled.push_back(true); labels.push_back("Back");
                }
                else if (launcher && optionsScreen)
                {
                    // launcher options: 0 the executable, 1 the patch notes, 2 the manual, 3 the guides, 4 install again or
                    // repair, 5 the language, 6 tidy or shrink the install (round 597), 7 back
                    boxes = { &optionRows[0], &optionRows[1], &optionRows[2], &optionRows[3], &optionRows[4], &optionRows[5], &optionRows[6], &optionRows[7], &quitButton };
                    enabled = { originalThere, true, !ManualPath(target).empty() || !MissingManual(target).empty(), true, true, true, true, true, true };
                    const bool tidyRow = tidyRowShown();    // (round 601: gone when there's nothing to tidy or shrink)
                    labels = { std::string("Play with: ") + (playOriginal ? "the original game (WoW_patched.exe)" : originalThere ? "WoW Engine" : "WoW Engine (the original: Windows only)"),
                               std::string("Patch notes (v") + WOWENGINE_VERSION + " update " + std::to_string(WOWENGINE_UPDATE) + ")",
                               !MissingManual(target).empty() ? "The manual (" + MissingManual(target) + ": not scanned yet)"
                               : ManualPath(target).empty() ? std::string("The manual (installed from the discs)") : "The manual (PDF)",
                               "Guides and help (" + std::to_string(Guides().size()) + ")",
                               "Install again or repair (discs or images)",
                               "Language: " + ReadSetting(target, "WoW Engine", "Language", "English"),
                               shrinkLeft.archives || shrinkLeft.wavs > 0 ? "Tidy or shrink the install" : "Tidy the install",
                               "The original game's options (WoW_patched.exe)", "Back" };
                    // (round 622) the original game's options, while it's the one the Start buttons start
                    if (!playOriginal)
                    {
                        boxes.erase(boxes.begin() + 7);
                        enabled.erase(enabled.begin() + 7);
                        labels.erase(labels.begin() + 7);
                    }
                    if (!tidyRow)
                    {
                        boxes.erase(boxes.begin() + 6);
                        enabled.erase(enabled.begin() + 6);
                        labels.erase(labels.begin() + 6);
                    }
                }
                else if (launcher)
                {
                    // (with the game installed there is no "Install from Discs": --install opens the install screen
                    // for anyone who wants to install again)
                    boxes = { &humanButton, &martianButton, &optionsButton, &quitButton };
                    enabled = { engineThere || playOriginal, engineThere || playOriginal, true, true };
                    labels = { "Start Human Game", "Start Martian Game", "Options", "Exit" };
                }
                else
                {
                    boxes = { &installButton, &imagesButton, &folderButton, &backButton, &exitButton };
                    bool canGoBack = installed && (phase == Phase::Waiting || phase == Phase::Failed);
                    enabled = { installEnabled, !busy, !busy && phase != Phase::NeedOtherDisc, canGoBack, true };
                    labels = { installLabel, "Use Disc Images...", "Choose Install Folder...", "Back", "Exit" };
                    // (round 597) shrinking: only Exit (each file is swapped in whole, so stopping leaves the rest)
                    if (phase == Phase::Shrinking)
                    {
                        boxes = { &exitButton };
                        enabled = { true };
                        labels = { "Exit (what's done stays done)" };
                    }
                    // (round 431) the HD movies' download: Pause / Resume and Cancel in the first two places
                    if (phase == Phase::Downloading)
                    {
                        bool paused = false;
                        {
                            std::lock_guard<std::mutex> l(state.lock);
                            paused = state.hdPaused;
                        }
                        boxes = { &installButton, &imagesButton, &exitButton };
                        enabled = { true, true, true };
                        labels = { paused ? "Resume" : "Pause", "Cancel the download", "Exit (it carries on next time)" };
                    }
                }
                auto startGame = [&](bool human) {
                    if (playOriginal)
                    {
                        // (round 399) the original executable, as WoWRevived's launcher starts it: the side by the
                        // disc marker's name (Human.cd or MARTIAN.cd), from the game's folder; it reads the same
                        // WoWRevived.ini (its registry redirected there by WoWRevived's patches)
                        std::error_code ec;
                        const fs::path humanCd = target / "Human.cd", martianCd = target / "MARTIAN.cd";
                        if (human && fs::exists(martianCd, ec)) fs::rename(martianCd, humanCd, ec);
                        if (!human && fs::exists(humanCd, ec)) fs::rename(humanCd, martianCd, ec);
                        // (round 416, the owner: the original starts as the side its .cd file names, so only it needs
                        // the marker) WoWLauncher's own install leaves both markers off the disc, WoW Engine being told
                        // the side; the original's is made here, empty (Human.cd's presence alone is what it and
                        // WoWRevived's DLLs read: there, a Human game; not there, a Martian one)
                        // (round 557) its files brought up to date from the release, and every one it needs checked
                        // before it starts: a missing DLL named here, not left to Windows' own error
                        syncOriginal();
                        {
                            std::string missing;
                            for (const char* name : { "WoW_patched.exe", "Smackw32.dll", "_inmm.dll" })
                                if (!fs::exists(target / name, ec)) missing += std::string("\n  ") + name;
                            if (!missing.empty())
                            {
                                const std::string text = "The original game can't start: these files aren't in the game's folder (" +
                                    target.string() + ") or in the release's resources\\original:" + missing +
                                    "\n\nExtract the Windows release again (it carries them in resources\\original), then start it again.";
                                SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "WoWLauncher", text.c_str(), video.Window());
                                return;
                            }
                        }
                        wow::launcher::original::ApplyDifficultyForSide(target, human);   // (round 623, as the old launcher's Start)
                        PrepareOriginalSizes(target);       // (round 420) its screen backgrounds for its size
                        {
                            // (round 622) Larger minimaps in its MAPS\MAPS.WoW, or the regular ones back (only when
                            // they aren't already: the archive is written again only for a change)
                            const std::string line = wow::install::SetLargerMinimaps(target, ReadSetting(target, "Launcher", "Larger minimaps", "0") == "1");
                            if (!line.empty()) SDL_Log("Maps: %s", line.c_str());
                        }
                        const fs::path wanted = human ? humanCd : martianCd;
                        if (!fs::exists(wanted, ec)) std::ofstream(wanted, std::ios::binary).flush();
                        SDL_Log("The original game as the %s (%s)", human ? "Humans" : "Martians", wanted.filename().string().c_str());
                        const fs::path exe = target / "WoW_patched.exe";
                        const std::string previous = fs::current_path(ec).string();
                        fs::current_path(target, ec);
                        const bool ok = LaunchDetached({ exe.string() });
                        fs::current_path(previous, ec);
                        if (ok) running = false;
                        else
                        {
                            std::string text = "The original game couldn't be started:\n" + exe.string() + "\n\n" + SDL_GetError();
                            SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "WoWLauncher", text.c_str(), video.Window());
                        }
                        return;
                    }
                    UndoOriginalSizes(target);              // (round 420) the original's backgrounds out of WoW Engine's way
                    std::string engine = EnginePath().string(), folder = target.string();
                    if (LaunchDetached({ engine, folder, human ? "--human" : "--martian" })) running = false;
                    else
                    {
                        std::string text = "WoWEngine couldn't be started:\n" + engine + "\n\n" + SDL_GetError();
                        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "WoWLauncher", text.c_str(), video.Window());
                    }
                };
                auto activate = [&](int index) {
                    if (launcher && notesScreen) { notesScreen = false; return; }
                    if (launcher && guidesScreen)
                    {
                        if (index + 1 >= int(boxes.size())) guidesScreen = false;
                        else if (size_t(guidesScroll + index) < guides.size()) OpenFile(guides[size_t(guidesScroll + index)].second);
                        return;
                    }
                    if (launcher && optionsScreen && originalScreen)
                    {
                        namespace orig = wow::launcher::original;
                        if (index + 1 == int(boxes.size()))     // Back: from Advanced to the page, from the page out
                        {
                            if (originalPage == orig::Page::Advanced) originalPage = orig::Page::Main;
                            else originalScreen = false;
                            return;
                        }
                        // only the settings here; the files are moved as the original starts (startGame), so WoW
                        // Engine's are never touched by a choice (round 622)
                        switch (orig::Step(target, originalPage, index, stepDir, stepBig, originalResolutions))
                        {
                        case orig::Action::OpenAdvanced: originalPage = orig::Page::Advanced; break;
                        case orig::Action::OpenTools:
                        {
                            const fs::path tool = toolsPath(target);
                            std::error_code ec;
                            const std::string previous = fs::current_path(ec).string();
                            fs::current_path(target, ec);
                            if (!tool.empty() && !LaunchDetached({ tool.string() }))
                                SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "WoWLauncher", ("WoWViewer couldn't be started:\n" + tool.string()).c_str(), video.Window());
                            fs::current_path(previous, ec);
                            break;
                        }
                        case orig::Action::OpenManual: OpenFile(ManualPath(target)); break;
                        case orig::Action::None: break;
                        }
                        return;
                    }
                    if (launcher && optionsScreen && labels[size_t(index)].rfind("The original game's options", 0) == 0)
                    {
                        originalScreen = true;
                        originalPage = wow::launcher::original::Page::Main;
                        return;
                    }
                    if (launcher && optionsScreen && tidyScreen)
                    {
                        const std::string& label = labels[size_t(index)];
                        tidyScreen = false;
                        if (label == "Back") return;
                        if (label.rfind("Smaller", 0) == 0)
                        {
                            // the choice kept as [Install] "Smaller archives" and "Music as FLAC", which an install
                            // (or Install again or repair) then follows as it ends
                            const bool music = label.find("only") == std::string::npos;
                            WriteSetting(target, "Install", "Smaller archives", "1");
                            WriteSetting(target, "Install", "Music as FLAC", music ? "1" : "0");
                            optionsScreen = false;
                            tidied.clear();
                            std::lock_guard<std::mutex> l(state.lock);
                            state.shrinkDone.clear();
                            state.message = "Making the install smaller...";
                            state.progress = 0;
                            state.phase = Phase::Shrinking;
                            state.wake.notify_all();
                            return;
                        }
                        // (round 590, TASKLIST F8b) the game's Presets "Clean up the kept copies" the same (core/Tidy):
                        // the log and record before last and half-written files taken away, the rest left and said
                        const tidy::Result r = tidy::Clean(tidy::Find(tidyFolders(target)));
                        for (const std::string& line : r.lines) SDL_Log("Tidy: %s", line.c_str());
                        WriteSetting(target, "Install", "Tidied", std::to_string(tidy::Version));   // (round 601)
                        tidyLeft = false;
                        tidied = "Tidied: " + std::to_string(r.removed) + " removed (" + std::to_string(r.bytes / 1024) + " KB), " +
                                 std::to_string(r.left) + " left (paused downloads, kept copies, the original's files)";
                        return;
                    }
                    if (launcher && optionsScreen && index == 1) { loadNotes(); notesScroll = 0; notesScreen = true; return; }
                    // (round 419, the owner: "patch notes help and the pdf manual can be accessed via the launcher") the
                    // manual and the help opened by the system's own viewer (the browser, a PDF reader)
                    if (launcher && optionsScreen && index == 2)
                    {
                        // (round 420, the owner: "a popup instead of opening the manual, saying they can scan and submit
                        // or must go without one") a language whose manual was never scanned: said so, the English one
                        // offered where the install has it
                        if (const std::string missing = MissingManual(target); !missing.empty())
                        {
                            std::error_code e2;
                            const fs::path english = target / "wotw-man-english-v1.pdf";
                            const bool haveEnglish = fs::exists(english, e2);
                            const std::string text = "No scan of the " + missing + " manual exists yet. If you have the printed " + missing +
                                " manual, a scan of it would be very welcome: share it on the WoWRevived Discord or in an issue on its GitHub "
                                "page, and it will be added to the install. Until then the game has no " + missing + " manual." +
                                (haveEnglish ? " The English manual is installed and can be opened instead." : "");
                            SDL_MessageBoxButtonData buttons[2] = { { SDL_MESSAGEBOX_BUTTON_ESCAPEKEY_DEFAULT | SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT, 0, "OK" },
                                                                    { 0, 1, "Open the English manual" } };
                            const SDL_MessageBoxData box{ SDL_MESSAGEBOX_INFORMATION, video.Window(), "The manual", text.c_str(), haveEnglish ? 2 : 1, buttons, nullptr };
                            int chosen = 0;
                            if (SDL_ShowMessageBox(&box, &chosen) && chosen == 1) OpenFile(english);
                            return;
                        }
                        OpenFile(ManualPath(target));
                        return;
                    }
                    if (launcher && optionsScreen && index == 3) { guides = Guides(); guidesScroll = 0; guidesScreen = true; return; }
                    // (round 420) the install screen over the game: an install made again copies only what's missing (the
                    // music an .iso couldn't give, anything a later update needs from the discs)
                    // (round 421, the owner: "implement the ability to change language ... insert the discs for the language of
                    // your choice") the game's text changed at once (WoWRevived's five TEXT files, kept with the release);
                    // its speech, briefings and movies are the discs', so a different language's discs are asked for, put
                    // in through Install again, which then writes every file of that release
                    if (launcher && optionsScreen && index == 5)
                    {
                        static const char* const Names[5] = { "English", "French", "German", "Italian", "Spanish" };
                        SDL_MessageBoxButtonData buttons[6];
                        for (int i = 0; i < 5; i++) buttons[i] = { 0, i, Names[i] };
                        buttons[5] = { SDL_MESSAGEBOX_BUTTON_ESCAPEKEY_DEFAULT, -1, "Cancel" };
                        const SDL_MessageBoxData box{ SDL_MESSAGEBOX_INFORMATION, video.Window(), "Language",
                            "The game's language: its menus and messages change at once. Its speech, briefings and movies come from "
                            "the discs, so for those too, install again from that language's discs (Options, Install again).",
                            6, buttons, nullptr };
                        int chosen = -1;
                        if (SDL_ShowMessageBox(&box, &chosen) && chosen >= 0 && chosen < 5)
                        {
                            const std::string was = ReadSetting(target, "WoW Engine", "Language", "English");
                            WriteSetting(target, "WoW Engine", "Language", Names[chosen]);
                            if (!CopyLanguageText(target))
                            {
                                WriteSetting(target, "WoW Engine", "Language", was);
                                SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_WARNING, "Language", "The game's text for that language wasn't found beside the "
                                                         "launcher (resources\\TEXT-*.ojd); extract the release again to change it.", video.Window());
                            }
                            else
                            {
                                CopyExtras(target);   // (round 422) and that language's manual, where the release has one
                                const std::string text = std::string("The game's text is now ") + Names[chosen] + ". Its speech, briefings and movies are "
                                    "still the " + was + " discs': Install again with the " + Names[chosen] + " discs (or their images) to change them too (only the files that differ are written).";
                                SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_INFORMATION, "Language", text.c_str(), video.Window());
                            }
                        }
                        return;
                    }
                    if (launcher && optionsScreen && index == 4)
                    {
                        // (round 427, the owner: "the smks can be deleted via a cleanup routine or maybe a button") with
                        // WoWRevived's HD movies in place (an .mp4 beside a .smk), the choice of taking the .smk away,
                        // the .mp4 played instead by both executables; Install again puts them back
                        // (round 430) and, where HD-MOVIES.txt has a link for the install's region and the HD movies aren't in
                        // yet, the choice of downloading them
                        std::string hdLanguage;
                        const std::string hdUrl = HdMoviesUrl(target, hdLanguage);
                        if (!hdUrl.empty() && !HdMoviesThere(target))
                        {
                            const std::string get = "Download the HD movies (" + hdLanguage + ", about 600 MB)";
                            SDL_MessageBoxButtonData buttons[3] = { { SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT, 0, "Install again or repair" },
                                                                    { 0, 1, get.c_str() },
                                                                    { SDL_MESSAGEBOX_BUTTON_ESCAPEKEY_DEFAULT, 2, "Cancel" } };
                            const std::string about = "WoWRevived's 1080p upscales of the movies for the " + hdLanguage + " release can be downloaded "
                                "and put in the game's FMV folders, beside the original ones (both WoW Engine and the original game play them" +
#ifdef _WIN32
                                std::string(").");
#else
                                std::string(Mp4Playable() ? "" : "; on this computer WoW Engine needs ffmpeg installed to play them") + ").";
#endif
                            const SDL_MessageBoxData box{ SDL_MESSAGEBOX_INFORMATION, video.Window(), "Install again or repair", about.c_str(), 3, buttons, nullptr };
                            int chosen = 2;
                            if (!SDL_ShowMessageBox(&box, &chosen) || chosen == 2) return;
                            if (chosen == 1)
                            {
                                optionsScreen = false;
                                std::lock_guard<std::mutex> l(state.lock);
                                state.hdUrl = hdUrl;
                                state.hdLanguage = hdLanguage;
                                state.hdDone.clear();
                                state.hdPaused = state.hdCancel = false;
                                state.message = "Starting the download...";
                                state.progress = 0;
                                state.phase = Phase::Downloading;
                                state.wake.notify_all();
                                return;
                            }
                        }
                        else if (const auto [count, bytes] = SmkWithMp4(target, false); count > 0 && Mp4Playable())
                        {
                            const std::string remove = "Remove the " + std::to_string(count) + " original movies the HD ones replace (" +
                                                       std::to_string(bytes / (1024 * 1024)) + " MB)";
                            SDL_MessageBoxButtonData buttons[3] = { { SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT, 0, "Install again or repair" },
                                                                    { 0, 1, remove.c_str() },
                                                                    { SDL_MESSAGEBOX_BUTTON_ESCAPEKEY_DEFAULT, 2, "Cancel" } };
                            const SDL_MessageBoxData box{ SDL_MESSAGEBOX_INFORMATION, video.Window(), "Install again or repair",
                                "WoWRevived's HD movies are installed beside the original ones. The original .smk movies they replace "
                                "can be removed to save space: both WoW Engine and the original game play the HD .mp4 instead. Install "
                                "again or repair (discs or images) puts them back.", 3, buttons, nullptr };
                            int chosen = 2;
                            if (!SDL_ShowMessageBox(&box, &chosen) || chosen == 2) return;
                            if (chosen == 1)
                            {
                                const auto [removed, freed] = SmkWithMp4(target, true);
                                const std::string text = std::to_string(removed) + " original movies removed, " +
                                                         std::to_string(freed / (1024 * 1024)) + " MB freed.";
                                SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_INFORMATION, "Install again or repair", text.c_str(), video.Window());
                                return;
                            }
                        }
                        optionsScreen = false;
                        std::lock_guard<std::mutex> l(state.lock);
                        state.phase = Phase::Waiting;
                        return;
                    }
                    if (launcher && optionsScreen)
                    {
                        if (index == 0)
                        {
                            // the release's copy and its two DLLs (WoWRevived's Smackw32.dll and _inmm.dll, built by the
                            // workflow from WoWPatches) into the game's folder, where it runs from. (Round 412: each time
                            // the original is chosen, and over a file of the same name that differs, kept beside it as
                            // .previous the first time; round 413: the disc's SMACKW32.DLL kept as smackw32_original.dll.)
                            if (!playOriginal) syncOriginal();
                            playWith = playOriginal ? "WoW Engine" : "The original game";
                            WriteSetting(target, "Launcher", "Play with", playWith);
                        }
                        else if (index == 6 && tidyRowShown())
                        {
                            // (round 597, V034-PLAN 7.9; a page of its own since round 598) Tidy, or the install made
                            // smaller (install/Shrink); with nothing left to shrink, the row tidies straight away
                            shrinkLeft = LeftToShrink(target);
                            if (shrinkLeft.archives || shrinkLeft.wavs > 0) { tidyScreen = true; tidied.clear(); return; }
                            const tidy::Result r = tidy::Clean(tidy::Find(tidyFolders(target)));
                            for (const std::string& line : r.lines) SDL_Log("Tidy: %s", line.c_str());
                            WriteSetting(target, "Install", "Tidied", std::to_string(tidy::Version));   // (round 601)
                            tidyLeft = false;
                            tidied = "Tidied: " + std::to_string(r.removed) + " removed (" + std::to_string(r.bytes / 1024) + " KB), " +
                                     std::to_string(r.left) + " left (paused downloads, kept copies, the original's files)";
                        }
                        else if (index + 1 == int(boxes.size())) { optionsScreen = false; tidied.clear(); }   // Back (7, or 6 with no Tidy row)
                        return;
                    }
                    if (launcher)
                    {
                        switch (index)
                        {
                        case 0: startGame(true); break;
                        case 1: startGame(false); break;
                        case 2: optionsScreen = true; break;
                        case 3: running = false; break;
                        }
                        return;
                    }
                    if (phase == Phase::Shrinking) { running = false; return; }   // (round 597) Exit
                    if (phase == Phase::Downloading)
                    {
                        std::lock_guard<std::mutex> l(state.lock);
                        if (index == 0) state.hdPaused = !state.hdPaused;
                        else if (index == 1) state.hdCancel = true;
                        else running = false;
                        return;
                    }
                    switch (index)
                    {
                    case 0:
                    {
                        std::lock_guard<std::mutex> l(state.lock);
                        if (phase == Phase::NeedOtherDisc) state.skipRequested = true;
                        else { state.startRequested = true; state.phase = Phase::Waiting; state.result = {}; state.message.clear(); }
                        state.wake.notify_all();
                        break;
                    }
                    case 1:
                    {
                        static const SDL_DialogFileFilter filters[] = { { "Disc images (.cue, .iso)", "cue;iso" } };
                        SDL_ShowOpenFileDialog(ImagesPicked, &answer, video.Window(), filters, 1, nullptr, true);
                        break;
                    }
                    case 2:
                        SDL_ShowOpenFolderDialog(FolderPicked, &answer, video.Window(), target.string().c_str(), false);
                        break;
                    case 3:
                    {
                        std::lock_guard<std::mutex> l(state.lock);
                        state.phase = Phase::Ready;
                        break;
                    }
                    case 4: running = false; break;
                    }
                };

                SDL_Event event;
                while (SDL_PollEvent(&event))
                {
                    int x = 0, y = 0;
                    switch (event.type)
                    {
                    case SDL_EVENT_QUIT: running = false; break;
                    case SDL_EVENT_MOUSE_MOTION:
                        if (video.ToGame(event.motion.x, event.motion.y, x, y)) { mouseX = x; mouseY = y; }
                        else mouseX = mouseY = -1;
                        break;
                    case SDL_EVENT_MOUSE_BUTTON_DOWN:
                    case SDL_EVENT_MOUSE_BUTTON_UP:
                    {
                        // (round 623) the right button steps a row of the original game's options back
                        const bool rightStep = event.button.button == SDL_BUTTON_RIGHT && launcher && optionsScreen && originalScreen;
                        if ((event.button.button != SDL_BUTTON_LEFT && !rightStep) || !video.ToGame(event.button.x, event.button.y, x, y)) break;
                        int hit = -1;
                        for (size_t i = 0; i < boxes.size(); i++) if (enabled[i] && boxes[i]->Contains(x, y)) hit = int(i);
                        if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN) pressed = hit;
                        else
                        {
                            stepDir = rightStep ? -1 : 1;
                            stepBig = (SDL_GetModState() & SDL_KMOD_SHIFT) != 0;
                            if (hit >= 0 && hit == pressed && !(rightStep && hit + 1 == int(boxes.size()))) activate(hit);
                            stepDir = 1;
                            stepBig = false;
                            pressed = -1;
                        }
                        break;
                    }
                    case SDL_EVENT_MOUSE_WHEEL:
                        if (notesScreen) scrollNotes(event.wheel.y > 0 ? -3 : 3);
                        if (guidesScreen) guidesScroll = std::clamp(guidesScroll + (event.wheel.y > 0 ? -1 : 1), 0, std::max(0, int(guides.size()) - GuidesShown));
                        if (launcher && optionsScreen && originalScreen && event.wheel.y != 0)
                        {
                            // (round 623) the wheel over a row of the original game's options steps it (not Back, nor a
                            // row that opens something)
                            for (size_t i = 0; i + 1 < boxes.size(); i++)
                                if (enabled[i] && boxes[i]->Contains(mouseX, mouseY))
                                {
                                    const bool opens = originalPage == wow::launcher::original::Page::Main && (i == 3 || i >= 9);
                                    if (opens) break;
                                    stepDir = event.wheel.y > 0 ? 1 : -1;
                                    stepBig = (SDL_GetModState() & SDL_KMOD_SHIFT) != 0;
                                    activate(int(i));
                                    stepDir = 1;
                                    stepBig = false;
                                    break;
                                }
                        }
                        break;
                    case SDL_EVENT_KEY_DOWN:
                        if (notesScreen && (event.key.key == SDLK_UP || event.key.key == SDLK_DOWN)) scrollNotes(event.key.key == SDLK_UP ? -1 : 1);
                        else if (notesScreen && (event.key.key == SDLK_PAGEUP || event.key.key == SDLK_PAGEDOWN)) scrollNotes(event.key.key == SDLK_PAGEUP ? -NotesShown : NotesShown);
                        else if (event.key.key == SDLK_ESCAPE && notesScreen) notesScreen = false;
                        else if (event.key.key == SDLK_ESCAPE && guidesScreen) guidesScreen = false;
                        else if (event.key.key == SDLK_ESCAPE && tidyScreen) tidyScreen = false;
                        else if (event.key.key == SDLK_ESCAPE && originalScreen && originalPage == wow::launcher::original::Page::Advanced) originalPage = wow::launcher::original::Page::Main;
                        else if (event.key.key == SDLK_ESCAPE && originalScreen) originalScreen = false;
                        else if (event.key.key == SDLK_ESCAPE && optionsScreen) optionsScreen = false;
                        else if (event.key.key == SDLK_ESCAPE) running = false;
                        else if ((event.key.key == SDLK_RETURN || event.key.key == SDLK_KP_ENTER) && enabled[0]) activate(0);
                        break;
                    default: break;
                    }
                }

                // answers from the folder / image dialogs
                {
                    std::lock_guard<std::mutex> a(answer.lock);
                    std::lock_guard<std::mutex> l(state.lock);
                    if (answer.folder) { state.target = *answer.folder; answer.folder.reset(); }
                    for (const std::string& image : answer.images) state.images.push_back(image);
                    if (!answer.images.empty()) state.wake.notify_all();
                    answer.images.clear();
                }

                // draw
                ui::Painter p(video.Pixels(), Width, Height);
                p.Fill({ 0, 0, Width, Height }, ui::Colour::Dialog);
                const bool pageOver = launcher && (notesScreen || guidesScreen || (optionsScreen && originalScreen));
                if (!picture.pixels.empty() && !pageOver) p.Image(picture.pixels.data(), picture.w, picture.h, pictureBox.x, pictureBox.y);
                else if (!pageOver) p.Fill(pictureBox, 0x101010);

                if (launcher && guidesScreen)
                {
                    if (guides.empty()) p.Text("No guides beside the launcher.", 12, 12, ui::Colour::GreyText);
                }
                else if (launcher && notesScreen)
                {
                    // the notes, a page of lines from the scroll position; the place in them along the right edge
                    for (int i = 0; i < NotesShown && notesScroll + i < int(notesLines.size()); i++)
                    {
                        const std::string& line = notesLines[size_t(notesScroll + i)];
                        const bool heading = !line.empty() && line.rfind("- ", 0) != 0 && line.rfind("  ", 0) != 0 && line.find("update-") != std::string::npos;
                        p.Text(line, 12, 12 + i * 18, heading ? ui::Colour::Warning : ui::Colour::Text);
                    }
                    if (int(notesLines.size()) > NotesShown)
                    {
                        const int track = NotesShown * 18, top = 12;
                        const int knob = std::max(16, track * NotesShown / int(notesLines.size()));
                        const int y = top + (track - knob) * notesScroll / std::max(1, int(notesLines.size()) - NotesShown);
                        p.Fill({ 416, top, 3, track }, 0x303030);
                        p.Fill({ 416, y, 3, knob }, 0xA0A0A0);
                    }
                }
                else if (launcher && optionsScreen && originalScreen)
                {
                    // (round 622) the page's heading and, under its rows, what they do
                    const bool advanced = originalPage == wow::launcher::original::Page::Advanced;
                    p.Text(advanced ? "The original game's Advanced settings" : "The original game's options (WoW_patched.exe)", 12, 12, ui::Colour::Text);
                    const std::string about = advanced
                        ? "Left click or the wheel up raises a value, the right button or the wheel down lowers it; Shift by ten. "
                          "Any change makes the difficulty Custom. These are WoWRevived.ini's own settings, so WoW Engine "
                          "reads most of them too. The turret limit is changed in OBJ.ojd."
                        : "Left click to change a row, the right button or the wheel to step back. The files the original needs "
                          "(its resolution's backgrounds and war map, Enhanced assets, the larger minimaps) are put in as it "
                          "starts and taken out before WoW Engine starts. The settings are WoWRevived.ini's own, shared with "
                          "WoW Engine where it has the same one (the resolution, the difficulty's values, fog, Enhanced assets).";
                    int y = 32 + 20 * (int(boxes.size()) - 1) + 6;
                    for (const std::string& line : ui::Painter::Wrap(about, 400)) { p.Text(line, 12, y, ui::Colour::GreyText); y += 17; }
                }
                else if (launcher && optionsScreen && tidyScreen)
                {
                    // (round 598) the page's heading and, under its rows, what each does, wrapped to fit
                    p.Text("Tidy or shrink the install", 12, 311, ui::Colour::Text);
                    const std::string about = "Smaller: the same pictures and lossless music (both executables play it), each file "
                                              "checked before it replaces the old. A few minutes; the choice is kept for later installs.";
                    int y = 327 + 18 * (int(boxes.size()) - 1) + 6;
                    for (const std::string& line : ui::Painter::Wrap(about, 400)) { p.Text(line, 12, y, ui::Colour::GreyText); y += 17; }
                }
                else if (launcher && optionsScreen)
                {
                    if (tidied.empty()) p.Text("Options (page 1 of 1)", 12, 311, ui::Colour::Text);
                    else p.Text(ui::Painter::Fit(tidied, 400), 12, 311, ui::Colour::Warning);
                }
                else if (launcher)
                {
                    std::string text = engineThere ? notice : "WoWEngine wasn't found next to WoWLauncher, so the game can't be started.";
                    if (!text.empty())
                    {
                        std::vector<std::string> lines = ui::Painter::Wrap(text, 400);
                        int y = 412;
                        for (size_t i = 0; i < lines.size() && i < 3; i++, y += 17)
                        {
                            std::string line = i == 2 && lines.size() > 3 ? ui::Painter::Fit(lines[i] + " " + lines[3], 400) : lines[i];
                            p.TextCentred(line, { 12, y, 400, 17 }, ui::Colour::Warning);
                        }
                    }
                }
                else
                {
                    auto discLine = [&](Side side, int y) {
                        const FoundDisc* disc = nullptr;
                        for (const FoundDisc& d : discs) if (d.side == side) { disc = &d; break; }
                        bool copied = side == Side::Human ? result.humanDisc : result.martianDisc;
                        p.Text(SideName(side) + " disc:", 12, y, ui::Colour::Text);
                        std::string text;
                        uint32_t colour = ui::Colour::GreyText;
                        if (copied) { text = "copied"; colour = 0x107010; }
                        else if (disc)
                        {
                            // drives by name ("D:\"), images by file name
                            fs::path source(disc->source);
                            text = ui::ToLatin1(source.has_extension() ? source.filename().string() : source.string());
                            if (!disc->language.empty()) text += "  (" + disc->language + ")";
                            colour = ui::Colour::Text;
                            if (!disc->tracks) { text += "  - no music on it"; colour = ui::Colour::Warning; }
                        }
                        else text = "not found - insert it, or use a disc image";
                        p.Text(ui::Painter::Fit(text, 412 - 110), 110, y, colour);
                    };
                    discLine(Side::Human, 320);
                    discLine(Side::Martian, 338);
                    p.Text("Install to:", 12, 356, ui::Colour::Text);
                    p.Text(ui::Painter::Fit(ui::ToLatin1(target.string()), 412 - 110), 110, 356, ui::Colour::Text);

                    bool noMusic = false;
                    for (const FoundDisc& d : discs) noMusic |= d.tracks == 0;
                    std::string status;
                    uint32_t statusColour = ui::Colour::Text;
                    switch (phase)
                    {
                    case Phase::Waiting:
                        if (discs.empty()) status = "Insert the Human or Martian disc.";
                        else if (noMusic) { status = "Ready, but an .iso image has no music, so the game won't either."; statusColour = ui::Colour::Warning; }
                        else status = "Ready to install.";
                        break;
                    case Phase::Copying: status = message; break;
                    case Phase::Downloading: status = message; break;
                    case Phase::Shrinking: status = message; break;
                    case Phase::NeedOtherDisc:
                        status = std::string("Insert the ") + (result.humanDisc ? "Martian" : "Human") + " disc to carry on, or skip it.";
                        break;
                    case Phase::Done:
                        status = "Some game files are missing: " + (result.missing.empty() ? std::string("?") : result.missing.front());
                        statusColour = ui::Colour::Warning;
                        break;
                    case Phase::Failed: status = "The install stopped: " + message; statusColour = ui::Colour::Warning; break;
                    case Phase::Ready: break;
                    }
                    if (busy) p.Progress({ 12, 378, 400, 14 }, progress);
                    p.Text(ui::Painter::Fit(status, 400), 12, 396, statusColour);
                }

                for (size_t i = 0; i < boxes.size(); i++)
                {
                    if (!launcher && i == 3 && !enabled[3]) continue; // "Back" only when there's a game to go back to
                    ui::Painter::State st = !enabled[i] ? ui::Painter::State::Disabled
                                          : pressed == int(i) ? ui::Painter::State::Pressed
                                          : boxes[i]->Contains(mouseX, mouseY) ? ui::Painter::State::Hot : ui::Painter::State::Normal;
                    p.Button(*boxes[i], labels[i], st, i == 0);
                }
                video.Present();
                if (!screenshot.empty() && double(SDL_GetTicks() - startedAt) >= screenshotSeconds * 1000.0)
                {
                    WriteBmp(screenshot, video.Pixels(), Width, Height);
                    running = false;
                }
            }
        }
    }

    state.quit = true;
    state.wake.notify_all();
    worker.join();
    SDL_Quit();
    return exitCode;
}
