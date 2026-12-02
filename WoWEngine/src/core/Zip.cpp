// (round 430) see Zip.h
#include "core/Zip.h"
#include "core/Png.h"
#include "core/Bytes.h"     // FormatError

#include <algorithm>
#include <array>
#include <fstream>
#include <stdexcept>

namespace fs = std::filesystem;

namespace wow::zip
{
    namespace
    {
        uint64_t Le(const uint8_t* p, int bytes)
        {
            uint64_t v = 0;
            for (int i = bytes - 1; i >= 0; i--) v = (v << 8) | p[i];
            return v;
        }

        std::vector<uint8_t> ReadAt(std::ifstream& in, uint64_t at, size_t size)
        {
            std::vector<uint8_t> b(size);
            in.clear();
            in.seekg(std::streamoff(at));
            in.read(reinterpret_cast<char*>(b.data()), std::streamsize(size));
            if (size_t(in.gcount()) != size) throw FormatError("zip: runs past its end");
            return b;
        }

        const std::array<uint32_t, 256>& Table()
        {
            static const std::array<uint32_t, 256> t = [] {
                std::array<uint32_t, 256> a{};
                for (uint32_t i = 0; i < 256; i++)
                {
                    uint32_t c = i;
                    for (int k = 0; k < 8; k++) c = c & 1 ? 0xEDB88320u ^ (c >> 1) : c >> 1;
                    a[i] = c;
                }
                return a;
            }();
            return t;
        }
    }

    uint32_t Crc32(const uint8_t* data, size_t size, uint32_t crc)
    {
        const auto& t = Table();
        crc = ~crc;
        for (size_t i = 0; i < size; i++) crc = t[(crc ^ data[i]) & 0xFF] ^ (crc >> 8);
        return ~crc;
    }

    std::vector<Entry> List(const fs::path& archive)
    {
        std::ifstream in(archive, std::ios::binary);
        if (!in) throw FormatError("zip: can't open it");
        in.seekg(0, std::ios::end);
        const uint64_t length = uint64_t(in.tellg());
        if (length < 22) throw FormatError("zip: too short");
        // the end of central directory record: within the last 64 KB and 22 bytes (its comment's room)
        const uint64_t tail = std::min<uint64_t>(length, 65557);
        const std::vector<uint8_t> end = ReadAt(in, length - tail, size_t(tail));
        size_t eocd = std::string::npos;
        for (size_t i = end.size() - 22 + 1; i-- > 0;)
            if (Le(&end[i], 4) == 0x06054B50) { eocd = i; break; }
        if (eocd == std::string::npos) throw FormatError("zip: no end of central directory");
        uint64_t count = Le(&end[eocd + 10], 2), dirSize = Le(&end[eocd + 12], 4), dirAt = Le(&end[eocd + 16], 4);
        // Zip64: the locator just before it gives the Zip64 record, with the counts and offsets past 4 GB
        if (eocd >= 20 && Le(&end[eocd - 20], 4) == 0x07064B50)
        {
            const uint64_t at = Le(&end[eocd - 20 + 8], 8);
            const std::vector<uint8_t> z = ReadAt(in, at, 56);
            if (Le(&z[0], 4) != 0x06064B50) throw FormatError("zip: a bad Zip64 record");
            count = Le(&z[32], 8);
            dirSize = Le(&z[40], 8);
            dirAt = Le(&z[48], 8);
        }
        if (dirAt + dirSize > length) throw FormatError("zip: its directory runs past its end");
        const std::vector<uint8_t> dir = ReadAt(in, dirAt, size_t(dirSize));
        std::vector<Entry> out;
        size_t p = 0;
        for (uint64_t n = 0; n < count; n++)
        {
            if (p + 46 > dir.size() || Le(&dir[p], 4) != 0x02014B50) throw FormatError("zip: a bad directory entry");
            Entry e;
            e.method = uint16_t(Le(&dir[p + 10], 2));
            e.crc = uint32_t(Le(&dir[p + 16], 4));
            e.packed = Le(&dir[p + 20], 4);
            e.size = Le(&dir[p + 24], 4);
            const size_t nameLen = size_t(Le(&dir[p + 28], 2)), extraLen = size_t(Le(&dir[p + 30], 2)), commentLen = size_t(Le(&dir[p + 32], 2));
            e.localHeader = Le(&dir[p + 42], 4);
            if (p + 46 + nameLen + extraLen + commentLen > dir.size()) throw FormatError("zip: a bad directory entry");
            e.name.assign(reinterpret_cast<const char*>(&dir[p + 46]), nameLen);
            // the Zip64 extra field: the sizes and the offset that didn't fit in 32 bits, in that order
            for (size_t x = p + 46 + nameLen; x + 4 <= p + 46 + nameLen + extraLen;)
            {
                const uint16_t id = uint16_t(Le(&dir[x], 2)), len = uint16_t(Le(&dir[x + 2], 2));
                if (id == 0x0001)
                {
                    size_t q = x + 4;
                    if (e.size == 0xFFFFFFFF && q + 8 <= x + 4 + len) { e.size = Le(&dir[q], 8); q += 8; }
                    if (e.packed == 0xFFFFFFFF && q + 8 <= x + 4 + len) { e.packed = Le(&dir[q], 8); q += 8; }
                    if (e.localHeader == 0xFFFFFFFF && q + 8 <= x + 4 + len) { e.localHeader = Le(&dir[q], 8); q += 8; }
                }
                x += 4 + len;
            }
            out.push_back(std::move(e));
            p += 46 + nameLen + extraLen + commentLen;
        }
        return out;
    }

