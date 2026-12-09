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

        // land08's fork: the block (as GroundImage draws it: a parallelogram along the line, its corners measured on
        // the original's file and pushed 7 pixels out so its dark outline is inside) where the junction's rails and
        // sleepers (128) were drawn on bare ground (96) edged in dark (7); those two given the gravel 300 pixels on
        // down the line, outside the block, so a map already repaired comes out the same (nothing written)
        std::string RepairLand08Fork(std::vector<uint8_t>& cls, const std::vector<uint8_t>& atm)
        {
            const Terrain t = Terrain::Load(cls, atm);
            if (t.width != 301 || t.height != 176 || t.header[9] != 1310938u) return {};
            const landmaker::Ground g = landmaker::GroundImage(t);
            static constexpr int Corner[4][2] = { { 3261, 1659 }, { 3332, 1618 }, { 3476, 1732 }, { 3410, 1782 } };
            constexpr int X0 = 3255, X1 = 3482, Y0 = 1612, Y1 = 1788, Dx = 300, Dy = 237;
            if (g.width < X1 + Dx || g.height < Y1 + Dy) return {};
            auto at = [&](int x, int y) { return g.texels[size_t(y) * size_t(g.width) + size_t(x)]; };
            auto inside = [&](int x, int y) {
                if (x < X0 || x >= X1 || y < Y0 || y >= Y1) return false;
                for (int k = 0; k < 4; k++)
                {
                    const int* p = Corner[k];
                    const int* q = Corner[(k + 1) % 4];
                    if ((q[0] - p[0]) * (y - p[1]) - (q[1] - p[1]) * (x - p[0]) < 0) return false;
                }
                return true;
            };
            // the original's junction there (its sleepers, the same before and after the repair): else not this map
            int area = 0, sleepers = 0, bare = 0;
            for (int y = Y0; y < Y1; y++)
                for (int x = X0; x < X1; x++)
                    if (inside(x, y)) { area++; sleepers += at(x, y) == 128; bare += at(x, y) == 96 || at(x, y) == 7; }
            if (area == 0 || sleepers * 100 < area * 15) return {};
            int changed = 0, shared = 0;
            cls = landmaker::RepaintCls(cls, t, [&](int x, int y, uint8_t was) -> uint8_t {
                return (was == 96 || was == 7) && inside(x, y) ? at(x + Dx, y + Dy) : was;
            }, &changed, &shared);
            if (changed == 0) return {};
            char note[160];
            std::snprintf(note, sizeof note, "LAND08.CLS: the railway fork's bare ground given its gravel (%d texels, %d patches, %d shared left)",
                          bare, changed, shared);
            return note;
        }

        // (round 621) land22's hole: nine vertices of the ridge in South Wales (rows 73-80, columns 148-149) at height
        // 1 (the sea's level) where every vertex round them is 237-253, so the ground has a pit to the bottom there; set
        // to 253, as the ridge's own vertices beside them are, which is WoWRevived's LAND22.CLS (its fix, byte for
        // byte: those nine bytes are all it changed). Taken as land22's only when the vertices round the nine are the
        // ridge's; a map already right is left as it is.
        std::string RepairLand22Hole(std::vector<uint8_t>& cls)
        {
            constexpr size_t Header = 0x44;
            constexpr int W = 176;
            static constexpr int Hole[9][2] = { { 73, 149 }, { 74, 149 }, { 75, 148 }, { 75, 149 }, { 76, 148 },
                                                { 76, 149 }, { 77, 148 }, { 78, 148 }, { 80, 148 } };
            if (cls.size() < Header + size_t(W) * W) return {};
            uint32_t width = 0, height = 0;
            for (int b = 0; b < 4; b++) { width |= uint32_t(cls[size_t(b)]) << (8 * b); height |= uint32_t(cls[size_t(4 + b)]) << (8 * b); }
            if (width != uint32_t(W) || height != uint32_t(W)) return {};
            auto at = [&](int row, int col) -> uint8_t& { return cls[Header + size_t(row) * W + size_t(col)]; };
            // the ridge round it: the vertices either side, all high
            for (int row = 72; row <= 81; row++)
                for (int col : { 147, 150 })
                    if (at(row, col) < 200) return {};
            int fixed = 0;
            for (const auto& v : Hole)
                if (at(v[0], v[1]) == 1) { at(v[0], v[1]) = 253; fixed++; }
            if (fixed == 0) return {};
            char note[120];
            std::snprintf(note, sizeof note, "LAND22.CLS: the hole in South Wales's ridge filled (%d vertices)", fixed);
            return note;
        }
    }

    std::string Repair(std::string_view name, std::vector<uint8_t>& cls, const std::vector<uint8_t>& atm)
    {
        try
        {
            if (Base(name) == "LAND08.CLS") return RepairLand08Fork(cls, atm);
            if (Base(name) == "LAND22.CLS") return RepairLand22Hole(cls);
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
