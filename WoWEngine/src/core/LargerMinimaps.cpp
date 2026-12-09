#include "core/LargerMinimaps.h"

#include "core/Archive.h"
#include "core/Ffuh.h"
#include "core/Sprite.h"

#include <cctype>
#include <fstream>
#include <iterator>
#include <stdexcept>

namespace wow::minimaps
{
    namespace
    {
        namespace fs = std::filesystem;

        std::string Base(std::string_view name)
        {
            const size_t slash = name.find_last_of("\\/");
            std::string b(slash == std::string_view::npos ? name : name.substr(slash + 1));
            for (char& c : b) c = char(std::toupper(static_cast<unsigned char>(c)));
            return b;
        }

        std::vector<uint8_t> ReadFile(const fs::path& p)
        {
            std::ifstream f(p, std::ios::binary);
            if (!f) return {};
            return std::vector<uint8_t>((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
        }

        bool WriteFile(const fs::path& p, const std::vector<uint8_t>& bytes)
        {
            std::ofstream f(p, std::ios::binary | std::ios::trunc);
            f.write(reinterpret_cast<const char*>(bytes.data()), std::streamsize(bytes.size()));
            return bool(f);
        }

        // the file in `dir` whose name matches `base` in any case (the game's folders mix them)
        fs::path Find(const fs::path& dir, const std::string& base)
        {
            std::error_code ec;
            for (const auto& f : fs::directory_iterator(dir, ec))
                if (f.is_regular_file(ec) && Base(f.path().filename().string()) == base) return f.path();
            return {};
        }
    }

    bool IsMinimap(std::string_view name)
    {
        const std::string b = Base(name);
        return b.size() == 10 && (b.compare(0, 4, "HMIN") == 0 || b.compare(0, 4, "MMIN") == 0) &&
               std::isdigit(static_cast<unsigned char>(b[4])) && std::isdigit(static_cast<unsigned char>(b[5])) &&
               b.compare(6, 4, ".SPR") == 0;
    }

    std::vector<uint8_t> Doubled(const std::vector<uint8_t>& spr)
    {
        const bool packed = ffuh::IsCompressed(spr);
        const IndexedImage in = Sprite(packed ? ffuh::Decompress(spr) : spr).Decode();
        IndexedImage out;
        out.width = in.width * 2;
        out.height = in.height * 2;
        out.pixels.resize(size_t(out.width) * size_t(out.height));
        for (int y = 0; y < out.height; y++)
            for (int x = 0; x < out.width; x++)
                out.pixels[size_t(y) * size_t(out.width) + size_t(x)] = in.pixels[size_t(y / 2) * size_t(in.width) + size_t(x / 2)];
        std::vector<uint8_t> bytes = EncodeSprite(out);
        return packed ? ffuh::Compress(bytes) : bytes;
    }

    std::vector<uint8_t> Halved(const std::vector<uint8_t>& spr)
    {
        const bool packed = ffuh::IsCompressed(spr);
        const IndexedImage in = Sprite(packed ? ffuh::Decompress(spr) : spr).Decode();
        IndexedImage out;
        out.width = in.width / 2;
        out.height = in.height / 2;
        out.pixels.resize(size_t(out.width) * size_t(out.height));
        for (int y = 0; y < out.height; y++)
            for (int x = 0; x < out.width; x++)
                out.pixels[size_t(y) * size_t(out.width) + size_t(x)] = in.pixels[size_t(y * 2) * size_t(in.width) + size_t(x * 2)];
        std::vector<uint8_t> bytes = EncodeSprite(out);
        return packed ? ffuh::Compress(bytes) : bytes;
    }

    int MakeLarger(const fs::path& regular, const fs::path& larger)
    {
        std::error_code ec;
        int made = 0;
        for (const auto& f : fs::directory_iterator(regular, ec))
        {
            const std::string name = f.path().filename().string();
            if (!f.is_regular_file(ec) || !IsMinimap(name) || !Find(larger, Base(name)).empty()) continue;
            const std::vector<uint8_t> bytes = ReadFile(f.path());
            if (bytes.empty()) continue;
            fs::create_directories(larger, ec);
            if (WriteFile(larger / name, Doubled(bytes))) made++;
        }
        return made;
    }

    Swap SwapArchive(const fs::path& mapsWow, bool larger, const fs::path& regularDir, const fs::path& largerDir)
    {
        Swap r;
        std::vector<KatEntry> entries;
        {
            Archive a(mapsWow);
            if (a.Kind() != ArchiveKind::Kat) return r;
            for (size_t i = 0; i < a.Entries().size(); i++) entries.push_back({ a.Entries()[i].name, a.Read(i, true) });
        }
        std::error_code ec;
        for (KatEntry& e : entries)
        {
            if (!IsMinimap(e.name)) continue;
            const std::string base = Base(e.name);
            fs::path regularFile = Find(regularDir, base);
            std::vector<uint8_t> regular = regularFile.empty() ? std::vector<uint8_t>() : ReadFile(regularFile);
            fs::path largerFile = Find(largerDir, base);
            std::vector<uint8_t> big = largerFile.empty() ? std::vector<uint8_t>() : ReadFile(largerFile);
            if (regular.empty())
            {
                // no loose regular copy: the archive's own is the regular one unless it is already the larger; then
                // (round 623: the release no longer carries the loose regular ones) it is the larger one halved, every
                // other pixel, which is the regular picture exactly (the larger is each of its pixels made four)
                if (!big.empty() && e.bytes == big)
                {
                    if (larger) continue;
                    try { regular = Halved(big); }
                    catch (const std::exception&) { r.left++; continue; }
                }
                else if (!larger) continue;     // (already regular, nothing to put back)
                else regular = e.bytes;
                fs::create_directories(regularDir, ec);
                if (!WriteFile(regularDir / base, regular)) throw std::runtime_error("couldn't keep " + (regularDir / base).string());
                r.kept++;
            }
            if (big.empty())
            {
                try { big = Doubled(regular); }
                catch (const std::exception&) { r.left++; continue; }
                fs::create_directories(largerDir, ec);
                WriteFile(largerDir / base, big);    // (kept for next time; made again if it can't be)
            }
            const std::vector<uint8_t>& want = larger ? big : regular;
            if (e.bytes == want) continue;
            if (e.bytes != regular && e.bytes != big) { r.left++; continue; }
            e.bytes = want;
            r.swapped++;
        }
        if (r.swapped == 0) return r;
        const std::vector<uint8_t> out = WriteKat(entries);
        fs::path temp = mapsWow;
        temp += ".new";
        if (!WriteFile(temp, out))
        {
            fs::remove(temp, ec);
            throw std::runtime_error("couldn't write " + temp.string());
        }
        fs::rename(temp, mapsWow, ec);
        if (ec)
        {
            fs::remove(temp, ec);
            throw std::runtime_error("couldn't replace " + mapsWow.string());
        }
        return r;
    }
}
