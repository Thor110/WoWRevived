#include "core/MapRepairs.h"

#include "core/Archive.h"
#include "core/Ffuh.h"
#include "core/LandMaker.h"
#include "core/Models.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <fstream>

namespace wow::maprepairs
{
    namespace
    {
        std::string Base(std::string_view name)
        {
            const size_t slash = name.find_last_of("\\/");
            if (slash != std::string_view::npos) name = name.substr(slash + 1);
            std::string s(name);
            for (char& c : s) c = char(std::toupper(static_cast<unsigned char>(c)));
            return s;
        }

        // land08's fork: the block found where nearly every texel is a sleeper's (128) or the bare ground between
        // them (96), its bare ground given the gravel 300 pixels on down the line
        std::string RepairLand08Fork(std::vector<uint8_t>& cls, const std::vector<uint8_t>& atm)
        {
            const Terrain t = Terrain::Load(cls, atm);
            if (t.width != 301 || t.height != 176 || t.header[9] != 1310938u) return {};
            const landmaker::Ground g = landmaker::GroundImage(t);
            constexpr int X0 = 3200, X1 = 3560, Y0 = 1560, Y1 = 1840, Reach = 4, Dx = 300, Dy = 237;
            if (g.width < X1 + Dx + Reach || g.height < Y1 + Dy + Reach) return {};
            auto at = [&](int x, int y) { return g.texels[size_t(y) * size_t(g.width) + size_t(x)]; };
            const int W = X1 - X0, H = Y1 - Y0;
            std::vector<uint8_t> block(size_t(W) * size_t(H), 0);
            int count = 0;
            for (int y = Y0; y < Y1; y++)
                for (int x = X0; x < X1; x++)
                {
                    int bare = 0;
                    for (int dy = -Reach; dy <= Reach; dy++)
                        for (int dx = -Reach; dx <= Reach; dx++)
                        {
                            const uint8_t v = at(x + dx, y + dy);
                            bare += v == 96 || v == 128;
                        }
                    if (bare * 10 >= (2 * Reach + 1) * (2 * Reach + 1) * 6 && at(x, y) == 96)
                    {
                        block[size_t(y - Y0) * size_t(W) + size_t(x - X0)] = 1;
                        count++;
                    }
                }
            if (count < 2000) return {};        // (already repaired, or not the original's land08)
            int changed = 0, shared = 0;
            cls = landmaker::RepaintCls(cls, t, [&](int x, int y, uint8_t was) -> uint8_t {
                if (x < X0 || x >= X1 || y < Y0 || y >= Y1 || !block[size_t(y - Y0) * size_t(W) + size_t(x - X0)] || was != 96) return was;
                return at(x + Dx, y + Dy);
            }, &changed, &shared);
            char note[160];
            std::snprintf(note, sizeof note, "LAND08.CLS: the railway fork's bare ground given its gravel (%d texels, %d patches, %d shared left)",
                          count, changed, shared);
            return note;
        }
    }

    std::string Repair(std::string_view name, std::vector<uint8_t>& cls, const std::vector<uint8_t>& atm)
    {
        try
        {
            if (Base(name) == "LAND08.CLS") return RepairLand08Fork(cls, atm);
        }
        catch (const std::exception&) {}        // (not a map this reads: left as it is)
        return {};
    }

    std::vector<std::string> RepairArchive(const std::filesystem::path& mapsWow)
    {
        std::vector<std::string> notes;
        std::vector<KatEntry> entries;
        bool any = false;
        {
            Archive a(mapsWow);
            if (a.Kind() != ArchiveKind::Kat) return notes;
            for (size_t i = 0; i < a.Entries().size(); i++) entries.push_back({ a.Entries()[i].name, a.Read(i, true) });
            for (KatEntry& e : entries)
            {
                const std::string base = Base(e.name);
                if (base.size() < 5 || base.compare(base.size() - 4, 4, ".CLS") != 0) continue;
                const std::string atmName = base.substr(0, base.size() - 4) + ".ATM";
                auto atm = std::find_if(entries.begin(), entries.end(), [&](const KatEntry& x) { return Base(x.name) == atmName; });
                if (atm == entries.end()) continue;
                const bool packed = ffuh::IsCompressed(e.bytes);
                std::vector<uint8_t> cls = packed ? ffuh::Decompress(e.bytes) : e.bytes;
                const std::vector<uint8_t> atmBytes = ffuh::IsCompressed(atm->bytes) ? ffuh::Decompress(atm->bytes) : atm->bytes;
                const std::string note = Repair(base, cls, atmBytes);
                if (note.empty()) continue;
                e.bytes = packed ? ffuh::Compress(cls) : std::move(cls);
                notes.push_back(note);
                any = true;
            }
        }
        if (!any) return notes;
        const std::vector<uint8_t> out = WriteKat(entries);
        std::filesystem::path temp = mapsWow;
        temp += ".new";
        {
            std::ofstream f(temp, std::ios::binary | std::ios::trunc);
            f.write(reinterpret_cast<const char*>(out.data()), std::streamsize(out.size()));
            if (!f) throw std::runtime_error("couldn't write " + temp.string());
        }
        std::error_code ec;
        std::filesystem::rename(temp, mapsWow, ec);
        if (ec)
        {
            std::filesystem::remove(temp, ec);
            throw std::runtime_error("couldn't replace " + mapsWow.string());
        }
        return notes;
    }
}
