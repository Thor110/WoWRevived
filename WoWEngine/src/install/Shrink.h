// MODERN (round 597, V034-PLAN 7.9, the owner: "automate the process during installtion to extract and re-encode
// everything ... to ensure that the filesize of the overall installation is smaller than the original files"; the
// music as FLAC, "then we can just update _inmm.dll for the vanilla build to run the FLAC music") The install made
// smaller, nothing lost:
//   - archives ([Install] "Smaller archives", on): DAT\Dat.wow and MAPS\MAPS.WoW written again by core/Repack (the
//     sprites' runs tighter, the same entries stored once), each checked entry by entry, put in place only when it
//     saves at least 64 KB (Dat.wow about 2.5 MB of 25; MAPS.WoW next to nothing, so left alone); both executables
//     read them as before
//   - music ([Install] "Music as FLAC", on): each ripped track (Music-Human, Music-Martian: NN TrackNN.wav) encoded
//     as FLAC by core/Flac (about half the size, lossless), decoded again and compared sample for sample, and only
//     then the WAV taken away; WoW Engine plays FLAC, and WoWRevived's _inmm.dll does for the original game since
//     this round. The playlist is written again for the new names.
// The installer does it at the end of an install, by the two settings; the launcher's Options, Tidy or shrink the
// install, does it for an install already there. Each file is written beside the old and swapped in only when it's
// checked, so stopping half way leaves every file whole.
#pragma once
#include "install/Installer.h"

#include <cstdint>
#include <filesystem>
#include <span>
#include <string>
#include <vector>

namespace wow::install
{
    struct ShrinkOptions
    {
        bool archives = true;
        bool music = true;
    };

    struct ShrinkResult
    {
        std::vector<std::string> lines;     // what was done to each file, or why not
        uint64_t saved = 0;                 // bytes
        bool failed = false;                // some file couldn't be checked (left as it was)
    };

    // the two settings from the install's WoWRevived.ini
    ShrinkOptions ShrinkSettings(const std::filesystem::path& target);

    // progress may throw to stop (between files)
    ShrinkResult Shrink(const std::filesystem::path& target, const ShrinkOptions& options, const Progress& progress);

    // (round 598) samples written as a FLAC beside `out` (.flac.new), checked by decoding it before and after it's
    // written, then renamed to `out`; false (and nothing left behind) with why when it isn't right. The rip writes
    // the music this way straight from the disc, and Shrink each WAV it finds.
    bool WriteCheckedFlac(const std::filesystem::path& out, std::span<const int16_t> samples, int channels, int rate, std::string& why);

    // (round 598) what's left to make smaller: Dat.wow not packed by Shrink yet (its size kept as [Install] "Packed
    // Dat.wow" when it was), the music's WAVs still there; the launcher offers only what's left
    struct ShrinkLeft
    {
        bool archives = false;
        int wavs = 0;
    };
    ShrinkLeft LeftToShrink(const std::filesystem::path& target);

    // a track's file in a music folder: NN TrackNN.flac where it's there, else the .wav (round 597)
    std::filesystem::path TrackFile(const std::filesystem::path& folder, int track);
}
