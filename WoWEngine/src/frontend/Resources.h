// Everything the front end draws with: the graphics table from OBJ.ojd, the strings from TEXT.ojd, the shade
// tables of the current palette group, and caches of the sprites and fonts the table points at.
// Missing files are reported once and then drawn as nothing, so one bad file doesn't stop the menus from working.
#pragma once
#include "core/Font.h"
#include "core/ObjOjd.h"
#include "core/ShadeTable.h"
#include "core/Sprite.h"
#include "core/TextOjd.h"
#include "core/Vfs.h"

#include <cctype>
#include <map>
#include <memory>
#include <set>
#include <optional>
#include <vector>
#include <string>
#include <utility>

namespace wow
{
    class Resources
    {
    public:
        // Throws if obj.ojd or Text.OJD can't be read.
        Resources(Vfs& vfs, bool human);

        bool Human() const { return human; }
        // (update 293) the other side's game: its strings and graphics entries read again and every sprite, frame,
        // font and picture let go (kept, as Enhanced assets toggled keeps them), read again as they're next used;
        // the shade tables are the caller's to load again (LoadShadeGroup)
        void SetHuman(bool h);
        const TextTable& Text() const { return text; }
        // (MODERN: one of the engine's own strings that the install's TEXT.ojd doesn't have is its built-in English)
        const std::string& String(int id) const;

        const GType* FindGType(int id) const;
        const Sprite* GetSprite(int gtype);
        const IndexedImage* GetFrame(int gtype, int frame = 0);
        // (round 369, docs/MULTIVERSE.md) pictures made by the engine in place of entries' frames (a Multiverse
        // earth's war map: the map, its sector map, the mini-map and its sectors, CHI), given before all else; and
        // strings in place of the game's (its sectors' names). Each call replaces the last set; empty for none.
        void SetGenerated(std::map<std::pair<int, int>, IndexedImage> pictures);
        void SetStringOverrides(std::map<int, std::string> strings) { stringOverrides = std::move(strings); }
        // (round 489, docs/MODERN.md "Texts") the texts changed by the mods' texts.txt and the battle map editor's
        // Texts, over everything else; GameString is a text without them (what Put back returns to)
        void SetTextEdits(std::map<int, std::string> edits) { textEdits = std::move(edits); }
        const std::string& GameString(int id) const;
        // (round 415, a sweep found) the language of the engine's own words where TEXT.ojd hasn't them (a string added
        // in an update the launcher hasn't merged into TEXT.ojd yet): the install's ([WoW Engine] "Language"), not English
        void SetEngineLanguage(int language) { engineLanguage = language; }
        int EngineLanguage() const { return engineLanguage; }
        // The view size (docs/MODERN.md "Resolution"). A sprite that has a copy made for the size, in
        // dat\extra\<width>x<height>\ beside the game's files (WoWRevived's menu backgrounds: humanbd, martbd,
        // legal1, legal2), is read from there. Changing it lets go of the sprites that were, or now are, such copies.
        void SetViewSize(int width, int height);
        // Files read in place of the game's own, by name without its folder (lower case) to a game path: the war
        // map's wider pictures for a view wider than the original's (WarMap::SetViewSize). Replaces the last set.
        void SetFileOverrides(std::map<std::string, std::string> files);
        bool HasFile(const std::string& gamePath) { return vfs.Exists(gamePath); }
        // MODERN ("Enhanced assets"): WoWRevived's enhanced interface sprites, dat\extra\HD\<name>, are read in
        // place of the game's of the same names. Taken at once: the sprites whose file changes are read again on
        // their next use (Refresh), the others are kept. AllowEnhancedAssets(false) (--no-loose) keeps it off.
        void SetEnhancedAssets(bool on);
        // (round 366) a mod on: its sprite pictures (PNG overrides) used whether or not Enhanced assets is
        void SetModsActive(bool on) { mods = on; }
        // goes up each time frames or sprites are let go (Enhanced assets toggled, another file for an entry): what
        // keeps a frame's pointer gets it again when this changes, to draw the new one (the old stays valid)
        int Generation() const { return generation; }
        void AllowEnhancedAssets(bool allowed) { enhancedAllowed = allowed; if (!allowed) SetEnhancedAssets(false); }
        bool EnhancedAssets() const { return enhanced; }
        const std::map<int, GType>& GTypes() const { return gtypes; }
        const Font* GetFont(int gtype);
        // MODERN (docs/OVERRIDE.md): a sprite frame's PNG in full colour (0xAARRGGBB), when an override is found for
        // it (with Enhanced assets on): <the sprite's file without .spr>_frame_NN.png for a sprite of several
        // frames, <name>.png for one of one, as WoWViewer exports them. GetFrame then gives that picture matched
        // to the sprite's colour table (level 0), for the drawing that goes through the tables.
        struct ColourImage { int width = 0, height = 0; std::vector<uint32_t> rgba; };
        const ColourImage* GetColourFrame(int gtype, int frame);
        // (round 512, V034-PLAN.md 2.20) a type's made icon (core/MadeIcon.h): Icons/Made/<the Build List sprite's
        // file>_type_NNNN.png, 48 x 48, read once; nothing with [Modern] "Made icons" off or none made for it
        const ColourImage* MadeIcon(int type, bool always = false);     // always: whatever the setting
        void SetMadeIcons(bool on) { madeIconsOn = on; }
        void ForgetMadeIcons() { madeIcons.clear(); }
        bool MadeIconsOn() const { return madeIconsOn; }
        std::string BuildListStem();          // "hu-cnt48" or "ma-cnt48": the side's Build List sprite's file name
        // A graphics entry's file as it is (class 6 entries are raw 8-bit images, like the route arrows' 256 x 64)
        const std::vector<uint8_t>* GetRaw(int gtype);
        // The first frame of a sprite file named outright rather than through the graphics table (the mini battle
        // maps, maps\hmin%02d.spr / mmin%02d.spr, 0x4A1F90), nothing if it can't be read
        const IndexedImage* GetFileImage(const std::string& file, int frame = 0);
        // A game file by its game path (dat\..., maps\...), loose or from the archives
        std::optional<std::vector<uint8_t>> LoadFile(const std::string& path)
        {
            if (!generatedFiles.empty())
            {
                std::string key = path;
                for (char& c : key) c = char(std::tolower(static_cast<unsigned char>(c)));
                if (auto g = generatedFiles.find(key); g != generatedFiles.end()) return g->second;
            }
            // (round 606) a file the engine makes (the railway station's IOBs), unless the game or a mod has one
            if (auto loaded = vfs.Load(path)) return loaded;
            std::string key = path;
            for (char& c : key) c = char(std::tolower(static_cast<unsigned char>(c)));
            return MadeFile(key);
        }
        // (round 372) a file made by the engine in place of a game path's (a Multiverse battle map's CLS and ATM), by its
        // game path in lower case; ClearGeneratedFiles forgets them all
        void SetGeneratedFile(std::string path, std::vector<uint8_t> bytes)
        {
            for (char& c : path) c = char(std::tolower(static_cast<unsigned char>(c)));
            generatedFiles[path] = std::move(bytes);
        }
        void ClearGeneratedFiles() { generatedFiles.clear(); generatedImages.clear(); }
        // (round 373) a picture made by the engine in place of a file's first frame (a made battle map's mini-map)
        void SetGeneratedImage(std::string path, IndexedImage image)
        {
            for (char& c : path) c = char(std::tolower(static_cast<unsigned char>(c)));
            generatedImages[path] = std::move(image);
        }
        // Loads a palette group's shade tables into their slots, as LoadShadeTables does (see ShadeGroups.h).
        void LoadShadeGroup(int paletteGType);
        // (round 501) one more table, dat\<file>.SHH, into a slot the loaded group leaves empty (a themed editor's
        // borrowed picture); dropped with the group at the next LoadShadeGroup
        void LoadExtraShade(int slot, const std::string& file);
        const ShadeTable* GetShade(int slot) const;
        const ShadeTable* ShadeFor(int gtype) const;

