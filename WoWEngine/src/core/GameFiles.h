// Finding the original game files on disk.
//
// The game was written for Windows, where file names are case-insensitive, and the files on the discs use a mix of
// cases (DAT\Dat.wow, MAPS\MAPS.WoW, Human.cd, MARTIAN.cd). Linux and most macOS setups are case-sensitive, so every
// game path goes through Resolve(), which matches each part of the path without regard to case.
#pragma once
#include <algorithm>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace wow
{
    class GameFiles
    {
    public:
        explicit GameFiles(std::filesystem::path root) : root(std::move(root)) {}

        const std::filesystem::path& Root() const { return root; }

        // MODERN (docs/MODERN.md "Files"): another folder whose DAT and MAPS files are used before the game's own:
        // the engine's folder, where its loose files (the fixed and enhanced ones, the backgrounds made for each
        // view size, the wider war map) are shipped. Only paths that begin DAT or MAPS look there, and (update 247) SFX and VOX.
        void AddOverlay(std::filesystem::path folder) { overlays.push_back(std::move(folder)); }
        // (round 366, the Mods menu) an overlay looked in before every other (a mod; the first mod first)
        void AddOverlayFirst(std::filesystem::path folder, size_t at = 0) { overlays.insert(overlays.begin() + std::ptrdiff_t(std::min(at, overlays.size())), std::move(folder)); }
        const std::vector<std::filesystem::path>& Overlays() const { return overlays; }

        // A game path such as "DAT\\Dat.wow" (either slash) to the real file, or nothing if it doesn't exist.
        std::optional<std::filesystem::path> Resolve(std::string_view gamePath) const;
        // Every real path the game path has: the overlays' (for DAT and MAPS paths), then the game folder's
        std::vector<std::filesystem::path> ResolveAll(std::string_view gamePath) const;
        // A path in a folder, each part matched without regard to case (any folder, not only the game's)
        static std::optional<std::filesystem::path> ResolveIn(const std::filesystem::path& folder, std::string_view gamePath);

        // The files the engine can't start without that are missing from Root().
        std::vector<std::string> Missing() const;
        bool IsComplete() const { return Missing().empty(); }

        // Every file that must be present for a complete install (shared with the installer).
        static const std::vector<std::string>& RequiredFiles();

        // Looks for a complete install in the usual places: the folder given on the command line, the working
        // folder, the folder the engine lives in and a "game" folder next to it.
        static std::optional<GameFiles> Locate(const std::vector<std::filesystem::path>& candidates);

    private:
        std::filesystem::path root;
        std::vector<std::filesystem::path> overlays;
        static bool Overlaid(const std::string& firstPart);
    };
}
