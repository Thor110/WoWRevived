// (round 430, TASKLIST C0i, the owner: WoWRevived's HD movies as one zip a region, downloaded and unpacked by the
// launcher) a .zip read the way the zip format lays it out: the end of central directory record (and its Zip64 form,
// for archives past 4 GB), the central directory's entries, each entry's local header and its data, stored or
// deflated (core/Png's InflateRaw), checked against its CRC-32. Only what's needed to take files out of a zip;
// nothing is written.
#pragma once
#include <cstdint>
#include <filesystem>
#include <functional>
#include <string>
#include <vector>

namespace wow::zip
{
    struct Entry
    {
        std::string name;               // as stored: '/' between folders
        uint16_t method = 0;            // 0 stored, 8 deflated
        uint32_t crc = 0;
        uint64_t packed = 0, size = 0;
        uint64_t localHeader = 0;       // where its local header starts
        bool Folder() const { return !name.empty() && name.back() == '/'; }
    };

    // The archive's entries. Throws FormatError if it isn't a zip it can read.
    std::vector<Entry> List(const std::filesystem::path& archive);

    // A name safe to put under a folder: no absolute path, no "..", no drive letter, '\' read as '/'; "" if it isn't
    std::string SafeName(const std::string& name);

    // Each entry kept by keep (given its safe name) written under folder, its CRC checked; progress has the bytes done
    // and the total; returns how many files were written. Throws FormatError or std::runtime_error on a fault.
    size_t Extract(const std::filesystem::path& archive, const std::filesystem::path& folder,
                   const std::function<bool(const std::string&)>& keep,
                   const std::function<void(uint64_t, uint64_t)>& progress = {});

    uint32_t Crc32(const uint8_t* data, size_t size, uint32_t crc = 0);
}
