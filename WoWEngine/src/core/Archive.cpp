#include "core/Archive.h"
#include "core/Bytes.h"
#include "core/Ffuh.h"

#include <cstring>

namespace wow
{
    namespace
    {
        constexpr size_t KatEntrySize = 44;
        constexpr size_t SfxlEntrySize = 16;
        constexpr uint32_t MaxEntries = 100000;

        char Lower(char c) { return (c >= 'A' && c <= 'Z') ? char(c - 'A' + 'a') : c; }
    }

    bool EqualsNoCase(std::string_view a, std::string_view b)
    {
        if (a.size() != b.size()) return false;
        for (size_t i = 0; i < a.size(); i++)
            if (Lower(a[i]) != Lower(b[i])) return false;
        return true;
    }

    Archive::Archive(const std::filesystem::path& p) : path(p), file(p, std::ios::binary)
    {
        if (!file) throw std::runtime_error("can't open " + p.string());
        file.seekg(0, std::ios::end);
        fileSize = uint64_t(file.tellg());
        file.seekg(0);

        uint8_t header[8] = {};
        if (!file.read(reinterpret_cast<char*>(header), sizeof(header))) throw FormatError(p.string() + ": too small to be an archive");
        ByteReader h(header);
        auto magic = h.Bytes(4);
        uint32_t count = h.U32();
        std::string_view m(reinterpret_cast<const char*>(magic.data()), 4);
        if (m == "KAT!") kind = ArchiveKind::Kat;
        else if (m == "SfxL") kind = ArchiveKind::Sfxl;
        else throw FormatError(p.string() + ": not a KAT! or SfxL archive");
        if (count > MaxEntries) throw FormatError(p.string() + ": implausible entry count");

        size_t entrySize = kind == ArchiveKind::Kat ? KatEntrySize : SfxlEntrySize;
        std::vector<uint8_t> directory(count * entrySize);
        if (!file.read(reinterpret_cast<char*>(directory.data()), std::streamsize(directory.size())))
            throw FormatError(p.string() + ": directory is cut short");

        ByteReader r(directory);
        entries.reserve(count);
        for (uint32_t i = 0; i < count; i++)
        {
            ArchiveEntry e;
            if (kind == ArchiveKind::Kat)
            {
                e.unknown = r.U32();
                e.offset = r.U32();
                e.length = r.U32();
                e.name = r.Name(12);
                r.Skip(20);
            }
            else
            {
                e.name = r.Name(8);
                e.length = r.U32();
                e.offset = r.U32();
            }
            if (uint64_t(e.offset) + e.length > fileSize) throw FormatError(p.string() + ": entry " + e.name + " points past the end of the file");
            entries.push_back(std::move(e));
        }
    }

    std::optional<size_t> Archive::Find(std::string_view name) const
    {
        for (size_t i = 0; i < entries.size(); i++)
            if (EqualsNoCase(entries[i].name, name)) return i;
        return std::nullopt;
    }

    std::vector<uint8_t> Archive::Read(size_t index, bool raw)
    {
        const ArchiveEntry& e = entries.at(index);
        std::vector<uint8_t> data(e.length);
        file.clear();
        file.seekg(std::streamoff(e.offset));
        if (!file.read(reinterpret_cast<char*>(data.data()), std::streamsize(data.size())))
            throw FormatError(path.string() + ": can't read " + e.name);
        if (raw || kind != ArchiveKind::Kat) return data;
        return ffuh::Decompress(data);
    }

    std::vector<uint8_t> Archive::Read(std::string_view name, bool raw)
    {
        auto index = Find(name);
        if (!index) throw std::runtime_error(path.string() + ": no entry named " + std::string(name));
        return Read(*index, raw);
    }

    std::vector<uint8_t> WriteKat(const std::vector<KatEntry>& entries)
    {
        size_t size = 8 + 44 * entries.size();
        for (const KatEntry& e : entries) size += 32 + e.bytes.size();
        std::vector<uint8_t> out(size, 0);
        auto put32 = [&](size_t at, uint32_t v) { for (int k = 0; k < 4; k++) out[at + size_t(k)] = uint8_t(v >> (8 * k)); };
        std::memcpy(out.data(), "KAT!", 4);
        put32(4, uint32_t(entries.size()));
        size_t at = 8 + 44 * entries.size();
        for (size_t i = 0; i < entries.size(); i++)
        {
            const KatEntry& e = entries[i];
            const size_t row = 8 + 44 * i;
            for (size_t k = 0; k < 32; k++) out[row + 12 + k] = 0xCD;
            for (size_t k = 0; k < e.name.size() && k < 12; k++) out[row + 12 + k] = uint8_t(e.name[k]);
            if (e.name.size() <= 12) out[row + 12 + e.name.size()] = 0;
            for (size_t k = 0; k < 32; k++) out[at + k] = k < e.name.size() ? uint8_t(e.name[k]) : uint8_t('*');
            at += 32;
            put32(row + 4, uint32_t(at));
            put32(row + 8, uint32_t(e.bytes.size()));
            if (!e.bytes.empty()) std::memcpy(out.data() + at, e.bytes.data(), e.bytes.size());
            at += e.bytes.size();
        }
        return out;
    }
}
