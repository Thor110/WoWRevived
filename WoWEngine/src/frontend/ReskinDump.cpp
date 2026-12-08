// (round 365, the owner: "a dump for reskin option which dumps all the game's content in the form it needs to be
// overridden ... plus a short text document") Colours, See them on their models, Dump the game for reskinning: the
// game's content written to "Reskin dump" in the main folder, each kind where and as the engine reads it back in place
// of the game's (README-RESKIN.txt in it says which readme covers which):
//   dat\       every file of DAT\Dat.wow, as the loose files that replace them, and every sprite's frames as the PNGs
//              the sprite overrides take (README-OVERRIDE.txt), coloured by the first screen's table that fills the
//              sprite's slot, at its first level
//   MAPS\      every file of MAPS\MAPS.WoW (the battle maps' land, CLS and ATM, the mini maps), as loose map files
//   TEXTURES\  the battle map's model textures as a texture pack, paletted PNGs (README-TEXTURE-PACKS.txt)
//   SFX\, VOX\ every sound the sound table names, as the loose WAVs (README-SOUNDS.txt)
// (round 600, the owner: "it should dump them in a readable format where possible ... otherwise they are of very little
// practical quick use to the end user"; "dump the game for reskinning also lags, we should give some sort of in progress
// message") the archives' own files moved to "original files" (dat, MAPS), and beside the PNGs and WAVs:
//   MODELS\    every vehicle (WOF) and building (IOB) as OBJ + MTL, their pictures the TEXTURES pack's
//   MAPS\      each sector's land as two PNGs: its heights (grey, water blue) and its ground types
//   PALETTES\  each .PAL's 256 colours as a 16 x 16 swatch
//   TABLES\    TEXT.ojd, OBJ.ojd, SFX.ojd and AI.ojd as text, a record a line (the OJD editor's form)
// Done a step at a time (ReskinSteps), the menu saying which step it's on between them.
#include "frontend/FrontEnd.h"

#include <algorithm>
#include <fstream>
#include <functional>
#include <iterator>
#include <map>

#include <SDL3/SDL_log.h>

#include "core/Archive.h"
#include "core/Bmp.h"
#include "core/EngineText.h"
#include "core/Export.h"
#include "core/IobMesh.h"
#include "core/IsoObject.h"
#include "core/Models.h"
#include "core/OjdFile.h"
#include "core/Palette.h"
#include "core/ShadeGroups.h"
#include "core/WofMesh.h"

namespace wow
{
    namespace
    {
        constexpr const char* Readme =
            "WoW Engine - the game's content, dumped for reskinning\r\n"
            "========================================================\r\n"
            "\r\n"
            "Written by Game Options, Colours, See them on their models, Dump the game for reskinning, from your own\r\n"
            "copy of the game. Each folder is laid out the way the engine reads it back in place of the game's own, so a\r\n"
            "file can be changed and put back where it came from. Share only your own changed files, never this dump.\r\n"
            "\r\n"
            "  TEXTURES\\   the battle map's units, buildings and scenery: a texture pack (README-TEXTURE-PACKS.txt).\r\n"
            "              Paint over a picture, keep its size (or 2, 4 or 8 times it), put the folder beside\r\n"
            "              WoWEngine.exe as TEXTURES and turn on Enhanced assets. Section 8 of that readme: new 3D\r\n"
            "              shapes for units (OBJ, glTF). The .patches.txt beside a building says where its pieces are.\r\n"
            "  dat\\        each sprite's frames as PNG (README-OVERRIDE.txt): a PNG\r\n"
            "              changed and put in the game's DAT folder, or the engine's dat folder, replaces that frame\r\n"
            "              (Enhanced assets on). The PNGs' colours are the first screen's that uses them; the menus'\r\n"
            "              are exact, a few pictures drawn on other screens may look off here but are read back the same.\r\n"
            "  MAPS\\       each sector's land as pictures to look at: LAND<nn>-heights.png (grey, higher lighter, water\r\n"
            "              blue) and LAND<nn>-ground.png (a colour a ground type). Not read back: the land itself is the\r\n"
            "              .CLS and .ATM in original files\\MAPS (or made in the battle map editor).\r\n"
            "  MODELS\\     every vehicle (WOF) and building (IOB) as OBJ + MTL for Blender and the like, textured with\r\n"
            "              the TEXTURES pictures. A changed one goes in TEXTURES as section 8 of README-TEXTURE-PACKS.txt\r\n"
            "              says (a model put there replaces the game's).\r\n"
            "  PALETTES\\   each palette's 256 colours as a 16 x 16 swatch (to look at; the .PAL is in original files).\r\n"
            "  TABLES\\     TEXT.ojd, OBJ.ojd, SFX.ojd and AI.ojd as text, a record a line, grouped by what each is for:\r\n"
            "              to read. Change them with Game Options, Data Analysis (the OJD editor).\r\n"
            "  original files\\  every file of DAT\\Dat.wow and MAPS\\MAPS.WoW as it is (for WoW Viewer and other\r\n"
            "              tools); a loose one in the game's DAT or MAPS folder is used in place of the archive's.\r\n"
            "  SFX\\, VOX\\  every sound and voice as WAV (README-SOUNDS.txt): a changed one in the game's SFX or\r\n"
            "              VOX\\HUMAN, VOX\\MARTIAN folder is played in its place (WAV, OGG, MP3, FLAC).\r\n"
            "\r\n"
            "As a mod (README-MODS.txt): copy the files you change into Mods\\<a name>\\ in the main folder, with the same\r\n"
            "folders around them, and turn it on in Game Options, Mods: no Enhanced assets needed, and it can be turned\r\n"
            "off again. Or put them straight where the game reads them (the folders above say where).\r\n"
            "\r\n"
            "For one custom campaign only (README-CUSTOM-CAMPAIGNS.txt, section 3b): put the changed textures in a folder\r\n"
            "named as the campaign's file, beside it in Campaigns, laid out as TEXTURES (human\\units, ...): they're used\r\n"
            "in that campaign's battles whether or not Enhanced assets is on, and nowhere else. A campaign can also bring\r\n"
            "its own intro and ending movies, briefing and narration (the same section).\r\n";
    }

