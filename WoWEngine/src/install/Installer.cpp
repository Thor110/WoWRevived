// IniStore.h includes <windows.h> on Windows, so keep that header's macros to a minimum
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#endif
#include "IniStore.h"
#include "core/SettingsTable.h"
#include "install/Installer.h"
#include "install/Shrink.h"
#include "core/Flac.h"
#include "core/GameFiles.h"
#include "core/EngineText.h"
#include "core/TextOjd.h"
#include "core/Archive.h"
#include "core/MapRepairs.h"
#include "core/LargerMinimaps.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <set>
#include <system_error>
#include <vector>
#include <stdexcept>

namespace fs = std::filesystem;

namespace wow::install
{
    namespace
    {
        constexpr int FirstMusicTrack = 2, LastMusicTrack = 5;

        std::string Lower(std::string s)
        {
            for (char& c : s) c = char(std::tolower(static_cast<unsigned char>(c)));
            return s;
        }

        // 44.1 kHz 16-bit stereo, as on the CD
        void WriteWavHeader(std::ofstream& out, uint64_t dataBytes)
        {
            auto u32 = [&](uint32_t v) { char b[4] = { char(v), char(v >> 8), char(v >> 16), char(v >> 24) }; out.write(b, 4); };
            auto u16 = [&](uint16_t v) { char b[2] = { char(v), char(v >> 8) }; out.write(b, 2); };
            out.write("RIFF", 4); u32(uint32_t(36 + dataBytes)); out.write("WAVE", 4);
            out.write("fmt ", 4); u32(16); u16(1); u16(2); u32(44100); u32(44100 * 4); u16(4); u16(16);
            out.write("data", 4); u32(uint32_t(dataBytes));
        }

        // (round 422, the owner: "make sure each update only the sfx, text and movies as per necessary") a file written
        // over one already there of the same size, when the disc is another language's release: the disc's bytes go to
        // a file beside it while they're compared with the old one's, and only a file that differs replaces the old,
        // so changing the language rewrites just what the releases don't share (their text, speech, sounds, movies),
        // whichever files those are, and the rest stay untouched
        class ChangedOnly
        {
        public:
            // (round 424, the review: the names built as paths, not narrow strings, so a folder named outside the
            // system's code page works on Windows)
            ChangedOnly(const fs::path& path) : path(path), fresh(Sibling(path, ".new")), old(path, std::ios::binary), out(fresh, std::ios::binary | std::ios::trunc) {}
            ~ChangedOnly() { if (!finished) { std::error_code ec; out.close(); fs::remove(fresh, ec); } }
            static fs::path Sibling(fs::path p, const char* ext) { p += ext; return p; }
            explicit operator bool() const { return bool(out); }
            std::ofstream& Stream() { return out; }
            void Skip(std::streamoff n) { old.seekg(n, std::ios::cur); }
            void Write(const char* data, size_t n)
            {
                out.write(data, std::streamsize(n));
                if (!same) return;
                buffer.resize(n);
                old.read(buffer.data(), std::streamsize(n));
                same = size_t(old.gcount()) == n && std::equal(buffer.begin(), buffer.end(), data);
            }
            // true when the file changed (and has been replaced); false when it was the same (and is left as it was)
            bool Finish(bool ok)
            {
                std::error_code ec;
                finished = true;
                out.close();
                old.close();
                if (!ok || !out) { fs::remove(fresh, ec); return false; }
                if (same) { fs::remove(fresh, ec); return false; }
                fs::rename(fresh, path, ec);
                if (ec)
                {
                    // (round 424, the review) the old moved aside first and put back if the new can't take its place,
                    // so a locked file never leaves the install without either
                    const fs::path aside = Sibling(path, ".old");
                    std::error_code e2;
                    fs::rename(path, aside, e2);
                    if (!e2) fs::rename(fresh, path, ec);
                    if (e2 || ec)
                    {
                        if (!e2) fs::rename(aside, path, e2);
                        fs::remove(fresh, e2);
                        const std::u8string name = path.filename().u8string();
                        throw std::runtime_error("can't replace " + std::string(name.begin(), name.end()) + " (is it in use by another program?)");
                    }
                    fs::remove(aside, e2);
                }
                return true;
            }
        private:
            fs::path path, fresh;
            std::ifstream old;
            std::ofstream out;
            std::vector<char> buffer;
            bool same = true, finished = false;
        };
    }

