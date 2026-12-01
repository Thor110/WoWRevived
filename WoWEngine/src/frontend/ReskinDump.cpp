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
#include "frontend/FrontEnd.h"

#include <algorithm>
#include <fstream>

#include <SDL3/SDL_log.h>

#include "core/Bmp.h"
#include "core/EngineText.h"
#include "core/Export.h"
#include "core/ShadeGroups.h"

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
            "  dat\\        every file of DAT\\Dat.wow, and each sprite's frames as PNG (README-OVERRIDE.txt): a PNG\r\n"
            "              changed and put in the game's DAT folder, or the engine's dat folder, replaces that frame\r\n"
            "              (Enhanced assets on). The PNGs' colours are the first screen's that uses them; the menus'\r\n"
            "              are exact, a few pictures drawn on other screens may look off here but are read back the same.\r\n"
            "  MAPS\\       every file of MAPS\\MAPS.WoW: each sector's land (LAND<nn>.CLS heights, .ATM ground), the\r\n"
            "              mini maps. A loose file in the game's MAPS folder is used in place of the archive's.\r\n"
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

    int FrontEnd::DumpForReskin(std::string& where)
    {
        namespace fs = std::filesystem;
        const fs::path out = files.Root() / "Reskin dump";
        where = out.string();
        std::error_code ec;
        fs::create_directories(out, ec);
        int total = 0;
        auto step = [&](const char* what, const std::function<int()>& f) {
            try { const int n = f(); total += n; SDL_Log("Reskin dump: %s, %d files", what, n); }
            catch (const std::exception& e) { SDL_Log("Reskin dump: %s failed (%s)", what, e.what()); }
        };
        if (auto dat = files.Resolve("DAT\\Dat.wow")) step("DAT\\Dat.wow", [&] { return exporter::ExtractArchive(*dat, out / "dat"); });
        if (auto maps = files.Resolve("MAPS\\MAPS.WoW")) step("MAPS\\MAPS.WoW", [&] { return exporter::ExtractArchive(*maps, out / "MAPS"); });
        step("the model textures", [&] { return exporter::ExportTextures(files.Root(), out / "TEXTURES", 44, true); });
        step("the sounds", [&] { return exporter::ExportSounds(files, out); });
        // the sprites' frames, as the overrides name them: each through the first palette group that fills its slot
        step("the sprites", [&] {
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
        });
        {
            std::ofstream readme(out / "README-RESKIN.txt", std::ios::binary);
            readme << Readme;
        }
        SDL_Log("Reskin dump: %d files in %s", total, where.c_str());
        return total;
    }
}