    // (round 600) the dump's steps, in order: each a name for the log and its work (the files it wrote)
    std::vector<std::pair<std::string, std::function<int()>>> FrontEnd::ReskinSteps()
    {
        namespace fs = std::filesystem;
        const fs::path out = files.Root() / "Reskin dump";
        std::vector<std::pair<std::string, std::function<int()>>> steps;
        auto write = [](const fs::path& path, const std::string& text) {
            std::ofstream f(path, std::ios::binary);
            f << text;
        };
        // an archive's files as they are, under "original files"; the same names an older dump left beside the PNGs
        // (before round 600) taken away, so dat and MAPS hold only what's readable
        auto original = [&](const char* archive, const char* folder) {
            return [this, out, archive, folder]() {
                const auto from = files.Resolve(archive);
                if (!from) return 0;
                std::error_code ec;
                try
                {
                    Archive a(*from);
                    for (const ArchiveEntry& e : a.Entries())
                    {
                        std::string lower = e.name;
                        for (char& c : lower) c = char(std::tolower(static_cast<unsigned char>(c)));
                        if (lower.size() > 4 && lower.compare(lower.size() - 4, 4, ".png") == 0) continue;
                        fs::remove(out / folder / e.name, ec);
                    }
                }
                catch (const std::exception&) {}
                return exporter::ExtractArchive(*from, out / "original files" / folder);
            };
        };
        steps.push_back({ "DAT\\Dat.wow's own files", original("DAT\\Dat.wow", "dat") });
        steps.push_back({ "MAPS\\MAPS.WoW's own files", original("MAPS\\MAPS.WoW", "MAPS") });
        steps.push_back({ "the model textures", [this, out] { return exporter::ExportTextures(files.Root(), out / "TEXTURES", 44, true); } });
        // every WOF and IOB as OBJ + MTL, its picture the texture pack's (found by name in TEXTURES)
        steps.push_back({ "the models as OBJ", [this, out, write] {
            const auto dat = files.Resolve("DAT\\Dat.wow");
            if (!dat) return 0;
            std::error_code ec;
            std::map<std::string, std::string> picture;     // a model's name (lower case) to its PNG, from MODELS
            for (auto it = fs::recursive_directory_iterator(out / "TEXTURES", ec); !ec && it != fs::recursive_directory_iterator(); it.increment(ec))
            {
                if (it->path().extension() != ".png") continue;
                std::string stem = it->path().stem().string();
                for (char& c : stem) c = char(std::tolower(static_cast<unsigned char>(c)));
                std::string rel = "../TEXTURES/" + fs::relative(it->path(), out / "TEXTURES", ec).generic_string();
                picture.emplace(stem, rel);
            }
            fs::create_directories(out / "MODELS", ec);
            Archive archive(*dat);
            int n = 0;
            for (size_t i = 0; i < archive.Entries().size(); i++)
            {
                const std::string& name = archive.Entries()[i].name;
                if (name.size() < 5) continue;
                std::string ext = name.substr(name.size() - 4), stem = name.substr(0, name.size() - 4);
                for (char& c : ext) c = char(std::toupper(static_cast<unsigned char>(c)));
                std::string lower = stem;
                for (char& c : lower) c = char(std::tolower(static_cast<unsigned char>(c)));
                const auto pic = picture.find(lower);
                const std::string texture = pic != picture.end() ? pic->second : std::string();   // not in the pack: unused, no picture
                std::string obj, mtl;
                try
                {
                    if (ext == ".WOF")
                    {
                        if (!ExportObj(archive.Read(i), lower + ".mtl", texture, obj, mtl)) continue;
                    }
                    else if (ext == ".IOB")
                    {
                        const IobModel m = IobModel::Load(archive.Read(i));
                        const auto mesh = BuildIobMesh(m, IsoObject::HalfWidth(m), IsoObject::OffsetY(m));
                        if (!ExportIobObj(m, mesh, lower + ".mtl", texture, obj, mtl)) continue;
                    }
                    else continue;
                }
                catch (const std::exception&) { continue; }
                write(out / "MODELS" / (lower + ".obj"), obj);
                write(out / "MODELS" / (lower + ".mtl"), mtl);
                n += 2;
            }
            return n;
        } });
        steps.push_back({ "the sounds", [this, out] { return exporter::ExportSounds(files, out); } });
        steps.push_back({ "the sprites", [this, out] {
            std::error_code ec;
            int n = 0;
            // the menus' group first (the side's main menu, F6 or F7), then the rest in the game's order: most
            // sprites are the menus', and an interface slot (5) is every group's
            std::vector<const ShadeGroup*> order;
            const int menus = res.Human() ? 0x2F6 : 0x2F7;
            for (const ShadeGroup& sg : ShadeGroups) if (sg.paletteGType == menus) order.push_back(&sg);
            for (const ShadeGroup& sg : ShadeGroups) if (sg.paletteGType != menus) order.push_back(&sg);
            for (const ShadeGroup* groupAt : order)
            {
                const ShadeGroup& group = *groupAt;
                bool loaded = false;
                for (const auto& [id, g] : res.GTypes())
                {
                    std::string file = g.file;
                    std::string lower = file;
                    for (char& c : lower) c = char(std::tolower(static_cast<unsigned char>(c)));
                    if (lower.size() < 4 || lower.compare(lower.size() - 4, 4, ".spr") != 0) continue;
                    // the first group with the slot, so each sprite is written once
                    const ShadeGroup* first = nullptr;
                    for (const ShadeGroup* sg : order)
                        for (int i = 0; i < sg->count && !first; i++) if (sg->slots[i] == g.paletteSlot) first = sg;
                    if (first != &group) continue;
                    if (!loaded) { res.LoadShadeGroup(group.paletteGType); loaded = true; }
                    const ShadeTable* shade = res.ShadeFor(id);
                    const Sprite* sprite = res.GetSprite(id);
                    if (!shade || !sprite) continue;
                    std::replace(lower.begin(), lower.end(), '\\', '/');
                    const fs::path path = out / fs::path(lower);
                    fs::create_directories(path.parent_path(), ec);
                    const std::string stem = path.stem().string();
                    const int frames = sprite->FrameCount();
                    for (int f = 0; f < frames; f++)
                    {
                        const IndexedImage* image = res.GetFrame(id, f);
                        if (!image || image->pixels.empty()) continue;
                        char name[16];
                        std::snprintf(name, sizeof name, f >= 100 ? "_frame_%03d" : "_frame_%02d", f);
                        const fs::path png = path.parent_path() / (frames > 1 ? stem + name + ".png" : stem + ".png");
                        if (fs::exists(png, ec)) continue;      // (two entries of one file: the first's colours)
                        WriteIndexedPng(png, image->pixels.data(), image->width, image->height, shade->Level(0));
                        n++;
                    }
                }
            }
            loadedGroup = -1;       // (the screen's own group loaded again as it's next drawn)
            return n;
        } });
        // each sector's land as pictures: its heights in grey (water blue), its ground types each a colour
        steps.push_back({ "the land as pictures", [this, out] {
            const auto maps = files.Resolve("MAPS\\MAPS.WoW");
            if (!maps) return 0;
            std::error_code ec;
            fs::create_directories(out / "MAPS", ec);
            Archive archive(*maps);
            int n = 0;
            for (size_t i = 0; i < archive.Entries().size(); i++)
            {
                std::string name = archive.Entries()[i].name;
                for (char& c : name) c = char(std::toupper(static_cast<unsigned char>(c)));
                if (name.size() < 5 || name.compare(name.size() - 4, 4, ".CLS") != 0) continue;
                const std::string stem = name.substr(0, name.size() - 4);
                std::vector<uint8_t> atm;
                for (size_t k = 0; k < archive.Entries().size(); k++)
                {
                    std::string other = archive.Entries()[k].name;
                    for (char& c : other) c = char(std::toupper(static_cast<unsigned char>(c)));
                    if (other == stem + ".ATM") atm = archive.Read(k);
                }
                Terrain t;
                try { t = Terrain::Load(archive.Read(i), atm); } catch (const std::exception&) { continue; }
                if (t.width <= 0 || t.height <= 0 || t.heights.size() < size_t(t.width) * size_t(t.height)) continue;
                uint32_t grey[256];
                for (int v = 0; v < 256; v++) grey[v] = uint32_t(v) << 16 | uint32_t(v) << 8 | uint32_t(v);
                grey[0] = 0x2050A0;     // water
                WriteIndexedPng(out / "MAPS" / (stem + "-heights.png"), t.heights.data(), t.width, t.height, grey, false);
                n++;
                if (!t.tiles.empty() && t.tiles.size() >= size_t(t.width - 1) * size_t(t.height - 1))
                {
                    uint32_t kinds[256];
                    static constexpr uint32_t Known[] = { 0x000000, 0x2050A0, 0x6A8F3A, 0x8C7A4E, 0x9A9A9A, 0x4E6B2E, 0xC2B280, 0x704830 };
                    for (int v = 0; v < 256; v++) kinds[v] = v < 8 ? Known[v] : uint32_t((v * 53) & 0xFF) << 16 | uint32_t((v * 97) & 0xFF) << 8 | uint32_t((v * 29) & 0xFF);
                    WriteIndexedPng(out / "MAPS" / (stem + "-ground.png"), t.tiles.data(), t.width - 1, t.height - 1, kinds, false);
                    n++;
                }
            }
            return n;
        } });
        // each palette's colours as a 16 x 16 swatch, 8 pixels a colour
        steps.push_back({ "the palettes", [this, out] {
            const auto dat = files.Resolve("DAT\\Dat.wow");
            if (!dat) return 0;
            std::error_code ec;
            fs::create_directories(out / "PALETTES", ec);
            Archive archive(*dat);
            int n = 0;
            for (size_t i = 0; i < archive.Entries().size(); i++)
            {
                std::string name = archive.Entries()[i].name;
                std::string upper = name;
                for (char& c : upper) c = char(std::toupper(static_cast<unsigned char>(c)));
                if (upper.size() < 5 || upper.compare(upper.size() - 4, 4, ".PAL") != 0) continue;
                Palette pal;
                try { pal = Palette::Load(archive.Read(i)); } catch (const std::exception&) { continue; }
                uint32_t colours[256];
                for (int c = 0; c < 256; c++) colours[c] = uint32_t(pal.colours[size_t(c)].r) << 16 | uint32_t(pal.colours[size_t(c)].g) << 8 | pal.colours[size_t(c)].b;
                std::vector<uint8_t> swatch(128 * 128);
                for (int y = 0; y < 128; y++)
                    for (int x = 0; x < 128; x++) swatch[size_t(y) * 128 + size_t(x)] = uint8_t((y / 8) * 16 + x / 8);
                WriteIndexedPng(out / "PALETTES" / (name.substr(0, name.size() - 4) + ".png"), swatch.data(), 128, 128, colours, false);
                n++;
            }
            return n;
        } });
        // the four tables as text, a record a line in the OJD editor's form, a heading for each group
        steps.push_back({ "the tables as text", [this, out, write] {
            std::error_code ec;
            fs::create_directories(out / "TABLES", ec);
            int n = 0;
            for (int k = 0; k < OjdFile::Kinds; k++)
            {
                const auto kind = OjdFile::Kind(k);
                const auto path = files.Resolve(OjdFile::FileName(kind));
                if (!path) continue;
                std::ifstream in(*path, std::ios::binary);
                const std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
                OjdFile f;
                try { f = OjdFile::Parse(kind, bytes); } catch (const std::exception&) { continue; }
                const auto groups = f.GroupsOf();
                std::string text = std::string(OjdFile::FileName(kind)) + " as text (WoW Engine's reskin dump; change it with Game Options, Data Analysis)\r\n";
                OjdFile::Group was{ OjdFile::None, -1 };
                for (size_t r = 0; r < f.records.size(); r++)
                {
                    const OjdFile::Group g = r < groups.size() ? groups[r] : OjdFile::Group{};
                    if (g.kind != was.kind || g.key != was.key)
                    {
                        char head[48];
                        std::snprintf(head, sizeof head, "\r\n[%d 0x%X]\r\n", int(g.kind), unsigned(g.key));
                        text += head;
                        was = g;
                    }
                    const OjdFile::OpInfo& info = OjdFile::Info(kind, f.records[r].op);
                    text += std::string("  ") + (info.name ? info.name : ("op " + std::to_string(f.records[r].op)).c_str());
                    const auto values = f.Values(r);
                    for (size_t v = 0; v < values.size(); v++)
                    {
                        text += v ? ", " : ": ";
                        if (v < info.fields.size() && info.fields[v].label && *info.fields[v].label) text += std::string(info.fields[v].label) + " ";
                        text += values[v];
                    }
                    text += "\r\n";
                }
                std::string stem = OjdFile::FileName(kind);
                write(out / "TABLES" / (stem.substr(0, stem.find('.')) + ".txt"), text);
                n++;
            }
            write(out / "README-RESKIN.txt", Readme);
            return n + 1;
        } });
        return steps;
    }

