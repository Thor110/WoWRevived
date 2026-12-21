// wowdump - lists and extracts the game's KAT! and SfxL archives.
//
//   wowdump <archive>                      list the entries
//   wowdump <archive> <outdir> [--raw]     extract every entry (FFUH entries are decompressed unless --raw)
//   wowdump --check <game folder>          report which required game files are missing
//   wowdump --sprite <archive> <sprite> <palette> <out.bmp> [frame]
//                                          render a sprite from an archive (e.g. DAT/Dat.wow CD_BD1.SPR CD.PAL)
//   wowdump --text <TEXT.ojd> [martian]    print every string with its id (Human strings unless "martian")
//   wowdump --obj <obj.ojd> [martian]      print the graphics table (id, class, palette slot, file)
//   wowdump --sfx <SFX.ojd> [martian]      print the sound table (id, type, volume, flags, samples)
//   wowdump --ai <AI.ojd>                  print the AI table (entries, then each side's rule lists)
//   wowdump --save <save file>             print a save's name, date and time, and where its sections are
//   wowdump --resave <save file> [out]     read a save exactly and write it again (checks the reader and writer)
//   wowdump --models <archive>             read every WOF, IOB and CLS/ATM in an archive and summarise them
//   wowdump --iob <archive> <name> <palette> <out.bmp>  save a building's pre-rendered picture
#include "core/IobMesh.h"
#include "core/IsoObject.h"
#include "core/MadeIcon.h"
#include "core/OriginalLimits.h"
#include "core/AiTable.h"
#include "core/AiOjd.h"
#include "core/OjdFile.h"
#include "core/Archive.h"
#include "core/Bmp.h"
#include "core/BuildList.h"
#include "core/Export.h"
#include "core/Ffuh.h"
#include "core/GameFiles.h"
#include "core/Models.h"
#include "core/Landscape.h"
#include "core/TerrainView.h"
#include "core/Scenery.h"
#include "core/WofView.h"
#include "core/Random.h"
#include "core/ObjOjd.h"
#include "core/Research.h"
#include "core/SaveFile.h"
#include "core/SaveGame.h"
#include "core/Smacker.h"
#include "core/Palette.h"
#include "core/Png.h"
#include "core/TexturePack.h"
#include "core/SoundTable.h"
#include "core/ShadeTable.h"
#include "core/Sprite.h"
#include "core/TextOjd.h"
#include "core/SettingsTable.h"
#include "core/WofMesh.h"
#include "core/Skirmish.h"
#include "warmap/Generate.h"
#include "warmap/EarthPaint.h"
#include "warmap/RealEarth.h"
#include "warmap/WarMapData.h"
#include "core/LandMaker.h"
#include "core/ProcMap.h"
#include "core/Railways.h"
#include "core/Deployment.h"
#include "core/Package.h"
#include "core/Fractal.h"
#include "core/StateSpace.h"
#include "IniStore.h"

#include <cstring>
#include <algorithm>
#include <cstdlib>
#include <cctype>
#include <cstdio>
#include <exception>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <functional>
#include <map>
#include <set>
#include <tuple>
#include <vector>
#include <string>

namespace fs = std::filesystem;

static int Usage()
{
    std::fprintf(stderr,
        "usage: wowdump <archive>                  list entries\n"
        "       wowdump <archive> <outdir> [--raw] extract entries\n"
        "       wowdump --check <game folder>      check for the required game files\n"
        "       wowdump --statespace [sectors]  the earths' and maps' state space, the original's and WoW Engine's\n"
        "       wowdump --statespace-factors [sectors]  each count's exact factors (tools/statespace_chart.py)\n"
        "       wowdump --fractal <ruleset.fractal> <out.png> [size] [depth]  a fractal drawn as the map tools use it\n"
        "       wowdump --fractal-sheet <Fractals folder> <out.png> [cell]  every template on one sheet\n"
        "       wowdump --package \"<settings line>\"|<seed> <game folder> <out folder>  an earth's battle maps for the original game\n"
        "       wowdump --roundtrip <game folder>  every archive rebuilt from its entries and compared; every FFUH entry compressed again\n"
        "       wowdump --sprite <archive> <sprite> <palette> <out.bmp> [frame]\n"
        "       wowdump --text <TEXT.ojd> [martian] print the game's strings\n"
        "       wowdump --obj <obj.ojd> [martian]   print the graphics table\n"
        "       wowdump --sfx <SFX.ojd> [martian]   print the sound table\n"
        "       wowdump --ai <AI.ojd>              print the AI table\n"
        "       wowdump --units <OBJ.ojd>          print each unit type's counter frame, class and war map speed\n       wowdump --icon-frames <OBJ.ojd>    each Build List sprite's frames by what they're for (picture, grey, leftover, empty)\n       wowdump --limits <game folder>     how full the original's fixed tables are (unit types, AI types, sounds, text lines)\n"
                     "       wowdump --earth <seed> <sectors> <out.bmp>  a Multiverse earth (docs/MULTIVERSE.md): its sector map and tables\n"
                     "       wowdump --earth \"<settings line>\" <out.bmp>  the same from a whole line (width=, height=, land=, islands=, rough=)\n"
        "       wowdump --default-ini <out.ini>     write the documented WoWRevived.ini (every setting, nothing set)\n"
        "       wowdump --obj <archive> <outdir>     every WOF model, and every building (IOB) whose points fit its picture,\n"
        "                                           as OBJ + MTL (docs/MODELS.md)\n"
        "       wowdump --objcheck <archive>        each WOF (and fitted IOB) to OBJ and back, checked against the game's\n"
        "       wowdump --arrows <OBJ.ojd>         print the route arrow styles\n"
        "       wowdump --smk <movie.smk> <outdir> [every]  decode a Smacker movie: frames as BMPs, sound as a WAV\n"
        "       wowdump --save <save file>         print a save's name, date and sections\n"
        "       wowdump --resave <save> [out]      read a save exactly, write it again and compare\n"
        "       wowdump --aicheck <AI.ojd>         read AI.ojd as the AI editor does, write it again and compare\n"
        "       wowdump --ojdcheck <X.ojd>         TEXT, AI, OBJ or SFX.ojd read as the editors do, every field set again, compared\n"
        "       wowdump --models <archive>         check and summarise every WOF, IOB and CLS\n"
        "       wowdump --iob <archive> <name> <palette> <out.bmp>\n"
        "       wowdump --textures <game folder> <outdir> [level]\n"
        "                                          every unit's and building's texture as 8-bit BMPs, by side\n"
        "       wowdump --landscape <map.CLS> <map.ATM> [<OBJ.ojd> <hour> <LANDR.INT> <out.bmp>]\n"
        "                                          build a battle map's terrain; light it for an hour\n"
        "       wowdump --terrain <map.CLS> <map.ATM> <OBJ.ojd> <hour> <dat folder> <out.bmp> | <x> <y> <out.bmp>\n"
        "                                          draw the ground as the battle map does: all of it, or 640x480 at x,y\n");
    return 2;
}

static std::vector<uint8_t> ReadFile(const fs::path& path)
{
    std::ifstream in(path, std::ios::binary);
    if (!in) throw std::runtime_error("can't open " + path.string());
    return std::vector<uint8_t>(std::istreambuf_iterator<char>(in), {});
}

// transparent pixels (index 0) are shown as magenta
static void WriteSpriteBmp(const fs::path& path, const wow::IndexedImage& image, const wow::Palette& palette)
{
    std::vector<uint32_t> pixels(image.pixels.size());
    for (size_t i = 0; i < pixels.size(); i++)
    {
        uint8_t index = image.pixels[i];
        wow::Rgb c = index == 0 ? wow::Rgb{ 255, 0, 255 } : palette.colours[index];
        pixels[i] = (uint32_t(c.r) << 16) | (uint32_t(c.g) << 8) | c.b;
    }
    wow::WriteBmp(path, pixels.data(), image.width, image.height);
}

