#include "install/Shrink.h"

#include "core/Flac.h"
#include "core/GameFiles.h"
#include "core/Repack.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <mutex>
#include <thread>

namespace fs = std::filesystem;

namespace wow::install
{
    namespace
    {
        constexpr uint64_t SmallestSaving = 64 * 1024;

        std::string Mb(uint64_t bytes)
        {
            char text[32];
            std::snprintf(text, sizeof text, "%.1f MB", double(bytes) / (1024.0 * 1024.0));
            return text;
        }

        bool On(const std::string& value) { return !value.empty() && value != "0" && value != "false" && value != "off"; }

        std::vector<uint8_t> ReadAll(const fs::path& file)
        {
            std::ifstream in(file, std::ios::binary);
            return std::vector<uint8_t>((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        }
    }

    ShrinkOptions ShrinkSettings(const fs::path& target)
    {
        ShrinkOptions o;
        o.archives = On(ReadSetting(target, "Install", "Smaller archives", "1"));
        o.music = On(ReadSetting(target, "Install", "Music as FLAC", "1"));
        return o;
    }

    bool WriteCheckedFlac(const fs::path& out, std::span<const int16_t> samples, int channels, int rate, std::string& why)
    {
        std::error_code e;
        const std::vector<uint8_t> packed = flac::Encode(samples, channels, rate);
        if (!flac::Verify(packed, samples, channels, rate)) { why = "the FLAC didn't decode the same"; return false; }
        const fs::path made = fs::path(out.string() + ".new");
        {
            std::ofstream f(made, std::ios::binary | std::ios::trunc);
            f.write(reinterpret_cast<const char*>(packed.data()), std::streamsize(packed.size()));
            if (!f) { f.close(); fs::remove(made, e); why = "couldn't write the FLAC"; return false; }
        }
        // read back from the disk before it's put in place
        if (!flac::Verify(ReadAll(made), samples, channels, rate)) { fs::remove(made, e); why = "the FLAC didn't read back"; return false; }
        fs::rename(made, out, e);
        if (e) { fs::remove(made, e); why = "couldn't put the FLAC in place"; return false; }
        return true;
    }

    ShrinkLeft LeftToShrink(const fs::path& target)
    {
        ShrinkLeft left;
        std::error_code ec;
        const GameFiles files(target);
        if (const auto dat = files.Resolve("DAT\\Dat.wow"))
        {
            const std::string packed = ReadSetting(target, "Install", "Packed Dat.wow", "");
            left.archives = packed.empty() || packed != std::to_string(fs::file_size(*dat, ec));
        }
        for (const char* folder : { "Music-Human", "Music-Martian" })
            if (const auto dir = files.Resolve(folder))
                for (const auto& e : fs::directory_iterator(*dir, ec))
                {
                    std::string ext = e.path().extension().string();
                    for (char& c : ext) c = char(std::tolower(static_cast<unsigned char>(c)));
                    if (ext == ".wav" && e.is_regular_file(ec)) left.wavs++;
                }
        return left;
    }

    fs::path TrackFile(const fs::path& folder, int track)
    {
        char name[32];
        std::snprintf(name, sizeof name, "%02d Track%02d.flac", track, track);
        std::error_code ec;
        if (fs::is_regular_file(folder / name, ec)) return folder / name;
        std::snprintf(name, sizeof name, "%02d Track%02d.wav", track, track);
        return folder / name;
    }

    ShrinkResult Shrink(const fs::path& target, const ShrinkOptions& options, const Progress& progress)
    {
        ShrinkResult result;
        std::error_code ec;
        const GameFiles files(target);

        // the music's WAVs, to know how much of the work each part is (the archives count as a few tracks)
        std::vector<fs::path> wavs;
        if (options.music)
            for (const char* folder : { "Music-Human", "Music-Martian" })
            {
                const auto dir = files.Resolve(folder);
                if (!dir) continue;
                for (const auto& e : fs::directory_iterator(*dir, ec))
                {
                    std::string ext = e.path().extension().string();
                    for (char& c : ext) c = char(std::tolower(static_cast<unsigned char>(c)));
                    if (ext == ".wav" && e.is_regular_file(ec)) wavs.push_back(e.path());
                }
            }
        std::sort(wavs.begin(), wavs.end());
        const double archiveShare = options.archives ? (wavs.empty() ? 1.0 : 0.15) : 0.0;

        if (options.archives)
        {
            const char* names[2] = { "DAT\\Dat.wow", "MAPS\\MAPS.WoW" };
            for (int a = 0; a < 2; a++)
            {
                const auto file = files.Resolve(names[a]);
                if (!file) continue;
                const fs::path made = fs::path(file->string() + ".new");
                const double base = archiveShare * a / 2.0;
                progress("Packing " + file->filename().string() + " tighter", base);
                const repack::Result r = repack::Kat(*file, made, [&](double f) { progress("Packing " + file->filename().string() + " tighter", base + archiveShare / 2.0 * f); });
                if (!r.ok)
                {
                    fs::remove(made, ec);
                    if (r.error == "no smaller") { result.lines.push_back(file->filename().string() + ": already as small as it packs"); if (a == 0) WriteSetting(target, "Install", "Packed Dat.wow", std::to_string(fs::file_size(*file, ec))); }
                    else { result.lines.push_back(file->filename().string() + ": left as it was (" + r.error + ")"); result.failed = true; }
                    continue;
                }
                if (r.before - r.after < SmallestSaving)
                {
                    fs::remove(made, ec);
                    if (a == 0) WriteSetting(target, "Install", "Packed Dat.wow", std::to_string(r.before));
                    result.lines.push_back(file->filename().string() + ": already as small as it packs (" + std::to_string(r.before - r.after) + " bytes to gain)");
                    continue;
                }
                fs::rename(made, *file, ec);
                if (ec) { fs::remove(made, ec); result.lines.push_back(file->filename().string() + ": couldn't be replaced"); result.failed = true; continue; }
                result.saved += r.before - r.after;
                if (a == 0) WriteSetting(target, "Install", "Packed Dat.wow", std::to_string(r.after));
                result.lines.push_back(file->filename().string() + ": " + Mb(r.before) + " to " + Mb(r.after) + " (" + std::to_string(r.sprites) +
                                       " sprites packed tighter, " + std::to_string(r.shared) + " copies stored once)");
            }
        }

        if (!wavs.empty())
        {
            // a few tracks at once (each its own thread, the work checked as it's done); progress from this thread
            std::atomic<size_t> next{ 0 }, done{ 0 };
            std::mutex lock;
            std::vector<std::string> lines(wavs.size());
            std::vector<uint64_t> saved(wavs.size(), 0);
            std::vector<bool> bad(wavs.size(), false);
            std::atomic<bool> stop{ false };
            auto work = [&]() {
                for (size_t i; !stop && (i = next++) < wavs.size(); done++)
                {
                    const fs::path& wav = wavs[i];
                    const std::string label = wav.parent_path().filename().string() + "/" + wav.filename().string();
                    std::error_code e;
                    const std::vector<uint8_t> bytes = ReadAll(wav);
                    std::vector<int16_t> samples;
                    int channels = 0, rate = 0;
                    if (!flac::ReadPcmWav(bytes, samples, channels, rate)) { lines[i] = label + ": not a 16-bit WAV, left as it was"; bad[i] = true; continue; }
                    fs::path out = wav;
                    out.replace_extension(".flac");
                    std::string why;
                    if (!WriteCheckedFlac(out, samples, channels, rate, why)) { lines[i] = label + ": " + why + ", left as it was"; bad[i] = true; continue; }
                    const uint64_t packedSize = fs::file_size(out, e);
                    fs::remove(wav, e);
                    saved[i] = bytes.size() > packedSize ? bytes.size() - packedSize : 0;
                    lines[i] = label + ": " + Mb(bytes.size()) + " to " + Mb(packedSize) + " as FLAC";
                }
            };
            const size_t threads = std::clamp<size_t>(std::thread::hardware_concurrency() / 2, 1, 2);   // (each track's work holds about 250 MB)
            std::vector<std::thread> pool;
            for (size_t t = 0; t < std::min(threads, wavs.size()); t++) pool.emplace_back(work);
            try
            {
                while (done < wavs.size())
                {
                    progress("Music to FLAC: " + std::to_string(done.load()) + " of " + std::to_string(wavs.size()) + " tracks",
                             archiveShare + (1.0 - archiveShare) * double(done.load()) / double(wavs.size()));
                    std::this_thread::sleep_for(std::chrono::milliseconds(100));
                }
            }
            catch (...)
            {
                stop = true;
                for (auto& t : pool) t.join();
                throw;
            }
            for (auto& t : pool) t.join();
            for (size_t i = 0; i < wavs.size(); i++)
            {
                if (!lines[i].empty()) result.lines.push_back(lines[i]);
                result.saved += saved[i];
                result.failed |= bad[i];
            }
            WritePlaylist(target);
        }
        progress("Done", 1.0);
        return result;
    }
}