    std::string SafeName(const std::string& name)
    {
        std::string n = name;
        std::replace(n.begin(), n.end(), '\\', '/');
        if (n.empty() || n[0] == '/' || (n.size() > 1 && n[1] == ':')) return {};
        size_t start = 0;
        while (start <= n.size())
        {
            const size_t end = std::min(n.find('/', start), n.size());
            const std::string part = n.substr(start, end - start);
            if (part == "..") return {};
            start = end + 1;
        }
        return n;
    }

    size_t Extract(const fs::path& archive, const fs::path& folder, const std::function<bool(const std::string&)>& keep,
                   const std::function<void(uint64_t, uint64_t)>& progress)
    {
        const std::vector<Entry> entries = List(archive);
        uint64_t total = 0, done = 0;
        for (const Entry& e : entries) if (!e.Folder() && keep(SafeName(e.name))) total += e.size;
        std::ifstream in(archive, std::ios::binary);
        size_t written = 0;
        for (const Entry& e : entries)
        {
            const std::string name = SafeName(e.name);
            if (name.empty() || e.Folder() || !keep(name)) continue;
            if (e.method != 0 && e.method != 8) throw FormatError("zip: " + name + " is packed a way this can't read");
            const std::vector<uint8_t> local = ReadAt(in, e.localHeader, 30);
            if (Le(&local[0], 4) != 0x04034B50) throw FormatError("zip: a bad local header for " + name);
            const uint64_t dataAt = e.localHeader + 30 + Le(&local[26], 2) + Le(&local[28], 2);
            const fs::path out = folder / fs::path(std::u8string(name.begin(), name.end()));
            std::error_code ec;
            fs::create_directories(out.parent_path(), ec);
            // written beside its place and moved in once whole and checked, so a fault never leaves half a file
            fs::path fresh = out;
            fresh += ".part";
            uint32_t crc = 0;
            {
                std::ofstream o(fresh, std::ios::binary | std::ios::trunc);
                if (!o) throw std::runtime_error("can't write " + name);
                if (e.method == 0)
                {
                    std::vector<char> chunk(1 << 20);
                    in.clear();
                    in.seekg(std::streamoff(dataAt));
                    for (uint64_t left = e.size; left > 0;)
                    {
                        const size_t n = size_t(std::min<uint64_t>(left, chunk.size()));
                        in.read(chunk.data(), std::streamsize(n));
                        if (size_t(in.gcount()) != n) throw FormatError("zip: " + name + " runs past its end");
                        crc = Crc32(reinterpret_cast<const uint8_t*>(chunk.data()), n, crc);
                        o.write(chunk.data(), std::streamsize(n));
                        left -= n;
                        done += n;
                        if (progress) progress(done, total);
                    }
                }
                else
                {
                    const std::vector<uint8_t> packed = ReadAt(in, dataAt, size_t(e.packed));
                    const std::vector<uint8_t> data = InflateRaw(packed, size_t(e.size));
                    if (data.size() != e.size) throw FormatError("zip: " + name + " unpacks to the wrong size");
                    crc = Crc32(data.data(), data.size());
                    o.write(reinterpret_cast<const char*>(data.data()), std::streamsize(data.size()));
                    done += e.size;
                    if (progress) progress(done, total);
                }
                if (!o) throw std::runtime_error("couldn't write " + name);
            }
            if (crc != e.crc) { fs::remove(fresh, ec); throw FormatError("zip: " + name + " is damaged (its CRC doesn't match)"); }
            fs::rename(fresh, out, ec);
            if (ec) { fs::remove(out, ec); fs::rename(fresh, out, ec); }
            if (ec) throw std::runtime_error("can't put " + name + " in place");
            written++;
        }
        return written;
    }
}