int main(int argc, char** argv)
{
    try
    {
        if (argc < 2) return Usage();
        std::string first = argv[1];

        // (update 349, docs/FINAL.md A11) the assets' round trip: each archive the game has rebuilt from its entries
        // and compared with the file byte for byte (its table, then each entry's bytes at its place), and each FFUH
        // entry decompressed, compressed again with the game's encoder and compared with the one shipped. A game
        // folder without the files is skipped, not failed. Exit 0 when everything came back the same.
        if (first == "--roundtrip" && argc == 3)
        {
            const fs::path game = argv[2];
            auto findCi = [&](const fs::path& dir, const std::string& name) -> std::optional<fs::path> {
                std::error_code ec;
                if (!fs::is_directory(dir, ec)) return std::nullopt;
                for (const auto& e : fs::directory_iterator(dir, ec))
                    if (wow::EqualsNoCase(e.path().filename().string(), name)) return e.path();
                return std::nullopt;
            };
            struct Want { const char* dir; const char* file; };
            // (round 431, the formats audit: the voices too)
            const Want wants[] = { { "DAT", "Dat.wow" }, { "MAPS", "MAPS.WoW" }, { "SFX", "sfx.wow" }, { "VOX", "human.wow" }, { "VOX", "martian.wow" } };
            int archives = 0, sameArchives = 0;
            size_t entries = 0, packed = 0, samePacked = 0, decodedOnly = 0;
            for (const Want& w : wants)
            {
                auto dir = findCi(game, w.dir);
                auto file = dir ? findCi(*dir, w.file) : std::nullopt;
                if (!file) { std::printf("%s\\%s: not here, skipped\n", w.dir, w.file); continue; }
                std::ifstream in(*file, std::ios::binary);
                const std::vector<uint8_t> original((std::istreambuf_iterator<char>(in)), {});
                wow::Archive a(*file);
                const bool kat = a.Kind() == wow::ArchiveKind::Kat;
                const size_t entrySize = kat ? 44 : 16;
                std::vector<uint8_t> rebuilt(original.size(), 0);
                auto put32 = [&](size_t at, uint32_t v) { for (int k = 0; k < 4; k++) rebuilt[at + size_t(k)] = uint8_t(v >> (8 * k)); };
                std::memcpy(rebuilt.data(), kat ? "KAT!" : "SfxL", 4);
                put32(4, uint32_t(a.Entries().size()));
                size_t at = 8, end = 8 + entrySize * a.Entries().size();
                for (size_t i = 0; i < a.Entries().size(); i++, at += entrySize)
                {
                    const wow::ArchiveEntry& e = a.Entries()[i];
                    if (kat)
                    {
                        put32(at, e.unknown);
                        put32(at + 4, e.offset);
                        put32(at + 8, e.length);
                        for (size_t k = 0; k < 32; k++) rebuilt[at + 12 + k] = 0xCD;
                        for (size_t k = 0; k < e.name.size() && k < 12; k++) rebuilt[at + 12 + k] = uint8_t(e.name[k]);
                        // (the terminating zero even after a name of all twelve: in the fill's first byte, as the game's tool wrote it)
                        if (e.name.size() <= 12) rebuilt[at + 12 + e.name.size()] = 0;
                    }
                    else
                    {
                        for (size_t k = 0; k < 8; k++) rebuilt[at + k] = k < e.name.size() ? uint8_t(e.name[k]) : 0;
                        put32(at + 8, e.length);
                        put32(at + 12, e.offset);
                    }
                    const std::vector<uint8_t> raw = a.Read(i, true);
                    std::memcpy(rebuilt.data() + e.offset, raw.data(), raw.size());
                    // a KAT! entry's bytes come after a label of 32: its name, then '*' to the end (no zero)
                    if (kat && e.offset >= 32 + 8 + entrySize * a.Entries().size())
                        for (size_t k = 0; k < 32; k++) rebuilt[e.offset - 32 + k] = k < e.name.size() ? uint8_t(e.name[k]) : uint8_t('*');
                    end = std::max(end, size_t(e.offset) + raw.size());
                    entries++;
                    if (wow::ffuh::IsCompressed(raw))
                    {
                        packed++;
                        const std::vector<uint8_t> plain = wow::ffuh::Decompress(raw);
                        const std::vector<uint8_t> again = wow::ffuh::Compress(plain);
                        if (again == raw) samePacked++;
                        else if (wow::ffuh::Decompress(again) == plain) decodedOnly++;
                        else std::printf("  %s: compressed again it doesn't decompress to the same bytes\n", e.name.c_str());
                    }
                }
                // bytes the entries don't cover (gaps, a tail) are taken as they are, and counted
                size_t uncovered = 0;
                std::vector<bool> covered(original.size(), false);
                for (size_t k = 0; k < 8 + entrySize * a.Entries().size() && k < covered.size(); k++) covered[k] = true;
                for (const wow::ArchiveEntry& e : a.Entries())
                    for (size_t k = kat && e.offset >= 32 ? e.offset - 32 : e.offset; k < size_t(e.offset) + e.length && k < covered.size(); k++) covered[k] = true;
                for (size_t k = 0; k < original.size(); k++) if (!covered[k]) { rebuilt[k] = original[k]; uncovered++; }
                size_t firstDiff = original.size();
                for (size_t k = 0; k < original.size(); k++) if (rebuilt[k] != original[k]) { firstDiff = k; break; }
                archives++;
                const bool same = firstDiff == original.size();
                sameArchives += same ? 1 : 0;
                std::printf("%s\\%s: %zu entries, %zu bytes: %s%s\n", w.dir, w.file, a.Entries().size(), original.size(),
                            same ? "rebuilt the same" : ("differs at byte " + std::to_string(firstDiff)).c_str(),
                            uncovered ? (", " + std::to_string(uncovered) + " bytes between entries kept as they were").c_str() : "");
            }
            std::printf("%d of %d archives rebuilt the same; %zu entries, %zu compressed: %zu compressed again the same, %zu to "
                        "other bytes that decompress the same\n", sameArchives, archives, entries, packed, samePacked, decodedOnly);
            return sameArchives == archives ? 0 : 1;
        }

        if (first == "--check")
        {
            if (argc != 3) return Usage();
            wow::GameFiles files(argv[2]);
            auto missing = files.Missing();
            for (const auto& m : missing) std::printf("missing: %s\n", m.c_str());
            if (missing.empty()) std::printf("all required game files found\n");
            return missing.empty() ? 0 : 1;
        }

        if (first == "--sprite")
        {
            if (argc != 6 && argc != 7) return Usage();
            wow::Archive archive(argv[2]);
            wow::Sprite sprite(archive.Read(argv[3]));
            wow::Palette palette = wow::Palette::Load(archive.Read(argv[4]));
            int frame = argc == 7 ? std::stoi(argv[6]) : 0;
            const auto& info = sprite.Info();
            std::printf("%ux%u, %u frame(s)\n", info.width, info.height, info.frames);
            WriteSpriteBmp(argv[5], sprite.Decode(frame), palette);
            return 0;
        }

        if (first == "--smk" && (argc == 4 || argc == 5))
        {
            wow::Smacker movie{ fs::path(argv[2]) };
            fs::path out = argv[3];
            fs::create_directories(out);
            int every = argc == 5 ? std::max(1, std::atoi(argv[4])) : 100;
            std::printf("%d x %d (shown %d high), %d frames at %.4f s, audio %s %d Hz %d ch\n", movie.Width(), movie.Height(),
                        movie.DisplayHeight(), movie.Frames(), movie.FrameSeconds(), movie.HasAudio() ? "yes" : "no",
                        movie.AudioRate(), movie.AudioChannels());
            std::vector<int16_t> audio;
            while (movie.DecodeFrame(audio))
            {
                if (movie.FrameIndex() % every) continue;
                // a 24-bit BMP of the frame as shown (every other line when interlaced)
                int w = movie.Width(), h = movie.DisplayHeight();
                const size_t row = (size_t(w) * 3 + 3) & ~size_t(3); // rows are padded to 4 bytes
                std::vector<uint8_t> bmp(54 + row * size_t(h));
                auto put32 = [&](size_t at, uint32_t v) { for (int i = 0; i < 4; i++) bmp[at + size_t(i)] = uint8_t(v >> (8 * i)); };
                bmp[0] = 'B'; bmp[1] = 'M'; put32(2, uint32_t(bmp.size())); put32(10, 54); put32(14, 40);
                put32(18, uint32_t(w)); put32(22, uint32_t(-h)); bmp[26] = 1; bmp[28] = 24;
                for (int y = 0; y < h; y++)
                {
                    int source = movie.Interlaced() || movie.Doubled() ? y / 2 : y;
                    bool blank = movie.Interlaced() && (y & 1);
                    for (int x = 0; x < w; x++)
                    {
                        uint32_t c = blank ? 0 : movie.Palette()[movie.Pixels()[size_t(source) * size_t(w) + size_t(x)]];
                        size_t at = 54 + size_t(y) * row + size_t(x) * 3;
                        bmp[at] = uint8_t(c); bmp[at + 1] = uint8_t(c >> 8); bmp[at + 2] = uint8_t(c >> 16);
                    }
                }
                char name[32];
                std::snprintf(name, sizeof(name), "frame%05d.bmp", movie.FrameIndex());
                std::ofstream(out / name, std::ios::binary).write(reinterpret_cast<const char*>(bmp.data()), std::streamsize(bmp.size()));
            }
            // the sound as a WAV
            uint32_t bytes = uint32_t(audio.size() * 2), rate = uint32_t(movie.AudioRate()), ch = uint32_t(movie.AudioChannels());
            std::vector<uint8_t> wav(44);
            auto put = [&](size_t at, uint32_t v, int n) { for (int i = 0; i < n; i++) wav[at + size_t(i)] = uint8_t(v >> (8 * i)); };
            std::memcpy(wav.data(), "RIFF", 4); put(4, 36 + bytes, 4); std::memcpy(wav.data() + 8, "WAVEfmt ", 8);
            put(16, 16, 4); put(20, 1, 2); put(22, ch, 2); put(24, rate, 4); put(28, rate * ch * 2, 4); put(32, ch * 2, 2); put(34, 16, 2);
            std::memcpy(wav.data() + 36, "data", 4); put(40, bytes, 4);
            std::ofstream w(out / "audio.wav", std::ios::binary);
            w.write(reinterpret_cast<const char*>(wav.data()), 44);
            w.write(reinterpret_cast<const char*>(audio.data()), std::streamsize(bytes));
            std::printf("%zu samples of sound\n", audio.size());
            return 0;
        }

        if (first == "--arrows" && argc == 3)
        {
            for (const auto& [id, t] : wow::ObjOjd::LoadArrowTypes(ReadFile(argv[2])))
                std::printf("arrow %d  gtype 0x%X  %d %d %d %d  %g\n", id, t.gtype, t.a, t.b, t.c, t.d, t.f);
            return 0;
        }

        // --research OBJ.ojd TEXT.ojd save [human|martian]: both research trees as the save has them, and a check
        // that writing them again gives the same bytes
        if (first == "--research" && (argc == 5 || argc == 6))
        {
            const bool playingHuman = !(argc == 6 && std::string(argv[5]) == "martian");
            auto units = wow::ObjOjd::LoadUnits(ReadFile(argv[2]));
            auto text = wow::TextTable::Load(ReadFile(argv[3]), playingHuman);
            auto save = ReadFile(argv[4]);
            std::vector<uint8_t> blob;
            for (bool human : { true, false })
            {
                wow::Research r(human, human == playingHuman, units, text, {}, playingHuman, {});
                size_t at = 0;
                const char* tag = wow::Research::Tag(human);
                for (; at + 4 <= save.size(); at++) if (std::memcmp(&save[at], tag, 4) == 0) break;
                size_t start = at;
                at += 4;
                bool ok = r.Load(save, at);
                std::printf("%s research: %s, %zu bytes, current %d\n", tag, ok ? "loaded" : "FAILED", at - start, r.CurrentNumber());
                std::vector<uint8_t> again;
                r.Save(again);
                bool same = again.size() == at - start && std::equal(again.begin(), again.end(), save.begin() + std::ptrdiff_t(start));
                std::printf("  written again: %s\n", same ? "identical" : "DIFFERENT");
                {
                    wow::Research fresh(human, human == playingHuman, units, text, {}, playingHuman, {});
                    std::vector<uint8_t> made;
                    fresh.Save(made);
                    bool asNew = made.size() == at - start && std::equal(made.begin(), made.end(), save.begin() + std::ptrdiff_t(start));
                    std::printf("  a new tree writes: %s\n", asNew ? "the same" : "something else");
                }
                for (const auto& item : r.Items())
                    std::printf("  %3d  %-4s 0x%03X  %-44s %5d h  state %d  page %2d  pre %d %d %d %d\n", item.number,
                        item.kind == 0 ? "unit" : item.kind == 1 ? "bldg" : item.kind == 2 ? "enh" : "trig", item.type,
                        item.name.c_str(), item.total, item.state, item.page, item.pre[0], item.pre[1], item.pre[2], item.pre[3]);
                blob.insert(blob.end(), again.begin(), again.end());
            }
            return 0;
        }

        // --factories save: every object's factory (its WMOB tail), and a check that writing them again changes nothing
        if (first == "--factories" && argc == 3)
        {
            auto save = wow::SaveFile::Parse(ReadFile(argv[2]));
            int objects = 0, read = 0, factories = 0, same = 0;
            for (int s = 1; s <= 30; s++)
                for (const auto& list : save.Sector(s).lists)
                    for (const wow::SaveObject& o : list)
                    {
                        objects++;
                        auto t = wow::ReadTail(o);
                        if (!t)
                        {
                            std::printf("sector %d type %d: tail not found (%zu bytes), last 48:", s, o.Type(), o.bytes.size());
                            for (size_t i = o.bytes.size() > 48 ? o.bytes.size() - 48 : 0; i < o.bytes.size(); i++) std::printf(" %02X", o.bytes[i]);
                            std::printf("\n");
                            continue;
                        }
                        read++;
                        wow::SaveObject copy = o;
                        wow::WriteTail(copy, *t);
                        if (copy.bytes == o.bytes) same++;
                        if (t->hasFactory)
                        {
                            factories++;
                            std::printf("sector %2d type %3d: factory, %zu queued%s\n", s, o.Type(), t->queue.entries.size(), t->queue.busy ? ", busy" : "");
                            for (const auto& e : t->queue.entries)
                                std::printf("    type %d target %08X repeat %d hours %.1f\n", e.type, e.target, e.repeat, e.hours);
                        }
                    }
            std::printf("%d objects, %d tails read (%d written back the same), %d factories\n", objects, read, same, factories);
            return 0;
        }

        // --tables OBJ.ojd: the loader's tables kept by graphics id (records 6, 10, 11) and unit type (12, 13)
        if (first == "--tables" && argc == 3)
        {
            auto t = wow::ObjOjd::LoadBattleTables(ReadFile(argv[2]));
            for (const auto& [id, e] : t.six) std::printf("6  id %4d  %g %g %d %d\n", id, double(e.a), double(e.b), e.c, e.d);
            for (const auto& [id, e] : t.ten) { std::printf("10 id %4d ", id); for (int v : e) std::printf(" %d", v); std::printf("\n"); }
            for (const auto& [id, e] : t.eleven) std::printf("11 id %4d  %d %g\n", id, e.first, double(e.second));
            for (const auto& [ty, e] : t.twelve) { std::printf("12 type %4d", ty); for (int v : e) std::printf(" %d", v); std::printf("\n"); }
            for (const auto& [ty, e] : t.thirteen) std::printf("13 type %4d  %g %d %d %d\n", ty, double(e.f), e.a, e.b, e.c);
            for (const auto& [h, e] : t.dayTimes)
            {
                std::printf("9  hour %2d  angle %3d", h, e.angle);
                for (const auto& set : e.sets) std::printf("  '%s' %g %g %g %g", set.name.c_str(), double(set.f[0]), double(set.f[1]), double(set.f[2]), double(set.f[3]));
                std::printf("\n");
            }
            return 0;
        }

        // (update 248) the documented WoWRevived.ini with nothing set: every setting's description and default
        // (core/SettingsTable.h), as WoWLauncher adds them to an install's; written to readme/WoWRevived.default.ini,
        // which a unit test keeps the same as the table
        if (first == "--default-ini" && argc == 3)
        {
            wow::IniStore ini;
            wow::settingstable::Document(ini);
            const std::string text = ini.Serialize();
            FILE* f = std::fopen(argv[2], "wb");
            if (!f) { std::fprintf(stderr, "can't write %s\n", argv[2]); return 1; }
            std::fwrite(text.data(), 1, text.size(), f);
            std::fclose(f);
            std::printf("%s: %zu settings\n", argv[2], std::size(wow::settingstable::Settings));
            return 0;
        }
        // (round 369, docs/MULTIVERSE.md) a Multiverse earth made from a seed: its sectors in colours, the borders
        // dark, each waypoint a white dot, and its tables printed
        // (round 372, docs/MULTIVERSE.md "Battle maps") a battle map's files made from numbers, its ground's
        // texels from an original map: without a seed the original's own heights and ground again (the writer's
        // check), with one a new land of rolling hills, <water> percent sea
        // (round 640, docs/PROCEDURAL-MAPS.md phase 1) the 30 original maps measured: each ground class's share of the
        // cells and its look (procmap::MeasureLooks: the texels its inside is painted with), written as the table the
        // engine is built with (src/core/ProcLooks.inc) and a report
        // (round 640) --mapgen-paint <game> <map number> <out>: an original map's own heights and ground classes painted
        // by procmap's rule with its measured looks (no picture of the original's), written as <out>.cls / .atm beside
        // the original's own (<out>-original.cls / .atm), to be drawn side by side with --terrain
        if (first == "--mapgen-paint" && argc == 5)
        {
            const fs::path game = argv[2];
            std::optional<fs::path> mapsFile;
            for (const auto& e : fs::directory_iterator(game))
                if (wow::EqualsNoCase(e.path().filename().string(), "MAPS"))
                    for (const auto& f : fs::directory_iterator(e.path()))
                        if (wow::EqualsNoCase(f.path().filename().string(), "MAPS.WoW")) mapsFile = f.path();
            if (!mapsFile) return 1;
            wow::Archive a(*mapsFile);
            auto entry = [&](const std::string& name) -> std::optional<std::vector<uint8_t>> {
                for (size_t i = 0; i < a.Entries().size(); i++)
                    if (wow::EqualsNoCase(a.Entries()[i].name, name)) return wow::ffuh::Decompress(a.Read(i, true));
                return std::nullopt;
            };
            const int m = std::atoi(argv[3]);
            char base[16];
            std::snprintf(base, sizeof base, "land%02d", m);
            auto cls = entry(std::string(base) + ".cls"), atm = entry(std::string(base) + ".atm");
            if (!cls || !atm) return 1;
            const wow::Terrain t = wow::Terrain::Load(*cls, *atm);
            wow::landmaker::Land land;
            land.width = t.width; land.height = t.height; land.heights = t.heights; land.atm = t.tiles;
            land.cell = int32_t(t.header[9]); land.rowStep = int32_t(t.header[10]); land.heightScale = int32_t(t.header[11]);
            const auto looks = wow::procmap::OriginalLooks();
            const wow::procmap::Looks& l = looks[size_t(std::clamp(m - 1, 0, int(looks.size()) - 1))];
            const std::vector<uint8_t> made = wow::landmaker::WriteClsPainted(land, wow::procmap::PainterFor(land, l, 1), &t);
            const std::string out = argv[4];
            auto put = [](const std::string& path, const std::vector<uint8_t>& b) { FILE* f = std::fopen(path.c_str(), "wb"); if (f) { std::fwrite(b.data(), 1, b.size(), f); std::fclose(f); } };
            put(out + ".cls", made);
            put(out + ".atm", t.tiles);
            put(out + "-original.cls", *cls);
            put(out + "-original.atm", *atm);
            const wow::TerrainTiles tiles = wow::TerrainTiles::Load(wow::Terrain::Load(made, t.tiles));
            std::printf("%s painted: %zu bytes, %zu patches (the original %zu bytes)\n", base, made.size(), tiles.offsets.size(), cls->size());
            return 0;
        }
        // (round 640) --mapgen-make <game> <sector> <seed> <out>: a procedural battle map (lands=5) for an original sector,
        // its size and scale, its entry points kept dry and joined by roads, without an earth to match; writes
        // out.cls, out.atm and out.nsb (its trees) and prints what was made
        if (first == "--mapgen-make" && argc == 6)
        {
            const fs::path game = argv[2];
            std::optional<fs::path> mapsFile;
            for (const auto& e : fs::directory_iterator(game))
                if (wow::EqualsNoCase(e.path().filename().string(), "MAPS"))
                    for (const auto& f : fs::directory_iterator(e.path()))
                        if (wow::EqualsNoCase(f.path().filename().string(), "MAPS.WoW")) mapsFile = f.path();
            if (!mapsFile) return 1;
            wow::Archive a(*mapsFile);
            auto entry = [&](const std::string& name) -> std::optional<std::vector<uint8_t>> {
                for (size_t i = 0; i < a.Entries().size(); i++)
                    if (wow::EqualsNoCase(a.Entries()[i].name, name)) return wow::ffuh::Decompress(a.Read(i, true));
                return std::nullopt;
            };
            const int sector = std::atoi(argv[3]);
            char base[16];
            std::snprintf(base, sizeof base, "land%02d", sector);
            auto cls = entry(std::string(base) + ".cls"), atm = entry(std::string(base) + ".atm");
            if (!cls || !atm) return 1;
            const wow::Terrain t = wow::Terrain::Load(*cls, *atm);
            wow::procmap::Request q;
            q.seed = std::strtoull(argv[4], nullptr, 0);
            q.width = t.width;
            q.height = t.height;
            q.cell = int32_t(t.header[9]);
            q.rowStep = int32_t(t.header[10]);
            q.heightScale = int32_t(t.header[11]);
            bool boats = false;
            for (int previous = 1; previous <= 99; previous++)
                for (int moveClass : { 0, 5 })
                {
                    int x = 0, y = 0;
                    wow::deploy::EntryPoint(previous, sector, moveClass, x, y);
                    if (!x && !y) continue;
                    if (moveClass == 5) { q.boatEntries.push_back({ x, y }); boats = true; }
                    else { q.keepDry.push_back({ x, y, 6 }); q.roadEnds.push_back({ x, y }); }
                }
            (void)boats;
            q.coastal = !(sector == 3 || sector == 7 || sector == 10 || sector == 13 || sector == 16 || sector == 19 || sector == 20 || sector == 24);
            if (!q.coastal) q.boatEntries.clear();
            if (const char* gen = std::getenv("WOWENGINE_MAPGEN")) q.version = std::atoi(gen);     // (round 641: an earlier generator)
            if (std::getenv("WOWENGINE_MAPGEN_RAILS"))
            {
                // (round 642) railways as a made earth's would run: from the land ways in (the first three), planned
                // as the battle map plans them (railways::PlanFromPlaces)
                std::vector<std::array<int, 2>> places;
                for (const auto& k : q.keepDry) if (places.size() < 3) places.push_back({ k.x, k.y });
                const wow::Landscape here = wow::Landscape::Create(t);
                const double rw = here.WorldWidth(), rh = double((int64_t(here.Height()) * here.Cell()) >> 16);
                for (const auto& line : wow::railways::PlanFromPlaces(q.seed, places, rw, rh))
                {
                    std::vector<std::pair<double, double>> pts;
                    for (const auto& pt : line.points) pts.push_back({ pt[0], pt[1] });
                    q.rails.push_back(std::move(pts));
                }
            }
            const wow::procmap::Made m = wow::procmap::Make(q);
            const std::string out = argv[5];
            auto put = [](const std::string& path, const std::vector<uint8_t>& b) { FILE* f = std::fopen(path.c_str(), "wb"); if (f) { std::fwrite(b.data(), 1, b.size(), f); std::fclose(f); } };
            put(out + ".cls", m.cls);
            put(out + ".atm", m.atm);
            put(out + ".nsb", wow::WriteScenery(m.scenery));
            const wow::TerrainTiles tiles = wow::TerrainTiles::Load(wow::Terrain::Load(m.cls, m.atm));
            std::printf("sector %d seed %s: %d x %d, looks %d, %zu bytes, %zu patches, rivers %d, road cells %d, trees %d, joined %d, settlements %d, buildings %d, lamps %d, bridges %d, necks %d, railways %zu, railway bridges %d, embankments %d, docks %d\n", sector, argv[4],
                        m.land.width, m.land.height, m.looksIndex, m.cls.size(), tiles.offsets.size(), m.rivers, m.roads, m.trees, m.joined, m.settlements, m.buildings, m.lamps, m.bridges,
                        m.necks, q.rails.size(), m.railBridges, m.embankments, m.docks);
            if (FILE* f = std::fopen((out + "-buildings.txt").c_str(), "w"))
            {
                // (round 641) the buildings and lamps, in cells
                for (const auto& o : m.scenery) if ((o.type >= 230 && o.type <= 279) || (o.type >= 445 && o.type <= 447)) std::fprintf(f, "%d at %.1f,%.1f\n", o.type, o.x / 20.0, o.y / 20.0);
                std::fclose(f);
            }
            if (!q.rails.empty())
                if (FILE* f = std::fopen((out + "-rails.txt").c_str(), "w"))
                {
                    // (round 642) the railways, one line each: its points in cells
                    for (const auto& line : q.rails)
                    {
                        for (const auto& [x, y] : line) std::fprintf(f, "%.1f,%.1f ", x / 20.0, y / 20.0);
                        std::fprintf(f, "\n");
                    }
                    std::fclose(f);
                }
            const auto sh = wow::procmap::ClassShares(m.land);
            for (int k = 1; k < 16; k++) std::printf(" %d:%.1f%%", k, sh[size_t(k)]);
            std::printf("\n");
            return 0;
        }
        // (round 640) --mapgen-earth <game> <earth seed> <sectors> <outdir>: an earth made from the seed and, for each of
        // its sectors, its procedural battle map matching it (landmatch=1): sNN.cls/.atm, and sNN-frame.pgm the earth's
        // land under it (white land, grey the sector's own, black sea; round 644: dark grey its rivers; round 645: its roads
        // and towns), to set beside the map
        if (first == "--mapgen-earth" && argc == 6)
        {
            const fs::path game = argv[2];
            std::optional<fs::path> mapsFile;
            for (const auto& e : fs::directory_iterator(game))
                if (wow::EqualsNoCase(e.path().filename().string(), "MAPS"))
                    for (const auto& f : fs::directory_iterator(e.path()))
                        if (wow::EqualsNoCase(f.path().filename().string(), "MAPS.WoW")) mapsFile = f.path();
            if (!mapsFile) return 1;
            wow::Archive a(*mapsFile);
            auto entry = [&](const std::string& name) -> std::optional<std::vector<uint8_t>> {
                for (size_t i = 0; i < a.Entries().size(); i++)
                    if (wow::EqualsNoCase(a.Entries()[i].name, name)) return wow::ffuh::Decompress(a.Read(i, true));
                return std::nullopt;
            };
            const uint64_t seed = std::strtoull(argv[3], nullptr, 0);
            const auto g = wow::warmap::GenerateEarth(seed, std::atoi(argv[4]));
            if (!g) return 1;
            const fs::path out = argv[5];
            fs::create_directories(out);
            for (int sector = 1; sector <= g->count; sector++)
            {
                const int land = g->land[size_t(sector)];
                char base[16];
                std::snprintf(base, sizeof base, "land%02d", land);
                auto cls = entry(std::string(base) + ".cls"), atm = entry(std::string(base) + ".atm");
                if (!cls || !atm) continue;
                const wow::Terrain t = wow::Terrain::Load(*cls, *atm);
                wow::procmap::Request q;
                q.seed = wow::package::SectorSeed(seed, sector);
                // (round 648) WOWENGINE_SECTORSEED="7:15,...": those sectors made again with that sub-seed (sectorseed=)
                if (const char* ss = std::getenv("WOWENGINE_SECTORSEED"))
                    if (const auto subs = wow::skirmish::ParseSectorSeeds(ss); subs.count(sector)) q.seed = wow::skirmish::WithSubSeed(q.seed, subs.at(sector));
                q.width = t.width;
                q.height = t.height;
                q.cell = int32_t(t.header[9]);
                q.rowStep = int32_t(t.header[10]);
                q.heightScale = int32_t(t.header[11]);
                q.coastal = !g->landlocked[size_t(sector)];
                q.frame = wow::procmap::FrameOf(g->labels, g->relief, g->width, g->height, sector, double(t.width - 1) / double(t.height - 1));
                if (q.version >= 5)     // (round 644) the earth's rivers under it
                {
                    static const wow::warmap::Geography* riversOf = nullptr;
                    static wow::warmap::RiverLayer rivers;
                    if (riversOf != &*g)
                    {
                        const char* area = std::getenv("WOWENGINE_RIVERAREA");     // (to try another; the game's is fixed)
                        rivers = wow::warmap::RiverFlow(*g, area ? std::atoi(area) : wow::warmap::BattleRiverArea(*g));
                        riversOf = &*g;
                        if (std::getenv("WOWENGINE_MAPGEN_OUT"))
                        {
                            size_t landPx = 0;
                            for (uint8_t l : g->labels) landPx += l != 0;
                            std::printf("(earth %d x %d, %zu land pixels, %d sectors, rivers at %d)\n", g->width, g->height, landPx, g->count, area ? std::atoi(area) : wow::warmap::BattleRiverArea(*g));
                        }
                    }
                    wow::procmap::AddRivers(q.frame, rivers.flow, rivers.down, g->width, g->height);
                }
                if (q.version >= 6)     // (round 645) its towns and roads
                {
                    const wow::warmap::EarthTowns towns = wow::warmap::TownsOf(*g);
                    std::vector<std::array<int, 3>> places;
                    for (const wow::warmap::EarthPlace& p : towns.places) places.push_back({ p.x, p.y, p.kind });
                    wow::procmap::AddTowns(q.frame, places, towns.roads, g->width, g->height);
                }
                if (q.version >= 7)     // (round 646) its land cover
                    wow::procmap::AddCover(q.frame, wow::warmap::CoverOf(*g), g->width, g->height);
                if (q.version >= 8)     // (round 647) its railways: WOWENGINE_RAILS=<percent> (the line's rails=; none unset)
                    if (const char* rp = std::getenv("WOWENGINE_RAILS"))
                    {
                        std::vector<std::vector<std::array<double, 2>>> lines;
                        for (const auto& r : wow::warmap::RailwaysOf(*g, seed, std::atoi(rp))) lines.push_back(r.points);
                        wow::procmap::AddRails(q.frame, lines);
                        for (const auto& run : wow::procmap::FrameRailsWorld(q.frame, q.width, q.height, q.cell)) q.rails.push_back(run);
                    }
                std::vector<int> around;
                for (int n : g->neighbours[size_t(sector)]) if (n > 0) around.push_back(n); else if (n < 0) break;
                for (const wow::procmap::Way& w : wow::procmap::WaysIn(g->labels, g->width, g->height, q.frame, sector, around, t.width, t.height, int32_t(t.header[9])))
                {
                    q.keepDry.push_back({ w.landX, w.landY, 6 });
                    q.roadEnds.push_back({ w.landX, w.landY });
                    if (q.coastal && w.boat) q.boatEntries.push_back({ w.boatX, w.boatY });
                }
                const wow::procmap::Made m = wow::procmap::Make(q);
                char name[16];
                std::snprintf(name, sizeof name, "s%02d", sector);
                auto put = [](const fs::path& path, const std::vector<uint8_t>& b) { FILE* f = std::fopen(path.string().c_str(), "wb"); if (f) { std::fwrite(b.data(), 1, b.size(), f); std::fclose(f); } };
                put(out / (std::string(name) + ".cls"), m.cls);
                put(out / (std::string(name) + ".atm"), m.atm);
                std::string pgm = "P5 " + std::to_string(q.frame.width) + " " + std::to_string(q.frame.height) + " 255\n";
                std::vector<uint8_t> bytes(pgm.begin(), pgm.end());
                for (size_t i = 0; i < q.frame.land.size(); i++) bytes.push_back(i < q.frame.river.size() && q.frame.river[i] ? 60 : q.frame.ours[i] ? 160 : q.frame.land[i] ? 255 : 0);
                {
                    // (round 645) the earth's roads (100) and places (200) over it
                    const size_t head = pgm.size();
                    for (const auto& run : q.frame.roads)
                        for (const auto& [px, py] : run)
                        {
                            const int x = int(px), y = int(py);
                            if (x >= 0 && y >= 0 && x < q.frame.width && y < q.frame.height) bytes[head + size_t(y) * size_t(q.frame.width) + size_t(x)] = 100;
                        }
                    for (const auto& p : q.frame.places)
                        for (int dy = -3; dy <= 3; dy++)
                            for (int dx = -3; dx <= 3; dx++)
                            {
                                const int x = int(p.x) + dx, y = int(p.y) + dy;
                                if (x >= 0 && y >= 0 && x < q.frame.width && y < q.frame.height) bytes[head + size_t(y) * size_t(q.frame.width) + size_t(x)] = 200;
                            }
                }
                put(out / (std::string(name) + "-frame.pgm"), bytes);
                {
                    // (round 646) the tree circles, sNN-trees.txt: "x y" in cells, one a line
                    std::string trees;
                    const double cw = t.header[9] / 65536.0;
                    for (const auto& o : m.scenery)
                        if (o.type >= 0xD0 && o.type <= 0xDF) trees += std::to_string(int(o.x / cw)) + " " + std::to_string(int(o.y / cw)) + "\n";
                    put(out / (std::string(name) + "-trees.txt"), std::vector<uint8_t>(trees.begin(), trees.end()));
                    // (round 647) the railways it was made knowing, sNN-rails.txt: one line each, "x y" pairs in cells
                    std::string rails;
                    for (const auto& run : q.rails)
                    {
                        for (const auto& [x, y] : run) rails += std::to_string(x / cw) + " " + std::to_string(y / cw) + " ";
                        rails += "\n";
                    }
                    put(out / (std::string(name) + "-rails.txt"), std::vector<uint8_t>(rails.begin(), rails.end()));
                }
                if (!q.frame.cover.empty())
                {
                    // (round 646) the earth's land cover under it, sNN-cover.ppm: the sea dark blue, grass green, fields
                    // yellow, heath brown, rock grey, woods dark green, meadow light green
                    static const uint8_t rgb[7][3] = { { 20, 40, 90 }, { 90, 150, 60 }, { 210, 190, 90 }, { 130, 90, 70 }, { 160, 160, 150 }, { 30, 80, 30 }, { 140, 200, 110 } };
                    std::string ppm = "P6 " + std::to_string(q.frame.width) + " " + std::to_string(q.frame.height) + " 255\n";
                    std::vector<uint8_t> px(ppm.begin(), ppm.end());
                    for (const uint8_t c : q.frame.cover) for (int k = 0; k < 3; k++) px.push_back(rgb[c < 7 ? c : 0][k]);
                    put(out / (std::string(name) + "-cover.ppm"), px);
                }
                const auto sh = wow::procmap::ClassShares(m.land);
                std::printf("%s (land%02d %d x %d, frame %d x %d at %d,%d%s): water %.0f%%, rivers %d, roads %d, trees %d, joined %d, made in %.0f ms\n", name, land, t.width, t.height,
                            q.frame.width, q.frame.height, q.frame.x0, q.frame.y0, q.coastal ? ", coast" : "", sh[1] + sh[2] + sh[3], m.rivers, m.roads, m.trees, m.joined, m.totalMs);
                // (round 650, phase 14) WOWENGINE_TIMINGS=1: each stage's time
                if (std::getenv("WOWENGINE_TIMINGS"))
                {
                    std::printf("    ");
                    for (const auto& [stageName, ms] : m.timings) std::printf("%s %.0f; ", stageName, ms);
                    std::printf("\n");
                }
            }
            return 0;
        }
        // (round 643, docs/PROCEDURAL-MAPS.md phase 1) --mapgen-check <game> <earth seed> <sectors>: the 30 original maps
        // measured (procmap::MeasureMap: the ground's shares, woods and buildings to the dry land, the main land, the
        // slope), their range for each measure, then each of the earth's procedural maps (lands=5, landmatch=1, its
        // railways from its first three ways in) measured and marked '!' where it's outside the originals' range widened
        // by a tenth of it each way; the last line counts them. WOWENGINE_MAPGEN=<n> makes them with an earlier generator.
        if (first == "--mapgen-check" && argc == 5)
        {
            const fs::path game = argv[2];
            auto findCi = [&](const fs::path& dir, const std::string& name) -> std::optional<fs::path> {
                std::error_code ec;
                if (!fs::is_directory(dir, ec)) return std::nullopt;
                for (const auto& e : fs::directory_iterator(dir, ec))
                    if (wow::EqualsNoCase(e.path().filename().string(), name)) return e.path();
                return std::nullopt;
            };
            auto mapsDir = findCi(game, "MAPS");
            auto mapsFile = mapsDir ? findCi(*mapsDir, "MAPS.WoW") : std::nullopt;
            auto obj = findCi(game, "OBJ.ojd");
            auto datDir = findCi(game, "DAT");
            if (!mapsFile || !obj || !datDir) { std::fprintf(stderr, "MAPS\\MAPS.WoW, DAT or OBJ.ojd not found in %s\n", argv[2]); return 1; }
            const std::vector<uint8_t> objBytes = ReadFile(obj->string());
            const auto sectorMaps = wow::ObjOjd::LoadSectorMaps(objBytes);
            const auto units = wow::ObjOjd::LoadUnits(objBytes);
            // (phase 11) the computer player's build sites, both sides', on each original sector's map (AI.ojd)
            std::map<int, std::vector<wow::AiRule>> siteRules;
            if (auto ai = findCi(game, "AI.ojd"))
            {
                const wow::AiTable table = wow::AiTable::Load(ReadFile(ai->string()));
                for (int f = 0; f < 2; f++)
                    for (const auto& [sec, rules] : table.rules[f]) siteRules[sec].insert(siteRules[sec].end(), rules.begin(), rules.end());
            }
            // the share of a sector's sites its building may go on (WarMap::SiteRoom's ground test: Landscape::CanBuildAt
            // over its square), -1 with no sites
            auto sitesBuildable = [&](const wow::Terrain& t, int sec) -> double {
                auto r = siteRules.find(sec);
                if (r == siteRules.end() || r->second.empty()) return -1;
                const wow::Landscape land = wow::Landscape::Create(t);
                const int cell = std::max(1, int(land.Cell()));
                int ok = 0;
                for (const wow::AiRule& rule : r->second)
                {
                    const int type = rule.words[0], x = int16_t(rule.words[1]), y = int16_t(rule.words[2]);
                    auto u = units.find(type);
                    const int half46 = u == units.end() ? 8 : u->second.currentHitPoints;
                    const int size = ((2 * half46) + 14) & ~15;
                    const int tx = int((int64_t(x) << 16) / cell), ty = int((int64_t(y) << 16) / cell);
                    const int hv = int(((int64_t(size) << 16) / cell + 1) / 2);
                    if (land.CanBuildAt(tx - hv, ty - hv, tx + hv, ty + hv, type >= 0x27 && type <= 0x29)) ok++;
                }
                return ok * 100.0 / double(r->second.size());
            };
            wow::Archive a(*mapsFile);
            auto entry = [&](const std::string& name) -> std::optional<std::vector<uint8_t>> {
                for (size_t i = 0; i < a.Entries().size(); i++)
                    if (wow::EqualsNoCase(a.Entries()[i].name, name)) return wow::ffuh::Decompress(a.Read(i, true));
                return std::nullopt;
            };
            constexpr int N = wow::procmap::MeasureCount + 1;     // and the sites' share
            const int Sites = wow::procmap::MeasureCount;
            auto name = [&](int k) { return k == Sites ? "sites%" : wow::procmap::MeasureName(k); };
            std::array<double, N> lo, hi, sumO{}, sumM{};
            std::array<int, N> countO{}, countM{};
            int madeCount = 0;
            lo.fill(1e18);
            hi.fill(-1e18);
            std::printf("%-10s", "map");
            for (int k = 0; k < N; k++) std::printf(" %14s", name(k));
            std::printf("\n");
            int originals = 0;
            for (int sector = 1; sector <= 30; sector++)
            {
                auto m = sectorMaps.find(sector);
                auto nsbPath = findCi(*datDir, std::to_string(sector) + ".nsb");
                if (m == sectorMaps.end()) continue;
                std::string file = m->second;
                const size_t slash = file.find_last_of("\\/");
                if (slash != std::string::npos) file = file.substr(slash + 1);
                const std::string base = file.substr(0, file.rfind('.'));
                auto cls = entry(base + ".cls"), atm = entry(base + ".atm");
                if (!cls || !atm) continue;
                const wow::Terrain t = wow::Terrain::Load(*cls, *atm);
                std::vector<wow::SceneryObject> list;
                if (nsbPath) list = wow::LoadScenery(ReadFile(nsbPath->string()));
                const auto mv = wow::procmap::MeasureMap(wow::procmap::LandOf(t), list);
                std::array<double, N> v{};
                std::copy(mv.begin(), mv.end(), v.begin());
                v[size_t(Sites)] = sitesBuildable(t, sector);
                std::printf("original%02d", sector);
                for (int k = 0; k < N; k++)
                {
                    if (v[size_t(k)] < 0) { std::printf(" %14s", "-"); continue; }
                    std::printf(" %14.1f", v[size_t(k)]);
                    sumO[size_t(k)] += v[size_t(k)];
                    countO[size_t(k)]++;
                    lo[size_t(k)] = std::min(lo[size_t(k)], v[size_t(k)]);
                    hi[size_t(k)] = std::max(hi[size_t(k)], v[size_t(k)]);
                }
                std::printf("\n");
                originals++;
            }
            if (!originals) { std::fprintf(stderr, "no original maps read\n"); return 1; }
            std::printf("%-10s", "range");
            for (int k = 0; k < N; k++) { if (lo[size_t(k)] > hi[size_t(k)]) { lo[size_t(k)] = hi[size_t(k)] = 0; } char r[40]; std::snprintf(r, sizeof r, "%.1f-%.1f", lo[size_t(k)], hi[size_t(k)]); std::printf(" %14s", r); }
            std::printf("\n");
            const uint64_t seed = std::strtoull(argv[3], nullptr, 0);
            const auto g = wow::warmap::GenerateEarth(seed, std::atoi(argv[4]));
            if (!g) return 1;
            int inside = 0, all = 0;
            std::array<int, N> outside{};
            std::vector<std::pair<int, wow::procmap::MatchMeasure>> matches;     // (round 651)
            for (int sector = 1; sector <= g->count; sector++)
            {
                char base[16];
                std::snprintf(base, sizeof base, "land%02d", g->land[size_t(sector)]);
                auto cls = entry(std::string(base) + ".cls"), atm = entry(std::string(base) + ".atm");
                if (!cls || !atm) continue;
                const wow::Terrain t = wow::Terrain::Load(*cls, *atm);
                wow::procmap::Request q;
                q.seed = wow::package::SectorSeed(seed, sector);
                // (round 648) WOWENGINE_SECTORSEED="7:15,...": those sectors made again with that sub-seed (sectorseed=)
                if (const char* ss = std::getenv("WOWENGINE_SECTORSEED"))
                    if (const auto subs = wow::skirmish::ParseSectorSeeds(ss); subs.count(sector)) q.seed = wow::skirmish::WithSubSeed(q.seed, subs.at(sector));
                q.width = t.width;
                q.height = t.height;
                q.cell = int32_t(t.header[9]);
                q.rowStep = int32_t(t.header[10]);
                q.heightScale = int32_t(t.header[11]);
                q.coastal = !g->landlocked[size_t(sector)];
                if (const char* gen = std::getenv("WOWENGINE_MAPGEN")) q.version = std::atoi(gen);
                q.frame = wow::procmap::FrameOf(g->labels, g->relief, g->width, g->height, sector, double(t.width - 1) / double(t.height - 1));
                if (q.version >= 5)     // (round 644) the earth's rivers under it
                {
                    static const wow::warmap::Geography* riversOf = nullptr;
                    static wow::warmap::RiverLayer rivers;
                    if (riversOf != &*g)
                    {
                        const char* area = std::getenv("WOWENGINE_RIVERAREA");     // (to try another; the game's is fixed)
                        rivers = wow::warmap::RiverFlow(*g, area ? std::atoi(area) : wow::warmap::BattleRiverArea(*g));
                        riversOf = &*g;
                        if (std::getenv("WOWENGINE_MAPGEN_OUT"))
                        {
                            size_t landPx = 0;
                            for (uint8_t l : g->labels) landPx += l != 0;
                            std::printf("(earth %d x %d, %zu land pixels, %d sectors, rivers at %d)\n", g->width, g->height, landPx, g->count, area ? std::atoi(area) : wow::warmap::BattleRiverArea(*g));
                        }
                    }
                    wow::procmap::AddRivers(q.frame, rivers.flow, rivers.down, g->width, g->height);
                }
                if (q.version >= 6)     // (round 645) its towns and roads
                {
                    const wow::warmap::EarthTowns towns = wow::warmap::TownsOf(*g);
                    std::vector<std::array<int, 3>> places;
                    for (const wow::warmap::EarthPlace& p : towns.places) places.push_back({ p.x, p.y, p.kind });
                    wow::procmap::AddTowns(q.frame, places, towns.roads, g->width, g->height);
                }
                if (q.version >= 7)     // (round 646) its land cover
                    wow::procmap::AddCover(q.frame, wow::warmap::CoverOf(*g), g->width, g->height);
                if (q.version >= 8)     // (round 647) its railways: WOWENGINE_RAILS=<percent> (the line's rails=; none unset)
                    if (const char* rp = std::getenv("WOWENGINE_RAILS"))
                    {
                        std::vector<std::vector<std::array<double, 2>>> lines;
                        for (const auto& r : wow::warmap::RailwaysOf(*g, seed, std::atoi(rp))) lines.push_back(r.points);
                        wow::procmap::AddRails(q.frame, lines);
                        for (const auto& run : wow::procmap::FrameRailsWorld(q.frame, q.width, q.height, q.cell)) q.rails.push_back(run);
                    }
                std::vector<int> around;
                for (int n : g->neighbours[size_t(sector)]) if (n > 0) around.push_back(n); else if (n < 0) break;
                std::vector<std::array<int, 2>> places;
                for (const wow::procmap::Way& w : wow::procmap::WaysIn(g->labels, g->width, g->height, q.frame, sector, around, t.width, t.height, int32_t(t.header[9])))
                {
                    q.keepDry.push_back({ w.landX, w.landY, 6 });
                    q.roadEnds.push_back({ w.landX, w.landY });
                    if (q.coastal && w.boat) q.boatEntries.push_back({ w.boatX, w.boatY });
                    if (places.size() < 3) places.push_back({ w.landX, w.landY });
                }
                // the borrowed map's build sites kept dry and level, as the game does (FrontEnd: FactionSitesIn)
                const int borrowed = g->land[size_t(sector)];
                if (auto r = siteRules.find(borrowed); r != siteRules.end())
                    for (const wow::AiRule& rule : r->second)
                    {
                        q.keepDry.push_back({ int16_t(rule.words[1]), int16_t(rule.words[2]), 4 });
                        q.sites.push_back({ int16_t(rule.words[1]), int16_t(rule.words[2]), int(rule.words[0]) });
                    }
                const wow::Landscape here = wow::Landscape::Create(t);
                for (const auto& line : wow::railways::PlanFromPlaces(q.seed, places, here.WorldWidth(), double((int64_t(here.Height()) * here.Cell()) >> 16)))
                {
                    std::vector<std::pair<double, double>> pts;
                    for (const auto& pt : line.points) pts.push_back({ pt[0], pt[1] });
                    q.rails.push_back(std::move(pts));
                }
                const wow::procmap::Made made = wow::procmap::Make(q);
                if (const char* outDir = std::getenv("WOWENGINE_MAPGEN_OUT"))
                {
                    // (a developer's) each made map's files, sNN.cls/.atm and its buildings, to look at
                    char nm[16];
                    std::snprintf(nm, sizeof nm, "s%02d", sector);
                    const std::string o = std::string(outDir) + "/" + nm;
                    auto put = [](const std::string& path, const std::vector<uint8_t>& b) { FILE* f = std::fopen(path.c_str(), "wb"); if (f) { std::fwrite(b.data(), 1, b.size(), f); std::fclose(f); } };
                    put(o + ".cls", made.cls);
                    put(o + ".atm", made.atm);
                    if (FILE* f = std::fopen((o + "-buildings.txt").c_str(), "w"))
                    {
                        for (const auto& ob : made.scenery) if ((ob.type >= 230 && ob.type <= 279) || (ob.type >= 445 && ob.type <= 447)) std::fprintf(f, "%d at %.1f,%.1f\n", ob.type, ob.x / 20.0, ob.y / 20.0);
                        std::fclose(f);
                    }
                    if (FILE* f = std::fopen((o + "-sites.txt").c_str(), "w"))
                    {
                        for (const auto& st : q.sites) std::fprintf(f, "%d at %.1f,%.1f\n", st[2], st[0] / 20.0, st[1] / 20.0);
                        std::fclose(f);
                    }
                    std::printf("(%s: %d x %d)\n", nm, made.land.width, made.land.height);
                }
                // (round 651, phase 16) the match measure against its frame of the war map
                if (!q.frame.Empty()) matches.push_back({ sector, wow::procmap::MatchFrame(q.frame, made.land) });
                const auto mv = wow::procmap::MeasureMap(made.land, made.scenery);
                std::array<double, N> v{};
                std::copy(mv.begin(), mv.end(), v.begin());
                v[size_t(Sites)] = sitesBuildable(wow::Terrain::Load(made.cls, made.atm), borrowed);
                std::printf("made%02d    ", sector);
                madeCount++;
                for (int k = 0; k < N; k++)
                {
                    if (v[size_t(k)] < 0) { std::printf(" %14s", "-"); continue; }
                    sumM[size_t(k)] += v[size_t(k)];
                    countM[size_t(k)]++;
                    if (k == Sites)
                    {
                        // the sites: every one usable (the originals manage about three in four)
                        all++;
                        if (v[size_t(k)] >= 100.0) inside++; else outside[size_t(k)]++;
                        std::printf(" %13.1f%c", v[size_t(k)], v[size_t(k)] >= 100.0 ? ' ' : '!');
                        continue;
                    }
                    const double span = hi[size_t(k)] - lo[size_t(k)], x = v[size_t(k)];
                    const bool ok = x >= lo[size_t(k)] - span * 0.1 && x <= hi[size_t(k)] + span * 0.1;
                    all++;
                    if (ok) inside++; else outside[size_t(k)]++;
                    std::printf(" %13.1f%c", x, ok ? ' ' : '!');
                }
                std::printf("\n");
            }
            // (round 651, phase 16) the match measure: each map against its war map frame, then all of them together
            if (!matches.empty())
            {
                double landSum = 0, coastSum = 0, reliefSum = 0;
                int rivers = 0, riversMet = 0, roads = 0, roadsMet = 0, coasts = 0, oneSided = 0;
                for (const auto& [sector, mm] : matches)
                {
                    char coast[32];
                    if (mm.coastDistance < 0) std::snprintf(coast, sizeof coast, "on one only");
                    else std::snprintf(coast, sizeof coast, "%.2f px", mm.coastDistance);
                    std::printf("match%02d    land %.1f%%, coast %s, relief %.2f, rivers %d of %d, roads %d of %d\n", sector, mm.landAgree,
                                coast, mm.relief, mm.riverMet, mm.riverEdges, mm.roadMet, mm.roadEdges);
                    landSum += mm.landAgree;
                    if (mm.coastDistance < 0) oneSided++;
                    else if (mm.coastDistance > 0) { coastSum += mm.coastDistance; coasts++; }
                    reliefSum += mm.relief;
                    rivers += mm.riverEdges;
                    riversMet += mm.riverMet;
                    roads += mm.roadEdges;
                    roadsMet += mm.roadMet;
                }
                const double n = double(matches.size());
                std::printf("match~     land %.1f%%, coast %.2f px (%d with a coast on both, %d on one only), relief %.2f, rivers %d of %d, "
                            "roads %d of %d (%zu maps)\n", landSum / n, coasts ? coastSum / coasts : 0.0, coasts, oneSided,
                            reliefSum / n, riversMet, rivers, roadsMet, roads, matches.size());
            }
            // the means, the originals' and the made maps', side by side
            (void)madeCount;
            for (const auto& [label, sum, count] : { std::tuple{ "originals", &sumO, &countO }, std::tuple{ "made", &sumM, &countM } })
            {
                std::printf("%-10s", (std::string(label) + "~").c_str());
                for (int k = 0; k < N; k++) std::printf(" %14.1f", (*count)[size_t(k)] ? (*sum)[size_t(k)] / (*count)[size_t(k)] : 0.0);
                std::printf("\n");
            }
            std::printf("%d of %d measures within the %d originals' range", inside, all, originals);
            for (int k = 0; k < N; k++) if (outside[size_t(k)]) std::printf(", %s %d out", name(k), outside[size_t(k)]);
            std::printf("\n");
            return 0;
        }
        if (first == "--mapgen-survey" && argc == 5)
        {
            const fs::path game = argv[2];
            auto findCi = [&](const fs::path& dir, const std::string& name) -> std::optional<fs::path> {
                std::error_code ec;
                if (!fs::is_directory(dir, ec)) return std::nullopt;
                for (const auto& e : fs::directory_iterator(dir, ec))
                    if (wow::EqualsNoCase(e.path().filename().string(), name)) return e.path();
                return std::nullopt;
            };
            auto mapsDir = findCi(game, "MAPS");
            auto mapsFile = mapsDir ? findCi(*mapsDir, "MAPS.WoW") : std::nullopt;
            if (!mapsFile) { std::fprintf(stderr, "MAPS\\MAPS.WoW not found in %s\n", argv[2]); return 1; }
            wow::Archive a(*mapsFile);
            auto entry = [&](const std::string& name) -> std::optional<std::vector<uint8_t>> {
                for (size_t i = 0; i < a.Entries().size(); i++)
                    if (wow::EqualsNoCase(a.Entries()[i].name, name)) return wow::ffuh::Decompress(a.Read(i, true));
                return std::nullopt;
            };
            std::vector<wow::procmap::Looks> looks;
            std::vector<std::string> names;
            FILE* report = std::fopen(argv[4], "wb");
            if (!report) { std::fprintf(stderr, "can't write %s\n", argv[4]); return 1; }
            std::array<uint64_t, 16> cellsAll{};
            uint64_t cellsTotal = 0;
            for (int m = 1; m <= 30; m++)
            {
                char base[16];
                std::snprintf(base, sizeof base, "land%02d", m);
                auto cls = entry(std::string(base) + ".cls"), atm = entry(std::string(base) + ".atm");
                if (!cls || !atm) { std::fprintf(report, "%s: not found\n", base); continue; }
                const wow::Terrain t = wow::Terrain::Load(*cls, *atm);
                const wow::landmaker::Ground g = wow::landmaker::GroundImage(t);
                looks.push_back(wow::procmap::MeasureLooks(g));
                names.push_back(base);
                std::array<uint64_t, 16> cells{};
                for (uint8_t b : t.tiles) cells[size_t(b & 15)]++;
                std::fprintf(report, "%s: %d x %d, height scale %.3f\n", base, t.width, t.height, double(int32_t(t.header[11])) / 65536.0);
                for (int c = 0; c < 16; c++)
                {
                    cellsAll[size_t(c)] += cells[size_t(c)];
                    cellsTotal += cells[size_t(c)];
                    const auto& l = looks.back()[size_t(c)];
                    if (!cells[size_t(c)]) continue;
                    std::fprintf(report, "  class %2d: %6.2f%% of cells, %d texels:", c, 100.0 * double(cells[size_t(c)]) / double(t.tiles.size()), int(l.count));
                    for (int k = 0; k < l.count && k < 4; k++) std::fprintf(report, " %d (%.1f%%)", int(l.texel[k]), 100.0 * l.share[k] / 65536.0);
                    std::fprintf(report, "\n");
                }
            }
            std::fprintf(report, "all 30: ");
            for (int c = 0; c < 16; c++) std::fprintf(report, " %d:%.2f%%", c, cellsTotal ? 100.0 * double(cellsAll[size_t(c)]) / double(cellsTotal) : 0.0);
            std::fprintf(report, "\n");
            std::fclose(report);
            const std::string src = wow::procmap::LooksSource(looks, names);
            FILE* f = std::fopen(argv[3], "wb");
            if (!f) { std::fprintf(stderr, "can't write %s\n", argv[3]); return 1; }
            std::fwrite(src.data(), 1, src.size(), f);
            std::fclose(f);
            std::printf("%zu maps measured: %s, %s\n", looks.size(), argv[3], argv[4]);
            return 0;
        }
        if (first == "--landgen" && argc >= 5)
        {
            const wow::Terrain src = wow::Terrain::Load(ReadFile(argv[2]), ReadFile(argv[3]));
            const wow::landmaker::Ground ground = wow::landmaker::GroundImage(src);
            wow::landmaker::Land land;
            uint64_t seed = 1;
            if (argc >= 6)
            {
                auto code = wow::skirmish::ParseCode(argv[5]);
                seed = code ? *code : std::strtoull(argv[5], nullptr, 0);
                const int size = argc >= 7 ? std::atoi(argv[6]) : 201;
                land = wow::landmaker::MakeLand(seed, size, size, argc >= 8 ? std::atoi(argv[7]) : 20);
            }
            else
            {
                land.width = src.width; land.height = src.height; land.heights = src.heights; land.atm = src.tiles;
                land.cell = int32_t(src.header[9]); land.rowStep = int32_t(src.header[10]); land.heightScale = int32_t(src.header[11]);
            }
            const std::vector<uint8_t> cls = argc >= 6 ? wow::landmaker::WriteCls(land, ground, seed) : wow::landmaker::WriteClsAligned(land, ground, wow::landmaker::GroundTop(src), &src);
            const std::vector<uint8_t> atm = wow::landmaker::WriteAtm(land);
            const std::string out = argv[4];
            FILE* f = std::fopen((out + ".cls").c_str(), "wb");
            if (!f) return 1;
            std::fwrite(cls.data(), 1, cls.size(), f); std::fclose(f);
            f = std::fopen((out + ".atm").c_str(), "wb");
            std::fwrite(atm.data(), 1, atm.size(), f); std::fclose(f);
            const wow::Terrain back = wow::Terrain::Load(cls, atm);
            std::printf("%s.cls: %d x %d, %zu bytes, ground %d x %d\n", out.c_str(), back.width, back.height, cls.size(), ground.width, ground.height);
            return 0;
        }
        // (round 371: or a whole settings line, "v3 seed=... kind=multiverse sectors=20 islands=60 width=3000")
        // (round 376) a Multiverse earth's battle maps packed for the original game: MAPS.WoW rebuilt with each of
        // the 30 sectors' battle maps made from the seed (and their mini-maps), the rest as it was
        // (round 536, V034-PLAN.md 3.4) how much of each sector's scenery a made battle map keeps: every sector made
        // from the seed (package::MakeSector), its dat\<sector>.nsb laid on it (landmaker::KeepScenery), counted by
        // kind (tree circles, lone trees, buildings and other models, lamps, bridges, the unseen sound markers)
        if (first == "--scenery-survey" && argc == 4)
        {
            uint64_t seed = 0;
            if (auto code = wow::skirmish::ParseCode(argv[3])) seed = *code;
            else seed = std::strtoull(argv[3], nullptr, 0);
            const fs::path game = argv[2];
            auto findCi = [&](const fs::path& dir, const std::string& name) -> std::optional<fs::path> {
                std::error_code ec;
                if (!fs::is_directory(dir, ec)) return std::nullopt;
                for (const auto& e : fs::directory_iterator(dir, ec))
                    if (wow::EqualsNoCase(e.path().filename().string(), name)) return e.path();
                return std::nullopt;
            };
            auto mapsDir = findCi(game, "MAPS");
            auto mapsFile = mapsDir ? findCi(*mapsDir, "MAPS.WoW") : std::nullopt;
            auto obj = findCi(game, "OBJ.ojd");
            auto datDir = findCi(game, "DAT");
            if (!mapsFile || !obj || !datDir) { std::fprintf(stderr, "MAPS\\MAPS.WoW, DAT or OBJ.ojd not found in %s\n", argv[2]); return 1; }
            const std::vector<uint8_t> objBytes = ReadFile(obj->string());
            const auto sectorMaps = wow::ObjOjd::LoadSectorMaps(objBytes);
            const auto units = wow::ObjOjd::LoadUnits(objBytes);
            const auto gtypes = wow::ObjOjd::LoadGTypes(objBytes, true);
            wow::Archive a(*mapsFile);
            auto entry = [&](const std::string& name) -> std::optional<std::vector<uint8_t>> {
                for (size_t i = 0; i < a.Entries().size(); i++)
                    if (wow::EqualsNoCase(a.Entries()[i].name, name)) return wow::ffuh::Decompress(a.Read(i, true));
                return std::nullopt;
            };
            enum Kind { Circle, Tree, Model, Lamp, Bridge, Unseen, Kinds };
            const char* names[Kinds] = { "tree circles", "lone trees", "buildings/models", "lamps", "bridges", "unseen (sounds)" };
            auto kindOf = [&](int type) {
                if (type >= 0xCF && type <= 0xD4) return Circle;
                if (type >= 0xD5 && type <= 0xE5) return Tree;
                if (type >= 445 && type <= 447) return Bridge;
                auto u = units.find(type);
                if (u == units.end()) return Unseen;
                for (const auto& part : u->second.parts) if (part.a >= 334 && part.a <= 346) return Lamp;
                auto g = gtypes.find(u->second.field28);
                return g != gtypes.end() && g->second.gclass == 1 ? Model : Unseen;
            };
            int total[Kinds][3] = {};
            for (int sector = 1; sector <= 30; sector++)
            {
                auto m = sectorMaps.find(sector);
                auto nsbPath = findCi(*datDir, std::to_string(sector) + ".nsb");
                if (m == sectorMaps.end() || !nsbPath) continue;
                std::string file = m->second;
                const size_t slash = file.find_last_of("\\/");
                if (slash != std::string::npos) file = file.substr(slash + 1);
                const std::string base = file.substr(0, file.rfind('.'));
                auto cls = entry(base + ".cls"), atm = entry(base + ".atm");
                if (!cls || !atm) continue;
                const wow::Terrain src = wow::Terrain::Load(*cls, *atm);
                const auto list = wow::LoadScenery(ReadFile(nsbPath->string()));
                // (round 539) WOWENGINE_SURVEY_TOWNS: lands=3, the towns moved (clear of the entry points; the build
                // sites are AI.ojd's, not read here)
                std::vector<wow::landmaker::TownMove> moves;
                if (std::getenv("WOWENGINE_SURVEY_TOWNS"))
                {
                    std::vector<std::pair<int, int>> clear;
                    for (int previous = 1; previous <= 99; previous++)
                        for (int moveClass : { 0, 5 })
                        {
                            int x = 0, y = 0;
                            wow::deploy::EntryPoint(previous, sector, moveClass, x, y);
                            if (x || y) clear.push_back({ x, y });
                        }
                    moves = wow::landmaker::PlanTownMoves(wow::package::SectorSeed(seed, sector), src, list, clear, 4, true, std::atoi(std::getenv("WOWENGINE_SURVEY_TOWNS")) >= 4 ? 50 : 0);
                    for (const auto& mv : moves)
                        std::printf("  town %s: cells %d,%d to %d,%d (%d x %d) by %+d,%+d\n", mv.copy ? "copied" : "moved", mv.x0, mv.y0, mv.x1, mv.y1, mv.x1 - mv.x0, mv.y1 - mv.y0, mv.dx, mv.dy);
                }
                const auto movedList = moves.empty() ? list : wow::landmaker::MoveScenery(list, moves, src);
                const wow::Terrain movedSrc = moves.empty() ? src : wow::landmaker::MovedOriginal(src, moves);
                const auto made = wow::package::MakeSector(wow::package::SectorSeed(seed, sector), src, wow::package::WaterFor(wow::warmap::OriginalGeography().landlocked[size_t(sector)]), &list, &moves);
                wow::landmaker::SceneryKept n;
                if (std::getenv("WOWENGINE_SURVEY_ORIGINAL")) wow::landmaker::KeepScenery(src, list, &n);   // the control: the original's own land
                else wow::landmaker::KeepScenery(made.land, movedList, &n, &movedSrc);
                int here[Kinds][3] = {};
                const auto& counted = std::getenv("WOWENGINE_SURVEY_ORIGINAL") ? list : movedList;
                for (size_t i = 0; i < counted.size() && i < n.each.size(); i++) { here[kindOf(counted[i].type)][n.each[i]]++; total[kindOf(counted[i].type)][n.each[i]]++; }
                {
                    // the original's land heights and the made land's: mean and 95th percentile (dry vertices)
                    auto stats = [](const std::vector<uint8_t>& hs) {
                        std::vector<int> v; for (uint8_t x : hs) if (x) v.push_back(x);
                        if (v.empty()) return std::pair<int, int>{ 0, 0 };
                        std::sort(v.begin(), v.end()); long sum = 0; for (int x : v) sum += x;
                        return std::pair<int, int>{ int(sum / long(v.size())), v[v.size() * 95 / 100] };
                    };
                    const auto o = stats(src.heights), m2 = stats(made.land.heights);
                    // the share of dry cells steeper than vehicles climb (the ATM's slope above 5)
                    auto steep = [](const std::vector<uint8_t>& atm) {
                        int dryCells = 0, over = 0;
                        for (uint8_t a : atm) { const int t = a & 15; if (t >= 1 && t <= 3) continue; dryCells++; if ((a >> 4) > 5) over++; }
                        return dryCells ? 100.0 * over / dryCells : 0.0;
                    };
                    std::printf("  heights: original mean %d, 95%% %d, steep %.1f%%; made mean %d, 95%% %d, steep %.1f%%\n", o.first, o.second, steep(src.tiles),
                                m2.first, m2.second, steep(made.land.atm));
                }
                {
                    // (round 541) cells too steep to draw (a half cell over 127 rows on screen: left undrawn, black)
                    for (int pass = 0; pass < 2; pass++)
                    {
                    wow::landmaker::Land orig;
                    if (pass == 1) { orig.width = src.width; orig.height = src.height; orig.heights = src.heights; for (auto& v : orig.heights) v &= uint8_t(src.header[13] ? src.header[13] : 0xFF); }
                    const auto& L = pass == 0 ? made.land : orig;
                    const double hs = (src.header[11] ? int32_t(src.header[11]) : 69070) / 65536.0, row = int32_t(src.header[10]) / 65536.0;
                    int cliffs = 0;
                    for (int y = 0; y + 1 < L.height; y++)
                        for (int x = 0; x + 1 < L.width; x++)
                        {
                            auto H = [&](int yy, int xx) { return double(L.heights[size_t(yy) * size_t(L.width) + size_t(xx)]); };
                            const double top = std::min(0.0 - H(y, x) * hs, 0.0 - H(y, x + 1) * hs), bottom = std::max(row - H(y + 1, x) * hs, row - H(y + 1, x + 1) * hs);
                            if (bottom - top > 127) { cliffs++; if (std::getenv("WOWENGINE_SURVEY_CLIFFS") && cliffs <= 20) std::printf("    cliff at %d,%d: %g %g / %g %g (original %d %d / %d %d)\n", x, y, H(y, x), H(y, x + 1), H(y + 1, x), H(y + 1, x + 1),
                                src.heights[size_t(y) * size_t(src.width) + size_t(x)], src.heights[size_t(y) * size_t(src.width) + size_t(x + 1)], src.heights[size_t(y + 1) * size_t(src.width) + size_t(x)], src.heights[size_t(y + 1) * size_t(src.width) + size_t(x + 1)]); }
                        }
                    if (cliffs) std::printf("  cliffs too steep to draw (%s): %d cells\n", pass == 0 ? "made" : "the original's", cliffs);
                    }
                }
                std::printf("sector %2d (%s): %d kept, %d moved, %d left out;", sector, base.c_str(), n.kept, n.moved, n.dropped);
                for (int k = 0; k < Kinds; k++)
                    if (here[k][0] + here[k][1] + here[k][2]) std::printf(" %s %d/%d/%d", names[k], here[k][0], here[k][1], here[k][2]);
                std::printf("\n");
            }
            std::printf("all sectors (kept/moved/left out):\n");
            for (int k = 0; k < Kinds; k++) std::printf("  %-18s %5d %5d %5d\n", names[k], total[k][0], total[k][1], total[k][2]);
            return 0;
        }
        // (round 641, docs/PROCEDURAL-MAPS.md phase 8) the buildings as procedural villages place them: each building
        // type's footprint (its model's radius as the battle map takes it, 0.66 x the larger of width and depth, in
        // cells) and how the originals stand them: how many, the median distance to the nearest road cell (class 10)
        // and to the nearest other building
        if (first == "--mapgen-buildings" && (argc == 3 || argc == 4))
        {
            const fs::path game = argv[2];
            auto findCi = [&](const fs::path& dir, const std::string& name) -> std::optional<fs::path> {
                std::error_code ec;
                if (!fs::is_directory(dir, ec)) return std::nullopt;
                for (const auto& e : fs::directory_iterator(dir, ec))
                    if (wow::EqualsNoCase(e.path().filename().string(), name)) return e.path();
                return std::nullopt;
            };
            auto mapsDir = findCi(game, "MAPS");
            auto mapsFile = mapsDir ? findCi(*mapsDir, "MAPS.WoW") : std::nullopt;
            auto obj = findCi(game, "OBJ.ojd");
            auto datDir = findCi(game, "DAT");
            auto datWow = datDir ? findCi(*datDir, "Dat.wow") : std::nullopt;
            if (!mapsFile || !obj || !datDir || !datWow) { std::fprintf(stderr, "MAPS\\MAPS.WoW, DAT\\Dat.wow or OBJ.ojd not found in %s\n", argv[2]); return 1; }
            const std::vector<uint8_t> objBytes = ReadFile(obj->string());
            const auto sectorMaps = wow::ObjOjd::LoadSectorMaps(objBytes);
            const auto units = wow::ObjOjd::LoadUnits(objBytes);
            const auto gtypes = wow::ObjOjd::LoadGTypes(objBytes, true);
            wow::Archive a(*mapsFile), dat(*datWow);
            auto entry = [&](const std::string& name) -> std::optional<std::vector<uint8_t>> {
                for (size_t i = 0; i < a.Entries().size(); i++)
                    if (wow::EqualsNoCase(a.Entries()[i].name, name)) return wow::ffuh::Decompress(a.Read(i, true));
                return std::nullopt;
            };
            auto isBuilding = [](int t) { return (t >= 230 && t <= 279) || t == 272; };
            std::map<int, double> radius;   // cells
            std::map<int, std::pair<int, int>> size;   // width, depth (world units)
            for (int t = 230; t <= 279; t++)
            {
                auto u = units.find(t);
                if (u == units.end()) continue;
                auto g = gtypes.find(u->second.field28);
                if (g == gtypes.end() || g->second.gclass != 1) continue;
                std::string file = g->second.file;
                const size_t slash = file.find_last_of("\\/");
                if (slash != std::string::npos) file = file.substr(slash + 1);
                auto i = dat.Find(file);
                if (!i) continue;
                try
                {
                    const wow::IobModel m = wow::IobModel::Load(dat.Read(*i));
                    const int w = 2 * wow::IsoObject::HalfWidth(m), d = wow::IsoObject::Depth(m);
                    size[t] = { w, d };
                    radius[t] = std::max(w, d) * 0.66 / 20.0;
                }
                catch (const std::exception&) {}
            }
            struct Row { int count = 0; std::vector<double> road, nearest, water; std::map<int, int> under; };
            std::map<int, Row> rows;
            for (int sector = 1; sector <= 30; sector++)
            {
                auto m = sectorMaps.find(sector);
                auto nsbPath = findCi(*datDir, std::to_string(sector) + ".nsb");
                if (m == sectorMaps.end() || !nsbPath) continue;
                std::string file = m->second;
                const size_t slash = file.find_last_of("\\/");
                if (slash != std::string::npos) file = file.substr(slash + 1);
                const std::string base = file.substr(0, file.rfind('.'));
                auto cls = entry(base + ".cls"), atm = entry(base + ".atm");
                if (!cls || !atm) continue;
                const wow::Terrain src = wow::Terrain::Load(*cls, *atm);
                const auto list = wow::LoadScenery(ReadFile(nsbPath->string()));
                const int W = src.width - 1, H = src.height - 1;
                auto classAt = [&](int x, int y) { return (x < 0 || y < 0 || x >= W || y >= H) ? -1 : src.tiles[size_t(y) * size_t(W) + size_t(x)] & 15; };
                for (size_t i = 0; i < list.size(); i++)
                {
                    const auto& o = list[i];
                    if (!isBuilding(o.type)) continue;
                    Row& r = rows[o.type];
                    r.count++;
                    if (argc == 4 && std::atoi(argv[3]) == sector) std::printf("  %d at %.1f,%.1f (%d %d %d %d)\n", o.type, o.x / 20.0, o.y / 20.0, o.extra[0], o.extra[1], o.extra[2], o.extra[3]);   // (one sector's list)
                    const double cx = o.x / 20.0, cy = o.y / 20.0;
                    r.under[classAt(int(cx), int(cy))]++;
                    double best = 99;
                    for (int dy = -15; dy <= 15; dy++)
                        for (int dx = -15; dx <= 15; dx++)
                            if (classAt(int(cx) + dx, int(cy) + dy) == 10) best = std::min(best, std::hypot(dx + 0.5 - (cx - int(cx)), dy + 0.5 - (cy - int(cy))));
                    r.road.push_back(best);
                    double wet = 99;     // (round 642) the nearest water (classes 1-3): the docks' and the mills' shore
                    for (int dy = -15; dy <= 15; dy++)
                        for (int dx = -15; dx <= 15; dx++)
                            if (const int k = classAt(int(cx) + dx, int(cy) + dy); k >= 1 && k <= 3) wet = std::min(wet, std::hypot(dx + 0.5 - (cx - int(cx)), dy + 0.5 - (cy - int(cy))));
                    r.water.push_back(wet);
                    if (argc == 4 && std::atoi(argv[3]) == 0 && o.type >= 268 && o.type <= 271)
                    {
                        // (the shops' two looks: which way the nearest road cell lies)
                        int bx = 0, by = 0; double bd = 99;
                        for (int dy = -8; dy <= 8; dy++)
                            for (int dx = -8; dx <= 8; dx++)
                                if (classAt(int(cx) + dx, int(cy) + dy) == 10 && std::hypot(dx, dy) < bd) { bd = std::hypot(dx, dy); bx = dx; by = dy; }
                        std::printf("  shop %d in sector %d: nearest road %+d,%+d\n", o.type, sector, bx, by);
                    }
                    double nb = 999;
                    for (size_t j = 0; j < list.size(); j++)
                        if (j != i && isBuilding(list[j].type)) nb = std::min(nb, std::hypot((list[j].x - o.x) / 20.0, (list[j].y - o.y) / 20.0));
                    r.nearest.push_back(nb);
                }
            }
            auto median = [](std::vector<double> v) { if (v.empty()) return 0.0; std::sort(v.begin(), v.end()); return v[v.size() / 2]; };
            std::printf("| Type | Width x depth | Radius (cells) | Count | Road (median) | Water (median) | Nearest building | Under (class: count) |\n|---|---|---|---|---|---|---|---|\n");
            for (const auto& [t, r] : rows)
            {
                std::string under;
                for (const auto& [c, n] : r.under) under += std::to_string(c) + ":" + std::to_string(n) + " ";
                std::printf("| %d | %d x %d | %.1f | %d | %.1f | %.1f | %.1f | %s|\n", t, size[t].first, size[t].second, radius[t], r.count, median(r.road), median(r.water), median(r.nearest), under.c_str());
            }
            return 0;
        }
        // (round 538, TASKLIST D1 / G1) a catalogue of what the 30 battle maps place: every scenery type (its name, kind,
        // footprint, count, sectors, how far apart) and each sector's make-up (its style, density, lamps' and houses'
        // spacing), as Markdown (docs/CATALOGUE.md is this command's output)
        if (first == "--catalogue" && argc == 3)
        {
            const fs::path game = argv[2];
            auto findCi = [&](const fs::path& dir, const std::string& name) -> std::optional<fs::path> {
                std::error_code ec;
                if (!fs::is_directory(dir, ec)) return std::nullopt;
                for (const auto& e : fs::directory_iterator(dir, ec))
                    if (wow::EqualsNoCase(e.path().filename().string(), name)) return e.path();
                return std::nullopt;
            };
            auto mapsDir = findCi(game, "MAPS");
            auto mapsFile = mapsDir ? findCi(*mapsDir, "MAPS.WoW") : std::nullopt;
            auto obj = findCi(game, "OBJ.ojd");
            auto datDir = findCi(game, "DAT");
            if (!mapsFile || !obj || !datDir ) { std::fprintf(stderr, "MAPS\\MAPS.WoW, DAT or OBJ.ojd not found in %s\n", argv[2]); return 1; }
            const std::vector<uint8_t> objBytes = ReadFile(obj->string());
            const auto sectorMaps = wow::ObjOjd::LoadSectorMaps(objBytes);
            const auto units = wow::ObjOjd::LoadUnits(objBytes);
            const auto gtypes = wow::ObjOjd::LoadGTypes(objBytes, true);
            wow::Archive a(*mapsFile);
            auto entry = [&](const std::string& name) -> std::optional<std::vector<uint8_t>> {
                for (size_t i = 0; i < a.Entries().size(); i++)
                    if (wow::EqualsNoCase(a.Entries()[i].name, name)) return wow::ffuh::Decompress(a.Read(i, true));
                return std::nullopt;
            };
            enum Kind { Circle, Tree, Fence, Model, Lamp, Bridge, Unseen, Kinds };
            const char* names[Kinds] = { "tree circle", "lone tree", "fence", "building/model", "lamp", "bridge", "unseen" };
            auto kindOf = [&](int type) {
                if (type >= 0xCF && type <= 0xD4) return Circle;
                if (type >= 0xD5 && type <= 0xE5) return Tree;
                if (type >= 445 && type <= 447) return Bridge;
                if (type >= 451 && type <= 456) return Fence;
                if (wow::landmaker::UnseenScenery(type)) return Unseen;
                auto u = units.find(type);
                if (u == units.end()) return Unseen;
                for (const auto& part : u->second.parts) if (part.a >= 334 && part.a <= 346) return Lamp;
                auto g = gtypes.find(u->second.field28);
                return g != gtypes.end() && g->second.gclass == 1 ? Model : Unseen;
            };
            struct TypeRow { int count = 0; std::set<int> sectors; std::vector<double> nearest; };
            std::map<int, TypeRow> rows;
            auto median = [](std::vector<double> v) { if (v.empty()) return 0.0; std::sort(v.begin(), v.end()); return v[v.size() / 2]; };
            std::string sectorTable;
            for (int sector = 1; sector <= 30; sector++)
            {
                auto m = sectorMaps.find(sector);
                auto nsbPath = findCi(*datDir, std::to_string(sector) + ".nsb");
                if (m == sectorMaps.end() || !nsbPath) continue;
                std::string file = m->second;
                const size_t slash = file.find_last_of("\\/");
                if (slash != std::string::npos) file = file.substr(slash + 1);
                const std::string base = file.substr(0, file.rfind('.'));
                auto cls = entry(base + ".cls"), atm = entry(base + ".atm");
                if (!cls || !atm) continue;
                const wow::Terrain t = wow::Terrain::Load(*cls, *atm);
                const auto list = wow::LoadScenery(ReadFile(nsbPath->string()));
                const double cell = t.header[9] ? t.header[9] / 65536.0 : 20.0;
                int dry = 0, wet = 0;
                for (uint8_t v : t.tiles) { const int ty = v & 15; if (ty >= 1 && ty <= 3) wet++; else dry++; }
                int count[Kinds] = {};
                std::map<int, std::vector<std::pair<double, double>>> byType;
                std::vector<std::pair<double, double>> lamps, houses;
                for (const auto& o : list)
                {
                    const Kind k = kindOf(o.type);
                    count[k]++;
                    rows[o.type].count++;
                    rows[o.type].sectors.insert(sector);
                    byType[o.type].push_back({ o.x / cell, o.y / cell });
                    if (k == Lamp) lamps.push_back({ o.x / cell, o.y / cell });
                    if (k == Model) houses.push_back({ o.x / cell, o.y / cell });
                }
                // each object's nearest of the same kind / type, in cells
                auto nearestOf = [](const std::vector<std::pair<double, double>>& pts) {
                    std::vector<double> out;
                    for (size_t i = 0; i < pts.size(); i++)
                    {
                        double best = 1e18;
                        for (size_t j = 0; j < pts.size(); j++)
                            if (i != j) best = std::min(best, std::hypot(pts[i].first - pts[j].first, pts[i].second - pts[j].second));
                        if (best < 1e17) out.push_back(best);
                    }
                    return out;
                };
                for (auto& [type, pts] : byType) for (double d : nearestOf(pts)) rows[type].nearest.push_back(d);
                const double per = dry ? 1000.0 / dry : 0;
                const double built = count[Model] * per, water = 100.0 * wet / std::max(1, dry + wet);
                // (by what the 30 hold: London's hundreds of buildings, the towns' street lamps, a village's dozen or more houses)
                std::string style = count[Model] >= 300 ? "city (London)" : count[Lamp] >= 10 ? "town" : count[Model] >= 15 ? "villages and farms"
                                  : count[Circle] * per >= 15 ? "woodland" : "open country";
                (void)built;
                if (water >= 25) style += ", much water";
                else if (water >= 5) style += ", river or coast";
                char line[400];
                std::snprintf(line, sizeof line, "| %d | %s | %d x %d | %.0f%% | %s | %d | %d | %d | %d | %d | %.1f | %.1f |\n", sector, base.c_str(), t.width - 1,
                              t.height - 1, water, style.c_str(), count[Model], count[Lamp], count[Circle], count[Tree], count[Bridge],
                              median(nearestOf(lamps)), median(nearestOf(houses)));
                sectorTable += line;
            }
            std::printf("# The battle maps' catalogue\n\n");
            std::printf("Made by `wowdump --catalogue <game folder>` (round 538, TASKLIST D1 / G1): what the original's 30 battle maps\n");
            std::printf("place, read from MAPS.WoW, DAT\\<sector>.nsb and OBJ.ojd (scenery has no names in TEXT.ojd; its object names are OBJ.ojd's). Distances are in cells (20 world\n");
            std::printf("units); \"nearest\" is the median distance from each object to the nearest other of its kind (sectors) or type\n");
            std::printf("(types), 0 where two stand on one spot. The style is a rule of thumb: 300 buildings or more a city, 10 street\n");
            std::printf("lamps or more a town, 15 buildings or more villages and farms, else woodland or open country by its tree circles.\n\n");
            std::printf("## The sectors\n\n");
            std::printf("| Sector | Map | Cells | Water | Style | Buildings | Lamps | Tree circles | Lone trees | Bridges | Lamps nearest | Buildings nearest |\n");
            std::printf("|---|---|---|---|---|---|---|---|---|---|---|---|\n%s\n", sectorTable.c_str());
            std::printf("## The types\n\n");
            std::printf("| Type | Object name (OBJ.ojd) | Kind | Count | Sectors | Nearest of its type |\n|---|---|---|---|---|---|\n");
            for (const auto& [type, r] : rows)
            {
                auto u = units.find(type);
                std::string code = u != units.end() ? u->second.objectName : "";
                for (char& c : code) if (c == '|' || !std::isprint(static_cast<unsigned char>(c))) c = ' ';
                std::string where;
                if (r.sectors.size() > 8) where = std::to_string(r.sectors.size()) + " sectors";
                else for (int sct : r.sectors) where += (where.empty() ? "" : " ") + std::to_string(sct);
                std::printf("| %d (0x%X) | %s | %s | %d | %s | %.1f |\n", type, type, code.c_str(), names[kindOf(type)], r.count,
                            where.c_str(), median(r.nearest));
            }
            return 0;
        }
        if (first == "--package" && argc == 5)
        {
            uint64_t seed = 0;
            std::optional<wow::package::Procedural> procedural;     // (round 649: a lands=5 line packs procedural maps)
            if (auto line = wow::skirmish::Parse(argv[2]))
            {
                seed = line->seed;
                if (line->lands == wow::skirmish::ProceduralLands)
                {
                    procedural.emplace();
                    procedural->version = line->mapGen;
                    procedural->sectorSeeds = line->sectorSeeds;
                }
            }
            else if (auto code = wow::skirmish::ParseCode(argv[2])) seed = *code;
            else { std::fprintf(stderr, "not a settings line or seed code: %s\n", argv[2]); return 1; }
            const fs::path game = argv[3];
            auto findCi = [&](const fs::path& dir, const std::string& name) -> std::optional<fs::path> {
                std::error_code ec;
                if (!fs::is_directory(dir, ec)) return std::nullopt;
                for (const auto& e : fs::directory_iterator(dir, ec))
                    if (wow::EqualsNoCase(e.path().filename().string(), name)) return e.path();
                return std::nullopt;
            };
            auto mapsDir = findCi(game, "MAPS");
            auto mapsFile = mapsDir ? findCi(*mapsDir, "MAPS.WoW") : std::nullopt;
            auto obj = findCi(game, "OBJ.ojd");
            if (!mapsFile || !obj) { std::fprintf(stderr, "MAPS\\MAPS.WoW or OBJ.ojd not found in %s\n", argv[3]); return 1; }
            std::ifstream objIn(*obj, std::ios::binary);
            const std::vector<uint8_t> objBytes((std::istreambuf_iterator<char>(objIn)), {});
            const auto sectorMaps = wow::ObjOjd::LoadSectorMaps(objBytes);
            if (procedural)
                if (auto ai = findCi(game, "AI.ojd"))
                {
                    std::ifstream aiIn(*ai, std::ios::binary);
                    procedural->aiOjd.assign(std::istreambuf_iterator<char>(aiIn), {});
                }
            wow::Archive a(*mapsFile);
            std::vector<std::pair<std::string, std::vector<uint8_t>>> entries;
            for (size_t i = 0; i < a.Entries().size(); i++) entries.emplace_back(a.Entries()[i].name, a.Read(i, true));
            const auto r = wow::package::PackMaps(entries, seed,
                [&](int sector) { auto it = sectorMaps.find(sector); return it == sectorMaps.end() ? std::string() : it->second; },
                [](int sector) { return wow::warmap::OriginalGeography().landlocked[size_t(sector)]; },
                [&](int sector) -> std::optional<std::vector<uint8_t>> {
                    auto datDir = findCi(game, "DAT");
                    auto nsb = datDir ? findCi(*datDir, std::to_string(sector) + ".nsb") : std::nullopt;
                    if (!nsb) return std::nullopt;
                    std::ifstream in(*nsb, std::ios::binary);
                    return std::vector<uint8_t>((std::istreambuf_iterator<char>(in)), {});
                },
                [](int sector) { std::printf("sector %d\r", sector); std::fflush(stdout); }, procedural ? &*procedural : nullptr);
            // the package: <out>\MAPS\MAPS.WoW and <out>\DAT\<sector>.nsb, laid out as the game folder is
            const fs::path outDir = argv[4];
            std::error_code ec;
            fs::create_directories(outDir / "MAPS", ec);
            fs::create_directories(outDir / "DAT", ec);
            {
                std::ofstream out(outDir / "MAPS" / "MAPS.WoW", std::ios::binary);
                out.write(reinterpret_cast<const char*>(r.maps.data()), std::streamsize(r.maps.size()));
                if (!out) { std::fprintf(stderr, "can't write %s\n", argv[4]); return 1; }
            }
            for (const auto& [sector, bytes] : r.scenery)
            {
                std::ofstream out(outDir / "DAT" / (std::to_string(sector) + ".nsb"), std::ios::binary);
                out.write(reinterpret_cast<const char*>(bytes.data()), std::streamsize(bytes.size()));
            }
            std::printf("%d battle maps made, MAPS.WoW %zu bytes and %zu scenery files written to %s\n", r.sectors, r.maps.size(), r.scenery.size(), argv[4]);
            for (const std::string& n : r.notes) std::printf("beyond the original: %s\n", n.c_str());
            return 0;
        }

        // (round 378, docs/FRACTALS.md) a fractal ruleset drawn as the tools use it; or every template in a folder
        // on one sheet, each named, with any that won't read listed
        if (first == "--fractal" && (argc == 4 || argc == 5 || argc == 6))
        {
            std::ifstream in(argv[2], std::ios::binary);
            const std::string text((std::istreambuf_iterator<char>(in)), {});
            std::string why;
            auto r = wow::fractal::Parse(text, &why);
            if (!r) { std::fprintf(stderr, "%s: %s\n", argv[2], why.c_str()); return 1; }
            const int size = argc >= 5 ? std::atoi(argv[4]) : 512, depth = argc == 6 ? std::atoi(argv[5]) : -1;
            const auto f = wow::fractal::Draw(*r, size, size, depth);
            std::vector<uint32_t> px(f.v.size());
            for (size_t i = 0; i < px.size(); i++) px[i] = 0xFF000000u | uint32_t(f.v[i]) * 0x010101u;
            wow::WritePng(argv[3], px.data(), f.width, f.height);
            std::printf("v%d, depth %d, %d x %d\n", r->version, depth < 0 ? wow::fractal::AutoDepth(*r) : depth, f.width, f.height);
            return 0;
        }
        if (first == "--fractal-sheet" && (argc == 4 || argc == 5))
        {
            const auto all = wow::fractal::LoadFolder(argv[2]);
            const int cell = argc == 5 ? std::atoi(argv[4]) : 96, cols = 16, rows = int((all.size() + cols - 1) / cols);
            std::vector<uint32_t> px(size_t(cols * cell) * size_t(std::max(1, rows) * cell), 0xFF101418u);
            int bad = 0;
            for (size_t k = 0; k < all.size(); k++)
            {
                std::string why;
                auto r = wow::fractal::Parse(all[k].text, &why);
                if (!r) { std::printf("%s: %s\n", all[k].name.c_str(), why.c_str()); bad++; continue; }
                const auto f = wow::fractal::Draw(*r, cell - 4, cell - 4, -1, 100000);
                const int ox = int(k % cols) * cell + 2, oy = int(k / cols) * cell + 2;
                size_t lit = 0;
                for (int y = 0; y < f.height; y++)
                    for (int x = 0; x < f.width; x++)
                    {
                        const uint8_t v = f.v[size_t(y) * size_t(f.width) + size_t(x)];
                        lit += v ? 1 : 0;
                        if (v) px[size_t(oy + y) * size_t(cols * cell) + size_t(ox + x)] = 0xFF000000u | (uint32_t(v) << 16) | (uint32_t(v) << 8) | uint32_t(v / 2 + 60);
                    }
                if (!lit) std::printf("%s: draws nothing\n", all[k].name.c_str());
            }
            wow::WritePng(argv[3], px.data(), cols * cell, std::max(1, rows) * cell);
            std::printf("%zu templates, %d not read\n", all.size(), bad);
            return bad ? 1 : 0;
        }

        // (round 389) the earths' and maps' state space: each dimension's count within the original's limits and WoW
        // Engine's, as powers of ten (core/StateSpace.h, docs/STATESPACE.md "The earths' space")
        // (round 397) each row's exact factors, a line a row: name, the original's and WoW Engine's (base^power joined by
        // *, 1 for one way only), its note, tab separated; tools/statespace_chart.py writes the numbers out and draws them
        if (first == "--statespace-factors")
        {
            const int sectors = argc >= 3 ? std::max(2, std::atoi(argv[2])) : 30;
            auto text = [](const wow::statespace::Factors& f) {
                std::string s;
                for (const auto& [b, p] : f) s += (s.empty() ? "" : "*") + std::to_string(b) + "^" + std::to_string(p);
                return s.empty() ? std::string("1") : s;
            };
            for (const auto& r : wow::statespace::Rows(sectors))
                std::printf("%s\t%s\t%s\t%s\n", r.name.c_str(), text(r.originalFactors).c_str(), text(r.engineFactors).c_str(), r.note.c_str());
            return 0;
        }
        if (first == "--statespace")
        {
            const int sectors = argc >= 3 ? std::max(2, std::atoi(argv[2])) : 30;
            const auto rows = wow::statespace::Rows(sectors);
            std::printf("%-46s %16s %16s\n", "dimension", "original", "WoW Engine");
            for (const auto& r : rows)
                std::printf("%-46s %16s %16s  %s\n", r.name.c_str(), r.original > 0 ? ("10^" + std::to_string(int(r.original + 0.5))).c_str() : "1",
                            r.engine > 0 ? ("10^" + std::to_string(int(r.engine + 0.5))).c_str() : "1", r.note.c_str());
            double o = 0, e = 0;
            wow::statespace::Totals(rows, o, e);
            std::printf("%-46s %16s %16s\n", "all of them together", ("10^" + std::to_string(int(o + 0.5))).c_str(), ("10^" + std::to_string(int(e + 0.5))).c_str());
            return 0;
        }

        // (round 524, V034-PLAN.md 3.1a) a made earth's war map picture painted from its own relief, as a side sees it:
        // --earth-picture <Dat.wow> <Multiverse settings line> <H|M> <out.bmp>; prints the side's colours it paints with
        if (first == "--earth-picture" && argc == 6)
        {
            if (const char* folder = std::getenv("WOWENGINE_FRACTALS")) wow::fractal::SetTemplates(wow::fractal::LoadFolder(folder));
            // (round 530) a real earth's heights: WOWENGINE_REAL=<folder> holding <name>.asc
            if (const char* folder = std::getenv("WOWENGINE_REAL"))
            {
                const std::string dir = folder;
                wow::warmap::SetRealLoader([dir](const std::string& name, const wow::warmap::Projection& p, int w, int h) -> std::optional<wow::warmap::RealHeights> {
                    // (round 542) with <name>.water.asc and <name>.regions.asc if they're there
                    auto read = [&dir](const std::string& file) -> std::optional<std::string> {
                        std::ifstream in(dir + "/" + file, std::ios::binary);
                        if (!in) return std::nullopt;
                        return std::string((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
                    };
                    std::string why;
                    auto made = wow::warmap::LoadRealFiles(read, name, p, w, h, &why);
                    if (!made) std::fprintf(stderr, "real earth %s: %s\n", name.c_str(), why.c_str());
                    return made;
                });
            }
            auto line = wow::skirmish::Parse(argv[3]);
            if (!line || !line->Multiverse()) { std::fprintf(stderr, "not a Multiverse settings line: %s\n", argv[3]); return 1; }
            const char side = char(std::toupper(uint8_t(argv[4][0])));
            if (side != 'H' && side != 'M') return Usage();
            wow::Archive archive(argv[2]);
            const std::string s(1, side);
            const auto shade = wow::ShadeTable::LoadShh(archive.Read(s + "W" + s + "W.SHH"));
            const auto map = wow::Sprite(archive.Read(s + "WM.SPR")).Decode(0);
            const auto sectors = wow::Sprite(archive.Read(s + "WMHI.SPR")).Decode(0);
            auto colours = wow::warmap::MeasureColours(map, sectors, shade.Level(wow::warmap::NormalLevel));
            std::printf("land %zu colours, sea %zu\n", colours.land.size(), colours.sea.size());
            for (size_t i = 0; i < colours.land.size(); i++) std::printf("  land %3d #%06X %llu\n", colours.land[i], colours.rgb[colours.land[i]], (unsigned long long)colours.landCount[i]);
            for (size_t i = 0; i < colours.sea.size(); i++) std::printf("  sea  %3d #%06X %llu\n", colours.sea[i], colours.rgb[colours.sea[i]], (unsigned long long)colours.seaCount[i]);
            if (std::getenv("WOWENGINE_ORIGINAL_BMP"))
            {
                std::vector<uint32_t> o(map.pixels.size());
                for (size_t i = 0; i < o.size(); i++) o[i] = 0xFF000000u | colours.rgb[map.pixels[i]];
                wow::WriteBmp(std::getenv("WOWENGINE_ORIGINAL_BMP"), o.data(), map.width, map.height);
            }
            auto g = wow::warmap::GenerateEarth(wow::warmap::EarthOf(*line));
            wow::warmap::ReliefLook look;
            if (const char* r = std::getenv("WOWENGINE_RIVERS")) look.riverArea = std::atoi(r);
            // (round 646) the layers a procedural earth's war map shows (lands=5 landmatch=1): its rivers, towns and
            // roads, and land cover, as the game paints them
            if (line->lands == wow::skirmish::ProceduralLands && line->landMatch && look.riverArea == 0)
            {
                const int v = line->mapGen ? line->mapGen : wow::procmap::Version;
                if (v >= 5) look.riverArea = -1;
                look.towns = v >= 6;
                look.cover = v >= 7;
                if (v >= 8) { look.railPercent = line->rails; look.railSeed = line->seed; }
            }
            look.tints = wow::warmap::ParseTints(line->tint);
            // (round 529) the Human map's grid (WOWENGINE_GRID=<degrees>, WOWENGINE_FOLDS=<hundredths>) and paper rows
            if (const char* gr = std::getenv("WOWENGINE_GRID")) { look.grid = std::atoi(gr) > 0; look.gridLook.step = std::atoi(gr); }
            if (const char* fo = std::getenv("WOWENGINE_FOLDS")) look.gridLook.folds = std::atoi(fo) / 100.0;
            look.gridLook.seed = uint32_t(line->seed ^ (line->seed >> 32));
            if (std::getenv("WOWENGINE_PAPER")) look.paperRows = true;
            if (const char* we = std::getenv("WOWENGINE_WEATHER")) { look.weather = std::atoi(we) / 100.0; look.weatherSeed = uint32_t(line->seed ^ (line->seed >> 32)); }
            // (round 526, 3.3a) a colours file over the measured, and the measured written out to start one from
            if (const char* f = std::getenv("WOWENGINE_COLOURS"))
            {
                const auto bytes = ReadFile(f);
                if (const std::string why = wow::warmap::ApplyColoursText(colours, std::string(bytes.begin(), bytes.end())); !why.empty())
                    std::printf("the colours file: %s", why.c_str());
            }
            if (const char* f = std::getenv("WOWENGINE_COLOURS_OUT")) { std::ofstream(f, std::ios::binary) << wow::warmap::ColoursText(colours); }
            const auto picture = wow::warmap::PaintRelief(*g, colours, look);
            std::vector<uint32_t> px(picture.size());
            for (size_t i = 0; i < px.size(); i++) px[i] = 0xFF000000u | colours.rgb[picture[i]];
            wow::WriteBmp(argv[5], px.data(), g->width, g->height);
            std::printf("%d x %d, %d sectors\n", g->width, g->height, g->count);
            return 0;
        }
        if (first == "--earth" && (argc == 5 || argc == 4))
        {
            // (round 378) a line's fractal= from the templates in WOWENGINE_FRACTALS (the Fractals folder)
            if (const char* folder = std::getenv("WOWENGINE_FRACTALS")) wow::fractal::SetTemplates(wow::fractal::LoadFolder(folder));
            wow::warmap::EarthSettings e;
            if (argc == 4)
            {
                auto line = wow::skirmish::Parse(argv[2]);
                if (!line || !line->Multiverse()) { std::fprintf(stderr, "not a Multiverse settings line: %s\n", argv[2]); return 1; }
                e = wow::warmap::EarthOf(*line);
            }
            else
            {
                auto seed = wow::skirmish::ParseCode(argv[2]);
                if (!seed) { std::fprintf(stderr, "not a seed code: %s\n", argv[2]); return 1; }
                e.seed = *seed;
                e.sectors = std::atoi(argv[3]);
            }
            auto g = wow::warmap::GenerateEarth(e);
            argv[4] = argv[argc - 1];
            const int w = g->width, h = g->height;
            std::vector<uint32_t> px(size_t(w) * h);
            for (size_t i = 0; i < px.size(); i++)
            {
                const int v = g->sectorMap[i], l = g->labels[i];
                if (v == 0) { const int d = g->relief[i]; px[i] = 0xFF000000u | uint32_t(std::max(20, 90 - d / 2) << 8) | uint32_t(std::max(60, 200 - d)); continue; }
                const uint32_t hash = uint32_t(l) * 2654435761u;
                const uint32_t base = 0xFF000000u | (((hash >> 8) & 0x7F) + 90) << 16 | (((hash >> 16) & 0x7F) + 90) << 8 | (((hash >> 24) & 0x7F) + 90);
                px[i] = v > 31 ? 0xFF202020u : base;
            }
            for (int s = 1; s <= g->count; s++)
            {
                const auto p = wow::warmap::Waypoint(s);    // (not active: read the earth's own)
                (void)p;
                const auto& e = g->info[size_t(s - 1)];
                for (int dy = -4; dy <= 4; dy++)
                    for (int dx = -4; dx <= 4; dx++)
                    {
                        if (e.ax + dx >= 0 && e.ax + dx < w && e.ay + dy >= 0 && e.ay + dy < h) px[size_t(e.ay + dy) * w + size_t(e.ax + dx)] = 0xFFFFFFFFu;
                        if ((e.bx || e.by) && e.bx + dx >= 0 && e.bx + dx < w && e.by + dy >= 0 && e.by + dy < h) px[size_t(e.by + dy) * w + size_t(e.bx + dx)] = 0xFF00FFFFu;
                    }
                const auto& b = g->info[size_t(s)];
                std::printf("sector %2d %-22s bounds %4d,%4d-%4d,%4d  waypoint %4d,%4d  sea %4d,%4d  %s  battle map of %2d  neighbours", s, g->names[size_t(s)].c_str(),
                            b.left, b.top, b.right, b.bottom, e.ax, e.ay, e.bx, e.by, g->landlocked[size_t(s)] ? "inland" : "coast ", g->land[size_t(s)]);
                for (int n : g->neighbours[size_t(s)]) if (n > 0) std::printf(" %d%s", n, g->adjacent[size_t(s)][size_t(n)] ? "" : "~");
                std::printf("\n");
            }
            std::printf("homes: Humans %d, Martians %d; %zu links, %zu routes\n", g->humanHome, g->martianHome, g->links.size(), g->routeLinks.size());
            // (round 567, V034-PLAN.md 5.9) each battle map against its sector's share, those far off listed
            {
                const auto ratio = wow::warmap::MapScales(*g);
                const auto offScale = wow::warmap::FarFromScale(*g);
                std::printf("map scale: %zu of %d sectors' battle maps far from their size (mapscale=1 deals them by size)", offScale.size(), g->count);
                for (int s : offScale) std::printf("  %d (map of %d, %.2fx)", s, g->land[size_t(s)], ratio[size_t(s)]);
                std::printf("\n");
            }
            wow::WriteBmp(argv[4], px.data(), w, h);
            return 0;
        }
        if (first == "--units" && argc == 3)
        {
            for (const auto& [id, u] : wow::ObjOjd::LoadUnits(ReadFile(argv[2])))
                if (u.warMapSpeed || u.field52 || u.field56 || u.category)
                {
                    std::printf("unit %3d %-4s built by %d %d %d  build %g days  faction %d (research %d, %d days)  category %d  battle units %d  counter %3d  class %d  +52 %3d  speed %4d (%.2f map px/hour)  +56 %4d  upkeep %g %g %g  working %g %g %g\n",
                                id, u.code.c_str(), u.builders[0], u.builders[1], u.builders[2], double(u.buildDays), u.faction, u.researchFaction, u.researchDays, u.category, u.battleUnits, u.counterFrame, u.moveClass, u.field52, u.warMapSpeed, u.warMapSpeed * 0.05, u.field56,
                                u.upkeep[0], u.upkeep[1], u.upkeep[2], u.activity[0], u.activity[1], u.activity[2]);
                    std::printf("          base %d  upgrade %d  max %d  needs %d  info %d  +28 %d  scale %g  parts %zu  emitters %zu  hp %d/%d  sizes %d %d  +43 %d  vision %d (%d)  armour %d (Human game %d, Martian %d)  +4C %d  +50 %d  +92 %d  +98 %d  +A0 %d  +A1 %d  +A2 %d  +A4 %d\n",
                                u.baseType, u.upgrade, u.maxPerSector, u.prerequisite, u.infoPage, u.field28, double(u.scale), u.parts.size(), u.emitters.size(),
                                u.hitPoints, u.currentHitPoints, u.size40, u.size41, u.field43, wow::ObjOjd::Vision(u, {}), u.visionRaw,
                                u.armourRaw, wow::ObjOjd::Armour(u, true, {}), wow::ObjOjd::Armour(u, false, {}), u.field4C, u.field50, u.field92, u.field98, u.fieldA0, u.fieldA1, u.fieldA2, u.fieldA4);
                }
            return 0;
        }

        // (round 515, V034-PLAN.md 2.18) each Build List sprite's frames by what they're for (core/MadeIcon.h)
        // (round 516, V034-PLAN.md 2.19) the four tables a game's .ojd files fill, against the original's sizes
        if (first == "--limits" && argc == 3)
        {
            bool past = false;
            for (const auto& f : wow::original::MeasureFiles(argv[2]))
            {
                std::printf("%-20s %4d used, the highest %4d of 0-%d%s\n", f.table.c_str(), f.used, f.highest, f.maxId,
                    f.Past() ? "  PAST THE ORIGINAL'S TABLE" : f.highest == f.maxId ? "  (full to its last id)" : "");
                past = past || f.Past();
            }
            return past ? 1 : 0;
        }
        if (first == "--icon-frames" && argc == 3)
        {
            std::vector<wow::icons::TypeFrame> types;
            for (const auto& [id, u] : wow::ObjOjd::LoadUnits(ReadFile(argv[2]))) types.push_back({ id, u.faction, u.counterFrame });
            for (int side = 0; side < 2; side++)
            {
                const std::vector<wow::icons::FrameUse> use = wow::icons::FrameUses(types, side);
                std::printf("%s:\n", side ? "MA-CNT48.SPR (the Martians')" : "HU-CNT48.SPR (the Humans')");
                std::map<int, int> count;
                for (auto u : use) count[int(u)]++;
                for (const auto& [u, n] : count) std::printf("  %-20s %3d\n", wow::icons::FrameUseName(wow::icons::FrameUse(u)), n);
                // each kind's frames, in runs
                for (const auto& [u, n] : count)
                {
                    std::printf("  %s:", wow::icons::FrameUseName(wow::icons::FrameUse(u)));
                    for (int f = 0; f < wow::icons::Frames; f++)
                    {
                        if (int(use[size_t(f)]) != u) continue;
                        int e = f;
                        while (e + 1 < wow::icons::Frames && int(use[size_t(e + 1)]) == u) e++;
                        if (e == f) std::printf(" %d", f); else std::printf(" %d-%d", f, e);
                        f = e;
                    }
                    std::printf("\n");
                }
            }
            return 0;
        }
        if (first == "--ai" && argc == 3)
        {
            auto table = wow::AiTable::Load(ReadFile(argv[2]));
            for (const auto& [id, e] : table.entries) std::printf("entry %3d  value %6d  weight %6d\n", id, e.value, e.weight);
            for (int side = 0; side < 2; side++)
                for (const auto& [list, rules] : table.rules[side])
                {
                    std::printf("%s list %d: %zu rules\n", side ? "Martian" : "Human", list, rules.size());
                    for (const auto& r : rules)
                    {
                        std::printf("   ");
                        for (int i = 0; i < r.count; i++) std::printf(" %5u", r.words[i]);
                        std::printf("\n");
                    }
                }
            std::printf("%zu entries\n", table.entries.size());
            return 0;
        }
        // (round 490, docs/MODERN.md "AI editor") AI.ojd read record by record and written back: the same bytes
        if (first == "--aicheck" && argc == 3)
        {
            std::ifstream in(argv[2], std::ios::binary);
            const std::vector<uint8_t> original((std::istreambuf_iterator<char>(in)), {});
            const wow::AiOjd doc = wow::AiOjd::Parse(original);
            const std::vector<uint8_t> again = doc.Write();
            const auto types = doc.Types();
            std::printf("AI.ojd: %zu records, %zu types, %d + %d build sites, %zu past the original's limits; %s\n", doc.records.size(),
                        types.size(), doc.SiteCount(0), doc.SiteCount(1), doc.Problems(true).size(),
                        again == original ? "written the same" : "NOT written the same");
            return again == original ? 0 : 1;
        }
        // (round 491, docs/MODERN.md "TEXT, OBJ and SFX editors") any of the four .ojd files read record by record as
        // the editors do, every record's fields read and set again unchanged, and written back: the same bytes
        if (first == "--ojdcheck" && argc == 3)
        {
            std::ifstream in(argv[2], std::ios::binary);
            const std::vector<uint8_t> original((std::istreambuf_iterator<char>(in)), {});
            std::string name = std::filesystem::path(argv[2]).filename().string();
            for (char& c : name) c = char(std::toupper((unsigned char)c));
            int kind = -1;
            for (int k = 0; k < wow::OjdFile::Kinds; k++)
            {
                std::string n = wow::OjdFile::FileName(wow::OjdFile::Kind(k));
                for (char& c : n) c = char(std::toupper((unsigned char)c));
                if (n == name) kind = k;
            }
            if (kind < 0) { std::fprintf(stderr, "not TEXT.ojd, AI.ojd, OBJ.ojd or SFX.ojd\n"); return 1; }
            wow::OjdFile doc = wow::OjdFile::Parse(wow::OjdFile::Kind(kind), original);
            size_t fields = 0, refused = 0;
            for (size_t r = 0; r < doc.records.size(); r++)
            {
                const auto values = doc.Values(r);
                for (size_t f = 0; f < values.size(); f++, fields++)
                    if (!doc.SetValue(r, f, values[f])) refused++;
            }
            const std::vector<uint8_t> again = doc.Write();
            std::printf("%s: %zu records, %zu fields set again (%zu refused), %zu past the original's limits; %s\n", wow::OjdFile::FileName(wow::OjdFile::Kind(kind)),
                        doc.records.size(), fields, refused, doc.Problems(true).size(), again == original && !refused ? "written the same" : "NOT written the same");
            return again == original && !refused ? 0 : 1;
        }
        if (first == "--resave" && (argc == 3 || argc == 4))
        {
            auto data = ReadFile(argv[2]);
            auto save = wow::SaveFile::Parse(data);
            auto written = save.Write();
            size_t objects = 0;
            for (const auto& sec : save.sectors) for (const auto& list : sec.lists) objects += list.size();
            std::printf("\"%s\": %zu objects, %zu routes, %zu messages, pods %u (%u h); written %s the original\n",
                save.Name().c_str(), objects, save.routes.size(), save.messages.size(), save.pods, save.podHours,
                written == data ? "the same as" : "DIFFERENT from");
            if (argc == 4)
            {
                std::ofstream out(argv[3], std::ios::binary);
                out.write(reinterpret_cast<const char*>(written.data()), std::streamsize(written.size()));
            }
            return written == data ? 0 : 1;
        }
        if (first == "--addfence" && argc == 9)
        {
            // a test aid: a finished fence of a type added to a sector's player's constructions, from its command
            // building's battle place plus (dx0, dy0) to plus (dx1, dy1): wowdump --addfence <save> <out> <sector> <type>
            // <dx0,dy0> <dx1,dy1> <list>
            wow::SaveFile save = wow::SaveFile::Parse(ReadFile(argv[2]));
            const int sector = std::atoi(argv[4]), type = std::atoi(argv[5]), list = std::atoi(argv[8]);
            int dx0 = 0, dy0 = 0, dx1 = 0, dy1 = 0;
            std::sscanf(argv[6], "%d,%d", &dx0, &dy0);
            std::sscanf(argv[7], "%d,%d", &dx1, &dy1);
            float cx = 0, cy = 0;
            for (const auto& o : save.Sector(sector).lists[2])
                if (!o.BattlePositions().empty()) { cx = o.BattlePositions()[0].first; cy = o.BattlePositions()[0].second; break; }
            wow::SaveObject f = wow::SaveObject::MakeBuilding(type, list, sector, 100, false, wow::SaveObject::BuildingClass::Line);
            std::vector<bool> used = save.UsedIds();
            f.Renumber(used);
            f.SetSector(sector);
            f.SetBattlePosition(cx + float(dx0), cy + float(dy0));
            const int line[4] = { int(cx) + dx0, int(cy) + dy0, int(cx) + dx1, int(cy) + dy1 };
            f.SetLinePoints(line);
            f.SetValue(0, 1.0f);
            f.SetValue(1, 1.0f);
            save.Sector(sector).lists[size_t(list)].push_back(f);
            const auto bytes = save.Write();
            std::ofstream(argv[3], std::ios::binary).write(reinterpret_cast<const char*>(bytes.data()), std::streamsize(bytes.size()));
            std::printf("fence %d in sector %d from %d,%d to %d,%d\n", type, sector, line[0], line[1], line[2], line[3]);
            return 0;
        }
        if (first == "--addunit" && argc == 8)
        {
            // a test aid: n vehicles of a type added to a sector's list (0 the player's units, 1 the other side's),
            // at the battle position of the first object of that sector with one, plus (dx, dy):
            // wowdump --addunit <save> <out> <sector> <type> <list> <dx,dy>   (count from the type's battle units)
            wow::SaveFile save = wow::SaveFile::Parse(ReadFile(argv[2]));
            const int sector = std::atoi(argv[4]), type = std::atoi(argv[5]), list = std::atoi(argv[6]);
            int dx = 0, dy = 0;
            std::sscanf(argv[7], "%d,%d", &dx, &dy);
            float cx = 0, cy = 0;
            for (const auto& l : save.Sector(sector).lists)
                for (const auto& o : l)
                    if (!o.BattlePositions().empty() && (cx == 0 && cy == 0) && o.BattlePositions()[0].first != 0) { cx = o.BattlePositions()[0].first; cy = o.BattlePositions()[0].second; }
            const auto units = wow::ObjOjd::LoadUnits(ReadFile(fs::path(argv[2]).parent_path() / "OBJ.ojd"));
            auto u = units.find(type);
            const int n = u == units.end() ? 1 : std::max(1, u->second.battleUnits);
            wow::SaveObject o = wow::SaveObject::MakeUnit(type, list, sector, n, 0, false);   // (0: the type's full health)
            std::vector<bool> used = save.UsedIds();
            o.Renumber(used);
            o.SetSector(sector);
            o.SetBattlePosition(cx + float(dx), cy + float(dy));
            save.Sector(sector).lists[size_t(list)].push_back(o);
            const auto bytes = save.Write();
            std::ofstream(argv[3], std::ios::binary).write(reinterpret_cast<const char*>(bytes.data()), std::streamsize(bytes.size()));
            std::printf("%d of type %d in sector %d list %d near %g,%g\n", n, type, sector, list, double(cx + float(dx)), double(cy + float(dy)));
            return 0;
        }
        if (first == "--save" && argc == 3)
        {
            auto data = ReadFile(argv[2]);
            auto info = wow::SaveInfo::Read(data);
            std::printf("version %u  \"%s\"  %02d/%02d/%d %02d:%02d (%.2f hours)  war map %u %u %u %u  hours elapsed %u\n",
                info.version, info.name.c_str(), info.Day(), info.Month(), info.Year(), info.Hour(), info.Minute(), double(info.ticks),
                info.warMap[0], info.warMap[1], info.warMap[2], info.warMap[3], info.dateTime[0]);
            std::map<std::string, int> counts;
            for (const auto& t : wow::SaveInfo::Tags(data)) counts[t.name]++;
            for (const auto& [n, c] : counts) std::printf("  %s x%d\n", n.c_str(), c);
            static const char* const Lists[6] = { "HUNI", "AUNI", "HCON", "ACON", "HRES", "ARES" };
            auto owners = wow::SaveInfo::SectorOwners(data);
            std::printf("  owners (sector 1-30, 0 Human 1 Martian 2 no one):");
            for (int i = 1; i <= 30; i++) std::printf(" %d", owners[size_t(i)]);
            std::printf("\n");
            for (const auto& o : wow::SaveInfo::WarMapObjects(data))
            {
                std::printf("  sector %2d %s type %3d  id %3d at %d,%d", o.sector, Lists[o.list], o.unitType, o.id, o.x, o.y);
                if (o.list >= 2) std::printf("  (%g, %g)", o.value[0], o.value[1]);
                std::printf("\n");
            }
            // the fences' two ends (WFence's four values after BATP)
            try
            {
                const wow::SaveFile save = wow::SaveFile::Parse(data);
                for (int sector = 1; sector <= 30; sector++)
                    for (const auto& list : save.Sector(sector).lists)
                        for (const auto& o : list)
                            if (int p[4]; o.LinePoints(p))
                                std::printf("  sector %2d fence type %d  id %d  from %d,%d to %d,%d\n", sector, o.Type(), o.Id(), p[0], p[1], p[2], p[3]);
            }
            catch (const std::exception&) {}
            return 0;
        }
        // (update 248, docs/MODELS.md) every WOF in an archive as OBJ + MTL (--obj), or each one exported, read back
        // and put into the game's file again, checked against the game's points and triangles (--objcheck)
        if ((first == "--obj" && argc == 4) || (first == "--objcheck" && (argc == 3 || argc == 4)))
        {
            const bool check = first == "--objcheck";
            // (--objcheck <archive> <dir>: each model from <dir>/<name>.obj, .gltf or .glb where there's one)
            const std::string from = check && argc == 4 ? argv[3] : "";
            wow::Archive archive(argv[2]);
            if (!check) { std::error_code ec; std::filesystem::create_directories(argv[3], ec); }   // (round 547: a new folder made)
            int ok = 0, failed = 0, iobs = 0, iobSkipped = 0;
            for (size_t i = 0; i < archive.Entries().size(); i++)
            {
                const std::string& name = archive.Entries()[i].name;
                if (name.size() < 4) continue;
                std::string e = name.substr(name.size() - 4);
                for (char& c : e) c = char(std::toupper(static_cast<unsigned char>(c)));
                if (e == ".IOB")
                {
                    // (round 547, docs/MODELS.md) a building as its fitted mesh, its texture the pack's picture for it;
                    // checked: read back, the same faces at the same places
                    const std::string stem = name.substr(0, name.size() - 4);
                    wow::IobModel m;
                    try { m = wow::IobModel::Load(archive.Read(i)); } catch (const std::exception&) { continue; }
                    const auto mesh = wow::BuildIobMesh(m, wow::IsoObject::HalfWidth(m), wow::IsoObject::OffsetY(m));
                    std::string obj, mtl;
                    if (!wow::ExportIobObj(m, mesh, stem + ".mtl", stem + ".png", obj, mtl)) { iobSkipped++; continue; }
                    if (!check)
                    {
                        const std::string base = std::string(argv[3]) + "/" + stem;
                        if (FILE* f = std::fopen((base + ".obj").c_str(), "wb")) { std::fwrite(obj.data(), 1, obj.size(), f); std::fclose(f); }
                        if (FILE* f = std::fopen((base + ".mtl").c_str(), "wb")) { std::fwrite(mtl.data(), 1, mtl.size(), f); std::fclose(f); }
                        iobs++;
                        continue;
                    }
                    std::vector<std::string> warnings;
                    const auto back = wow::IobMeshFromPieces(m, wow::ParseObj(obj, warnings), warnings);
                    bool same = back.ok && back.faces.size() == mesh.faces.size();
                    for (size_t f = 0; same && f < mesh.faces.size(); f++)
                        for (int k = 0; k < 3; k++)
                        {
                            const auto &x = mesh.faces[f].c[size_t(k)], &y = back.faces[f].c[size_t(k)];
                            same = same && std::abs(x.x - y.x) < 0.01 && std::abs(x.y - y.y) < 0.01 && std::abs(x.z - y.z) < 0.01 &&
                                   std::abs(x.u - y.u) < 0.01 && std::abs(x.v - y.v) < 0.01;
                        }
                    if (same) iobs++;
                    else { failed++; std::printf("%-12s differs after OBJ and back\n", name.c_str()); }
                    continue;
                }
                if (e != ".WOF") continue;
                const std::string stem = name.substr(0, name.size() - 4);
                std::vector<uint8_t> data = archive.Read(i);
                std::string obj, mtl;
                if (!wow::ExportObj(data, stem + ".mtl", stem + ".png", obj, mtl)) { std::printf("%-12s not read\n", name.c_str()); failed++; continue; }
                if (!check)
                {
                    const std::string base = std::string(argv[3]) + "/" + stem;
                    if (FILE* f = std::fopen((base + ".obj").c_str(), "wb")) { std::fwrite(obj.data(), 1, obj.size(), f); std::fclose(f); }
                    if (FILE* f = std::fopen((base + ".mtl").c_str(), "wb")) { std::fwrite(mtl.data(), 1, mtl.size(), f); std::fclose(f); }
                    ok++;
                    continue;
                }
                std::vector<std::string> warnings;
                std::vector<wow::MeshPiece> pieces;
                bool given = false;
                if (!from.empty())
                    for (const char* x : { ".obj", ".gltf", ".glb" })
                    {
                        std::ifstream in(from + "/" + stem + x, std::ios::binary);
                        if (!in) continue;
                        const std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(in)), {});
                        pieces = x[1] == 'o' ? wow::ParseObj(std::string(bytes.begin(), bytes.end()), warnings) : wow::ParseGltf(bytes, warnings);
                        given = true;
                        break;
                    }
                if (!from.empty() && !given) continue;
                if (from.empty()) pieces = wow::ParseObj(obj, warnings);
                std::vector<uint8_t> back = data;
                wow::ApplyMeshes(back, pieces, warnings);
                // the same points and triangles, piece by piece
                bool same = warnings.empty();
                try
                {
                    const auto a = wow::WofModel::Load(data), b = wow::WofModel::Load(back);
                    same = same && a.pieces.size() == b.pieces.size();
                    // (a glTF's points at the same place are one, so for it the shapes are compared: each triangle's
                    // corners at the same places, with the same material and atlas places)
                    const bool shape = !from.empty() && std::string(argv[3]).size() && pieces.size() && given &&
                                       std::ifstream(from + "/" + stem + ".obj").fail();
                    for (size_t p = 0; same && p < a.pieces.size(); p++)
                    {
                        const auto &pa = a.pieces[p], &pb = b.pieces[p];
                        same = pa.faces.size() == pb.faces.size() && (shape || pa.vertices == pb.vertices);
                        for (size_t f = 0; same && f < pa.faces.size(); f++)
                        {
                            if (!shape) { same = std::memcmp(&pa.faces[f], &pb.faces[f], sizeof(wow::WofFace)) == 0; continue; }
                            const auto &fa = pa.faces[f], &fb = pb.faces[f];
                            same = fa.material == fb.material && std::memcmp(fa.uv, fb.uv, sizeof(fa.uv)) == 0;
                            for (int k = 0; same && k < 3; k++)
                                same = fa.v[k] < pa.vertices.size() && fb.v[k] < pb.vertices.size() && pa.vertices[fa.v[k]] == pb.vertices[fb.v[k]];
                        }
                    }
                }
                catch (const std::exception& ex) { same = false; warnings.push_back(ex.what()); }
                if (same) ok++;
                else
                {
                    failed++;
                    std::printf("%-12s differs%s\n", name.c_str(), warnings.empty() ? "" : (": " + warnings.front()).c_str());
                }
            }
            std::printf("%d models %s, %d %s\n", ok, check ? "the same after OBJ and back" : "written", failed, check ? "differ" : "not read");
            std::printf("%d buildings (IOB) %s, %d left as pictures (their points don't fit their picture)\n", iobs,
                        check ? "the same after OBJ and back" : "written", iobSkipped);
            return failed ? 1 : 0;
        }
        if (first == "--models" && argc == 3)
        {
            wow::Archive archive(argv[2]);
            int ok = 0, failed = 0;
            auto ext = [](const std::string& n) { auto d = n.rfind('.'); std::string e = d == std::string::npos ? "" : n.substr(d + 1); for (char& c : e) c = char(std::toupper(static_cast<unsigned char>(c))); return e; };
            for (size_t i = 0; i < archive.Entries().size(); i++)
            {
                const std::string& name = archive.Entries()[i].name;
                std::string e = ext(name);
                if (e != "WOF" && e != "IOB" && e != "CLS") continue;
                try
                {
                    auto data = archive.Read(i);
                    if (e == "WOF")
                    {
                        auto m = wow::WofModel::Load(data);
                        size_t v = 0, f = 0;
                        for (const auto& p : m.pieces) { v += p.vertices.size(); f += p.faces.size(); }
                        std::printf("%-12s WOF  %3zu pieces %5zu vertices %5zu faces  texture 256x%d  %zu materials\n", name.c_str(), m.pieces.size(), v, f, m.textureHeight, m.materials.size() / 4);
                    }
                    else if (e == "IOB")
                    {
                        auto m = wow::IobModel::Load(data);
                        auto pic = m.Picture();
                        std::printf("%-12s IOB  %5d points %5d patches %s  header %dx%d  picture %dx%d\n", name.c_str(), m.faceCount, m.litTriangles, m.smooth ? "smooth" : "flat  ", m.width, m.height, pic.width, pic.height);
                        // (round 547) as a 3D mesh: how well its points fit its picture
                        const auto mesh = wow::BuildIobMesh(m, wow::IsoObject::HalfWidth(m), wow::IsoObject::OffsetY(m));
                        std::printf("%-12s      mesh %s  %3zu faces  fit %.2f px  scale %.2f\n", "", mesh.ok ? "ok  " : "poor", mesh.faces.size(), mesh.rms, mesh.scale);
                    }
                    else
                    {
                        std::string atmName = name.substr(0, name.size() - 3) + "ATM";
                        std::vector<uint8_t> atm;
                        if (auto a = archive.Find(atmName)) atm = archive.Read(*a);
                        auto t = wow::Terrain::Load(data, atm);
                        int land = 0;
                        for (uint8_t h : t.heights) land += h != 0;
                        bool atmOk = t.tiles.size() == size_t(t.width - 1) * size_t(t.height - 1);
                        std::printf("%-12s CLS  %dx%d  %d triangles  %zu more bytes  land %d%%  ATM %s\n", name.c_str(), t.width, t.height, t.triangles, t.rest.size(), int(100.0 * land / double(t.heights.size())), atmOk ? "matches" : t.tiles.empty() ? "missing" : "wrong size");
                    }
                    ok++;
                }
                catch (const std::exception& ex) { std::printf("%-12s FAILED: %s\n", name.c_str(), ex.what()); failed++; }
            }
            std::printf("%d read, %d failed\n", ok, failed);
            return failed ? 1 : 0;
        }
        if (first == "--landscape" && (argc == 4 || argc == 8))
        {
            wow::Terrain t = wow::Terrain::Load(ReadFile(argv[2]), ReadFile(argv[3]));
            wow::Landscape l = wow::Landscape::Create(t);
            int lo = 1 << 30, hi = -(1 << 30), water = 0, passable = 0, build = 0, line = 0;
            for (int y = 0; y < l.Height(); y++)
                for (int x = 0; x < l.Width(); x++)
                {
                    const auto& v = l.At(x, y);
                    lo = std::min(lo, int(v.height));
                    hi = std::max(hi, int(v.height));
                    water += wow::Landscape::IsWater(v.atm & 15);
                    passable += l.IsAreaPassable(x, y, x + 1, y + 1);
                    build += l.CanBuildAt(x, y, x + 2, y + 2, false);
                    line += l.CanBuildLine(x, y, x + 5, y + 3, false);
                }
            std::printf("%dx%d vertices, cell %.3f, world %d wide, top y %d, heights %d to %d\n", l.Width(), l.Height(), l.Cell() / 65536.0, l.WorldWidth(), l.TopY(), lo, hi);
            std::printf("water vertices %d, passable %d, 2x2 buildable %d, line starts %d\n", water, passable, build, line);
            int cx = l.WorldWidth() / 2, cy = (l.Height() * (l.Cell() >> 16)) / 2;
            int n[3];
            l.NormalAt(cx, cy, n);
            std::printf("centre (%d, %d): height %d (nearest %d), normal %d %d %d, screen row 100 looks at world y %d\n", cx, cy, l.HeightAt(cx, cy), l.HeightAtNearest(cx, cy), n[0], n[1], n[2], l.ScreenYToWorldY(cx, 100));
            if (argc == 8)
            {
                auto tables = wow::ObjOjd::LoadBattleTables(ReadFile(argv[4]));
                int hour = std::atoi(argv[5]);
                auto it = tables.dayTimes.find(hour);
                if (it == tables.dayTimes.end()) throw std::runtime_error("OBJ.ojd has no lighting for that hour");
                const auto& set = it->second.sets[0];
                auto sun = wow::Landscape::SunFor(it->second.angle, set.f);
                sun.shade = wow::Landscape::ShadeLevel(ReadFile(argv[6]), set.f[2], 0.0f);
                l.LightTheMap(sun);
                std::printf("hour %d: angle %d, set '%s' %g %g %g %g, shade level %g, point light %g\n", hour, it->second.angle, set.name.c_str(), double(set.f[0]), double(set.f[1]), double(set.f[2]), double(set.f[3]), double(sun.shade), double(sun.pointLight));
                std::vector<uint32_t> px(size_t(l.Width()) * size_t(l.Height()));
                for (size_t i = 0; i < px.size(); i++)
                {
                    uint32_t g = l.Vertices()[i].light;
                    px[i] = (g << 16) | (g << 8) | g;
                }
                wow::WriteBmp(argv[7], px.data(), l.Width(), l.Height());
            }
            return 0;
        }
        if (first == "--terrain" && (argc == 8 || argc == 10))
        {
            fs::path dat = argv[6];
            wow::Terrain t = wow::Terrain::Load(ReadFile(argv[2]), ReadFile(argv[3]));
            wow::Landscape l = wow::Landscape::Create(t);
            auto tiles = wow::TerrainTiles::Load(t);
            auto tables = wow::ObjOjd::LoadBattleTables(ReadFile(argv[4]));
            auto it = tables.dayTimes.find(std::atoi(argv[5]));
            if (it == tables.dayTimes.end()) throw std::runtime_error("OBJ.ojd has no lighting for that hour");
            const auto& set = it->second.sets[0];
            std::string letter = set.name.empty() ? "M" : set.name.substr(0, 1);
            auto ints = ReadFile(dat / ("LANDR0" + letter + ".INT"));
            auto sun = wow::Landscape::SunFor(it->second.angle, set.f);
            sun.shade = wow::Landscape::ShadeLevel(ints, set.f[2], 0.0f);
            l.LightTheMap(sun);
            auto table = wow::ShadeTable::LoadShh(ReadFile(dat / ("LANDR0" + letter + ".SHH")));
            wow::random::Seed(1);
            wow::random::FillTable();
            auto dither = wow::DitherTables::Build(ReadFile(dat / "DITH.DAT"));
            int scrollX = 0, scrollY = 0, width = (l.Cell() >> 16) * l.Width(), height = (l.RowStep() >> 16) * l.Height() + l.TopY() + 64;
            if (argc == 10) { scrollX = std::atoi(argv[7]); scrollY = std::atoi(argv[8]); width = 640; height = 480; }
            std::vector<uint32_t> px(size_t(width) * size_t(height), 0);
            wow::TerrainView::Target target{ px.data(), width, 0, 0, width, height };
            wow::TerrainView::Render(l, tiles, table, ints, dither, target, -scrollX, -scrollY);
            wow::WriteBmp(argc == 10 ? argv[9] : argv[7], px.data(), width, height);
            std::printf("%s: %d patches, drew %dx%d at %d,%d (hour %d, '%s')\n", argv[2], int(tiles.offsets.size()), width, height, scrollX, scrollY, it->first, set.name.c_str());
            return 0;
        }
        if (first == "--scenery" && argc == 4)
        {
            auto objects = wow::LoadScenery(ReadFile(argv[2]));
            auto obj = ReadFile(argv[3]);
            auto units = wow::ObjOjd::LoadUnits(obj);
            auto gtypes = wow::ObjOjd::LoadGTypes(obj, true);
            std::map<int, int> counts;
            for (const auto& o : objects) counts[o.type]++;
            std::printf("%zu objects\n", objects.size());
            for (const auto& [type, n] : counts)
            {
                auto u = units.find(type);
                int g = u != units.end() ? u->second.field28 : 0;
                auto gt = gtypes.find(g);
                std::printf("type %4d x%-5d %-6s gtype 0x%03X class %2d  %s\n", type, n, u != units.end() ? u->second.code.c_str() : "?", g,
                            gt != gtypes.end() ? int(gt->second.gclass) : -1, gt != gtypes.end() ? gt->second.file.c_str() : "");
                if (u != units.end())
                    for (const auto& p : u->second.parts)
                    {
                        auto cu = units.find(p.a);
                        int cg = cu != units.end() ? cu->second.field28 : 0;
                        auto cgt = gtypes.find(cg);
                        std::printf("    part type %d at %d,%d,%d scale %g: gtype 0x%03X class %d %s\n", p.a, int16_t(p.b), int16_t(p.c), int16_t(p.d), double(p.f), cg,
                                    cgt != gtypes.end() ? int(cgt->second.gclass) : -1, cgt != gtypes.end() ? cgt->second.file.c_str() : "");
                    }
            }
            return 0;
        }
        if (first == "--wof" && (argc >= 8 && argc <= 10))
        {
            // --wof <OBJ.ojd> <gtype> <dat folder> <map.CLS> <map.ATM> <out.bmp> [heading [frame]]: the model at the map's
            // middle at noon, through the noon table of its slot
            auto obj = ReadFile(argv[2]);
            int gtype = int(std::strtol(argv[3], nullptr, 0));
            fs::path dat = argv[4];
            auto gtypes = wow::ObjOjd::LoadGTypes(obj, true);
            auto tables = wow::ObjOjd::LoadBattleTables(obj);
            auto g = gtypes.find(gtype);
            if (g == gtypes.end() || g->second.gclass != 2) throw std::runtime_error("not a WOF GType");
            auto six = tables.six.find(gtype);
            float scale = six != tables.six.end() ? six->second.a : 65536.0f;
            int follow = six != tables.six.end() ? six->second.c : 0;
            std::string file = g->second.file;
            if (auto slash = file.rfind('\\'); slash != std::string::npos) file = file.substr(slash + 1);
            for (char& c : file) c = char(std::toupper(static_cast<unsigned char>(c)));
            wow::WofInstance model(ReadFile(dat / file), scale, follow);
            wow::Terrain t = wow::Terrain::Load(ReadFile(argv[5]), ReadFile(argv[6]));
            wow::Landscape land = wow::Landscape::Create(t);
            static const char* const SlotFiles[] = { "", "BMHBM", "BMHVM", "BMMVM", "BMMBM", "", "", "", "", "", "BMR0NAM" };
            int slot = g->second.paletteSlot;
            std::string shade = slot >= 1 && slot <= 10 && SlotFiles[slot][0] ? SlotFiles[slot] : "BMHVM";
            auto table = wow::ShadeTable::LoadShh(ReadFile(dat / (shade + ".SHH")));
            auto day = tables.dayTimes.find(12);
            const float noon[4] = { 0.9f, 0.1f, 0.75f, 0.0f };
            auto sun = wow::Landscape::SunFor(90, day != tables.dayTimes.end() ? day->second.sets[0].f : noon);
            int heading = argc >= 9 ? std::atoi(argv[8]) : 512;
            if (argc == 10) model.SetFrame(std::atoi(argv[9]));
            int x = land.WorldWidth() / 2, y = land.Height() * (land.Cell() >> 16) / 2;
            model.Transform(land, heading, x, y, land.HeightAt(x, y), true);
            const int W = 320, H = 240;
            std::vector<uint32_t> px(size_t(W) * H, 0x404040);
            wow::TerrainView::Target target{ px.data(), W, 0, 0, W, H };
            int ox = W / 2 - x, oy = H / 2 - land.ProjectY(y, land.HeightAt(x, y));
            model.Draw(sun, table, target, ox, oy);
            wow::WriteBmp(argv[7], px.data(), W, H);
            std::printf("%s: scale %g, ground follow %d, slot %d (%s), bounds x %d..%d\n", file.c_str(), double(scale), follow, slot,
                        shade.c_str(), model.MinX(), model.MaxX());
            return 0;
        }
        if (first == "--textures" && (argc == 4 || argc == 5))
        {
            // every model texture in the texture pack's layout, 8-bit BMPs (round 365: the engine's own exporter,
            // core/Export, which the Colours menu's dump uses for its paletted PNGs)
            const int level = argc == 5 ? std::atoi(argv[4]) : 44;
            const int n = wow::exporter::ExportTextures(argv[2], argv[3], level, false, [](const std::string& line) { std::printf("%s\n", line.c_str()); });
            std::printf("%d textures\n", n);
            return 0;
        }
        if (first == "--texcheck" && argc == 4)
        {
            // every model a texture pack has a picture for, read as the battle map reads it, against the game's own:
            // the same indices (an unchanged export gives the game's bytes back), or how many differ
            const fs::path game = argv[2];
            const auto obj = ReadFile(game / "OBJ.ojd");
            wow::Archive archive(game / "DAT" / "Dat.wow");
            auto gtypes = wow::ObjOjd::LoadGTypes(obj, true);
            for (auto& [id, g] : wow::ObjOjd::LoadGTypes(obj, false)) gtypes.emplace(id, g);
            const auto folders = wow::textures::Folders(gtypes, wow::ObjOjd::LoadUnits(obj));
            wow::TexturePack pack;
            if (!pack.Open(argv[3])) throw std::runtime_error("no pictures in the pack");
            std::map<int, std::vector<uint32_t>> palettes;
            int same = 0, differ = 0, refused = 0;
            for (const auto& [id, folder] : folders)
            {
                const wow::GType& g = gtypes.at(id);
                const std::string stem = wow::textures::Stem(g.file);
                auto path = pack.Find(folder, stem, false);
                if (!path) continue;
                auto& pal = palettes[g.paletteSlot];
                if (pal.empty())
                {
                    auto t = wow::ShadeTable::LoadShh(archive.Read(wow::textures::PaletteTable(g.paletteSlot) + ".SHH"));
                    pal.assign(t.Level(wow::textures::ExportLevel), t.Level(wow::textures::ExportLevel) + 256);
                    for (auto& c : pal) c &= 0xFFFFFFu;
                }
                auto png = wow::DecodePng(ReadFile(*path));
                auto entry = archive.Find(g.file.substr(g.file.find_last_of('\\') + 1));
                if (!entry) continue;
                auto data = archive.Read(*entry);
                // a picture 2, 4 or 8 times the game's size is made the game's first (textures::FitTo)
                {
                    int w = 256, h = wow::textures::WofAtlasHeight(data);
                    if (h <= 0) { const auto pic = wow::IobModel::Load(data).Picture(); w = pic.width; h = pic.height; }
                    if (auto fitted = wow::textures::FitTo(png, w, h)) png = std::move(*fitted);
                }
                std::vector<uint8_t> game;
                if (wow::textures::WofAtlasHeight(data) > 0) game = wow::WofModel::Load(data).texture;
                else game = wow::IobModel::Load(data).Picture().pixels;
                const auto indices = wow::textures::Indices(png, pal.data(), &game);
                std::vector<uint8_t> was, now;
                if (wow::textures::WofAtlasHeight(data) > 0)
                {
                    const int h = wow::textures::WofAtlasHeight(data);
                    auto m = wow::WofModel::Load(data);
                    was = m.texture;
                    if (!wow::textures::ReplaceWofAtlas(data, indices, png.width, png.height)) { refused++; std::printf("%s/%s: the wrong size (%dx%d, not 256x%d)\n", folder.c_str(), stem.c_str(), png.width, png.height, h); continue; }
                    now = wow::WofModel::Load(data).texture;
                }
                else
                {
                    auto m = wow::IobModel::Load(data);
                    const auto pic = m.Picture();
                    if (png.width != pic.width || png.height != pic.height) { refused++; std::printf("%s/%s: the wrong size\n", folder.c_str(), stem.c_str()); continue; }
                    wow::IndexedImage img{ pic.width, pic.height, indices };
                    // what the game draws of each patch: its header height's rows (TerrainView::DrawPatch), each
                    // row's skip, count and pixels
                    auto drawn = [](const wow::IobModel& im) {
                        std::vector<uint8_t> out;
                        for (const auto& p : im.patches)
                        {
                            size_t pos = p.offset;
                            for (int row = 0; row < int(p.height) && pos + 1 < im.patchData.size(); row++)
                            {
                                const int skip = im.patchData[pos], run = im.patchData[pos + 1], count = run & 0x7F;
                                pos += 2;
                                out.push_back(uint8_t(skip));
                                out.push_back(uint8_t(count));
                                for (int k = 0; k < count && pos < im.patchData.size(); k++) out.push_back(im.patchData[(run & 0x80) ? pos : pos + size_t(k)]);
                                pos += (run & 0x80) ? 1 : size_t(count);
                            }
                        }
                        return out;
                    };
                    was = drawn(m);
                    now = drawn(m.Repainted(img));
                }
                // (an index whose colour at the export's level is the same as the game's index's, but another number:
                // the tables repeat some colours at one level that part at others, so the shading can differ)
                size_t n = 0, sameColour = 0;
                for (size_t i = 0; i < was.size() && i < now.size(); i++)
                    if (was[i] != now[i]) { n++; if (pal[was[i]] == pal[now[i]]) sameColour++; }
                if (n || was.size() != now.size())
                {
                    differ++;
                    std::printf("%s/%s: %zu pixels differ (%zu of them the same colour at the level, another index)\n", folder.c_str(), stem.c_str(), n, sameColour);
                }
                else same++;
            }
            std::printf("%d the same, %d differ, %d refused\n", same, differ, refused);
            return differ || refused ? 1 : 0;
        }
        if (first == "--png" && argc == 4)
        {
            // a PNG read as the texture packs are, its pixels written raw (0xAARRGGBB, little-endian) for checking
            auto img = wow::DecodePng(ReadFile(argv[2]));
            std::ofstream out(argv[3], std::ios::binary);
            out.write(reinterpret_cast<const char*>(img.rgba.data()), std::streamsize(img.rgba.size() * 4));
            std::printf("%dx%d %s\n", img.width, img.height, img.paletted ? "paletted" : "colour");
            return 0;
        }
        if (first == "--iob" && argc == 6)
        {
            wow::Archive archive(argv[2]);
            auto model = wow::IobModel::Load(archive.Read(argv[3]));
            wow::Palette palette = wow::Palette::Load(archive.Read(argv[4]));
            WriteSpriteBmp(argv[5], model.Picture(), palette);
            return 0;
        }
        if (first == "--sfx")
        {
            if (argc != 3 && argc != 4) return Usage();
            bool human = !(argc == 4 && std::string(argv[3]) == "martian");
            auto table = wow::SoundTable::Load(ReadFile(argv[2]), human);
            for (const auto& [id, s] : table.Sounds())
            {
                std::printf("0x%03X  %-10s vol %.2f%s%s%s%s", unsigned(id), wow::SoundTable::TypeName(s.type), double(s.volume),
                    s.loop ? "  loop" : "", s.positional ? "  positional" : "", s.stereo ? "  stereo" : "", s.flag6 ? "  queued" : "");
                for (int g = 0; g < 3; g++)
                {
                    if (s.groups[g].empty()) continue;
                    std::printf("  [");
                    for (size_t i = 0; i < s.groups[g].size(); i++)
                        std::printf("%s%s%s@%d", i ? " " : "", s.groups[g][i].vox ? "VOX:" : "", s.groups[g][i].name.c_str(), s.groups[g][i].rate);
                    std::printf("]");
                }
                std::printf("\n");
            }
            std::printf("%zu sounds\n", table.Sounds().size());
            return 0;
        }
        if (first == "--text" || first == "--obj")
        {
            if (argc != 3 && argc != 4) return Usage();
            bool human = !(argc == 4 && std::string(argv[3]) == "martian");
            auto data = ReadFile(argv[2]);
            if (first == "--text")
            {
                auto table = wow::TextTable::Load(data, human);
                for (int id = 0; id < int(wow::TextTable::GameIds); id++)
                {
                    if (!table.Has(id)) continue;
                    std::string text = table.Get(id);
                    for (char& c : text) if (c == '\n') c = '|';
                    std::printf("0x%03X  %s\n", id, text.c_str());
                }
                std::printf("%zu strings\n", table.Count());
            }
            else
            {
                auto table = wow::ObjOjd::LoadGTypes(data, human);
                for (const auto& [id, g] : table)
                    std::printf("0x%04X  class %3u  palette %2u  hotspot %4d,%-4d %s  %s\n", unsigned(id), g.gclass, g.paletteSlot,
                        g.hotX, g.hotY, g.loadOnUse ? "     " : "early", g.file.c_str());
                std::printf("%zu graphics entries\n", table.size());
            }
            return 0;
        }

        wow::Archive archive(first);
        bool raw = argc >= 4 && std::string(argv[3]) == "--raw";
        const char* kind = archive.Kind() == wow::ArchiveKind::Kat ? "KAT!" : "SfxL";

        if (argc == 2)
        {
            std::printf("%s archive, %zu entries\n", kind, archive.Entries().size());
            for (size_t i = 0; i < archive.Entries().size(); i++)
            {
                const auto& e = archive.Entries()[i];
                auto head = archive.Read(i, true);
                std::printf("%5zu  %-12s  offset %10u  length %9u%s\n", i, e.name.c_str(), e.offset, e.length,
                    wow::ffuh::IsCompressed(head) ? "  FFUH" : "");
            }
            return 0;
        }

        fs::path outDir = argv[2];
        fs::create_directories(outDir);
        for (size_t i = 0; i < archive.Entries().size(); i++)
        {
            std::string name = archive.Entries()[i].name;
            if (archive.Kind() == wow::ArchiveKind::Sfxl) name += ".raw"; // headerless 16-bit mono PCM
            if (name.empty() || name.find_first_of("/\\:") != std::string::npos || name == "." || name == "..")
            {
                std::fprintf(stderr, "skipping entry %zu with an unsafe name\n", i);
                continue;
            }
            auto data = archive.Read(i, raw);
            std::ofstream out(outDir / name, std::ios::binary);
            out.write(reinterpret_cast<const char*>(data.data()), std::streamsize(data.size()));
            if (!out) throw std::runtime_error("can't write " + (outDir / name).string());
        }
        std::printf("extracted %zu entries to %s\n", archive.Entries().size(), outDir.string().c_str());
        return 0;
    }
    catch (const std::exception& ex)
    {
        std::fprintf(stderr, "wowdump: %s\n", ex.what());
        return 1;
    }
}
