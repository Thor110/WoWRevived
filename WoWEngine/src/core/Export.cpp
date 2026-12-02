#include "core/Export.h"

#include <cctype>
#include <algorithm>
#include <fstream>
#include <map>
#include <set>
#include <stdexcept>
#include <vector>

#include "core/Archive.h"
#include "core/Bmp.h"
#include "core/FileBytes.h"
#include "core/GameFiles.h"
#include "core/Models.h"
#include "core/ObjOjd.h"
#include "core/ShadeTable.h"
#include "core/SoundTable.h"

namespace wow::exporter
{
    namespace fs = std::filesystem;

    namespace
    {
        // An 8-bit BMP: the indices kept, a 256-colour palette (index 0 magenta, see-through in the game)
        void WriteIndexedBmp(const fs::path& path, const uint8_t* indices, int width, int height, const uint32_t* colours)
        {
            const int stride = (width + 3) & ~3;
            const uint32_t offset = 14 + 40 + 1024, size = offset + uint32_t(stride) * uint32_t(height);
            std::vector<uint8_t> out(size, 0);
            auto put32 = [&](size_t at, uint32_t v) { for (int i = 0; i < 4; i++) out[at + size_t(i)] = uint8_t(v >> (i * 8)); };
            auto put16 = [&](size_t at, uint16_t v) { out[at] = uint8_t(v); out[at + 1] = uint8_t(v >> 8); };
            out[0] = 'B'; out[1] = 'M';
            put32(2, size); put32(10, offset);
            put32(14, 40); put32(18, uint32_t(width)); put32(22, uint32_t(height)); put16(26, 1); put16(28, 8);
            put32(34, uint32_t(stride) * uint32_t(height)); put32(46, 256); put32(50, 256);
            for (int i = 0; i < 256; i++) put32(54 + size_t(i) * 4, i == 0 ? 0xFF00FFu : colours[i] & 0xFFFFFFu);
            for (int y = 0; y < height; y++)
                std::copy_n(indices + size_t(height - 1 - y) * size_t(width), width, out.begin() + std::ptrdiff_t(offset + size_t(y) * size_t(stride)));
            std::ofstream file(path, std::ios::binary);
            file.write(reinterpret_cast<const char*>(out.data()), std::streamsize(out.size()));
            if (!file) throw std::runtime_error("can't write " + path.string());
        }

        void WriteWav(const fs::path& path, const std::vector<int16_t>& samples, int rate, int channels)
        {
            std::vector<uint8_t> out;
            auto put32 = [&](uint32_t v) { for (int i = 0; i < 4; i++) out.push_back(uint8_t(v >> (i * 8))); };
            auto put16 = [&](uint16_t v) { out.push_back(uint8_t(v)); out.push_back(uint8_t(v >> 8)); };
            const uint32_t bytes = uint32_t(samples.size() * 2);
            out.insert(out.end(), { 'R', 'I', 'F', 'F' }); put32(36 + bytes); out.insert(out.end(), { 'W', 'A', 'V', 'E' });
            out.insert(out.end(), { 'f', 'm', 't', ' ' }); put32(16); put16(1); put16(uint16_t(channels)); put32(uint32_t(rate));
            put32(uint32_t(rate * channels * 2)); put16(uint16_t(channels * 2)); put16(16);
            out.insert(out.end(), { 'd', 'a', 't', 'a' }); put32(bytes);
            for (int16_t s : samples) put16(uint16_t(s));
            std::ofstream file(path, std::ios::binary);
            file.write(reinterpret_cast<const char*>(out.data()), std::streamsize(out.size()));
            if (!file) throw std::runtime_error("can't write " + path.string());
        }
    }

    int ExtractArchive(const fs::path& path, const fs::path& out)
    {
        Archive archive(path);
        fs::create_directories(out);
        int n = 0;
        for (size_t i = 0; i < archive.Entries().size(); i++)
        {
            std::string name = archive.Entries()[i].name;
            if (archive.Kind() == ArchiveKind::Sfxl) name += ".snd";    // (the library's own form: 16-bit mono PCM)
            if (name.empty() || name.find_first_of("/\\:") != std::string::npos || name == "." || name == "..") continue;
            const std::vector<uint8_t> data = archive.Read(i);
            std::ofstream file(out / name, std::ios::binary);
            file.write(reinterpret_cast<const char*>(data.data()), std::streamsize(data.size()));
            if (!file) throw std::runtime_error("can't write " + (out / name).string());
            n++;
        }
        return n;
    }