    bool Skipped(const std::string& discPath)
    {
        static const std::set<std::string> files = {
            "_inst32i.ex_", "_isdel.exe", "_setup.dll", "_sys1.cab", "_user1.cab", "autoexec.exe", "autorun.exe",
            "autorun.inf", "cms16.dll", "cms32_95.dll", "cms32_nt.dll", "data.tag", "data1.cab", "dsetup.dll",
            "dsetup16.dll", "dsetup32.dll", "lang.dat", "layout.bin", "os.dat", "readme.txt", "setup.exe", "setup.ini",
            "setup.ins", "setup.lid", "wow.exe", "wowstart.exe",
            "english.cd", "french.cd", "german.cd", "italian.cd", "spanish.cd", // turned into [WoW Engine] "Language" in the ini
            "human.cd", "martian.cd", // the side markers: WoWLauncher tells WoWEngine the side (--human / --martian)
        };
        std::string lower = Lower(discPath);
#ifdef _WIN32
        // (round 413, the owner: "only the windows install needs to grab the original") the disc's own Smacker
        // library, for WoWRevived's Smackw32 to hand the .smk movies to when the original executable plays them
        if (lower == "winsys/smackw32.dll") return false;
#endif
        if (lower.rfind("directx/", 0) == 0 || lower.rfind("winsys/", 0) == 0) return true;
        return lower.find('/') == std::string::npos && files.count(lower) > 0;
    }

    // Where a disc file goes. The movies are laid out as WoWRevived's Smackw32 wrapper looks for them: TITLE and
    // RAGELOGO (the same on both discs) in FMV, and each disc's own INTRO, VICTORY and DEFEAT in FMV-Human or
    // FMV-Martian, so both sides keep theirs. Everything else keeps its place.
    std::string TargetPath(const std::string& discPath, Side side, bool& ownSide)
    {
        ownSide = false;
        std::string lower = Lower(discPath);
        if (lower.rfind("fmv/", 0) == 0 && lower.find('/', 4) == std::string::npos && fs::path(lower).extension() == ".smk")
        {
            std::string name = discPath.substr(4);
            std::string upper = name;
            for (char& c : upper) c = char(std::toupper(static_cast<unsigned char>(c)));
            upper = upper.substr(0, upper.size() - 4) + ".smk";
            if (upper == "TITLE.smk" || upper == "RAGELOGO.smk") return "FMV/" + upper;
            ownSide = true;
            return std::string(side == Side::Human ? "FMV-Human/" : "FMV-Martian/") + upper;
        }
        // (round 413) the disc's Smacker library beside the game, under the name WoWRevived's Smackw32 loads it by
        if (lower == "winsys/smackw32.dll") return "smackw32_original.dll";
        // (update 265, the owner) the manual the French and Italian Human discs have, in the main folder beside
        // TEXT.ojd and named for its language
        if (lower == "extras/manual/wotw-man-f-v1.pdf") return "wotw-man-french-v1.pdf";
        if (lower == "extras/manual/wotw-man-i-v1.pdf") return "wotw-man-italian-v1.pdf";
        return discPath;
    }

    DiscInfo Identify(Disc& disc)
    {
        DiscInfo info;
        static const char* const Languages[] = { "English", "French", "German", "Italian", "Spanish" };
        for (const DiscFile& f : disc.Files())
        {
            std::string lower = Lower(f.path);
            if (lower == "human.cd") info.side = Side::Human;
            else if (lower == "martian.cd" && info.side == Side::Unknown) info.side = Side::Martian;
            for (const char* language : Languages)
                if (lower == Lower(language) + ".cd") info.language = language;
        }
        return info;
    }

    const char* MusicFolder(Side discSide) { return discSide == Side::Human ? "Music-Human" : "Music-Martian"; }

