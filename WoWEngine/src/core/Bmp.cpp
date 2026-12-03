#include "core/Bmp.h"

#include <fstream>
#include <stdexcept>
#include <algorithm>
#include <utility>
#include <vector>

namespace wow
{
    namespace
    {
        void Put16(std::vector<uint8_t>& out, uint32_t v) { out.push_back(uint8_t(v)); out.push_back(uint8_t(v >> 8)); }
        void Put32(std::vector<uint8_t>& out, uint32_t v) { Put16(out, v & 0xFFFF); Put16(out, v >> 16); }
    }

    void WriteBmp(const std::filesystem::path& path, const uint32_t* pixels, int width, int height)
    {
        uint32_t stride = (uint32_t(width) * 3 + 3) & ~3u;
        uint32_t pixelBytes = stride * uint32_t(height);
        std::vector<uint8_t> out;
        out.reserve(54 + pixelBytes);
        out.push_back('B'); out.push_back('M');
        Put32(out, 54 + pixelBytes); Put32(out, 0); Put32(out, 54);
        Put32(out, 40); Put32(out, uint32_t(width)); Put32(out, uint32_t(height));
        Put16(out, 1); Put16(out, 24); Put32(out, 0); Put32(out, pixelBytes);
        Put32(out, 2835); Put32(out, 2835); Put32(out, 0); Put32(out, 0);
        for (int y = height - 1; y >= 0; y--) // bottom-up
        {
            size_t rowStart = out.size();
            for (int x = 0; x < width; x++)
            {
                uint32_t p = pixels[size_t(y) * width + x];
                out.push_back(uint8_t(p)); out.push_back(uint8_t(p >> 8)); out.push_back(uint8_t(p >> 16));
            }
            while (out.size() - rowStart < stride) out.push_back(0);
        }
        std::ofstream file(path, std::ios::binary);
        file.write(reinterpret_cast<const char*>(out.data()), std::streamsize(out.size()));
        if (!file) throw std::runtime_error("can't write " + path.string());
    }

    namespace
    {
        // a PNG of the rows given (each a filter byte, 0, then the pixels), the colour type's header, any chunks
        // before the data (PLTE, tRNS), stored as zlib stored blocks
        // (round 451) a deflate stream of fixed Huffman codes whose only matches are runs (a byte repeated, distance
        // 1): small for pictures of flat colour (a drawn earth's sectors, its rows filtered against the row above)
        std::vector<uint8_t> DeflateRuns(const std::vector<uint8_t>& raw)
        {
            std::vector<uint8_t> out;
            uint32_t bits = 0;
            int count = 0;
            auto put = [&](uint32_t value, int n) {     // n bits, least significant first
                for (int i = 0; i < n; i++)
                {
                    bits |= ((value >> i) & 1u) << count;
                    if (++count == 8) { out.push_back(uint8_t(bits)); bits = 0; count = 0; }
                }
            };
            auto code = [&](uint32_t value, int n) {    // a Huffman code: its most significant bit first
                for (int i = n - 1; i >= 0; i--) put((value >> i) & 1u, 1);
            };
            auto symbol = [&](int s) {
                if (s < 144) code(0x30u + uint32_t(s), 8);
                else if (s < 256) code(0x190u + uint32_t(s - 144), 9);
                else if (s < 280) code(uint32_t(s - 256), 7);
                else code(0xC0u + uint32_t(s - 280), 8);
            };
            static const int Base[29] = { 3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258 };
            static const int Extra[29] = { 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0 };
            put(1, 1);      // the last block
            put(1, 2);      // fixed Huffman codes
            for (size_t i = 0; i < raw.size();)
            {
                symbol(raw[i]);
                size_t run = 0;
                while (i + 1 + run < raw.size() && raw[i + 1 + run] == raw[i]) run++;
                i++;
                while (run >= 3)
                {
                    const int length = int(std::min<size_t>(run, 258));
                    int c = 28;
                    while (Base[c] > length) c--;
                    symbol(257 + c);
                    put(uint32_t(length - Base[c]), Extra[c]);
                    code(0, 5);     // distance 1
                    run -= size_t(length);
                    i += size_t(length);
                }
            }
            symbol(256);
            if (count) out.push_back(uint8_t(bits));
            return out;
        }

