// MODERN (round 597, V034-PLAN 7.9, the owner: "re-encode everything ... to ensure that the filesize of the overall
// installation is smaller than the original files"; the music as FLAC, "then we can just update _inmm.dll for the
// vanilla build to run the FLAC music"): a FLAC encoder for the ripped CD music, lossless, so the 16-bit tracks
// come back sample for sample. Blocks of 4096, each channel the best of the fixed predictors (orders 0-4), a linear
// predictor of order 8 or 12 (14-bit coefficients) or verbatim, its residual Rice coded in the partitioning that
// packs it smallest, stereo stored as left/right, left/side, right/side or mid/side, whichever is smallest (on the
// game's music as small as ffmpeg's own FLAC, within a percent). No MD5 in STREAMINFO (zero: "not worked
// out", which every decoder takes). About half a WAV's size on the game's music. dr_flac (third_party) reads it
// back, which Verify does before a WAV is ever replaced.
#pragma once
#include <cstdint>
#include <span>
#include <vector>

namespace wow::flac
{
    // interleaved 16-bit samples, 1 or 2 channels
    std::vector<uint8_t> Encode(std::span<const int16_t> samples, int channels, int rate);

    // true when the FLAC decodes (by dr_flac) to exactly these samples, channels and rate
    bool Verify(std::span<const uint8_t> flacFile, std::span<const int16_t> samples, int channels, int rate);

    // a 16-bit PCM WAV's samples, channels and rate (nothing for anything else); for the music's own WAVs
    bool ReadPcmWav(std::span<const uint8_t> wav, std::vector<int16_t>& samples, int& channels, int& rate);
}