    void FrontEnd::ShowReskinProgress(int done, int steps)
    {
        auto m = NewMenu(CmdColourDump);
        m->AddHeadingText(res.String(enginetext::CoDump));
        m->AddTextBlock(m->WrapBlock(enginetext::FillText(res.String(enginetext::CoDumping), std::to_string(done) + " / " + std::to_string(steps))));
        m->AddBottomButton(CmdColourDumpStop, 0x446);  // (round 600, the owner: "add a cancel button at the bottom"; it also centres the page) "Cancel"
        Show(std::move(m));
    }

    // (round 600) the dump's next step, a step an update after its page has been drawn; the answer once they're done
    void FrontEnd::ReskinStepUpdate()
    {
        if (reskinStep < 0) return;
        if (!screen || screen->Id() != CmdColourDump) { reskinStep = -1; return; }   // (left by Escape: stopped, as Cancel)
        auto steps = ReskinSteps();
        if (reskinStep < int(steps.size()))
        {
            auto& [what, run] = steps[size_t(reskinStep)];
            try { const int n = run(); reskinFiles += n; SDL_Log("Reskin dump: %s, %d files", what.c_str(), n); }
            catch (const std::exception& e) { SDL_Log("Reskin dump: %s failed (%s)", what.c_str(), e.what()); }
            reskinStep++;
            if (reskinStep < int(steps.size())) { ShowReskinProgress(reskinStep, int(steps.size())); return; }
        }
        SDL_Log("Reskin dump: %d files in %s", reskinFiles, (files.Root() / "Reskin dump").string().c_str());
        reskinStep = -1;
        auto m = NewMenu(CmdColourDump);
        m->AddHeadingText(res.String(enginetext::CoDump));
        // (the folder by its name in the game's folder: a whole path is wider than the screen)
        m->AddTextBlock(m->WrapBlock(enginetext::FillText(res.String(enginetext::CoDumped), "\"Reskin dump\"") + " (" + std::to_string(reskinFiles) + ")"));
        m->AddBottomButton(CmdColourModels, 0x40F);
        Show(std::move(m));
    }

    int FrontEnd::DumpForReskin(std::string& where)
    {
        where = (files.Root() / "Reskin dump").string();
        std::error_code ec;
        std::filesystem::create_directories(files.Root() / "Reskin dump", ec);
        int total = 0;
        for (auto& [what, run] : ReskinSteps())
        {
            try { const int n = run(); total += n; SDL_Log("Reskin dump: %s, %d files", what.c_str(), n); }
            catch (const std::exception& e) { SDL_Log("Reskin dump: %s failed (%s)", what.c_str(), e.what()); }
        }
        SDL_Log("Reskin dump: %d files in %s", total, where.c_str());
        return total;
    }
}
