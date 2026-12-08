#include "core/Repack.h"

#include "core/Archive.h"
#include "core/Ffuh.h"
#include "core/Sprite.h"

#include <algorithm>
#include <cstring>
#include <fstream>
#include <map>

namespace fs = std::filesystem;

namespace wow::repack
{
    namespace
    {
        void Put16(std::vector<uint8_t>& v, uint32_t x) { v.push_back(uint8_t(x)); v.push_back(uint8_t(x >> 8)); }
        void Put32At(std::vector<uint8_t>& v, size_t at, uint32_t x) { for (int i = 0; i < 4; i++) v[at + size_t(i)] = uint8_t(x >> (8 * i)); }

        bool EndsWithNoCase(const std::string& name, const char* ext)
        {
            const size_t n = std::strlen(ext);
            return name.size() >= n && EqualsNoCase(std::string_view(name).substr(name.size() - n), ext);
        }

        bool SamePictures(std::span<const uint8_t> a, std::span<const uint8_t> b)
        {
            try
            {
                const wow::Sprite x(std::vector<uint8_t>(a.begin(), a.end())), y(std::vector<uint8_t>(b.begin(), b.end()));
                if (x.Info().width != y.Info().width || x.Info().height != y.Info().height || x.FrameCount() != y.FrameCount()) return false;
                for (int f = 0; f < x.FrameCount(); f++)
                {
                    const IndexedImage p = x.Decode(f), q = y.Decode(f);
                    if (p.width != q.width || p.height != q.height || p.pixels != q.pixels) return false;
                }
                return true;
            }
            catch (...) { return false; }
        }
    }

    std::optional<std::vector<uint8_t>> Sprite(std::span<const uint8_t> raw)
    {
        std::vector<IndexedImage> frames;
        try
        {
            const wow::Sprite s(std::vector<uint8_t>(raw.begin(), raw.end()));
            if (s.FrameCount() <= 0) return std::nullopt;
            for (int f = 0; f < s.FrameCount(); f++) frames.push_back(s.Decode(f));
        }
        catch (...) { return std::nullopt; }
        const int w = frames[0].width, h = frames[0].height, n = int(frames.size());
        if (w <= 0 || h <= 0) return std::nullopt;
        for (const IndexedImage& f : frames)
            if (f.width != w || f.height != h || f.pixels.size() != size_t(w) * size_t(h)) return std::nullopt;

        std::vector<uint8_t> out;
        Put16(out, uint32_t(w)); Put16(out, uint32_t(h)); Put16(out, uint32_t(n));
        const size_t frameTable = out.size();
        out.resize(out.size() + 4 * size_t(n), 0);
        std::map<std::vector<uint8_t>, size_t> seen;     // a row's runs, where they are in the file
        std::vector<uint8_t> row;
        for (int f = 0; f < n; f++)
        {
            const size_t frameAt = out.size();
            Put32At(out, frameTable + 4 * size_t(f), uint32_t(frameAt));
            const size_t rowTable = out.size();
            out.resize(out.size() + 4 * size_t(h), 0);
            for (int y = 0; y < h; y++)
            {
                row.clear();
                const uint8_t* p = frames[size_t(f)].pixels.data() + size_t(y) * size_t(w);
                for (int x = 0; x < w;)
                {
                    int run = 1;
                    while (x + run < w && run < 255 && p[x + run] == p[x]) run++;
                    row.push_back(p[x]);
                    row.push_back(uint8_t(run));
                    x += run;
                }
                // a row's offset is from its frame's start and unsigned: an earlier frame's runs can't be reached
                size_t at;
                auto it = seen.find(row);
                if (it != seen.end() && it->second >= frameAt) at = it->second;
                else
                {
                    at = out.size();
                    out.insert(out.end(), row.begin(), row.end());
                    seen[row] = at;
                }
                Put32At(out, rowTable + 4 * size_t(y), uint32_t(at - frameAt));
            }
        }
        if (!SamePictures(raw, out)) return std::nullopt;
        return out;
    }