    int ExportTextures(const fs::path& game, const fs::path& out, int level, bool png, const std::function<void(const std::string&)>& log)
    {
        // Every WOF (vehicles) and IOB (buildings) the graphics table names, sorted by side and kind. A unit type's
        // model (+0x28, record 24) and its parts' (record 28) say whose it is; models no unit type names go by their
        // shade slot (1 Human buildings, 2 Human vehicles, 3 Martian vehicles, 4 Martian buildings), slot 1's being
        // the towns' and the countryside's (scenery/), as are slot 10's (the trees and the red weed). Each is coloured
        // by its slot's midday table (BM??M.SHH) at one level (44 of 64: about full light), its own indices kept.
        const auto objPath = GameFiles::ResolveIn(game, "OBJ.ojd");
        const auto datPath = GameFiles::ResolveIn(game, "DAT\\Dat.wow");
        if (!objPath || !datPath) throw std::runtime_error("OBJ.ojd or DAT\\Dat.wow not found");
        const auto obj = ReadFileBytes(*objPath);
        Archive archive(*datPath);
        auto gtypes = ObjOjd::LoadGTypes(obj, true);
        for (auto& [id, g] : ObjOjd::LoadGTypes(obj, false)) gtypes.emplace(id, g);
        const auto units = ObjOjd::LoadUnits(obj);
        std::map<int, std::pair<int, bool>> owner;     // gtype -> faction, building
        std::function<void(int, int, bool, int)> claim = [&](int type, int faction, bool building, int depth)
        {
            auto u = units.find(type);
            if (u == units.end() || depth > 4) return;
            owner.emplace(u->second.field28, std::make_pair(faction, building));
            for (const auto& part : u->second.parts) claim(part.a, faction, building, depth + 1);
        };
        for (const auto& [type, u] : units)
            if (u.faction <= 1) claim(type, u.faction, u.category >= 2, 0);
        const std::map<int, std::string> tables = { { 1, "BMHBM" }, { 2, "BMHVM" }, { 3, "BMMVM" }, { 4, "BMMBM" }, { 10, "BMR0NAM" } };
        std::map<int, ShadeTable> shade;
        for (const auto& [slot, name] : tables) shade[slot] = ShadeTable::LoadShh(archive.Read(name + ".SHH"));
        std::set<std::string> done;
        int written = 0;
        const std::string ext2 = png ? ".png" : ".bmp";
        for (const auto& [id, g] : gtypes)
        {
            std::string file = g.file.substr(g.file.find_last_of('\\') + 1);
            std::string ext = file.substr(file.find_last_of('.') + 1);
            for (char& c : ext) c = char(std::toupper(static_cast<unsigned char>(c)));
            if ((ext != "WOF" && ext != "IOB") || !shade.count(g.paletteSlot)) continue;
            std::string folder;
            std::string lower = file;
            for (char& c : lower) c = char(std::tolower(static_cast<unsigned char>(c)));
            if (lower.rfind("bridge", 0) == 0) folder = "scenery";       // the bridges belong to no one
            else if (auto o = owner.find(id); o != owner.end())
                folder = std::string(o->second.first == 0 ? "human/" : "martian/") + (o->second.second ? "buildings" : "units");
            else if (g.paletteSlot == 2) folder = "human/units";
            else if (g.paletteSlot == 3) folder = "martian/units";
            else if (g.paletteSlot == 4) folder = "martian/buildings";
            else folder = "scenery";
            const std::string stem = file.substr(0, file.find_last_of('.'));
            if (!done.insert(folder + "/" + stem).second) continue;
            auto data = archive.Find(file);
            if (!data) { if (log) log(file + ": not in the archive"); continue; }
            const uint32_t* colours = shade[g.paletteSlot].Level(level);
            fs::create_directories(out / folder);
            auto write = [&](const uint8_t* px, int w, int h) {
                if (png) WriteIndexedPng(out / folder / (stem + ext2), px, w, h, colours);
                else WriteIndexedBmp(out / folder / (stem + ext2), px, w, h, colours);
            };
            if (ext == "WOF")
            {
                auto m = WofModel::Load(archive.Read(*data));
                if (m.textureHeight <= 0 || m.texture.empty()) { if (log) log(file + ": no texture"); continue; }
                write(m.texture.data(), 256, m.textureHeight);
            }
            else
            {
                auto m = IobModel::Load(archive.Read(*data));
                auto pic = m.Picture();
                if (pic.pixels.empty()) { if (log) log(file + ": empty picture"); continue; }
                write(pic.pixels.data(), pic.width, pic.height);
                // where each lit triangle's patch sits in the picture (its pixels' bounds, decoded as Picture()
                // does), so a reworked picture can be cut back up
                std::vector<uint32_t> starts;
                for (const auto& p : m.patches) starts.push_back(p.offset);
                starts.push_back(uint32_t(m.patchData.size()));
                std::sort(starts.begin(), starts.end());
                struct Box { int x0, y0, x1, y1; };
                std::vector<Box> boxes;
                int minX = 0, minY = 0;
                for (const auto& p : m.patches)
                {
                    Box b{ 1 << 30, 1 << 30, -(1 << 30), -(1 << 30) };
                    size_t pos = p.offset;
                    const size_t end = p.offset < m.patchData.size() ? *std::upper_bound(starts.begin(), starts.end(), p.offset) : pos;
                    for (int row = 0; pos + 1 < end; row++)
                    {
                        const int skip = m.patchData[pos++], run = m.patchData[pos++];
                        if (skip == 0 && run == 0) break;
                        const int count = run & 0x7F;
                        pos += (run & 0x80) ? 1 : size_t(count);
                        if (count == 0) continue;
                        b.x0 = std::min(b.x0, p.x + skip); b.x1 = std::max(b.x1, p.x + skip + count);
                        b.y0 = std::min(b.y0, p.y + row); b.y1 = std::max(b.y1, p.y + row + 1);
                    }
                    if (b.x1 > b.x0) { minX = std::min(minX, b.x0); minY = std::min(minY, b.y0); }
                    boxes.push_back(b);
                }
                std::ofstream layout(out / folder / (stem + ".patches.txt"));
                layout << "# " << file << ": " << m.patches.size() << " patches (one per lit triangle), picture " << pic.width << "x" << pic.height
                       << ", the building's anchor at " << -minX << "," << -minY << " in it\n"
                       << "# patch: left top right bottom of its pixels in the picture (right, bottom exclusive), then its\n"
                       << "# colour and mode bytes; later patches are drawn over earlier ones\n";
                for (size_t i = 0; i < boxes.size(); i++)
                {
                    const Box& b = boxes[i];
                    layout << i << ": ";
                    if (b.x1 > b.x0) layout << b.x0 - minX << ' ' << b.y0 - minY << ' ' << b.x1 - minX << ' ' << b.y1 - minY;
                    else layout << "empty";
                    layout << "  " << int(m.patches[i].colour) << ' ' << int(m.patches[i].mode) << '\n';
                }
            }
            written++;
            if (log) log(folder + "/" + stem + " " + ext);
        }
        return written;
    }

    int ExportSounds(const GameFiles& files, const fs::path& out)
    {
        auto sfx = files.Resolve("SFX.ojd");
        if (!sfx) return 0;
        const std::vector<uint8_t> data = ReadFileBytes(*sfx);
        std::set<std::string> done;
        int written = 0;
        for (const bool human : { true, false })
        {
            const SoundTable table = SoundTable::Load(data, human);
            SoundLibrary library(files, human);
            for (const auto& [id, def] : table.Sounds())
                for (const auto& group : def.groups)
                    for (const SoundSample& s : group)
                    {
                        // where the engine looks for it loose: SFX\, or the side's VOX folder
                        const fs::path folder = s.vox ? out / "VOX" / (human ? "HUMAN" : "MARTIAN") : out / "SFX";
                        const std::string key = (folder / s.name).string();
                        if (s.name.empty() || !done.insert(key).second) continue;
                        auto pcm = library.Load(s, def.stereo);
                        if (!pcm) continue;
                        fs::create_directories(folder);
                        WriteWav(folder / (s.name + ".wav"), *pcm, s.rate, def.stereo ? 2 : 1);
                        written++;
                    }
        }
        return written;
    }
}
