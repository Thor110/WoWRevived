// Sets up a game folder from the two original discs (or their images):
//   1. works out which disc is which: the Human disc has Human.cd, the Martian disc MARTIAN.CD, and the
//      language comes from ENGLISH.CD / FRENCH.CD / GERMAN.CD / ITALIAN.CD / SPANISH.CD
//   2. copies the game files, leaving out everything WoWLauncher's clean-up deletes (the setup program, DirectX,
//      the side markers Human.cd and MARTIAN.CD...); the movies go to FMV (TITLE, RAGELOGO) and each disc's own
//      INTRO, VICTORY and DEFEAT to FMV-Human or FMV-Martian. The discs can come in either order: where both have a file, the Human
//      disc's copy wins (the Human disc always overwrites, the Martian disc never does)
//   3. rips the music (tracks 2-5 of each disc) to the folders the _inmm wrapper reads, named after the disc:
//      the Human disc's to Music-Human\NN TrackNN.wav, the Martian disc's to Music-Martian\NN TrackNN.wav
//   4. writes the language into WoWRevived.ini, [WoW Engine] "Language" (no side marker: WoWLauncher runs WoWEngine with --human or --martian)
//   5. (round 619) puts right the original's own mistakes in its battle maps, in MAPS\MAPS.WoW (core/MapRepairs)
//   6. checks that every file the engine needs is there
#pragma once
#include "install/Disc.h"

#include <filesystem>
#include <functional>
#include <string>
#include <vector>

namespace wow::install
{
    enum class Side { Unknown, Human, Martian };

    struct DiscInfo
    {
        Side side = Side::Unknown;
        std::string language; // "English", ... or empty
    };

    DiscInfo Identify(Disc& disc);

    struct InstallOptions
    {
        std::filesystem::path target;
        bool music = true;
    };

    // message and overall progress (0-1)
    using Progress = std::function<void(const std::string& message, double fraction)>;

    struct InstallResult
    {
        std::vector<std::string> warnings;  // things that didn't stop the install (no music on an .iso, ...)
        std::vector<std::string> missing;   // files the engine needs that still aren't there
        bool humanDisc = false, martianDisc = false; // which discs were copied
        bool musicMissing = false;                   // some or all of the music couldn't be ripped
        std::vector<std::string> changed;            // (round 422) files a disc of another language's release replaced
        std::vector<std::string> repaired;           // (round 619, core/MapRepairs.h) the original's maps put right
    };

    // Throws std::runtime_error on a failure that stops the install (can't write the target folder, ...).
    InstallResult Install(const std::vector<Disc*>& discs, const InstallOptions& options, const Progress& progress);

    // The same in two steps, for one drive and the discs swapped by hand: CopyDisc for each disc as it is
    // inserted (in any order), then Finish.
    void CopyDisc(Disc& disc, const InstallOptions& options, const Progress& progress, InstallResult& result);
    void Finish(const InstallOptions& options, InstallResult& result);
    // (round 619, core/MapRepairs.h) the original's own mistakes in its battle maps put right in the game folder's
    // MAPS\MAPS.WoW, so the original game draws them right too (sector 8's railway fork); Finish does it, and
    // wowinstall-cli --repair-maps for a folder installed before. A map already right is left as it is.
    void RepairMaps(const std::filesystem::path& target, InstallResult& result);
    // (round 622, core/LargerMinimaps) the original game's Larger Minimaps: MAPS\MAPS.WoW's mini-maps swapped for
    // the larger ones in MAPS\extra\larger (made from the regular loose ones when missing), or back again; a line
    // saying what was done (empty when nothing was). WoW Engine reads the loose regular ones and is never affected.
    std::string SetLargerMinimaps(const std::filesystem::path& target, bool larger);

    // WoWRevived's updated text (docs/MODERN.md "The game's text"): the folder that holds TEXT-EN.ojd, TEXT-FR.ojd,
    // TEXT-DE.ojd, TEXT-IT.ojd and TEXT-ES.ojd, set once by the program (WoWLauncher: its "resources" folder).
    // Finish then copies the one for the install's language ([WoW Engine] "Language" in the ini, which the
    // discs' language marker gave) in as the game's TEXT.ojd. CopyLanguageText does the same for an install
    // that is already there. True if the game's TEXT.ojd is now that file.
    // removeAfter: once the install's file has been copied in, the five files are deleted and the folder with them
    // if it is then empty (a release's "resources"; never the source's).
    void SetTextFolder(std::filesystem::path folder, bool removeAfter = false);
    bool CopyLanguageText(const std::filesystem::path& target);
    // (update 265) the playlist (HumanMartianPlaylist.m3u8, written fresh since round 558) and, for an English install,
    // the English manual from the same folder into the main folder; Finish does it, and so must anything calling
    // CopyLanguageText first
    void CopyExtras(const std::filesystem::path& target);
    void WritePlaylist(const std::filesystem::path& target);     // (round 558) the playlist alone
    // MODERN (update 248, docs/MODERN.md "The documented WoWRevived.ini"): every setting the engine reads, with its
    // description and default (core/SettingsTable.h), added to the install's WoWRevived.ini where it isn't documented
    // yet; values already set are kept, and nothing is added twice. True if the file was written.
    bool DocumentSettings(const std::filesystem::path& target);
    // (round 399) one setting of the install's WoWRevived.ini, read (fallback when it isn't there) and written: the
    // launcher's own options (its Options pages)
    std::string ReadSetting(const std::filesystem::path& target, const std::string& section, const std::string& name, const std::string& fallback);
    bool WriteSetting(const std::filesystem::path& target, const std::string& section, const std::string& name, const std::string& value);
    // (round 381, the owner) the release's WoWInstaller shortcut (WoWInstaller.cmd / .command / .sh: it starts
    // WoWLauncher) taken away from `folder` once the game is installed, as its job is done
    void RemoveInstallerShortcut(const std::filesystem::path& folder);
    // The music folder a disc's tracks go to: named after the disc (see 3. above).
    const char* MusicFolder(Side discSide);

    // Files and folders on the discs that aren't copied (the same list WoWLauncher removes).
    bool Skipped(const std::string& discPath);
}