    void CopyDisc(Disc& disc, const InstallOptions& options, const Progress& progress, InstallResult& result)
    {
        std::error_code ec;
        fs::create_directories(options.target, ec);
        if (ec) throw std::runtime_error("can't create " + options.target.string() + ": " + ec.message());
        DiscInfo info = Identify(disc);
        if (info.side == Side::Unknown) throw std::runtime_error(disc.Describe() + " isn't one of the game's discs (no Human.cd or MARTIAN.CD)");
        (info.side == Side::Human ? result.humanDisc : result.martianDisc) = true;
        // (round 421) whether this disc is of the install's own release: an install made again from it keeps the files
        // it already has at the disc's size; a disc of another language's release (the launcher's Language row asks for
        // one) writes every file again, its speech and movies the new language's
        bool sameRelease = true;
        std::string discKey, discLanguage;
        if (!info.language.empty())
        {
            // The install's language is kept in WoWRevived.ini ([WoW Engine] "Language"), with the other settings (it
            // used to be a file of its own, language.txt, which is taken over and removed if it is there).
            // Discs from two different language releases make a mixed install (the Human disc's text wins).
            const fs::path iniPath = options.target / IniStore::FileName();
            IniStore ini;
            ini.Load(iniPath.string());
            std::string earlier;
            if (!ini.Get("WoW Engine", "Language", earlier) || earlier.empty())
            {
                std::ifstream old(options.target / "language.txt");
                if (old) std::getline(old, earlier);
                while (!earlier.empty() && (earlier.back() == '\r' || earlier.back() == ' ')) earlier.pop_back();
            }
            // (round 424, the review) the release the install's speech, sounds and movies came from is kept per disc,
            // written only once that disc's copy has finished ([WoW Engine] "Human disc language" / "Martian disc
            // language"): the launcher's Language row changes "Language" (the text) before the discs are given, and
            // the Human disc sets it again before the Martian one is copied, so "Language" alone can't say whether a
            // disc is the install's own release (an install from before these keys: "Language" stands in)
            std::string fromDiscs;
            discKey = info.side == Side::Martian ? "Martian disc language" : "Human disc language";
            discLanguage = info.language;
            if (!ini.Get("WoW Engine", discKey, fromDiscs) || fromDiscs.empty()) fromDiscs = earlier;
            sameRelease = fromDiscs.empty() || fromDiscs == info.language;
            if (!earlier.empty() && earlier != info.language && info.side != Side::Human)
            {
                result.warnings.push_back("The discs are from different releases (" + earlier + " and " + info.language +
                    "); the game's text comes from the Human disc.");
                if (info.side != Side::Human) info.language = earlier;
            }
            ini.Set("WoW Engine", "Language", info.language);
            ini.Save();
            fs::remove(options.target / "language.txt", ec);
        }

        std::vector<DiscFile> files = disc.Files();
        std::vector<AudioTrack> tracks;
        if (options.music)
            for (const AudioTrack& t : disc.Tracks())
                if (t.number >= FirstMusicTrack && t.number <= LastMusicTrack) tracks.push_back(t);
        uint64_t total = 1, done = 0;
        for (const DiscFile& f : files) if (!Skipped(f.path)) total += f.size;
        for (const AudioTrack& t : tracks) total += t.frames * 2352;

        wow::GameFiles existing(options.target);
        for (const DiscFile& f : files)
        {
            if (Skipped(f.path)) continue;
            // the Human disc always writes its copy, the Martian disc only adds files that aren't there yet,
            // so the result is the same whichever disc comes first
            bool ownSide = false;
            std::string target = TargetPath(f.path, info.side, ownSide);
            auto already = existing.Resolve(target);
            if (already && info.side != Side::Human && !ownSide) continue;
            // (round 420, the owner: an install made again, or with other images, mends what's missing) a file already
            // there at the disc's size is kept, so installing again over a game copies only what it lacks
            const bool sameSize = already && fs::file_size(*already, ec) == f.size && !ec;
            if (sameRelease && sameSize) { done += f.size; continue; }
            fs::path out = already ? *already : options.target / fs::path(target);
            fs::create_directories(out.parent_path(), ec);
            progress("Copying " + f.path, double(done) / double(total));
            if (sameSize)
            {
                // another release's disc over a file of the same size: replaced only if its bytes differ
                ChangedOnly file(out);
                if (!file) throw std::runtime_error("can't write " + out.string() + ".new");
                bool ok = disc.ReadFile(f, [&](const uint8_t* data, size_t n) {
                    file.Write(reinterpret_cast<const char*>(data), n);
                    done += n;
                });
                if (!ok) { file.Finish(false); throw std::runtime_error("couldn't copy " + f.path + " from " + disc.Describe()); }
                if (file.Finish(true)) result.changed.push_back(target);
                continue;
            }
            if (!sameRelease && already) result.changed.push_back(target);
            std::ofstream file(out, std::ios::binary | std::ios::trunc);
            if (!file) throw std::runtime_error("can't write " + out.string());
            bool ok = disc.ReadFile(f, [&](const uint8_t* data, size_t n) {
                file.write(reinterpret_cast<const char*>(data), std::streamsize(n));
                done += n;
            });
            file.close();
            if (!ok || !file) throw std::runtime_error("couldn't copy " + f.path + " from " + disc.Describe());
        }

        const char* folder = MusicFolder(info.side);
        if (options.music && tracks.empty())
        {
            // say what's wrong, why, and what it means for the game
            std::string source = disc.Describe(), lower = Lower(source);
            bool iso = lower.find("iso image") != std::string::npos || lower.find(".iso") != std::string::npos;
            std::string side = info.side == Side::Human ? "Human" : "Martian";
            std::string why = iso ? "an .iso image holds only the data track, not the CD audio tracks the music is on"
                                  : "the music's audio tracks couldn't be read from it";
            result.warnings.push_back("No music was found on the " + side + " disc (" + source + "): " + why +
                ". The game will have no " + side + " music. Use the disc itself or a .bin/.cue image of it to get the music.");
            result.musicMissing = true;
        }
        for (const AudioTrack& t : tracks)
        {
            char name[32];
            std::snprintf(name, sizeof(name), "%02d Track%02d.wav", t.number, t.number);
            fs::path out = options.target / folder / name;
            fs::create_directories(out.parent_path(), ec);
            // (round 420) a track ripped whole already is kept: an .iso install given the .bin/.cue images (or the discs)
            // afterwards gains its music and nothing else is copied again
            const bool sameSize = fs::file_size(out, ec) == uint64_t(44) + uint64_t(t.frames) * 2352u && !ec;
            if (sameRelease && sameSize) { done += uint64_t(t.frames) * 2352u; continue; }
            // (round 597) a track the install already keeps as FLAC (install/Shrink: checked sample for sample when it
            // was made) is the same as ripping it again, for the same release, while [Install] "Music as FLAC" is on;
            // with it off, the WAV is ripped again and the FLAC goes
            fs::path flacFile = out;
            flacFile.replace_extension(".flac");
            if (sameRelease && ShrinkSettings(options.target).music && fs::is_regular_file(flacFile, ec) && !fs::exists(out, ec)) { done += uint64_t(t.frames) * 2352u; continue; }
            progress(std::string("Ripping ") + folder + "/" + (ShrinkSettings(options.target).music ? flacFile.filename().string() : std::string(name)), double(done) / double(total));
            // (round 598, the owner: "can't the music be ripped as flac rather than converted during the installation?")
            // with [Install] "Music as FLAC" on, the track is read from the disc into memory, made FLAC and checked
            // (decoded before and after it's written, install/Shrink's WriteCheckedFlac); no WAV is written at all
            if (ShrinkSettings(options.target).music)
            {
                std::vector<int16_t> samples;
                samples.reserve(size_t(t.frames) * 2352u / 2u);
                bool ok = disc.ReadTrack(t, [&](const uint8_t* data, size_t n) {
                    for (size_t k = 0; k + 1 < n; k += 2) samples.push_back(int16_t(uint16_t(data[k] | (data[k + 1] << 8))));
                    done += n;
                });
                // (round 599, the owner: "a brand new installation shouldn't tell me the 8 flac files were replaced")
                // "changed" lists what another release's disc replaced, so a track counts only when the install had it
                // already (as FLAC or WAV) and its music differs; one the same is left as it is
                auto fileBytes = [](const fs::path& f) {
                    std::ifstream in(f, std::ios::binary);
                    return std::vector<uint8_t>((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
                };
                const bool hadFlac = fs::is_regular_file(flacFile, ec), hadWav = fs::is_regular_file(out, ec);
                bool same = false;
                if (ok && hadFlac) same = flac::Verify(fileBytes(flacFile), samples, 2, 44100);
                else if (ok && hadWav)
                {
                    std::vector<int16_t> was;
                    int channels = 0, rate = 0;
                    same = flac::ReadPcmWav(fileBytes(out), was, channels, rate) && channels == 2 && was == samples;
                }
                std::string why;
                if (ok && same && hadFlac) { fs::remove(out, ec); continue; }
                if (ok && WriteCheckedFlac(flacFile, samples, 2, 44100, why))
                {
                    fs::remove(out, ec);      // a WAV of it from before: the FLAC is played now
                    if ((hadFlac || hadWav) && !same) result.changed.push_back(std::string(folder) + "/" + flacFile.filename().string());
                    continue;
                }
                if (ok)
                {
                    // the FLAC wasn't right: the track kept as a WAV instead, nothing lost
                    std::fprintf(stderr, "Rip: %s/%s as FLAC: %s; written as a WAV\n", folder, name, why.c_str());
                    std::ofstream wav(out, std::ios::binary | std::ios::trunc);
                    WriteWavHeader(wav, uint64_t(samples.size()) * 2u);
                    wav.write(reinterpret_cast<const char*>(samples.data()), std::streamsize(samples.size() * 2));
                    if (wav) continue;
                    wav.close();
                    fs::remove(out, ec);
                }
                if (fs::is_regular_file(flacFile, ec) || fs::is_regular_file(out, ec))
                    result.warnings.push_back("Couldn't read audio track " + std::to_string(t.number) + " from " + disc.Describe() +
                        "; the install's own copy of it is kept.");
                else
                {
                    result.warnings.push_back("Couldn't read audio track " + std::to_string(t.number) + " from " + disc.Describe() +
                        ", so that piece of music will be missing from the game.");
                    result.musicMissing = true;
                }
                continue;
            }
            fs::remove(flacFile, ec);     // ripped again as a WAV: an older FLAC of it would be played in place of it
            if (sameSize)
            {
                // (round 422) another release's music over the install's: the track kept unless it differs
                ChangedOnly wav(out);
                if (!wav) throw std::runtime_error("can't write " + out.string() + ".new");
                // (the same size, so the same header: written, and passed over in the old file)
                WriteWavHeader(wav.Stream(), t.frames * 2352);
                wav.Skip(44);
                bool ok = disc.ReadTrack(t, [&](const uint8_t* data, size_t n) {
                    wav.Write(reinterpret_cast<const char*>(data), n);
                    done += n;
                });
                if (!wav.Finish(ok))
                {
                    if (!ok)
                    {
                        result.warnings.push_back("Couldn't read audio track " + std::to_string(t.number) + " from " + disc.Describe() +
                            "; the install's own copy of it is kept.");
                    }
                }
                else result.changed.push_back(std::string(folder) + "/" + name);
                continue;
            }
            std::ofstream wav(out, std::ios::binary | std::ios::trunc);
            if (!wav) throw std::runtime_error("can't write " + out.string());
            WriteWavHeader(wav, t.frames * 2352);
            bool ok = disc.ReadTrack(t, [&](const uint8_t* data, size_t n) {
                wav.write(reinterpret_cast<const char*>(data), std::streamsize(n));
                done += n;
            });
            wav.close();
            if (!ok || !wav)
            {
                fs::remove(out, ec);
                result.warnings.push_back("Couldn't read audio track " + std::to_string(t.number) + " from " + disc.Describe() +
                    ", so that piece of music will be missing from the game.");
                result.musicMissing = true;
            }
        }
        // (round 424) this disc's release noted only now, its copy whole (a failed or cancelled copy is tried again in full)
        if (!discKey.empty())
        {
            IniStore done;
            done.Load((options.target / IniStore::FileName()).string());
            done.Set("WoW Engine", discKey, discLanguage);
            done.Save();
        }
        progress("Finished " + disc.Describe(), 1.0);
    }

    namespace
    {
        fs::path textFolder;
        bool removeTextFolder = false;

        // the five files gone, and their folder if nothing else is in it
        void RemoveTextFolder()
        {
            if (!removeTextFolder || textFolder.empty()) return;
            std::error_code ec;
            for (const char* code : { "EN", "FR", "DE", "IT", "ES" }) fs::remove(textFolder / (std::string("TEXT-") + code + ".ojd"), ec);
            // (and the English manual, copied to the main folder or not wanted: CopyExtras)
            fs::remove(textFolder / "wotw-man-english-v1.pdf", ec);
            if (fs::is_empty(textFolder, ec)) fs::remove(textFolder, ec);
            textFolder.clear();
        }
    }

    // the playlist: each disc's music, tracks 2-5 (the music folders the install makes, MusicFolder), as WoWRevived's.
    // (Round 558, the owner: "may as well only do it if the music rip is successful as well") only the tracks the
    // install has ripped, and no playlist at all when it has none
    void WritePlaylist(const fs::path& target)
    {
        std::string text = "#EXTM3U\n#HumanMartianPlaylist.m3u8\n";
        int tracks = 0;
        std::error_code ec;
        for (Side side : { Side::Human, Side::Martian })
            for (int track = 2; track <= 5; track++)
            {
                // (round 597) the track as FLAC where the install made it smaller (install/Shrink)
                const std::string name = TrackFile(target / MusicFolder(side), track).filename().string();
                if (!fs::is_regular_file(target / MusicFolder(side) / name, ec) || fs::file_size(target / MusicFolder(side) / name, ec) == 0) continue;
                text += std::string(MusicFolder(side)) + "\\" + name + "\n";
                tracks++;
            }
        if (tracks == 0) return;
        const fs::path file = target / "HumanMartianPlaylist.m3u8";
        {
            std::ifstream in(file, std::ios::binary);
            const std::string there((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
            if (there == text) return;
        }
        std::ofstream out(file, std::ios::binary);
        out << text;
    }

    void SetTextFolder(fs::path folder, bool removeAfter)
    {
        textFolder = std::move(folder);
        removeTextFolder = removeAfter;
    }

    // (update 265, the owner) WoWRevived's music playlist in the main folder, and its English manual for an
    // English install (the French and Italian discs bring their own, TargetPath), from the folder the updated texts
    // come from. (Round 558, the owner: "shouldnt we just create it instead in the installer as a fresh file") the
    // playlist written here, the install's music folders in order, rather than shipped in resources and copied
    void CopyExtras(const fs::path& target)
    {
        WritePlaylist(target);
        if (textFolder.empty()) return;
        IniStore ini;
        ini.Load((target / IniStore::FileName()).string());
        std::string language;
        ini.Get("WoW Engine", "Language", language);
        std::error_code ec;
        auto copy = [&](const char* name) {
            const fs::path from = textFolder / name;
            if (fs::is_regular_file(from, ec)) fs::copy_file(from, target / name, fs::copy_options::overwrite_existing, ec);
        };
        const std::string lower = Lower(language);
        if (lower.rfind("en", 0) == 0) copy("wotw-man-english-v1.pdf");
        // (round 422, TASKLIST C0h) the German and Spanish manuals, never scanned, remade from the English one
        // (tools/manual): the release carries them for those installs, as it carries the English one
        if (lower == "german") copy("wotw-man-german-v1.pdf");
        if (lower == "spanish") copy("wotw-man-spanish-v1.pdf");
    }

    void RemoveInstallerShortcut(const fs::path& folder)
    {
        for (const char* name : { "WoWInstaller.cmd", "WoWInstaller.command", "WoWInstaller.sh" })
        {
            std::error_code ec;
            if (fs::remove(folder / name, ec)) std::printf("Removed %s (the game is installed)\n", name);
        }
    }

    bool DocumentSettings(const fs::path& target)
    {
        IniStore ini;
        ini.Load((target / IniStore::FileName()).string());
        if (!settingstable::Document(ini)) return false;
        return ini.Save();
    }

    std::string ReadSetting(const fs::path& target, const std::string& section, const std::string& name, const std::string& fallback)
    {
        IniStore ini;
        ini.Load((target / IniStore::FileName()).string());
        std::string value;
        return ini.Get(section, name, value) && !value.empty() ? value : fallback;
    }

    bool WriteSetting(const fs::path& target, const std::string& section, const std::string& name, const std::string& value)
    {
        IniStore ini;
        ini.Load((target / IniStore::FileName()).string());
        ini.Set(section, name, value);
        return ini.Save();
    }

    bool CopyLanguageText(const fs::path& target)
    {
        if (textFolder.empty()) return false;
        IniStore ini;
        ini.Load((target / IniStore::FileName()).string());
        std::string language;
        if (!ini.Get("WoW Engine", "Language", language) || language.empty())
        {
            // (an install made before the language was a setting has it in language.txt)
            std::ifstream old(target / "language.txt");
            if (!old || !std::getline(old, language)) return false;
        }
        language = Lower(language);
        const char* code = language.rfind("en", 0) == 0 ? "EN" : language.rfind("fr", 0) == 0 ? "FR" :
                           language.rfind("ge", 0) == 0 || language.rfind("de", 0) == 0 ? "DE" : language.rfind("it", 0) == 0 ? "IT" :
                           language.rfind("sp", 0) == 0 || language.rfind("es", 0) == 0 ? "ES" : nullptr;
        if (!code) return false;
        std::error_code ec;
        const fs::path updated = textFolder / (std::string("TEXT-") + code + ".ojd");
        if (!fs::is_regular_file(updated, ec)) return false;
        auto read = [](const fs::path& path) {
            std::ifstream in(path, std::ios::binary);
            return std::string(std::istreambuf_iterator<char>(in), {});
        };
        // WoWRevived's file, then the engine's own strings in that language (core/EngineText.h), each one that the
        // file doesn't already have, as one more record at its end: 0xFF, a line number, type 2 (both sides), the
        // id, the length with its 0, the text in Latin-1
        std::string wanted = read(updated);
        if (wanted.empty()) return false;
        {
            std::set<int> present;
            for (size_t pos = 0; pos + 9 <= wanted.size();)
            {
                auto u16 = [&](size_t at) { return int(uint8_t(wanted[at])) | int(uint8_t(wanted[at + 1])) << 8; };
                const int type = int16_t(u16(pos + 3)), id = u16(pos + 5), length = u16(pos + 7);
                pos += 9;
                if (type >= 0 && type <= 2) { present.insert(id); pos += size_t(length); }
                else if (type != 3 && type != 4) break;      // not a record: leave the rest alone
            }
            const enginetext::Language which = code[0] == 'F' ? enginetext::French : code[0] == 'D' ? enginetext::German :
                                               code[0] == 'I' ? enginetext::Italian : code[1] == 'S' ? enginetext::Spanish : enginetext::English;
            for (const enginetext::Entry& e : enginetext::Table)
            {
                if (present.count(e.id)) continue;
                // (round 425, the formats audit) only ids inside the original's table (1333, 0x414410): the launcher
                // can start WoW.exe on this same TEXT.ojd, and it would write past its table on the engine's own
                // (ids from enginetext::First up), which the engine has built in, in the five languages, anyway. An
                // install the launcher merged them into before is written again without them at its next start.
                if (size_t(e.id) >= TextTable::GameIds) continue;
                const std::string text = enginetext::Latin1(e.text[which]);
                const size_t length = text.size() + 1;
                const char head[9] = { char(0xFF), char(e.id & 0xFF), char(e.id >> 8), 2, 0, char(e.id & 0xFF), char(e.id >> 8),
                                       char(length & 0xFF), char(length >> 8) };
                wanted.append(head, 9);
                wanted.append(text);
                wanted.push_back('\0');
            }
        }
        // over the game's own, whatever case its name has on disk; nothing is written when it is that already
        const auto existing = wow::GameFiles(target).Resolve("TEXT.ojd");
        const fs::path game = existing ? *existing : target / "TEXT.ojd";
        if (existing && read(game) == wanted) { RemoveTextFolder(); return true; }
        std::ofstream out(game, std::ios::binary | std::ios::trunc);
        out.write(wanted.data(), std::streamsize(wanted.size()));
        out.close();
        if (!out) return false;
        RemoveTextFolder();      // (the copy is in: the files it came from aren't needed again)
        return true;
    }

    void RepairMaps(const std::filesystem::path& target, InstallResult& result)
    {
        std::error_code ec;
        for (const auto& dir : std::filesystem::directory_iterator(target, ec))
        {
            if (!dir.is_directory() || !wow::EqualsNoCase(dir.path().filename().string(), "MAPS")) continue;
            for (const auto& f : std::filesystem::directory_iterator(dir.path(), ec))
                if (wow::EqualsNoCase(f.path().filename().string(), "MAPS.WoW"))
                {
                    try { for (const std::string& n : wow::maprepairs::RepairArchive(f.path())) result.repaired.push_back(n); }
                    catch (const std::exception& e) { result.warnings.push_back(std::string("The maps weren't repaired: ") + e.what()); }
                }
        }
    }

    std::string SetLargerMinimaps(const std::filesystem::path& target, bool larger)
    {
        std::error_code ec;
        for (const auto& dir : std::filesystem::directory_iterator(target, ec))
        {
            if (!dir.is_directory() || !wow::EqualsNoCase(dir.path().filename().string(), "MAPS")) continue;
            for (const auto& f : std::filesystem::directory_iterator(dir.path(), ec))
                if (wow::EqualsNoCase(f.path().filename().string(), "MAPS.WoW"))
                {
                    try
                    {
                        const wow::minimaps::Swap s = wow::minimaps::SwapArchive(f.path(), larger, dir.path(), dir.path() / "extra" / "larger");
                        std::string line;
                        if (s.swapped) line = std::to_string(s.swapped) + (larger ? " mini-maps made the larger ones" : " mini-maps made the regular ones again");
                        if (s.kept) line += (line.empty() ? "" : ", ") + std::to_string(s.kept) + " regular ones kept loose first";
                        if (s.left) line += (line.empty() ? "" : ", ") + std::to_string(s.left) + " left as they were (a mod's own)";
                        return line;
                    }
                    catch (const std::exception& e) { return std::string("The mini-maps weren't swapped: ") + e.what(); }
                }
        }
        return {};
    }

    void Finish(const InstallOptions& options, InstallResult& result)
    {
        CopyExtras(options.target);         // (before the text, which takes the folder away when it's done)
        CopyLanguageText(options.target);
        DocumentSettings(options.target);   // (update 248) every setting's description and default in WoWRevived.ini
        RemoveInstallerShortcut(options.target);    // (round 381: its job is done)
        RepairMaps(options.target, result);     // (round 619)
        wow::GameFiles files(options.target);
        if (!result.humanDisc) result.warnings.push_back("The Human disc wasn't copied, so its music (Music-Human) is missing.");
        if (!result.martianDisc) result.warnings.push_back("The Martian disc wasn't copied, so its music (Music-Martian) is missing.");
        if (!result.humanDisc || !result.martianDisc) result.musicMissing = true;
        // no side marker is kept: WoWLauncher tells WoWEngine the side (--human / --martian)
        result.missing = files.Missing();
    }

    InstallResult Install(const std::vector<Disc*>& discs, const InstallOptions& options, const Progress& progress)
    {
        InstallResult result;
        for (size_t i = 0; i < discs.size(); i++)
        {
            CopyDisc(*discs[i], options, [&](const std::string& message, double fraction) {
                progress(message, (double(i) + fraction) / double(discs.size()));
            }, result);
        }
        Finish(options, result);
        progress("Done", 1.0);
        return result;
    }
}