    private:
        void Missing(const std::string& what);
        void AddMadeGTypes();
        std::optional<std::vector<uint8_t>> MadeFile(const std::string& key);
        std::map<std::string, std::vector<uint8_t>> madeFiles;

        Vfs& vfs;
        bool human;
        TextTable text;
        std::map<int, GType> gtypes;
        std::map<int, std::unique_ptr<Sprite>> sprites;
        std::map<std::string, std::string> overrides;
        std::map<int, std::string> readFrom;   // each graphics entry's file as it was read
        bool madeIconsOn = false;
        std::map<std::pair<std::string, int>, ColourImage> madeIcons;    // (an empty one: looked for, none)
        std::string FileFor(const GType& g);
        void Refresh();                        // lets go of every entry whose file would now be another
        std::string sizeFolder;              // "dat\\extra\\800x600\\", empty until a size is set
        bool enhanced = false;      // MODERN: dat\extra\HD\ looked in first
        bool mods = false;          // (round 366) a mod is on
        bool enhancedAllowed = true;
        std::map<std::pair<int, int>, IndexedImage> frames;
        std::map<std::pair<int, int>, IndexedImage> generated;      // (round 369) SetGenerated's
        std::vector<std::map<std::pair<int, int>, IndexedImage>> retiredGenerated;
        std::map<int, std::string> stringOverrides;
        std::map<int, std::string> textEdits;
        int engineLanguage = 0;      // enginetext::Language
        std::map<std::string, std::vector<uint8_t>> generatedFiles;     // (round 372)
        std::map<std::string, IndexedImage> generatedImages;            // (round 373)
        std::map<std::pair<int, int>, ColourImage> colourFrames;   // MODERN: the PNG overrides found
        std::set<std::pair<int, int>> pngChecked;                  // frames already looked for
        void ApplyPngOverride(int id, int frame, IndexedImage& image);
        // MODERN (update 259): what is let go isn't freed but kept here, as a frame or sprite handed out may still
        // be held (the war map's map pictures): Enhanced assets toggled while playing freed them under it and
        // the war map's next draw read freed memory (a tester's crash). A few MB a toggle.
        std::vector<decltype(frames)::node_type> retiredFrames;
        std::vector<decltype(colourFrames)::node_type> retiredColourFrames;
        std::vector<std::unique_ptr<Sprite>> retiredSprites;
        std::vector<std::unique_ptr<Font>> retiredFonts;
        std::vector<std::optional<IndexedImage>> retiredFileImages;
        std::vector<std::optional<std::vector<uint8_t>>> retiredRaws;
        int generation = 0;
        void Retire(int id);                    // one entry's sprite, raw data and frames
        void RetireFrames();                    // every frame
        std::map<int, std::unique_ptr<Font>> fonts;
        std::map<int, std::optional<std::vector<uint8_t>>> raws;
        std::map<std::string, std::optional<IndexedImage>> fileImages;
        std::map<int, std::unique_ptr<ShadeTable>> shades; // by slot
        std::set<std::string> reported;
    };
}