        void WritePngFile(const std::filesystem::path& path, int width, int height, uint8_t colourType, const std::vector<uint8_t>& raw,
                          const std::vector<std::pair<const char*, std::vector<uint8_t>>>& before, bool compressed = false)
        {
            static uint32_t crcTable[256];
            static const bool made = [] {
                for (uint32_t n = 0; n < 256; n++)
                {
                    uint32_t c = n;
                    for (int k = 0; k < 8; k++) c = c & 1 ? 0xEDB88320u ^ (c >> 1) : c >> 1;
                    crcTable[n] = c;
                }
                return true;
            }();
            (void)made;
            auto be32 = [](std::vector<uint8_t>& o, uint32_t v) { o.push_back(uint8_t(v >> 24)); o.push_back(uint8_t(v >> 16)); o.push_back(uint8_t(v >> 8)); o.push_back(uint8_t(v)); };
            std::vector<uint8_t> out = { 0x89, 'P', 'N', 'G', 0x0D, 0x0A, 0x1A, 0x0A };
            auto chunk = [&](const char* type, const std::vector<uint8_t>& data) {
                be32(out, uint32_t(data.size()));
                const size_t start = out.size();
                out.insert(out.end(), type, type + 4);
                out.insert(out.end(), data.begin(), data.end());
                uint32_t c = 0xFFFFFFFFu;
                for (size_t i = start; i < out.size(); i++) c = crcTable[(c ^ out[i]) & 0xFF] ^ (c >> 8);
                be32(out, c ^ 0xFFFFFFFFu);
            };
            std::vector<uint8_t> ihdr;
            be32(ihdr, uint32_t(width)); be32(ihdr, uint32_t(height));
            ihdr.insert(ihdr.end(), { 8, colourType, 0, 0, 0 });
            chunk("IHDR", ihdr);
            for (const auto& [type, data] : before) chunk(type, data);
            std::vector<uint8_t> z = { 0x78, 0x01 };
            if (compressed) { const auto d = DeflateRuns(raw); z.insert(z.end(), d.begin(), d.end()); }
            else for (size_t at = 0; at < raw.size() || at == 0; )
            {
                const size_t n = std::min<size_t>(65535, raw.size() - at);
                z.push_back(at + n >= raw.size() ? 1 : 0);
                z.push_back(uint8_t(n)); z.push_back(uint8_t(n >> 8));
                z.push_back(uint8_t(~n)); z.push_back(uint8_t(~n >> 8));
                z.insert(z.end(), raw.begin() + std::ptrdiff_t(at), raw.begin() + std::ptrdiff_t(at + n));
                at += n;
                if (n == 0) break;
            }
            uint32_t a = 1, b = 0;
            for (uint8_t v : raw) { a = (a + v) % 65521; b = (b + a) % 65521; }
            be32(z, (b << 16) | a);
            chunk("IDAT", z);
            chunk("IEND", {});
            std::ofstream file(path, std::ios::binary);
            file.write(reinterpret_cast<const char*>(out.data()), std::streamsize(out.size()));
            if (!file) throw std::runtime_error("can't write " + path.string());
        }
    }

    void WritePng(const std::filesystem::path& path, const uint32_t* pixels, int width, int height)
    {
        std::vector<uint8_t> raw;
        raw.reserve(size_t(height) * (size_t(width) * 3 + 1));
        for (int y = 0; y < height; y++)
        {
            raw.push_back(0);
            for (int x = 0; x < width; x++)
            {
                const uint32_t p = pixels[size_t(y) * size_t(width) + size_t(x)];
                raw.push_back(uint8_t(p >> 16)); raw.push_back(uint8_t(p >> 8)); raw.push_back(uint8_t(p));
            }
        }
        WritePngFile(path, width, height, 2, raw, {});
    }

    void WriteIndexedPng(const std::filesystem::path& path, const uint8_t* indices, int width, int height, const uint32_t* colours,
                         bool zeroClear, bool compressed)
    {
        std::vector<uint8_t> raw;
        raw.reserve(size_t(height) * (size_t(width) + 1));
        for (int y = 0; y < height; y++)
        {
            // (round 451: compressed, each row but the first filtered against the one above: PNG's Up filter)
            const bool up = compressed && y > 0;
            raw.push_back(up ? 2 : 0);
            const uint8_t* row = indices + size_t(y) * size_t(width);
            if (!up) raw.insert(raw.end(), row, row + width);
            else for (int x = 0; x < width; x++) raw.push_back(uint8_t(row[x] - row[x - width]));
        }
        std::vector<uint8_t> plte;
        for (int i = 0; i < 256; i++)
        {
            const uint32_t c = zeroClear && i == 0 ? 0xFF00FFu : colours[i];
            plte.push_back(uint8_t(c >> 16)); plte.push_back(uint8_t(c >> 8)); plte.push_back(uint8_t(c));
        }
        std::vector<std::pair<const char*, std::vector<uint8_t>>> before = { { "PLTE", plte } };
        if (zeroClear) before.push_back({ "tRNS", { 0 } });     // (index 0 see-through, as the game draws it)
        WritePngFile(path, width, height, 3, raw, before, compressed);
    }
}