    Result Kat(const fs::path& from, const fs::path& to, const std::function<void(double)>& progress)
    {
        Result r;
        try
        {
            Archive old(from);
            if (old.Kind() != ArchiveKind::Kat) { r.error = from.filename().string() + " isn't a KAT! archive"; return r; }
            std::error_code ec;
            r.before = fs::file_size(from, ec);
            const auto& entries = old.Entries();
            r.entries = entries.size();

            // each entry's bytes to store, and where the sprites changed
            std::vector<std::vector<uint8_t>> stored(entries.size());
            std::vector<bool> resprite(entries.size(), false);
            for (size_t i = 0; i < entries.size(); i++)
            {
                if (progress) progress(0.8 * double(i) / double(std::max<size_t>(1, entries.size())));
                stored[i] = old.Read(i, true);
                if (!EndsWithNoCase(entries[i].name, ".spr")) continue;
                const bool packed = ffuh::IsCompressed(stored[i]);
                const std::vector<uint8_t> raw = packed ? ffuh::Decompress(stored[i]) : stored[i];
                auto again = Sprite(raw);
                if (!again) continue;
                std::vector<uint8_t> bytes = packed ? ffuh::Compress(*again) : std::move(*again);
                if (bytes.size() < stored[i].size()) { stored[i] = std::move(bytes); resprite[i] = true; r.sprites++; }
            }

            // the archive: the table, then each distinct entry's label and bytes once
            size_t size = 8 + 44 * entries.size();
            std::map<std::vector<uint8_t>, size_t> where;    // bytes -> the first entry with them
            std::vector<size_t> owner(entries.size());
            for (size_t i = 0; i < entries.size(); i++)
            {
                auto [it, fresh] = where.emplace(stored[i], i);
                owner[i] = it->second;
                if (fresh) size += 32 + stored[i].size();
                else r.shared++;
            }
            std::vector<uint8_t> out(size, 0);
            std::memcpy(out.data(), "KAT!", 4);
            Put32At(out, 4, uint32_t(entries.size()));
            std::vector<uint32_t> offset(entries.size(), 0);
            size_t at = 8 + 44 * entries.size();
            for (size_t i = 0; i < entries.size(); i++)
            {
                const ArchiveEntry& e = entries[i];
                const size_t rowAt = 8 + 44 * i;
                for (size_t k = 0; k < 32; k++) out[rowAt + 12 + k] = 0xCD;
                for (size_t k = 0; k < e.name.size() && k < 12; k++) out[rowAt + 12 + k] = uint8_t(e.name[k]);
                if (e.name.size() < 12 + 32) out[rowAt + 12 + std::min<size_t>(e.name.size(), 12)] = 0;
                Put32At(out, rowAt, e.unknown);
                if (owner[i] == i)
                {
                    for (size_t k = 0; k < 32; k++) out[at + k] = k < e.name.size() ? uint8_t(e.name[k]) : uint8_t('*');
                    at += 32;
                    offset[i] = uint32_t(at);
                    if (!stored[i].empty()) std::memcpy(out.data() + at, stored[i].data(), stored[i].size());
                    at += stored[i].size();
                }
                else offset[i] = offset[owner[i]];
                Put32At(out, rowAt + 4, offset[i]);
                Put32At(out, rowAt + 8, uint32_t(stored[i].size()));
            }
            r.after = out.size();
            if (r.after >= r.before) { r.error = "no smaller"; return r; }
            {
                std::ofstream file(to, std::ios::binary | std::ios::trunc);
                file.write(reinterpret_cast<const char*>(out.data()), std::streamsize(out.size()));
                if (!file) { r.error = "can't write " + to.string(); return r; }
            }

            // every entry read back from the new file and checked against the old
            Archive check(to);
            if (check.Entries().size() != entries.size()) { r.error = "the new archive's table doesn't read back"; return r; }
            for (size_t i = 0; i < entries.size(); i++)
            {
                if (progress) progress(0.8 + 0.2 * double(i) / double(std::max<size_t>(1, entries.size())));
                const ArchiveEntry& e = check.Entries()[i];
                if (e.name != entries[i].name || e.unknown != entries[i].unknown) { r.error = "entry " + std::to_string(i) + "'s name changed"; break; }
                const std::vector<uint8_t> was = old.Read(i), now = check.Read(i);
                const bool same = resprite[i] ? SamePictures(was, now) : was == now;
                if (!same) { r.error = entries[i].name + " doesn't read back the same"; break; }
            }
            if (!r.error.empty()) { fs::remove(to, ec); return r; }
            r.ok = true;
        }
        catch (const std::exception& ex)
        {
            r.error = ex.what();
            std::error_code ec;
            fs::remove(to, ec);
        }
        return r;
    }
}
