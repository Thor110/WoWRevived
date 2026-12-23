// The file formats and the game's numbers (src/core), on data made here: no game files are needed.
#include "Test.h"
#include "core/MadeIcon.h"
#include "core/DetMath.h"
#include "core/LandMaker.h"
#include "core/ProcMap.h"
#include "core/Railways.h"
#include "core/Scenery.h"
#include "core/ObjOjd.h"
#include "core/Ico.h"
#include "core/Package.h"
#include "core/Hash.h"
#include "core/Wav.h"
#include "core/Flac.h"
#include "core/Repack.h"
#include "core/Archive.h"
#include "core/GameFiles.h"
#include "core/SoundTable.h"
#include <iterator>
#include <filesystem>
#include "core/Zip.h"
#include <fstream>
#include <cmath>
#include <cstdlib>
#include "core/Bytes.h"
#include "core/EngineText.h"
#include "core/Ffuh.h"
#include "core/Research.h"
#include "core/Palette.h"
#include "core/Random.h"
#include "core/ShadeTable.h"
#include "core/Sprite.h"
#include "core/TextOjd.h"

#include <cstdint>
#include <string>
#include <vector>

using namespace wow;

namespace
{
    void Put16(std::vector<uint8_t>& b, uint16_t v) { b.push_back(uint8_t(v)); b.push_back(uint8_t(v >> 8)); }
    void Put32(std::vector<uint8_t>& b, uint32_t v) { for (int i = 0; i < 4; i++) b.push_back(uint8_t(v >> (8 * i))); }
}

// ---------------------------------------------------------------- Bytes

TEST("bytes: little-endian reads")
{
    const std::vector<uint8_t> data = { 0x12, 0x34, 0x12, 0x78, 0x56, 0x34, 0x12, 'a', 'b', 0, 'x' };
    ByteReader r(data);
    CHECK_EQ(int(r.U8()), 0x12);
    CHECK_EQ(int(r.U16()), 0x1234);
    CHECK_EQ(r.U32(), 0x12345678u);
    CHECK_EQ(r.Name(4), std::string("ab"));     // a fixed field, cut at its first 0
    CHECK_EQ(r.Remaining(), size_t(0));
}

TEST("bytes: reading past the end throws")
{
    const std::vector<uint8_t> data = { 1, 2, 3 };
    ByteReader r(data);
    CHECK_THROWS(r.U32());
    ByteReader s(data);
    s.Skip(2);
    CHECK_THROWS(s.U16());
}

// ---------------------------------------------------------------- FFUH

TEST("ffuh: compress then decompress gives the data back")
{
    std::vector<uint8_t> text;
    for (int i = 0; i < 5000; i++) text.push_back(uint8_t("the war of the worlds "[i % 22]));
    std::vector<uint8_t> noise;
    random::Seed(7);
    for (int i = 0; i < 4096; i++) noise.push_back(uint8_t(random::Rand()));
    std::vector<uint8_t> two = { 1, 2, 1, 1, 2, 2, 2, 1 };
    for (const auto* data : { &text, &noise, &two })
    {
        const std::vector<uint8_t> packed = ffuh::Compress(*data);
        CHECK(ffuh::IsCompressed(packed));
        CHECK_EQ(ffuh::Decompress(packed), *data);
    }
}

TEST("ffuh: text packs smaller than it was")
{
    std::vector<uint8_t> text;
    for (int i = 0; i < 5000; i++) text.push_back(uint8_t("aaaaabbbc"[i % 9]));
    CHECK(ffuh::Compress(text).size() < text.size());
}

TEST("ffuh: data that isn't compressed comes back as it is")
{
    const std::vector<uint8_t> plain = { 'K', 'A', 'T', '!', 1, 2, 3 };
    CHECK(!ffuh::IsCompressed(plain));
    CHECK_EQ(ffuh::Decompress(plain), plain);
}

TEST("ffuh: damaged data throws")
{
    std::vector<uint8_t> text(3000);
    for (size_t i = 0; i < text.size(); i++) text[i] = uint8_t(i * 7);
    std::vector<uint8_t> packed = ffuh::Compress(text);
    packed.resize(packed.size() / 2);       // cut short
    CHECK_THROWS(ffuh::Decompress(packed));
}

// ---------------------------------------------------------------- the game's random numbers

TEST("random: MSVC rand() after srand(1), as the war map seeds it")
{
    random::Seed(1);
    const int expected[] = { 41, 18467, 6334, 26500, 19169, 15724, 11478, 29358, 26962, 24464 };
    for (int e : expected) CHECK_EQ(random::Rand(), e);
}

TEST("random: the table and Random(n) stay in 0 to n")
{
    random::Seed(1);
    random::FillTable();
    CHECK_EQ(random::GameTable().values[0], 41);
    for (int i = 0; i < 3000; i++)
    {
        const int v = random::Random(5);
        CHECK(v >= 0 && v <= 5);
    }
    CHECK_EQ(random::Random(-1), 0);        // the game divides by 0 there; the engine gives 0
}

// ---------------------------------------------------------------- sprites, palettes, shade tables

TEST("sprite: run-length rows decode, index 0 see-through")
{
    // 4 x 2, one frame: row 0 = 3 x colour 5 then 1 x colour 0; row 1 = 2 x 0, 2 x 9
    std::vector<uint8_t> s;
    Put16(s, 4); Put16(s, 2); Put16(s, 1);
    Put32(s, 10);                       // the frame, from the sprite's start
    Put32(s, 8); Put32(s, 12);          // the rows, from the frame's start
    s.insert(s.end(), { 5, 3, 0, 1 });
    s.insert(s.end(), { 0, 2, 9, 2 });
    Sprite sprite(s);
    CHECK_EQ(int(sprite.Info().width), 4);
    CHECK_EQ(sprite.FrameCount(), 1);
    const IndexedImage img = sprite.Decode();
    const std::vector<uint8_t> want = { 5, 5, 5, 0, 0, 0, 9, 9 };
    CHECK_EQ(img.pixels, want);
}

TEST("sprite: a damaged header throws")
{
    std::vector<uint8_t> s = { 4, 0, 2 };
    CHECK_THROWS(Sprite(s));
}

TEST("palette: 6-bit colours, the blend table when the file has it")
{
    std::vector<uint8_t> pal(Palette::FileSize, 0);
    pal[3] = 63; pal[4] = 32; pal[5] = 1;      // colour 1
    pal[Palette::BlendOffset + 5] = 77;
    const Palette p = Palette::Load(pal);
    CHECK_EQ(int(p.colours[1].r), 252);
    CHECK_EQ(int(p.colours[1].g), 128);
    CHECK_EQ(int(p.colours[1].b), 4);
    CHECK_EQ(p.blend.size(), size_t(65536));
    CHECK_EQ(int(p.blend[5]), 77);
    const std::vector<uint8_t> small(Palette::BlendOffset, 0);
    CHECK(Palette::Load(small).blend.empty());
}

TEST("shade table: RGB565 levels to 24-bit colour")
{
    std::vector<uint8_t> shh = { 2 };
    for (int level = 0; level < 2; level++)
        for (int i = 0; i < 256; i++) Put16(shh, level == 0 ? 0xF800 : 0x07E0);    // red, then green
    const ShadeTable t = ShadeTable::LoadShh(shh);
    CHECK_EQ(t.Levels(), 2);
    CHECK_EQ(t.Level(0)[10], 0xFF0000u);
    CHECK_EQ(t.Level(1)[10], 0x00FF00u);
    CHECK_EQ(t.Level(99)[0], 0x00FF00u);    // clamped to the last level
    CHECK_THROWS(ShadeTable::LoadShh(std::vector<uint8_t>{ 0 }));
}

// ---------------------------------------------------------------- TEXT.ojd

namespace
{
    void TextRecord(std::vector<uint8_t>& b, int type, uint16_t a, const std::string& text)
    {
        b.insert(b.end(), { 0xFF, 0, 0 });
        Put16(b, uint16_t(type));
        Put16(b, a);
        Put16(b, uint16_t(text.size() + 1));
        b.insert(b.end(), text.begin(), text.end());
        b.push_back(0);
    }
    void TextPair(std::vector<uint8_t>& b, int type, uint16_t a, uint16_t c)
    {
        b.insert(b.end(), { 0xFF, 0, 0 });
        Put16(b, uint16_t(type)); Put16(b, a); Put16(b, c);
    }
}

TEST("text: each side's strings, copies, speech and escapes")
{
    std::vector<uint8_t> t;
    TextRecord(t, 2, 3, "North Western Highlands");
    TextRecord(t, 1, 10, "Human only");
    TextRecord(t, 0, 10, "Martian only");
    TextRecord(t, 2, 11, "two\\nlines");
    TextPair(t, 3, 12, 3);           // 12 is 3's text
    TextPair(t, 4, 3, 456);          // 3's speech is sound 456
    t.push_back(0);                  // the files end with a 0
    const TextTable human = TextTable::Load(t, true), martian = TextTable::Load(t, false);
    CHECK_EQ(human.Get(10), std::string("Human only"));
    CHECK_EQ(martian.Get(10), std::string("Martian only"));
    CHECK_EQ(human.Get(11), std::string("two\nlines"));
    CHECK_EQ(human.Get(12), std::string("North Western Highlands"));
    CHECK_EQ(human.Extra(3), 456);
    CHECK(!human.Has(99));
}

TEST("text: an unknown record type throws")
{
    std::vector<uint8_t> t;
    TextPair(t, 9, 1, 1);
    CHECK_THROWS(TextTable::Load(t, true));
}

TEST("engine text: every string has all five languages, in Latin-1")
{
    for (const enginetext::Entry& e : enginetext::Table)
        for (int l = 0; l < enginetext::Languages; l++)
        {
            REQUIRE(e.text[l] != nullptr);
            CHECK(std::string(e.text[l]).size() > 0);
            CHECK(enginetext::Latin1(e.text[l]).find('?') == std::string::npos || std::string(e.text[l]).find('?') != std::string::npos);
        }
    CHECK_EQ(enginetext::Latin1("Größe"), std::string("Gr\xF6\xDF" "e"));
    CHECK(enginetext::Find(enginetext::MenuScale) != nullptr);
    CHECK(enginetext::Find(enginetext::MenuScale + enginetext::TipOffset) != nullptr);
}

namespace
{
    // a WAV: the fmt chunk, then the data
    std::vector<uint8_t> MakeWav(uint16_t format, uint16_t channels, uint32_t rate, uint16_t bits, const std::vector<uint8_t>& samples)
    {
        std::vector<uint8_t> w;
        auto tag = [&](const char* t) { w.insert(w.end(), t, t + 4); };
        auto u32 = [&](uint32_t v) { for (int i = 0; i < 4; i++) w.push_back(uint8_t(v >> (8 * i))); };
        auto u16 = [&](uint16_t v) { w.push_back(uint8_t(v)); w.push_back(uint8_t(v >> 8)); };
        tag("RIFF"); u32(uint32_t(4 + 8 + 16 + 8 + samples.size())); tag("WAVE");
        tag("LIST"); u32(4); tag("INFO");                      // a chunk to step over
        tag("fmt "); u32(16); u16(format); u16(channels); u32(rate); u32(rate * channels * bits / 8); u16(uint16_t(channels * bits / 8)); u16(bits);
        tag("data"); u32(uint32_t(samples.size()));
        w.insert(w.end(), samples.begin(), samples.end());
        return w;
    }
}

TEST("wav: 16-bit mono at the sample's rate is read as it is")
{
    const std::vector<uint8_t> s = { 0x00, 0x10, 0x00, 0xF0, 0xFF, 0x7F };   // 4096, -4096, 32767
    std::string error;
    auto pcm = DecodeWav(MakeWav(1, 1, 22050, 16, s), 22050, error);
    REQUIRE(pcm.has_value());
    REQUIRE(pcm->size() == size_t(3));
    CHECK_EQ(int((*pcm)[0]), 4096);
    CHECK_EQ(int((*pcm)[1]), -4096);
    CHECK_EQ(int((*pcm)[2]), 32767);
}

TEST("wav: stereo mixed down, 44100 made 22050, 8-bit read; a file that isn't one says why")
{
    // two frames of stereo 16-bit: (1000, 3000) and (-1000, -3000) at 44100 -> one frame of 2000 at 22050
    const std::vector<uint8_t> s = { 0xE8, 0x03, 0xB8, 0x0B, 0x18, 0xFC, 0x48, 0xF4 };
    std::string error;
    auto pcm = DecodeWav(MakeWav(1, 2, 44100, 16, s), 22050, error);
    REQUIRE(pcm.has_value());
    REQUIRE(pcm->size() == size_t(1));
    CHECK(std::abs(int((*pcm)[0]) - 2000) <= 1);
    // 8-bit is unsigned: 128 is silence, 255 nearly the top
    pcm = DecodeWav(MakeWav(1, 1, 22050, 8, { 128, 255 }), 22050, error);
    REQUIRE(pcm.has_value());
    CHECK_EQ(int((*pcm)[0]), 0);
    CHECK((*pcm)[1] > 32000);
    CHECK(!DecodeWav(std::vector<uint8_t>{ 'R', 'I', 'F', 'F' }, 22050, error).has_value());
    CHECK(!error.empty());
    CHECK(!DecodeWav(MakeWav(2, 1, 22050, 4, { 1, 2 }), 22050, error).has_value());   // ADPCM isn't read
}

TEST("wav: a stereo sound keeps its two channels, and a mono file is doubled for one")
{
    // one stereo frame (1000, -1000) at the same rate
    std::string error;
    auto pcm = DecodeWav(MakeWav(1, 2, 22050, 16, { 0xE8, 0x03, 0x18, 0xFC }), 22050, error, 2);
    REQUIRE(pcm.has_value());
    REQUIRE(pcm->size() == size_t(2));
    CHECK_EQ(int((*pcm)[0]), 1000);
    CHECK_EQ(int((*pcm)[1]), -1000);
    pcm = DecodeWav(MakeWav(1, 1, 22050, 16, { 0xE8, 0x03 }), 22050, error, 2);
    REQUIRE(pcm.has_value());
    REQUIRE(pcm->size() == size_t(2));
    CHECK_EQ(int((*pcm)[0]), 1000);
    CHECK_EQ(int((*pcm)[1]), 1000);
}

TEST("wav: a stereo sound's export with a mono header at twice the rate is read back exactly")
{
    // (1000, -1000), (2000, -2000) as WoWViewer wrote it: mono, 44100
    const std::vector<uint8_t> s = { 0xE8, 0x03, 0x18, 0xFC, 0xD0, 0x07, 0x30, 0xF8 };
    std::string error;
    auto pcm = DecodeWav(MakeWav(1, 1, 44100, 16, s), 22050, error, 2);
    REQUIRE(pcm.has_value());
    REQUIRE(pcm->size() == size_t(4));
    CHECK_EQ(int((*pcm)[0]), 1000);
    CHECK_EQ(int((*pcm)[1]), -1000);
    CHECK_EQ(int((*pcm)[2]), 2000);
    CHECK_EQ(int((*pcm)[3]), -2000);
}

namespace
{
    // 0.1 s of a 440 Hz sine, mono at 11025 Hz, as Ogg Vorbis (made with ffmpeg's libvorbis, update 248)
    const uint8_t SineOgg[] = {
        0x4F, 0x67, 0x67, 0x53, 0x00, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x7D, 0x13, 0x81, 0xAD, 0x00, 0x00, 0x00, 0x00, 0x6E, 0x67,
        0x9F, 0xD7, 0x01, 0x1E, 0x01, 0x76, 0x6F, 0x72, 0x62, 0x69, 0x73, 0x00, 0x00, 0x00, 0x00, 0x01, 0x11, 0x2B, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x20, 0x4E, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x99, 0x01, 0x4F, 0x67, 0x67, 0x53, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x7D, 0x13, 0x81, 0xAD, 0x01, 0x00, 0x00, 0x00, 0x56, 0xB6, 0x1E, 0x79, 0x0B, 0x40, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xB5,
        0x03, 0x76, 0x6F, 0x72, 0x62, 0x69, 0x73, 0x0D, 0x00, 0x00, 0x00, 0x4C, 0x61, 0x76, 0x66, 0x36, 0x30, 0x2E, 0x31, 0x36, 0x2E, 0x31, 0x30, 0x30,
        0x01, 0x00, 0x00, 0x00, 0x1F, 0x00, 0x00, 0x00, 0x65, 0x6E, 0x63, 0x6F, 0x64, 0x65, 0x72, 0x3D, 0x4C, 0x61, 0x76, 0x63, 0x36, 0x30, 0x2E, 0x33,
        0x31, 0x2E, 0x31, 0x30, 0x32, 0x20, 0x6C, 0x69, 0x62, 0x76, 0x6F, 0x72, 0x62, 0x69, 0x73, 0x01, 0x05, 0x76, 0x6F, 0x72, 0x62, 0x69, 0x73, 0x12,
        0x42, 0x43, 0x56, 0x01, 0x00, 0x00, 0x01, 0x00, 0x0C, 0x52, 0x14, 0x21, 0x25, 0x19, 0x53, 0x4A, 0x63, 0x08, 0x95, 0x52, 0x52, 0x29, 0x05, 0x1D,
        0x63, 0x50, 0x5B, 0x47, 0x1D, 0x63, 0xD4, 0x39, 0x46, 0x21, 0x64, 0x10, 0x53, 0x88, 0x49, 0x19, 0xA5, 0x7B, 0x4F, 0x2A, 0x95, 0x58, 0x4A, 0xC8,
        0x11, 0x52, 0x58, 0x29, 0x45, 0x1D, 0x53, 0x4C, 0x53, 0x49, 0x95, 0x52, 0x96, 0x29, 0x45, 0x1D, 0x63, 0x14, 0x53, 0x48, 0x21, 0x53, 0xD6, 0x31,
        0x65, 0xA1, 0x73, 0x14, 0x4B, 0x86, 0x49, 0x09, 0x25, 0x6C, 0x4D, 0xAE, 0x74, 0x16, 0x4B, 0xE8, 0x99, 0x63, 0x96, 0x31, 0x46, 0x1D, 0x63, 0xCE,
        0x5A, 0x4A, 0x9D, 0x63, 0xD6, 0x31, 0x45, 0x1D, 0x63, 0x52, 0x52, 0x49, 0xA1, 0x73, 0x18, 0x3A, 0x66, 0x25, 0x64, 0x14, 0x3A, 0x46, 0xC5, 0xE8,
        0x62, 0x7C, 0x30, 0x3A, 0x95, 0xA2, 0x42, 0x28, 0xBE, 0xC7, 0xDE, 0x52, 0xE9, 0x2D, 0x85, 0x8A, 0x5B, 0x8A, 0xBD, 0xD7, 0x1A, 0x53, 0xEB, 0x2D,
        0x84, 0x18, 0x4B, 0x69, 0xC1, 0x08, 0x61, 0x73, 0xED, 0xB5, 0xD5, 0xDC, 0x4A, 0x6A, 0xC5, 0x18, 0x63, 0x8C, 0x31, 0xC6, 0xC5, 0xE2, 0x53, 0x28,
        0x82, 0xD0, 0x90, 0x55, 0x00, 0x00, 0x01, 0x00, 0x00, 0x40, 0x04, 0x01, 0x42, 0x43, 0x56, 0x01, 0x00, 0x0A, 0x00, 0x00, 0xC2, 0x50, 0x0C, 0x45,
        0x51, 0x80, 0xD0, 0x90, 0x55, 0x00, 0x40, 0x06, 0x00, 0x80, 0x00, 0x14, 0x45, 0x71, 0x14, 0xC7, 0x71, 0x1C, 0x47, 0x92, 0x24, 0xCB, 0x02, 0x42,
        0x43, 0x56, 0x01, 0x00, 0x40, 0x00, 0x00, 0x02, 0x00, 0x00, 0x28, 0x8E, 0xE1, 0x28, 0x92, 0x23, 0x49, 0x92, 0x64, 0x59, 0x96, 0x65, 0x59, 0x96,
        0xA6, 0x79, 0x96, 0xA8, 0xB9, 0xAA, 0x2F, 0xFB, 0xAE, 0x2E, 0xEB, 0xAE, 0xED, 0xEA, 0xBA, 0x0E, 0x84, 0x86, 0xAC, 0x04, 0x00, 0xC8, 0x00, 0x00,
        0x18, 0x86, 0x21, 0x87, 0xDE, 0x49, 0xCC, 0x90, 0x53, 0x90, 0x49, 0x26, 0x29, 0x55, 0xCC, 0x39, 0x08, 0xA1, 0xF5, 0x0E, 0x39, 0xE5, 0x14, 0x64,
        0xD2, 0x52, 0xC6, 0x98, 0x62, 0x8C, 0x51, 0xCE, 0x90, 0x53, 0x0C, 0x31, 0x05, 0x31, 0x86, 0xD0, 0x29, 0x85, 0x10, 0xD4, 0x4E, 0x39, 0xA5, 0x0C,
        0x22, 0x08, 0x43, 0x48, 0x9D, 0x64, 0xCE, 0x20, 0x4B, 0x3D, 0xE8, 0xE0, 0x62, 0xE7, 0x38, 0x10, 0x1A, 0xB2, 0x22, 0x00, 0x88, 0x02, 0x00, 0x00,
        0x8C, 0x41, 0x8C, 0x21, 0xC6, 0x90, 0x73, 0x0C, 0x4A, 0x06, 0x21, 0x72, 0x8E, 0x49, 0xC8, 0x20, 0x44, 0xCE, 0x39, 0x29, 0x9D, 0x94, 0x4C, 0x4A,
        0x28, 0xAD, 0xB4, 0x96, 0x49, 0x09, 0x2D, 0x95, 0xD6, 0x22, 0xE7, 0x9C, 0x94, 0x4E, 0x4A, 0x26, 0xA5, 0xB4, 0x16, 0x52, 0xCB, 0xA4, 0x94, 0xD6,
        0x42, 0x2B, 0x05, 0x00, 0x00, 0x04, 0x38, 0x00, 0x00, 0x04, 0x58, 0x08, 0x85, 0x86, 0xAC, 0x08, 0x00, 0xA2, 0x00, 0x00, 0x10, 0x83, 0x90, 0x52,
        0x48, 0x29, 0xC4, 0x94, 0x62, 0x4E, 0x31, 0x87, 0x94, 0x52, 0x8E, 0x29, 0xC7, 0x90, 0x52, 0xCC, 0x39, 0xC5, 0x98, 0x72, 0x8C, 0x31, 0xE8, 0x20,
        0x54, 0xCC, 0x31, 0xC8, 0x1C, 0x84, 0x48, 0x29, 0xC5, 0x18, 0x73, 0x4E, 0x39, 0xE6, 0x20, 0x64, 0x0C, 0x2A, 0xE6, 0x1C, 0x84, 0x0C, 0x32, 0x01,
        0x00, 0x00, 0x01, 0x0E, 0x00, 0x00, 0x01, 0x16, 0x42, 0xA1, 0x21, 0x2B, 0x02, 0x80, 0x38, 0x01, 0x00, 0x83, 0x24, 0x69, 0x9A, 0xA5, 0x69, 0xA2,
        0x68, 0x69, 0x9A, 0x28, 0x7A, 0xA6, 0xA8, 0xAA, 0xA2, 0x28, 0xAA, 0xAA, 0xE5, 0x79, 0xA6, 0xE9, 0x99, 0xA6, 0xAA, 0x7A, 0xA2, 0xA9, 0xAA, 0xA6,
        0xAA, 0xBA, 0xAE, 0xA9, 0xAA, 0xAE, 0x6C, 0x79, 0x9E, 0x69, 0x7A, 0xA6, 0xA8, 0xAA, 0x9E, 0x29, 0xAA, 0xAA, 0xA9, 0xAA, 0xAE, 0x6B, 0xAA, 0xAA,
        0xEB, 0x8A, 0xAA, 0x6A, 0xCB, 0xA6, 0xAB, 0xDA, 0xB6, 0xE9, 0xAA, 0xB6, 0xEC, 0xCA, 0xB2, 0x6E, 0xBB, 0xB2, 0xAC, 0xDB, 0x9E, 0xAA, 0xCA, 0xB6,
        0xA9, 0xBA, 0xB2, 0x6E, 0xAA, 0xAE, 0x6D, 0xBB, 0xB2, 0x6C, 0xEB, 0xAE, 0x2C, 0xDB, 0xBA, 0xE4, 0x79, 0xAA, 0xEA, 0x99, 0xA6, 0xEB, 0x7A, 0xA6,
        0xE9, 0xBA, 0xAA, 0xEB, 0xDA, 0xB2, 0xEA, 0xBA, 0xB2, 0xED, 0x99, 0xA6, 0xEB, 0x8A, 0xAA, 0x2B, 0xDB, 0xA6, 0xEB, 0xCA, 0xB2, 0xEB, 0xCA, 0xB6,
        0xAD, 0xCA, 0xB2, 0xAE, 0x6B, 0xA6, 0xE9, 0xBA, 0xA2, 0xAB, 0xDA, 0xAE, 0xA9, 0xBA, 0xB2, 0xED, 0xCA, 0xAE, 0x6D, 0xBB, 0xB2, 0xAC, 0xFB, 0xA6,
        0xEB, 0xEA, 0xB6, 0xEA, 0xCA, 0xBA, 0xAE, 0xCA, 0xB2, 0xEE, 0xDB, 0xB6, 0xAE, 0xFB, 0xB2, 0xAD, 0x0B, 0xBB, 0xE8, 0xBA, 0xB6, 0xAE, 0xCA, 0xAE,
        0xAE, 0xAB, 0xB2, 0xAC, 0xEB, 0xB2, 0x2D, 0xEB, 0xB6, 0x6C, 0xDB, 0x42, 0xC9, 0xF3, 0x54, 0xD5, 0x33, 0x4D, 0xD7, 0xF5, 0x4C, 0xD3, 0x75, 0x55,
        0xD7, 0xB5, 0x6D, 0xD5, 0x75, 0x6D, 0x5B, 0x33, 0x4D, 0xD7, 0x35, 0x5D, 0x57, 0x96, 0x45, 0xD5, 0x75, 0x65, 0xD5, 0x95, 0x75, 0x5D, 0x75, 0x65,
        0x5B, 0xF7, 0x4C, 0xD3, 0x75, 0x4D, 0x57, 0x95, 0x65, 0xD3, 0x55, 0x65, 0x59, 0x95, 0x65, 0xDD, 0x76, 0x65, 0x57, 0x97, 0x45, 0xD7, 0xB5, 0x6D,
        0x55, 0x96, 0x7D, 0x5D, 0x75, 0x65, 0x5F, 0x97, 0x6D, 0xDD, 0xF7, 0x65, 0x59, 0xD7, 0x7D, 0xD3, 0x75, 0x75, 0x5B, 0x95, 0x65, 0xDB, 0x57, 0x65,
        0x59, 0xF7, 0x65, 0x5D, 0xF7, 0x85, 0x59, 0xB7, 0x7D, 0xDD, 0x53, 0x55, 0x5B, 0x37, 0x5D, 0x57, 0xD7, 0x4D, 0xD7, 0xD5, 0x7D, 0x5B, 0xD7, 0x7D,
        0x61, 0xB6, 0x6D, 0xDF, 0x17, 0x5D, 0x57, 0xD7, 0x55, 0xD9, 0xD6, 0x85, 0x55, 0x96, 0x75, 0xDF, 0xD6, 0x7D, 0x65, 0x98, 0x75, 0x9D, 0x30, 0xBA,
        0xAE, 0xAE, 0xAB, 0xB6, 0xEC, 0xEB, 0xAA, 0x2C, 0xEB, 0xBE, 0xAE, 0xEB, 0xC6, 0x30, 0xEB, 0xBA, 0x30, 0xAC, 0xBA, 0x6D, 0xFC, 0xAE, 0xAD, 0x0B,
        0xC3, 0xAB, 0xEB, 0xC6, 0xB1, 0xEB, 0xBE, 0xAE, 0xDC, 0xBE, 0x8F, 0x6A, 0xDB, 0xBE, 0xF0, 0xEA, 0xB6, 0x31, 0xBC, 0xBA, 0x6E, 0x1C, 0xBB, 0xB0,
        0x1B, 0xBF, 0xED, 0xFB, 0xC6, 0xB1, 0xA9, 0xAA, 0x6D, 0x9B, 0xAE, 0xAB, 0xEB, 0xA6, 0x2B, 0xEB, 0xBA, 0x6C, 0xEB, 0xBE, 0x6F, 0xEB, 0xBA, 0x71,
        0x8C, 0xAE, 0xAB, 0xEB, 0xAA, 0x2C, 0xFB, 0xBA, 0xEA, 0xCA, 0xBE, 0x6F, 0xEB, 0xBA, 0xF0, 0xEB, 0xBE, 0x2F, 0x0C, 0xA3, 0xEB, 0xEA, 0xBA, 0x2A,
        0xCB, 0xBA, 0xB0, 0xDA, 0xB2, 0xAF, 0xCB, 0xBA, 0x2E, 0x0C, 0xBB, 0xAE, 0x1B, 0xC3, 0x6A, 0xDB, 0xC2, 0xEE, 0xDA, 0xBA, 0x70, 0xCC, 0xB2, 0x2E,
        0x0C, 0xB7, 0xEF, 0x2B, 0xC7, 0xAF, 0x0B, 0x43, 0xD5, 0xB6, 0x85, 0xE1, 0xD5, 0x75, 0xA3, 0xAB, 0xDB, 0xC6, 0x6F, 0x0B, 0xC3, 0xD2, 0x37, 0x76,
        0xBE, 0x00, 0x00, 0x80, 0x01, 0x07, 0x00, 0x80, 0x00, 0x13, 0xCA, 0x40, 0xA1, 0x21, 0x2B, 0x02, 0x80, 0x38, 0x01, 0x00, 0x06, 0x21, 0x08, 0x15,
        0x63, 0x10, 0x2A, 0xC6, 0x20, 0x84, 0x10, 0x52, 0x0A, 0x21, 0xA4, 0x54, 0x31, 0x06, 0x21, 0x63, 0x0E, 0x4A, 0xC6, 0x1C, 0x94, 0x10, 0x4A, 0x49,
        0x21, 0x94, 0xD2, 0x2A, 0xC6, 0x20, 0x64, 0x8E, 0x49, 0xC8, 0x1C, 0x93, 0x10, 0x4A, 0x68, 0xA9, 0x94, 0xD0, 0x4A, 0x28, 0xA5, 0xA5, 0x50, 0x4A,
        0x4B, 0xA1, 0x94, 0xD6, 0x52, 0x6A, 0x2D, 0xA6, 0xD4, 0x5A, 0x0C, 0xA1, 0xB4, 0x14, 0x4A, 0x69, 0xAD, 0x94, 0xD2, 0x5A, 0x6A, 0x29, 0xB6, 0xD4,
        0x52, 0x6C, 0x15, 0x63, 0x10, 0x32, 0xE7, 0xA4, 0x64, 0x8E, 0x49, 0x28, 0xA5, 0xB4, 0x56, 0x4A, 0x69, 0x29, 0x73, 0x4C, 0x4A, 0xC6, 0xA0, 0xA4,
        0x0E, 0x42, 0x2A, 0xA5, 0xA4, 0xD2, 0x4A, 0x49, 0xAD, 0x65, 0xCE, 0x49, 0xC9, 0xA0, 0xA3, 0xD2, 0x39, 0x48, 0xA9, 0xA4, 0xD2, 0x52, 0x49, 0xA9,
        0xB5, 0x50, 0x4A, 0x6B, 0xA1, 0x94, 0xD6, 0x4A, 0x4A, 0xB1, 0xA5, 0xD2, 0x4A, 0x6D, 0xAD, 0xC5, 0x1A, 0x4A, 0x69, 0x2D, 0xA4, 0xD2, 0x5A, 0x49,
        0xA9, 0xB5, 0xD4, 0x52, 0x6D, 0xAD, 0xB5, 0x5A, 0x23, 0xC6, 0x20, 0x64, 0x8C, 0x41, 0xC9, 0x9C, 0x93, 0x52, 0x4A, 0x49, 0xA9, 0x94, 0xD2, 0x5A,
        0xE6, 0x9C, 0x94, 0x0E, 0x3A, 0x2A, 0x99, 0x83, 0x92, 0x4A, 0x29, 0xA9, 0x95, 0x92, 0x52, 0xAC, 0x98, 0x93, 0xD2, 0x41, 0x28, 0x25, 0x83, 0x8C,
        0x4A, 0x49, 0xA5, 0xB5, 0x92, 0x4A, 0x2B, 0xA1, 0x94, 0xD6, 0x4A, 0x4A, 0xB1, 0x85, 0x52, 0x5A, 0x6B, 0xAD, 0xD5, 0x98, 0x52, 0x4B, 0x35, 0x94,
        0x92, 0x5A, 0x49, 0xA9, 0xC5, 0x50, 0x4A, 0x6B, 0xAD, 0xB5, 0x1A, 0x53, 0x2B, 0x35, 0x85, 0x50, 0x52, 0x0B, 0xA5, 0xB4, 0x16, 0x4A, 0x69, 0xAD,
        0xB5, 0x56, 0x6B, 0x6A, 0x2D, 0xB6, 0x50, 0x42, 0x6B, 0xA1, 0xA4, 0x16, 0x4B, 0x2A, 0x31, 0xB5, 0x16, 0x63, 0x6D, 0xAD, 0xC5, 0x18, 0x4A, 0x69,
        0xAD, 0xA4, 0x12, 0x5B, 0x29, 0xA9, 0xC5, 0x16, 0x5B, 0x8D, 0xAD, 0xB5, 0x58, 0x53, 0x4B, 0x35, 0x96, 0x92, 0x62, 0x6C, 0xAD, 0xD5, 0xD8, 0x4A,
        0x2D, 0x39, 0xD6, 0x5A, 0x6B, 0x4A, 0x2D, 0xD6, 0xD2, 0x52, 0x8C, 0xAD, 0xB5, 0x98, 0x5B, 0x4C, 0xB9, 0xC5, 0x58, 0x6B, 0x0D, 0x25, 0xB4, 0x16,
        0x4A, 0x69, 0xAD, 0x94, 0xD2, 0x5A, 0x4A, 0xAD, 0xC5, 0xD6, 0x5A, 0xAD, 0xA1, 0x94, 0xD6, 0x4A, 0x2A, 0xB1, 0x95, 0x92, 0x5A, 0x6C, 0xAD, 0xD5,
        0xD8, 0x5A, 0x8C, 0x35, 0x94, 0xD2, 0x62, 0x29, 0x29, 0xB5, 0x90, 0x4A, 0x6C, 0xAD, 0xB5, 0x58, 0x5B, 0x6C, 0x35, 0xA6, 0x96, 0x62, 0x6C, 0xB1,
        0xD5, 0x58, 0x52, 0x8B, 0x31, 0xC6, 0x58, 0x73, 0x4B, 0xB5, 0xD5, 0x94, 0x5A, 0x8B, 0xAD, 0xB5, 0x58, 0x4B, 0x2B, 0x35, 0xC6, 0x18, 0x6B, 0x6E,
        0x35, 0xE5, 0x52, 0x00, 0x00, 0xC0, 0x80, 0x03, 0x00, 0x40, 0x80, 0x09, 0x65, 0xA0, 0xD0, 0x90, 0x95, 0x00, 0x40, 0x14, 0x00, 0x00, 0x60, 0x0C,
        0x63, 0x8C, 0x41, 0x68, 0x14, 0x72, 0xCC, 0x39, 0x29, 0x8D, 0x52, 0xCE, 0x39, 0x27, 0x25, 0x73, 0x0E, 0x42, 0x08, 0x29, 0x65, 0xCE, 0x41, 0x08,
        0x21, 0xA5, 0xCE, 0x39, 0x08, 0xA5, 0xB4, 0xD4, 0x39, 0x07, 0xA1, 0x94, 0x94, 0x42, 0x29, 0x29, 0xA5, 0x14, 0x5B, 0x28, 0x25, 0xA5, 0xD6, 0x5A,
        0x2C, 0x00, 0x00, 0xA0, 0xC0, 0x01, 0x00, 0x20, 0xC0, 0x06, 0x4D, 0x89, 0xC5, 0x01, 0x0A, 0x0D, 0x59, 0x09, 0x00, 0x44, 0x01, 0x00, 0x20, 0xC6,
        0x28, 0xC5, 0x18, 0x84, 0xC6, 0x20, 0xA5, 0x18, 0x83, 0xD0, 0x18, 0xA3, 0x14, 0x63, 0x10, 0x2A, 0xA5, 0x18, 0x73, 0x0E, 0x42, 0xA5, 0x14, 0x63,
        0xCE, 0x41, 0xC8, 0x18, 0x73, 0xCE, 0x41, 0x29, 0x19, 0x63, 0xCE, 0x41, 0x27, 0x25, 0x84, 0x10, 0x42, 0x29, 0xA5, 0x84, 0x10, 0x42, 0x28, 0xA5,
        0x94, 0x02, 0x00, 0x00, 0x0A, 0x1C, 0x00, 0x00, 0x02, 0x6C, 0xD0, 0x94, 0x58, 0x1C, 0xA0, 0xD0, 0x90, 0x15, 0x01, 0x40, 0x14, 0x00, 0x00, 0x60,
        0x0C, 0x62, 0x0C, 0x31, 0x86, 0x20, 0x74, 0x52, 0x3A, 0x29, 0x11, 0x84, 0x4C, 0x4A, 0x27, 0xA5, 0x91, 0x12, 0x5A, 0x0B, 0x29, 0x65, 0x96, 0x4A,
        0x8A, 0x25, 0xC6, 0xCC, 0x5A, 0x89, 0xAD, 0xC4, 0xD8, 0x48, 0x09, 0xAD, 0x85, 0xD6, 0x32, 0x6B, 0x25, 0xC6, 0xD2, 0x62, 0x46, 0xAD, 0xC4, 0x58,
        0x62, 0x2A, 0x00, 0x00, 0xEC, 0xC0, 0x01, 0x00, 0xEC, 0xC0, 0x42, 0x28, 0x34, 0x64, 0x25, 0x00, 0x90, 0x07, 0x00, 0x40, 0x18, 0xA3, 0x14, 0x63,
        0xCE, 0x39, 0x67, 0x10, 0x62, 0xCC, 0x39, 0x08, 0x21, 0x34, 0x08, 0x31, 0xE6, 0x1C, 0x84, 0x10, 0x2A, 0xC6, 0x9C, 0x73, 0x0E, 0x42, 0x08, 0x15,
        0x63, 0xCE, 0x39, 0x07, 0x21, 0x84, 0xCE, 0x39, 0xE7, 0x20, 0x84, 0x10, 0x42, 0xE7, 0x9C, 0x73, 0x10, 0x42, 0x08, 0xA1, 0x83, 0x10, 0x42, 0x08,
        0xA5, 0x94, 0xD2, 0x41, 0x08, 0x21, 0x84, 0x52, 0x4A, 0xE9, 0x20, 0x84, 0x10, 0x42, 0x29, 0xA5, 0x74, 0x10, 0x42, 0x08, 0xA1, 0x94, 0x52, 0x0A,
        0x00, 0x00, 0x2A, 0x70, 0x00, 0x00, 0x08, 0xB0, 0x51, 0x64, 0x73, 0x82, 0x91, 0xA0, 0x42, 0x43, 0x56, 0x02, 0x00, 0x79, 0x00, 0x00, 0x80, 0x31,
        0x4A, 0x39, 0x27, 0x25, 0xA5, 0x46, 0x29, 0xC6, 0x20, 0xA4, 0x14, 0x5B, 0xA3, 0x14, 0x63, 0x10, 0x52, 0x6A, 0xAD, 0x62, 0x0C, 0x42, 0x4A, 0xAD,
        0xC5, 0x58, 0x31, 0x06, 0x21, 0xA5, 0xD6, 0x62, 0xEC, 0x20, 0xA4, 0xD4, 0x5A, 0x8C, 0xB5, 0x76, 0x10, 0x52, 0x6A, 0x2D, 0xC6, 0x5A, 0x43, 0x4A,
        0xAD, 0xC5, 0x58, 0x6B, 0xCE, 0x21, 0xA5, 0xD6, 0x62, 0xAC, 0x35, 0xD7, 0xD4, 0x5A, 0x8C, 0xB5, 0xE6, 0xDC, 0x7B, 0x6A, 0x2D, 0xC6, 0x5A, 0x73,
        0xCE, 0xB9, 0x00, 0x00, 0xDC, 0x05, 0x07, 0x00, 0xB0, 0x03, 0x1B, 0x45, 0x36, 0x27, 0x18, 0x09, 0x2A, 0x34, 0x64, 0x25, 0x00, 0x90, 0x07, 0x00,
        0x40, 0x20, 0xA4, 0x14, 0x63, 0x8C, 0x39, 0x87, 0x94, 0x62, 0x8C, 0x31, 0xE7, 0x9C, 0x43, 0x4A, 0x31, 0xC6, 0x98, 0x73, 0xCE, 0x29, 0xC6, 0x18,
        0x73, 0xCE, 0x39, 0xE7, 0x14, 0x63, 0x8C, 0x39, 0xE7, 0x9C, 0x73, 0x8C, 0x31, 0xE7, 0x9C, 0x73, 0xCE, 0x39, 0xC6, 0x98, 0x73, 0xCE, 0x39, 0xE7,
        0x9C, 0x73, 0xCE, 0x39, 0xE7, 0xA0, 0x83, 0x90, 0x39, 0xE7, 0x9C, 0x73, 0xD0, 0x41, 0xE8, 0x9C, 0x73, 0xCE, 0x39, 0x08, 0x21, 0x74, 0xCE, 0x39,
        0xE7, 0x1C, 0x84, 0x10, 0x0A, 0x00, 0x00, 0x2A, 0x70, 0x00, 0x00, 0x08, 0xB0, 0x51, 0x64, 0x73, 0x82, 0x91, 0xA0, 0x42, 0x43, 0x56, 0x02, 0x00,
        0xE1, 0x00, 0x00, 0x80, 0x31, 0x94, 0x52, 0x4A, 0x29, 0xA5, 0x94, 0x52, 0x4A, 0xA8, 0xA3, 0x94, 0x52, 0x4A, 0x29, 0xA5, 0x94, 0x52, 0x02, 0x21,
        0xA5, 0x94, 0x52, 0x4A, 0x29, 0xA5, 0x94, 0x52, 0x4A, 0x29, 0xA5, 0x94, 0x52, 0x4A, 0x29, 0xA5, 0x94, 0x52, 0x4A, 0x29, 0xA5, 0x94, 0x52, 0x4A,
        0x29, 0xA5, 0x94, 0x52, 0x4A, 0x29, 0xA5, 0x94, 0x52, 0x4A, 0x29, 0xA5, 0x94, 0x52, 0x4A, 0x29, 0xA5, 0x94, 0x52, 0x4A, 0x29, 0xA5, 0x94, 0x52,
        0x4A, 0x29, 0xA5, 0x94, 0x52, 0x4A, 0x29, 0xA5, 0x94, 0x52, 0x4A, 0x29, 0xA5, 0x94, 0x52, 0x4A, 0x29, 0xA5, 0x94, 0x52, 0x4A, 0x29, 0xA5, 0x94,
        0x52, 0x4A, 0x29, 0xA5, 0x94, 0x52, 0x4A, 0x29, 0xA5, 0x94, 0x52, 0x4A, 0x29, 0xA5, 0x94, 0x52, 0x4A, 0x29, 0xA5, 0x94, 0x52, 0x4A, 0x29, 0xA5,
        0x94, 0x52, 0x4A, 0x29, 0xA5, 0x94, 0x52, 0x4A, 0x29, 0x95, 0x52, 0x4A, 0x29, 0xA5, 0x94, 0x52, 0x4A, 0x29, 0xA5, 0x94, 0x52, 0x4A, 0x29, 0xA5,
        0x00, 0x20, 0xDF, 0x0A, 0x07, 0x00, 0xFF, 0x07, 0x1B, 0x67, 0x58, 0x49, 0x3A, 0x2B, 0x1C, 0x0D, 0x2E, 0x34, 0x64, 0x25, 0x00, 0x10, 0x0E, 0x00,
        0x00, 0x18, 0xC3, 0x18, 0x84, 0x8C, 0x39, 0x27, 0x25, 0xA5, 0x86, 0x31, 0x08, 0xA5, 0x74, 0x4E, 0x4A, 0x49, 0x25, 0x35, 0x8C, 0x41, 0x28, 0xA5,
        0x73, 0x12, 0x52, 0x4A, 0x29, 0x83, 0xD0, 0x5A, 0x6A, 0xA5, 0xA4, 0xD2, 0x52, 0x4A, 0x19, 0x84, 0x94, 0x62, 0x0B, 0x21, 0x95, 0x94, 0x5A, 0x0A,
        0xA5, 0xB4, 0x56, 0x6B, 0x29, 0xA9, 0xB5, 0x94, 0x52, 0x28, 0x29, 0xC5, 0x1A, 0x4B, 0x4A, 0xA9, 0xA5, 0xD6, 0x32, 0xE7, 0x24, 0xA4, 0x92, 0x5A,
        0x4B, 0xAD, 0xB6, 0x98, 0x39, 0x07, 0xA5, 0xA4, 0xD6, 0x5A, 0x6A, 0xAD, 0xC5, 0x10, 0x42, 0x4A, 0xB1, 0xB5, 0xD6, 0x52, 0x6B, 0xB1, 0x75, 0x52,
        0x52, 0x49, 0xAD, 0xB5, 0xD6, 0x5A, 0x6D, 0x2D, 0xA4, 0x94, 0x5A, 0x6B, 0x2D, 0xC6, 0xD6, 0x62, 0x6C, 0x25, 0xA5, 0x96, 0x5A, 0x6B, 0xA9, 0xC5,
        0xD6, 0x5A, 0x4C, 0xA9, 0xB5, 0x16, 0x5B, 0x4B, 0x2D, 0xC6, 0xD6, 0x62, 0x4B, 0xAD, 0xC5, 0xD8, 0x62, 0x8B, 0x31, 0xC6, 0x1A, 0x0B, 0x00, 0xE0,
        0x6E, 0x70, 0x00, 0x80, 0x48, 0xB0, 0x71, 0x86, 0x95, 0xA4, 0xB3, 0xC2, 0xD1, 0xE0, 0x42, 0x43, 0x56, 0x02, 0x00, 0x21, 0x01, 0x00, 0x04, 0x32,
        0x4A, 0x39, 0xE7, 0x9C, 0x83, 0x10, 0x42, 0x08, 0x21, 0x52, 0x8A, 0x31, 0xE7, 0xA0, 0x83, 0x10, 0x42, 0x08, 0x21, 0x44, 0x4A, 0x31, 0xE6, 0x9C,
        0x83, 0x10, 0x42, 0x08, 0x21, 0x84, 0x8C, 0x31, 0xE7, 0x20, 0x84, 0x10, 0x42, 0x08, 0xA1, 0x94, 0x90, 0x31, 0xE6, 0x1C, 0x84, 0x10, 0x42, 0x08,
        0x21, 0x84, 0x52, 0x3A, 0xE7, 0x20, 0x84, 0x50, 0x4A, 0x09, 0xA5, 0x94, 0x52, 0x4A, 0xE7, 0x1C, 0x84, 0x10, 0x42, 0x08, 0xA5, 0x94, 0x52, 0x4A,
        0x09, 0x21, 0x84, 0x10, 0x42, 0x28, 0xA5, 0x94, 0x52, 0x4A, 0x29, 0x21, 0x84, 0x10, 0x4A, 0x29, 0xA5, 0x94, 0x52, 0x4A, 0x29, 0x25, 0x84, 0x10,
        0x42, 0x28, 0xA5, 0x94, 0x52, 0x4A, 0x29, 0xA5, 0x84, 0x10, 0x42, 0x28, 0xA5, 0x94, 0x52, 0x4A, 0x29, 0xA5, 0x94, 0x10, 0x42, 0x28, 0xA5, 0x94,
        0x52, 0x4A, 0x29, 0xA5, 0x94, 0x12, 0x42, 0x08, 0xA1, 0x94, 0x52, 0x4A, 0x29, 0xA5, 0x94, 0x52, 0x42, 0x08, 0xA5, 0x94, 0x52, 0x4A, 0x29, 0xA5,
        0x94, 0x52, 0x4A, 0x28, 0x21, 0x84, 0x52, 0x4A, 0x29, 0xA5, 0x94, 0x52, 0x4A, 0x09, 0x25, 0x94, 0x52, 0x4A, 0x29, 0xA5, 0x94, 0x52, 0x4A, 0x29,
        0x21, 0x94, 0x52, 0x4A, 0x29, 0xA5, 0x94, 0x52, 0x4A, 0x29, 0xA5, 0x00, 0x00, 0x80, 0x03, 0x07, 0x00, 0x80, 0x00, 0x23, 0xE8, 0x24, 0xA3, 0xCA,
        0x22, 0x6C, 0x34, 0xE1, 0xC2, 0x03, 0x10, 0x00, 0x00, 0x00, 0x02, 0x00, 0x02, 0x4C, 0x00, 0x81, 0x01, 0x82, 0x82, 0x51, 0x08, 0x02, 0x84, 0x11,
        0x08, 0x00, 0x00, 0x00, 0x00, 0x00, 0x08, 0x00, 0xF8, 0x00, 0x00, 0x48, 0x0A, 0x80, 0x88, 0x88, 0x68, 0xE6, 0x0C, 0x0E, 0x10, 0x12, 0x14, 0x16,
        0x18, 0x1A, 0x1C, 0x1E, 0x20, 0x22, 0x24, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x04, 0x4F, 0x67, 0x67, 0x53,
        0x00, 0x04, 0x4F, 0x04, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x7D, 0x13, 0x81, 0xAD, 0x02, 0x00, 0x00, 0x00, 0x71, 0xF1, 0x57, 0x53, 0x06, 0x13,
        0x15, 0x14, 0x13, 0x13, 0x1A, 0x86, 0x92, 0xC2, 0xE2, 0x15, 0xC0, 0xFB, 0x8F, 0x03, 0x00, 0x00, 0x00, 0x22, 0x2E, 0x1A, 0x35, 0x69, 0x16, 0x00,
        0x92, 0x93, 0xEE, 0x20, 0xF3, 0x00, 0x00, 0x00, 0x00, 0x60, 0xF6, 0x8C, 0x02, 0x00, 0x00, 0xDC, 0x75, 0xD9, 0x2D, 0x00, 0x00, 0x96, 0x93, 0x20,
        0x93, 0x79, 0x00, 0x00, 0x00, 0x00, 0x70, 0xBB, 0x78, 0x00, 0x00, 0xA0, 0x7B, 0xEF, 0x8F, 0xD3, 0x00, 0x92, 0x93, 0xEE, 0x20, 0xF3, 0x00, 0x00,
        0x00, 0x00, 0x20, 0xAB, 0x9B, 0x00, 0x00, 0x40, 0x07, 0x67, 0x16, 0x00, 0x8A, 0xD3, 0xBE, 0xE5, 0x5E, 0x01, 0xFC, 0xFD, 0x02, 0x00, 0x00, 0x00,
        0xAC, 0x39, 0x53, 0x87, 0x23, 0x02, 0x00, 0x72, 0xCF, 0x49, 0x53, 0x7B, 0x05, 0xF0, 0xE7, 0x5F, 0x61, 0x06, 0x04, 0x1A, 0x00, 0x80, 0xC2, 0xF9,
        0xE1, 0xFC, 0x95, 0x95, 0x00, 0x74, 0xA2, 0xD8, 0x4C,
    };
    // (update 363) the same sine as FLAC, mono at 11025 Hz (ffmpeg's flac encoder; its padding and tag blocks taken out)
    const uint8_t SineFlac[] = {
        0x66, 0x4C, 0x61, 0x43, 0x80, 0x00, 0x00, 0x22, 0x04, 0x80, 0x04, 0x80, 0x00, 0x01, 0x6A, 0x00, 0x01, 0x6A, 0x02, 0xB1, 0x10, 0xF0, 0x00, 0x00,
        0x04, 0x4F, 0x5E, 0x0A, 0x40, 0xF9, 0xDB, 0xF3, 0x1E, 0x95, 0xE1, 0x16, 0xC3, 0x7A, 0xC7, 0xBA, 0x48, 0xDC, 0xFF, 0xF8, 0x7D, 0x08, 0x00, 0x04,
        0x4E, 0x2B, 0x11, 0x29, 0x4E, 0x00, 0x00, 0x03, 0xF8, 0x07, 0xB0, 0x0A, 0xEE, 0x0D, 0x7C, 0x0F, 0x33, 0x0F, 0xF6, 0x0F, 0xBA, 0xE6, 0xA0, 0xAA,
        0x17, 0xD7, 0xF9, 0xAB, 0xC2, 0xBF, 0x82, 0xFF, 0x7D, 0xC0, 0x47, 0x02, 0x44, 0x00, 0x07, 0x25, 0xA7, 0x72, 0x49, 0x24, 0x86, 0x49, 0x3F, 0xB4,
        0xC9, 0x92, 0x19, 0x08, 0x43, 0x33, 0x2E, 0xFE, 0x49, 0x90, 0x92, 0x49, 0x3C, 0xD6, 0x74, 0x99, 0x21, 0x24, 0x24, 0x93, 0x9A, 0xFE, 0x70, 0x86,
        0x12, 0x48, 0x4C, 0xFF, 0x4F, 0x27, 0x21, 0x09, 0xC9, 0x39, 0x54, 0xBC, 0xC9, 0x24, 0x84, 0x86, 0x4B, 0x25, 0x79, 0xC9, 0x92, 0x48, 0x12, 0x67,
        0x09, 0x52, 0xCF, 0x92, 0x49, 0x20, 0x49, 0x24, 0xCC, 0xB7, 0xE4, 0x99, 0x09, 0x21, 0x08, 0x7C, 0x3B, 0x65, 0x32, 0x64, 0x24, 0x90, 0x99, 0x92,
        0xA5, 0xF2, 0x72, 0x42, 0x48, 0x48, 0x49, 0xCF, 0x19, 0xA7, 0x21, 0x32, 0x12, 0x49, 0x3C, 0x35, 0x3E, 0x4A, 0x48, 0x4C, 0x24, 0x26, 0x7A, 0x5B,
        0x3C, 0x90, 0xC9, 0x0C, 0x92, 0x74, 0xED, 0x9C, 0x92, 0x4C, 0x24, 0x92, 0x67, 0xA5, 0xCE, 0x61, 0x24, 0x84, 0x24, 0x93, 0x96, 0x5D, 0x32, 0x92,
        0x42, 0x49, 0x93, 0x3F, 0x57, 0x32, 0x72, 0x12, 0x49, 0x26, 0x4D, 0xB9, 0x99, 0x61, 0x09, 0x24, 0x84, 0x99, 0xA7, 0xFE, 0x42, 0x19, 0x24, 0x90,
        0x9F, 0x35, 0x3C, 0x92, 0x48, 0x48, 0x64, 0x92, 0x72, 0xF7, 0x92, 0x64, 0x92, 0x49, 0x26, 0x7F, 0xB9, 0xC2, 0x19, 0x09, 0x92, 0x4E, 0x95, 0xF2,
        0x92, 0x64, 0x21, 0x26, 0x43, 0xA4, 0xDF, 0xC9, 0x84, 0x92, 0x61, 0x24, 0xFA, 0x55, 0x99, 0x24, 0x86, 0x42, 0x49, 0xE5, 0xEC, 0xF9, 0x26, 0x10,
        0x99, 0x09, 0x3C, 0xBF, 0x4C, 0x32, 0x42, 0x49, 0x08, 0x4D, 0x3E, 0xF9, 0x32, 0x4C, 0x24, 0x93, 0x21, 0xA9, 0xAE, 0x4C, 0x84, 0xC8, 0x49, 0x32,
        0x65, 0xE3, 0xCC, 0x93, 0x09, 0x09, 0x24, 0x92, 0xF3, 0x79, 0x26, 0x42, 0x12, 0x42, 0x43, 0x33, 0xCD, 0x7C, 0x98, 0x64, 0x21, 0x92, 0x4E, 0x6F,
        0x9A, 0x49, 0x24, 0x24, 0x93, 0x09, 0xF7, 0xB6, 0x4A, 0x42, 0x18, 0x48, 0x49, 0xC9, 0x75, 0xE7, 0x21, 0x32, 0x12, 0x4C, 0x3C, 0xD7, 0x79, 0x24,
        0x92, 0x49, 0x21, 0xFD, 0x37, 0x24, 0xC8, 0x49, 0x24, 0x92, 0x7F, 0x6F, 0xC9, 0x24, 0x21, 0x24, 0x93, 0x2C, 0xDE, 0x72, 0x12, 0x48, 0x49, 0x09,
        0x92, 0x66, 0xBE, 0xCC, 0x90, 0xC9, 0x0C, 0x93, 0xD3, 0x7C, 0x93, 0x09, 0x24, 0x84, 0x93, 0xFD, 0xF9, 0x09, 0x0A, 0x3A,
    };
}

TEST("ogg: decoded and made the sample's rate; something that isn't Ogg says why")
{
    std::string error;
    auto pcm = DecodeOgg(SineOgg, 22050, error);
    REQUIRE(pcm.has_value());
    CHECK(pcm->size() >= size_t(2150) && pcm->size() <= size_t(2260));   // 0.1 s at 22050
    int peak = 0;
    for (int16_t v : *pcm) peak = std::max(peak, std::abs(int(v)));
    CHECK(peak > 1000);                                                   // (ffmpeg's sine is at 1/8: about 4096)
    auto stereo = DecodeOgg(SineOgg, 22050, error, 2);
    REQUIRE(stereo.has_value());
    CHECK(stereo->size() == pcm->size() * 2);
    const uint8_t junk[] = { 'O', 'g', 'g', 'S', 0, 0, 0, 0 };
    CHECK(!DecodeOgg(junk, 22050, error).has_value());
    CHECK(!DecodeOgg(std::vector<uint8_t>{ 'R', 'I', 'F', 'F' }, 22050, error).has_value());
}

TEST("flac: decoded and made the sample's rate, told from its first bytes too; something that isn't FLAC says why")
{
    std::string error;
    auto pcm = DecodeFlac(SineFlac, 22050, error);
    REQUIRE(pcm.has_value());
    CHECK(pcm->size() >= size_t(2150) && pcm->size() <= size_t(2260));   // 0.1 s at 22050
    int peak = 0;
    for (int16_t v : *pcm) peak = std::max(peak, std::abs(int(v)));
    CHECK(peak > 1000);
    auto stereo = DecodeAudio(SineFlac, 22050, error, 2);
    REQUIRE(stereo.has_value());
    CHECK(stereo->size() == pcm->size() * 2);
    const uint8_t junk[] = { 'f', 'L', 'a', 'C', 0, 0, 0, 0 };
    CHECK(!DecodeFlac(junk, 22050, error).has_value());
    CHECK(!DecodeFlac(SineOgg, 22050, error).has_value());
}

TEST("loose sounds: a FLAC (or any of the formats, told from its bytes) from a mod's folder replaces the sample")
{
    namespace fs = std::filesystem;
    const fs::path root = fs::temp_directory_path() / "wowtests-loose-flac";
    std::error_code ec;
    fs::remove_all(root, ec);
    fs::create_directories(root / "game", ec);
    fs::create_directories(root / "mod" / "SFX", ec);
    {
        std::ofstream out(root / "mod" / "SFX" / "Crank1.flac", std::ios::binary);
        out.write(reinterpret_cast<const char*>(SineFlac), sizeof SineFlac);
    }
    GameFiles files(root / "game");
    files.AddOverlayFirst(root / "mod");
    SoundLibrary library(files);
    std::string logged;
    library.log = [&](const std::string& line) { logged += line + "\n"; };
    auto pcm = library.Load(SoundSample{ "Crank1", false, 22050 });
    REQUIRE(pcm.has_value());
    CHECK(pcm->size() >= size_t(2150) && pcm->size() <= size_t(2260));
    CHECK(logged.find("Crank1.flac") != std::string::npos);
    CHECK(!library.Load(SoundSample{ "Missing", false, 22050 }).has_value());
    fs::remove_all(root, ec);
}

// (update 279, the network game, docs/NETWORK.md N0.8) the game's own sine and cosine give the same bits on every
// system: the 4096 headings' values (and a whole power) hashed against what Linux's GCC and Clang builds give; a
// different hash on Windows or macOS means a lockstep game between them would go out of step
TEST("detmath: sine and cosine the same bits everywhere")
{
    Hash h;
    for (int k = 0; k < 4096; k++)
    {
        const double a = double(k) * 0.000244140625 * 6.283185307;
        const double s = detmath::Sin(a), c = detmath::Cos(a);
        h.Bytes(&s, 8);
        h.Bytes(&c, 8);
    }
    const double p = detmath::PowInt(1.37, 8);
    h.Bytes(&p, 8);
    CHECK_EQ(h.Value(), 0x9ff2973162ffed15ull);
    CHECK(std::fabs(detmath::Sin(1.0) - std::sin(1.0)) < 1e-15);
    CHECK(std::fabs(detmath::Cos(-2.5) - std::cos(-2.5)) < 1e-15);
}

// (update 282) the arctangent, arcsine and tangent the same way: a grid of points' angles (the war map's headings,
// the bridges' slopes), against the library's within an ulp or so
TEST("detmath: arctangent and arcsine the same bits everywhere")
{
    Hash h;
    for (int y = -40; y <= 40; y++)
        for (int x = -40; x <= 40; x++)
        {
            const double a = detmath::Atan2(double(y) * 3.7, double(x) * 2.9);
            h.Bytes(&a, 8);
            CHECK(std::fabs(a - std::atan2(double(y) * 3.7, double(x) * 2.9)) < 1e-15);
        }
    for (int k = -1000; k <= 1000; k++)
    {
        const double s = detmath::Asin(double(k) / 1000.0), t = detmath::Tan(double(k) / 700.0);
        h.Bytes(&s, 8);
        h.Bytes(&t, 8);
        CHECK(std::fabs(s - std::asin(double(k) / 1000.0)) < 1e-14);
    }
    CHECK_EQ(h.Value(), 0x3a0ab2d74f3653e1ull);
}

// (round 408, the owner: boats never spawned on land in the made maps, "with enough space")
TEST("made battle maps: every coastal one has a stretch of sea an Ironclad fits in")
{
    int remade = 0;
    for (int w : { 97, 129, 161 })
        for (uint64_t seed = 1; seed <= 100; seed++)
        {
            const uint64_t s = seed * 7919 + uint64_t(w);
            const auto plain = wow::landmaker::MakeLand(s, w, w, wow::package::WaterFor(false));
            const auto land = wow::landmaker::MakeSeaLand(s, w, w, wow::package::WaterFor(false));
            CHECK(wow::landmaker::LargestSeaSquare(land) >= wow::landmaker::ShipRoom);
            if (wow::landmaker::LargestSeaSquare(plain) >= wow::landmaker::ShipRoom) CHECK(plain.heights == land.heights);
            else remade++;
        }
    CHECK(remade > 0);   // the noise does leave some without, so the check is doing something
}

// (round 534, V034-PLAN.md 3.4) the borrowed map's scenery kept on a made land where it can stand
TEST("landmaker: scenery kept, moved and left out by the made land")
{
    // 20 x 20 cells, all dry and flat but a lake in the middle (cells 8-11) and a steep cell at (2, 2)
    wow::Terrain t;
    t.width = t.height = 21;
    t.header[9] = 1310982;
    t.tiles.assign(20 * 20, 4);
    for (int y = 8; y < 12; y++) for (int x = 8; x < 12; x++) t.tiles[size_t(y) * 20 + size_t(x)] = 1;
    t.tiles[2 * 20 + 2] = 4 | (9 << 4);
    auto at = [](int cx, int cy) { return std::pair<int, int>{ cx * 20 + 10, cy * 20 + 10 }; };
    std::vector<wow::SceneryObject> list;
    auto add = [&](int type, int cx, int cy) { wow::SceneryObject o; o.type = type; std::tie(o.x, o.y) = at(cx, cy); list.push_back(o); };
    add(0xD5, 15, 15);      // a tree on dry land: kept
    add(0xD5, 9, 9);        // a tree in the lake: moved to the shore
    add(0x2C0, 16, 4);      // a house far from water: kept
    add(0x2C0, 7, 10);      // a house by the lake (round 536: its own cell dry): kept
    add(0x2C0, 10, 10);     // a house in the lake: left out
    add(995, 10, 10);       // a river's sound marker in the lake (draws nothing): kept
    wow::SceneryObject bridge; bridge.type = 445;       // a bridge with an end in the lake: left out
    std::tie(bridge.extra[0], bridge.extra[1]) = at(9, 9);
    std::tie(bridge.extra[2], bridge.extra[3]) = at(14, 9);
    bridge.x = bridge.extra[0]; bridge.y = bridge.extra[1];
    list.push_back(bridge);
    wow::landmaker::SceneryKept n;
    const auto kept = wow::landmaker::KeepScenery(t, list, &n);
    CHECK_EQ(n.kept, 4);
    CHECK_EQ(n.moved, 1);
    CHECK_EQ(n.dropped, 2);
    CHECK_EQ(int(kept.size()), 5);
    CHECK_EQ(kept[0].x, list[0].x);
    CHECK_EQ(kept[1].type, 0xD5);
    const int mx = kept[1].x * 65536 / 1310982, my = kept[1].y * 65536 / 1310982;
    CHECK(mx == 7 || my == 7);           // the nearest ring: the cell just outside the lake
    CHECK_EQ(kept[2].x, list[2].x);
    CHECK_EQ(kept[3].x, list[3].x);
    CHECK_EQ(kept[4].type, 995);
    CHECK(n.each == (std::vector<uint8_t>{ 0, 1, 0, 0, 2, 0, 2 }));
    // (round 537) with the borrowed map: the house in the lake stands where the original's lake is too; where the
    // original had dry land under it, still left out
    wow::Terrain borrowed = t;
    wow::landmaker::SceneryKept b;
    wow::landmaker::KeepScenery(t, list, &b, &borrowed);
    CHECK(b.each == (std::vector<uint8_t>{ 0, 1, 0, 0, 0, 0, 2 }));
    borrowed.tiles[10 * 20 + 10] = 4;
    wow::landmaker::KeepScenery(t, list, &b, &borrowed);
    CHECK(b.each == (std::vector<uint8_t>{ 0, 1, 0, 0, 2, 0, 2 }));
}

// (round 570, V034-PLAN.md 5.5 / 5.9, mapgrow=) a borrowed map made larger: its heights spread over the new grid,
// its water kept where it was, each cell's ground the original's under it; the scenery moved out with it, and a
// place taken there and back the same place
TEST("landmaker: a borrowed map made larger, its scenery moved out with it (round 570)")
{
    wow::Terrain t;
    t.width = t.height = 21;
    t.header[9] = 1310982;
    t.tiles.assign(20 * 20, 4);
    t.heights.assign(21 * 21, 0);
    for (int y = 0; y < 21; y++) for (int x = 0; x < 21; x++) t.heights[size_t(y) * 21 + size_t(x)] = uint8_t(x < 5 ? 0 : 10 + x);
    for (int y = 0; y < 20; y++) t.tiles[size_t(y) * 20 + 19] = 7;
    const wow::Terrain e = wow::landmaker::Enlarged(t, 41, 41);
    CHECK_EQ(e.width, 41);
    CHECK_EQ(e.height, 41);
    CHECK_EQ(int(e.heights.size()), 41 * 41);
    CHECK_EQ(int(e.tiles.size()), 40 * 40);
    CHECK_EQ(int(e.header[0]), 41);
    CHECK_EQ(int(e.header[2]), 41 * 41);
    CHECK_EQ(int(e.header[4]), int((int64_t(40) * 1310982) >> 16));
    CHECK_EQ(int(e.heights[0]), 0);                     // the water where it was
    CHECK_EQ(int(e.heights[7]), 0);
    CHECK_EQ(int(e.heights[40]), int(t.heights[20]));   // the far edge the original's
    CHECK(e.heights[30] > e.heights[20] && e.heights[30] < e.heights[40]);   // rising between the original's own
    CHECK_EQ(int(e.tiles[39]), 7);                      // the ground the original's cell under it
    CHECK_EQ(int(e.tiles[0]), 4);
    CHECK(wow::landmaker::Enlarged(t, 21, 21).heights == t.heights);   // not larger: the same
    // the scenery out and back
    std::vector<wow::SceneryObject> list(2);
    list[0].type = 0xD5; list[0].x = 12345; list[0].y = 6789;
    list[1].type = 445; list[1].x = 100; list[1].y = 200;
    list[1].extra[0] = 100; list[1].extra[1] = 200; list[1].extra[2] = 3001; list[1].extra[3] = 4003;
    const double sx = 41.0 / 21.0, sy = 1.5;
    const auto out = wow::landmaker::ScaledScenery(list, sx, sy);
    CHECK_EQ(out[0].x, wow::landmaker::ScaleWorld(12345, sx));
    CHECK_EQ(out[0].y, wow::landmaker::ScaleWorld(6789, sy));
    CHECK_EQ(out[1].extra[2], wow::landmaker::ScaleWorld(3001, sx));
    CHECK_EQ(out[1].extra[3], wow::landmaker::ScaleWorld(4003, sy));
    for (int v = 0; v < 40000; v += 7)
    {
        CHECK_EQ(wow::landmaker::ScaleWorld(wow::landmaker::ScaleWorld(v, sx), 1.0 / sx), v);
        CHECK_EQ(wow::landmaker::ScaleWorld(wow::landmaker::ScaleWorld(v, 2.0), 0.5), v);
    }
}

// (round 539, V034-PLAN.md 3.4, lands=3) the original's towns moved by the seed: a town and its ground swapped with
// open country, nothing put in the water, on a bridge, on another town or by a place kept clear
TEST("landmaker: towns moved by the seed, clear of water, bridges and the sites")
{
    // 60 x 60 cells, dry and flat but a lake (cells 0-59 x 40-59: the bottom third); heights rising to the right
    wow::Terrain t;
    t.width = t.height = 61;
    t.header[9] = 1310982;
    t.tiles.assign(60 * 60, 4);
    t.heights.assign(61 * 61, 0);
    for (int y = 0; y < 61; y++) for (int x = 0; x < 61; x++) t.heights[size_t(y) * 61 + size_t(x)] = uint8_t(10 + x);
    for (int y = 40; y < 60; y++) for (int x = 0; x < 60; x++) t.tiles[size_t(y) * 60 + size_t(x)] = 1;
    auto at = [](int cx, int cy) { return std::pair<int, int>{ cx * 20 + 10, cy * 20 + 10 }; };
    std::vector<wow::SceneryObject> list;
    auto add = [&](int type, int cx, int cy) { wow::SceneryObject o; o.type = type; std::tie(o.x, o.y) = at(cx, cy); list.push_back(o); };
    add(0x2C0, 10, 10); add(0x2C0, 12, 11); add(272, 11, 13);     // a town of two houses and a lamp
    add(0x2C0, 30, 37);                                             // a farm by the lake: stays (water in its square)
    add(0xD5, 45, 10);                                              // a tree in open country
    add(995, 11, 11);                                               // the town's sound marker
    wow::SceneryObject bridge; bridge.type = 445;
    std::tie(bridge.extra[0], bridge.extra[1]) = at(50, 30);
    std::tie(bridge.extra[2], bridge.extra[3]) = at(50, 33);
    bridge.x = bridge.extra[0]; bridge.y = bridge.extra[1];
    list.push_back(bridge);
    const std::vector<std::pair<int, int>> clear = { at(5, 30) };
    for (uint64_t seed = 1; seed <= 20; seed++)
    {
        const auto moves = wow::landmaker::PlanTownMoves(seed, t, list, clear);
        CHECK_EQ(int(moves.size()), 1);
        if (moves.size() != 1) continue;
        const auto& m = moves[0];
        CHECK(m.x0 == 6 && m.y0 == 6 && m.x1 == 17 && m.y1 == 18);  // the town and 4 cells round it
        const int tx = m.x0 + m.dx, ty = m.y0 + m.dy, bw = m.x1 - m.x0, bh = m.y1 - m.y0;
        CHECK(ty + bh <= 40);                                       // not in the lake
        CHECK(!(50 >= tx - 1 && 50 < tx + bw + 1 && 30 >= ty - 1 && 33 < ty + bh + 1));   // not on the bridge
        CHECK(!(5 >= tx - 6 && 5 < tx + bw + 6 && 30 >= ty - 6 && 30 < ty + bh + 6));     // clear of the site
        CHECK(tx >= m.x1 + 2 || tx + bw + 2 <= m.x0 || ty >= m.y1 + 2 || ty + bh + 2 <= m.y0);   // not onto itself
        // the scenery: the town's to its new place, the order kept, the bridge where it was
        const auto moved = wow::landmaker::MoveScenery(list, moves, t);
        CHECK_EQ(int(moved.size()), int(list.size()));
        CHECK_EQ(moved[0].x, list[0].x + int((int64_t(m.dx) * 1310982) >> 16));
        CHECK_EQ(moved[2].y, list[2].y + int((int64_t(m.dy) * 1310982) >> 16));
        CHECK_EQ(moved[3].x, list[3].x);
        CHECK_EQ(moved[5].x, moved[0].x - list[0].x + list[5].x);   // its sound marker with it
        CHECK_EQ(moved[6].x, list[6].x);
        // its ground: the town's heights where it goes, the open country's where it was
        const wow::Terrain swapped = wow::landmaker::MovedOriginal(t, moves);
        CHECK_EQ(int(swapped.heights[size_t(ty + 2) * 61 + size_t(tx + 2)]), int(t.heights[size_t(m.y0 + 2) * 61 + size_t(m.x0 + 2)]));
        CHECK_EQ(int(swapped.heights[size_t(m.y0 + 2) * 61 + size_t(m.x0 + 2)]), int(t.heights[size_t(ty + 2) * 61 + size_t(tx + 2)]));
        // its painting: each cell of the two squares takes the other's
        const auto shifts = wow::landmaker::TownShifts(moves, 60, 60);
        CHECK_EQ(int(shifts[(size_t(ty) * 60 + size_t(tx)) * 2]), -m.dx);
        CHECK_EQ(int(shifts[(size_t(m.y0) * 60 + size_t(m.x0)) * 2 + 1]), m.dy);
        CHECK_EQ(int(shifts[(size_t(0) * 60 + size_t(59)) * 2]), 0);
    }
    // the same seed, the same plan; another seed, another place
    const auto a = wow::landmaker::PlanTownMoves(7, t, list, clear), b = wow::landmaker::PlanTownMoves(7, t, list, clear);
    CHECK(a.size() == 1 && b.size() == 1 && a[0].dx == b[0].dx && a[0].dy == b[0].dy);
    int differ = 0;
    for (uint64_t seed = 1; seed <= 20; seed++)
    {
        const auto c = wow::landmaker::PlanTownMoves(seed, t, list, clear);
        if (c.size() == 1 && (c[0].dx != a[0].dx || c[0].dy != a[0].dy)) differ++;
    }
    CHECK(differ >= 10);
}

// (round 541, lands=4) new villages: copies of the original's own put in free squares, the original's left where it is;
// and every made cell drawable
TEST("landmaker: new villages copied from the original's, every cell drawable")
{
    wow::Terrain t;
    t.width = t.height = 61;
    t.header[9] = 1310982;
    t.tiles.assign(60 * 60, 4);
    t.heights.assign(61 * 61, 20);
    for (int x = 0; x < 61; x++) t.heights[size_t(30) * 61 + size_t(x)] = 40;      // a ridge row, to tell the ground apart
    auto at = [](int cx, int cy) { return std::pair<int, int>{ cx * 20 + 10, cy * 20 + 10 }; };
    std::vector<wow::SceneryObject> list;
    auto add = [&](int type, int cx, int cy) { wow::SceneryObject o; o.type = type; std::tie(o.x, o.y) = at(cx, cy); list.push_back(o); };
    add(0x2C0, 10, 10); add(272, 11, 12);       // a village: a house and a lamp
    add(0xD5, 50, 50);                          // a tree in the fields
    int copies = 0;
    for (uint64_t seed = 1; seed <= 10; seed++)
    {
        const auto moves = wow::landmaker::PlanTownMoves(seed, t, list, {}, 4, false, 100);
        for (const auto& m : moves)
        {
            CHECK(m.copy);
            copies++;
            const auto out = wow::landmaker::MoveScenery(list, moves, t);
            // the village's own where it was, its copy added after the list's own
            CHECK_EQ(out[0].x, list[0].x);
            CHECK(int(out.size()) >= int(list.size()) + 2 - 1);
            const auto& c = out[out.size() - 2];
            CHECK_EQ(c.type, 0x2C0);
            CHECK_EQ(c.x, list[0].x + int((int64_t(m.dx) * 1310982) >> 16));
            // its ground copied, the original's own as it was
            const wow::Terrain g = wow::landmaker::MovedOriginal(t, moves);
            CHECK_EQ(int(g.heights[size_t(m.y0 + 1) * 61 + size_t(m.x0 + 1)]), int(t.heights[size_t(m.y0 + 1) * 61 + size_t(m.x0 + 1)]));
            const auto shifts = wow::landmaker::TownShifts(moves, 60, 60);
            CHECK_EQ(int(shifts[(size_t(m.y0) * 60 + size_t(m.x0)) * 2]), 0);
            CHECK_EQ(int(shifts[(size_t(m.y0 + m.dy) * 60 + size_t(m.x0 + m.dx)) * 2]), -m.dx);
        }
    }
    CHECK(copies >= 8);
    // a cliff too steep to draw (255 beside 1, at a large height scale) lowered until each cell fits
    wow::landmaker::Land l;
    l.width = l.height = 4;
    l.heights.assign(16, 1);
    l.heights[5] = 255;
    const int lowered = wow::landmaker::FitDrawable(l, 121176, 927004, 120);
    CHECK(lowered > 0);
    for (int r = 0; r + 1 < 4; r++)
        for (int c = 0; c + 1 < 4; c++)
        {
            int64_t top = INT64_MAX, bottom = INT64_MIN;
            for (int k = 0; k < 4; k++)
            {
                const int rr = r + (k >> 1), cc = c + (k & 1);
                const int64_t p = (int64_t(rr) * 927004 - int64_t(l.heights[size_t(rr) * 4 + size_t(cc)]) * 121176) >> 16;
                top = std::min(top, p); bottom = std::max(bottom, p);
            }
            CHECK(bottom - top <= 120);
        }
}

// (round 538, the catalogue) record 16's whole object name kept beside the four characters the game keeps
TEST("OBJ.ojd: a type's whole object name and its code")
{
    std::vector<uint8_t> b;
    auto rec = [&](int type) { b.push_back(0xFF); b.push_back(0); b.push_back(0); b.push_back(uint8_t(type)); b.push_back(uint8_t(type >> 8)); };
    rec(17); b.push_back(4); b.push_back(0);
    rec(15); b.push_back(0x10); b.push_back(0x01);         // type 272
    const std::string name = "OTYPE_StreetLamp";
    rec(16); b.push_back(uint8_t(name.size() + 1)); b.push_back(0);
    for (char c : name) b.push_back(uint8_t(c));
    b.push_back(0);
    const auto units = wow::ObjOjd::LoadUnits(b);
    CHECK(units.count(272) == 1);
    CHECK_EQ(units.at(272).objectName, name);
    CHECK_EQ(units.at(272).code, std::string("Lamp"));
}

// (round 537) a cell's slope from its rise in world units, as the original's maps measure it
TEST("landmaker: slopes measured at the map's height scale")
{
    using wow::landmaker::SlopeNibble;
    CHECK_EQ(int(SlopeNibble(10, 10, 10, 10, 65536)), 0);
    CHECK_EQ(int(SlopeNibble(10, 11, 10, 10, 65536)), 1);
    CHECK_EQ(int(SlopeNibble(10, 18, 10, 10, 65536)), 4);      // 8 world units
    CHECK_EQ(int(SlopeNibble(10, 50, 10, 10, 65536)), 5);      // 40: as far as vehicles climb
    CHECK_EQ(int(SlopeNibble(10, 51, 10, 10, 65536)), 6);
    CHECK_EQ(int(SlopeNibble(10, 50, 10, 10, 17572)), 4);      // the same rise on a map of a quarter the scale: 10 world units
    CHECK(int(SlopeNibble(0, 255, 0, 0, 1 << 20)) <= 15);
    CHECK_EQ(wow::landmaker::ClimbableRise(65536), 40);
    CHECK_EQ(wow::landmaker::ClimbableRise(17572), 149);
}

// (round 536) the made land's heights take the original's spread, and no slope steeper than the limit
TEST("landmaker: heights matched to the original's and slopes limited")
{
    wow::Terrain t;
    t.width = t.height = 41;
    t.heights.assign(41 * 41, 0);
    for (size_t i = 0; i < t.heights.size(); i++) t.heights[i] = uint8_t(1 + (i * 7) % 200);
    auto land = wow::landmaker::MakeLand(77, 41, 41, 0);
    for (uint8_t h : land.heights) CHECK(h > 0);           // water 0: no sea of its own
    wow::landmaker::MatchHeights(land, t);
    std::vector<uint8_t> a = land.heights, b = t.heights;
    std::sort(a.begin(), a.end());
    std::sort(b.begin(), b.end());
    CHECK(a == b);                                          // the same heights, as many of each
    land.heights[20 * 41 + 20] = 0;                         // a pond in the middle, held at 0
    wow::landmaker::LimitSlopes(land, nullptr, 4);
    CHECK_EQ(int(land.heights[20 * 41 + 20]), 0);
    for (int y = 0; y < 41; y++)
        for (int x = 0; x + 1 < 41; x++)
        {
            CHECK(std::abs(int(land.heights[size_t(y) * 41 + size_t(x)]) - int(land.heights[size_t(y) * 41 + size_t(x + 1)])) <= 4 ||
                  land.heights[size_t(y) * 41 + size_t(x)] == 0 || land.heights[size_t(y) * 41 + size_t(x + 1)] == 0);
        }
}

// (round 414) the player icons: an icon written and read back the same; a 4-bit one with its AND mask; the shipped ones
TEST("icons: a 32-bit icon written and read back, see-through kept")
{
    wow::IconImage a{ 32, 32, std::vector<uint32_t>(32 * 32) };
    for (int i = 0; i < 32 * 32; i++) a.rgba[size_t(i)] = (i % 7 == 0) ? 0u : 0xFF000000u | uint32_t(i * 2654435761u & 0xFFFFFF);
    const auto bytes = wow::EncodeIco(a);
    const wow::IconImage b = wow::DecodeIco(bytes);
    CHECK_EQ(b.width, 32);
    CHECK_EQ(b.height, 32);
    CHECK(a.rgba == b.rgba);
}

TEST("icons: a 4-bit icon's palette and AND mask")
{
    // 8 x 8, 4 bits: every pixel index 1 (red), the AND mask setting the top-left pixel see-through
    std::vector<uint8_t> bmp(40, 0);
    auto put32 = [&](size_t at, uint32_t v) { for (int i = 0; i < 4; i++) bmp[at + size_t(i)] = uint8_t(v >> (8 * i)); };
    put32(0, 40); put32(4, 8); put32(8, 16); bmp[12] = 1; bmp[14] = 4;
    for (int i = 0; i < 16; i++) { bmp.push_back(0); bmp.push_back(0); bmp.push_back(i == 1 ? 0xFF : 0); bmp.push_back(0); }
    for (int y = 0; y < 8; y++) for (int b = 0; b < 4; b++) bmp.push_back(0x11);
    for (int y = 0; y < 8; y++) { bmp.push_back(y == 7 ? 0x80 : 0); bmp.push_back(0); bmp.push_back(0); bmp.push_back(0); }
    std::vector<uint8_t> ico = { 0, 0, 1, 0, 1, 0, 8, 8, 16, 0, 1, 0, 4, 0 };
    for (int i = 0; i < 4; i++) ico.push_back(uint8_t(bmp.size() >> (8 * i)));
    ico.push_back(22); ico.push_back(0); ico.push_back(0); ico.push_back(0);
    ico.insert(ico.end(), bmp.begin(), bmp.end());
    const wow::IconImage img = wow::DecodeIco(ico);
    CHECK_EQ(img.width, 8);
    CHECK_EQ(img.rgba[0], 0u);
    CHECK_EQ(img.rgba[1], 0xFFFF0000u);
    CHECK_EQ(img.rgba[63], 0xFFFF0000u);
}

TEST("icons: the Icons folder's presets read, the largest image of each")
{
    int read = 0;
    for (const char* name : { "WoW Engine.ico", "WoWViewer.ico" })
    {
        std::ifstream f(std::string(WOWENGINE_SOURCE_DIR) + "/Icons/" + name, std::ios::binary);
        CHECK(f.good());
        if (!f) continue;
        std::vector<uint8_t> d((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
        const wow::IconImage img = wow::DecodeIco(d);
        CHECK_EQ(img.width, 48);
        int opaque = 0;
        for (uint32_t c : img.rgba) if (c >> 24) opaque++;
        CHECK(opaque > 48 * 48 / 4);
        read++;
    }
    CHECK_EQ(read, 2);
}

// (round 418, the owner: "the version ship with patch notes ... keep track of all the edits updates notes and numbers")
// the update number the build carries, the newest patch notes entry and the newest delivery row agree
TEST("version chain: WOWENGINE_UPDATE, PATCHNOTES.md's newest entry and SIEVE-UPDATES.md's newest row agree")
{
    auto readAll = [](const std::string& path) {
        std::ifstream f(path, std::ios::binary);
        return std::string((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
    };
    const std::string notes = readAll(std::string(WOWENGINE_SOURCE_DIR) + "/docs/PATCHNOTES.md");
    const std::string cmake = readAll(std::string(WOWENGINE_SOURCE_DIR) + "/CMakeLists.txt");
    const std::string log = readAll(std::string(WOWENGINE_SOURCE_DIR) + "/../SIEVE-UPDATES.md");
    auto numberAfter = [](const std::string& text, const std::string& key) {
        const size_t at = text.find(key);
        return at == std::string::npos ? -1 : std::atoi(text.c_str() + at + key.size());
    };
    const int update = numberAfter(cmake, "set(WOWENGINE_UPDATE ");
    const int newestNotes = numberAfter(notes, "## WoWEngine-update-");
    int newestRow = -1;
    for (size_t at = 0; (at = log.find("\n| ", at)) != std::string::npos; at++)
        if (const int n = std::atoi(log.c_str() + at + 3); n > newestRow) newestRow = n;
    CHECK(update > 0);
    CHECK_EQ(newestNotes, update);
    CHECK_EQ(newestRow, update);
}

// (round 430, core/Zip) a zip as Python writes one: a stored entry, a deflated one and one whose name climbs out of
// the folder; the first two come out whole (their CRCs checked), the third is refused
TEST("zip: stored and deflated entries taken out; a name out of the folder refused")
{
    namespace fs = std::filesystem;
    static const uint8_t Zip[] = { 0x50, 0x4B, 0x03, 0x04, 0x14, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x21, 0x00, 0x85, 0x33, 0x15, 0xCA, 0x12, 0x00, 0x00, 0x00, 0x12, 0x00, 0x00, 0x00, 0x09, 0x00, 0x00, 0x00, 0x46, 0x4D, 0x56, 0x2F, 0x41, 0x2E, 0x6D, 0x70, 0x34, 0x73, 0x74, 0x6F, 0x72, 0x65, 0x64, 0x20, 0x6D, 0x6F, 0x76, 0x69, 0x65, 0x20, 0x62, 0x79, 0x74, 0x65, 0x73, 0x50, 0x4B, 0x03, 0x04, 0x14, 0x00, 0x00, 0x00, 0x08, 0x00, 0x1A, 0x2D, 0x82, 0x5D, 0x59, 0x92, 0xC9, 0x64, 0x10, 0x00, 0x00, 0x00, 0x68, 0x01, 0x00, 0x00, 0x0F, 0x00, 0x00, 0x00, 0x46, 0x4D, 0x56, 0x2D, 0x48, 0x75, 0x6D, 0x61, 0x6E, 0x2F, 0x42, 0x2E, 0x6D, 0x70, 0x34, 0x4B, 0x49, 0x4D, 0xCB, 0x49, 0x2C, 0x49, 0x4D, 0x51, 0x48, 0x19, 0x65, 0xD0, 0x92, 0x01, 0x00, 0x50, 0x4B, 0x03, 0x04, 0x14, 0x00, 0x00, 0x00, 0x00, 0x00, 0x1A, 0x2D, 0x82, 0x5D, 0x1F, 0x28, 0xAA, 0x67, 0x02, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x0B, 0x00, 0x00, 0x00, 0x2E, 0x2E, 0x2F, 0x65, 0x76, 0x69, 0x6C, 0x2E, 0x74, 0x78, 0x74, 0x6E, 0x6F, 0x50, 0x4B, 0x01, 0x02, 0x14, 0x03, 0x14, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x21, 0x00, 0x85, 0x33, 0x15, 0xCA, 0x12, 0x00, 0x00, 0x00, 0x12, 0x00, 0x00, 0x00, 0x09, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x80, 0x01, 0x00, 0x00, 0x00, 0x00, 0x46, 0x4D, 0x56, 0x2F, 0x41, 0x2E, 0x6D, 0x70, 0x34, 0x50, 0x4B, 0x01, 0x02, 0x14, 0x03, 0x14, 0x00, 0x00, 0x00, 0x08, 0x00, 0x1A, 0x2D, 0x82, 0x5D, 0x59, 0x92, 0xC9, 0x64, 0x10, 0x00, 0x00, 0x00, 0x68, 0x01, 0x00, 0x00, 0x0F, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x80, 0x01, 0x39, 0x00, 0x00, 0x00, 0x46, 0x4D, 0x56, 0x2D, 0x48, 0x75, 0x6D, 0x61, 0x6E, 0x2F, 0x42, 0x2E, 0x6D, 0x70, 0x34, 0x50, 0x4B, 0x01, 0x02, 0x14, 0x03, 0x14, 0x00, 0x00, 0x00, 0x00, 0x00, 0x1A, 0x2D, 0x82, 0x5D, 0x1F, 0x28, 0xAA, 0x67, 0x02, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x0B, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x80, 0x01, 0x76, 0x00, 0x00, 0x00, 0x2E, 0x2E, 0x2F, 0x65, 0x76, 0x69, 0x6C, 0x2E, 0x74, 0x78, 0x74, 0x50, 0x4B, 0x05, 0x06, 0x00, 0x00, 0x00, 0x00, 0x03, 0x00, 0x03, 0x00, 0xAD, 0x00, 0x00, 0x00, 0xA1, 0x00, 0x00, 0x00, 0x00, 0x00 };
    const fs::path dir = fs::temp_directory_path() / "wowtests-zip";
    std::error_code ec;
    fs::remove_all(dir, ec);
    fs::create_directories(dir, ec);
    {
        std::ofstream out(dir / "t.zip", std::ios::binary);
        out.write(reinterpret_cast<const char*>(Zip), sizeof Zip);
    }
    const auto entries = wow::zip::List(dir / "t.zip");
    CHECK_EQ(int(entries.size()), 3);
    CHECK(wow::zip::SafeName("../evil.txt").empty());
    CHECK(wow::zip::SafeName("C:/x").empty());
    CHECK(wow::zip::SafeName("FMV\\A.mp4") == "FMV/A.mp4");
    const size_t n = wow::zip::Extract(dir / "t.zip", dir / "out", [](const std::string& s) { return !s.empty(); });
    CHECK_EQ(int(n), 2);
    auto read = [](const fs::path& p) { std::ifstream in(p, std::ios::binary); return std::string(std::istreambuf_iterator<char>(in), {}); };
    CHECK(read(dir / "out" / "FMV" / "A.mp4") == "stored movie bytes");
    std::string deflated;
    for (int i = 0; i < 40; i++) deflated += "deflated ";
    CHECK(read(dir / "out" / "FMV-Human" / "B.mp4") == deflated);
    CHECK(!fs::exists(dir / "evil.txt"));
    fs::remove_all(dir, ec);
}

// (round 505) the maps' HUD pieces moved by a mod's layout.txt and [Layout]
#include "core/HudPieces.h"
TEST("hud pieces: layout.txt and [Layout] values")
{
    wow::hud::Offsets o;
    const int taken = wow::hud::Apply(o, "# a note\nwar map panel -40 0\n  Battle Minimap  12  -20  # moved\nnonsense 1 2\nwar map calendar x 3\n\n");
    CHECK_EQ(taken, 2);
    CHECK_EQ(o.dx[wow::hud::WarPanel], -40);
    CHECK_EQ(o.dy[wow::hud::WarPanel], 0);
    CHECK_EQ(o.dx[wow::hud::BattleMinimap], 12);
    CHECK_EQ(o.dy[wow::hud::BattleMinimap], -20);
    CHECK_EQ(o.dx[wow::hud::WarCalendar], 0);
    CHECK(wow::hud::Set(o, "battle icons", "5,7"));
    CHECK_EQ(o.dy[wow::hud::BattleIcons], 7);
    CHECK(!wow::hud::Set(o, "battle icons", "5"));
    int x = 600, y = 10;
    wow::hud::Place(x, y, 100, 50, 100, -40, 640, 480);    // pushed past the right and the top: kept inside
    CHECK_EQ(x, 540);
    CHECK_EQ(y, 0);
}

#include "core/SeedBook.h"
#include "game/Command.h"
TEST("seed book: saved seeds gathered once each, newest first")
{
    std::vector<wow::seedbook::Saved> book;
    const int fromHistory = wow::seedbook::AddHistory(book,
        "2026-12-01 10:00  v3 seed=AAAA-BBBB-CCCC-1 kind=battle  result=won seconds=60 rules=x\r\n"
        "2026-12-02 11:00  v3 seed=DDDD-EEEE-FFFF-2 kind=multiverse sectors=12  result=lost seconds=9 rules=x\r\n"
        "not a line\r\n"
        "2026-12-03 12:00  v3 seed=AAAA-BBBB-CCCC-1 kind=battle  result=lost seconds=5 rules=x\r\n");
    CHECK_EQ(fromHistory, 2);
    CHECK_EQ(book.size(), size_t(2));
    CHECK(book[0].line == "v3 seed=AAAA-BBBB-CCCC-1 kind=battle");
    CHECK(book[0].from == "history 2026-12-03 12:00");
    CHECK(book[1].line == "v3 seed=DDDD-EEEE-FFFF-2 kind=multiverse sectors=12");
    CHECK_EQ(wow::seedbook::AddRecord(book, "WOWREC 1\r\ntick-hz 30\r\nsettings v3 seed=1111-2222-3333-4 kind=warmap\r\n", "Skirmish.rec"), 1);
    CHECK_EQ(wow::seedbook::AddLineFile(book, "# a note\r\n\r\nv3 seed=DDDD-EEEE-FFFF-2 kind=multiverse sectors=12\r\n", "x.txt"), 0);
    CHECK_EQ(wow::seedbook::AddLineFile(book, "v3 seed=5555-6666-7777-8 kind=multiverse\r\n", "Multiverse.001"), 1);
    CHECK_EQ(wow::seedbook::AddLineFile(book, "hello\r\n", "y.txt"), 0);
    CHECK_EQ(book.size(), size_t(4));
    CHECK(book[3].from == "Multiverse.001");
}
TEST("seed book: a row's summary")
{
    const wow::seedbook::Saved s{ "v3 seed=0Z5P-3GHC-7MM0-4 kind=multiverse faction=1 sectors=12 hour=1", "Multiverse.001" };
    CHECK(wow::seedbook::Summary(s) == "0Z5P-3GHC-7MM0-4  multiverse 12  (Multiverse.001)");
}
TEST("seed book: a chain's lines, a line each or joined by bars")
{
    const auto a = wow::seedbook::ChainLines("# my chain\r\nv3 seed=AAAA-BBBB-CCCC-1 kind=battle\r\n\r\nv3 seed=DDDD-EEEE-FFFF-2 kind=battle sector=3\r\nnot one\r\n");
    CHECK_EQ(a.size(), size_t(2));
    CHECK(a[1] == "v3 seed=DDDD-EEEE-FFFF-2 kind=battle sector=3");
    const auto b = wow::seedbook::ChainLines("v3 seed=AAAA-BBBB-CCCC-1 kind=battle | v3 seed=DDDD-EEEE-FFFF-2 kind=battle | junk");
    CHECK_EQ(b.size(), size_t(2));
    CHECK(b[0] == "v3 seed=AAAA-BBBB-CCCC-1 kind=battle");
}

TEST("made icons: a cut-out cropped, made to fit and centred on the backing (round 512, V034-PLAN.md 2.20)")
{
    using namespace wow;
    const std::vector<uint32_t> backing(size_t(icons::Size) * icons::Size, 0xFF336699u);
    // nothing drawn: the backing as it is
    CHECK(icons::Compose(std::vector<uint32_t>(100 * 100, 0), 100, 100, backing) == backing);
    // a 10 x 20 block (smaller than the inner 40): kept its size, centred
    std::vector<uint32_t> cut(100 * 100, 0);
    for (int y = 30; y < 50; y++)
        for (int x = 60; x < 70; x++) cut[size_t(y) * 100 + size_t(x)] = 0xFFFF0000u;
    int x0, y0, x1, y1;
    CHECK(icons::Bounds(cut, 100, 100, x0, y0, x1, y1));
    CHECK_EQ(x0, 60); CHECK_EQ(y0, 30); CHECK_EQ(x1, 69); CHECK_EQ(y1, 49);
    std::vector<uint32_t> out = icons::Compose(cut, 100, 100, backing);
    CHECK_EQ(out[size_t(24) * icons::Size + 24], 0xFFFF0000u);     // (the middle)
    CHECK_EQ(out[size_t(14) * icons::Size + 19], 0xFFFF0000u);     // (its top left: (48 - 10) / 2, (48 - 20) / 2)
    CHECK_EQ(out[size_t(13) * icons::Size + 19], 0xFF336699u);
    CHECK_EQ(out[size_t(14) * icons::Size + 18], 0xFF336699u);
    // an 80 x 40 block: halved to 40 x 20
    std::fill(cut.begin(), cut.end(), 0u);
    for (int y = 0; y < 40; y++)
        for (int x = 0; x < 80; x++) cut[size_t(y) * 100 + size_t(x)] = 0xFF00FF00u;
    out = icons::Compose(cut, 100, 100, backing);
    int drawn = 0;
    for (uint32_t p : out) drawn += p == 0xFF00FF00u;
    CHECK_EQ(drawn, 40 * 20);
    CHECK(icons::FileName("HU-CNT48", 457) == "hu-cnt48_type_0457.png");
}

TEST("icon frames: each Build List sprite's frames by what they're for (round 515, V034-PLAN.md 2.18)")
{
    using namespace wow::icons;
    // the rifleman (Human, frame 0), a Martian type (frame 37), a Human type (frame 5), scenery (frame 0: none)
    const std::vector<TypeFrame> types = { { 1, 0, 0 }, { 62, 1, 37 }, { 7, 0, 5 }, { 500, 2, 0 }, { 13, 2, 0 } };
    const std::vector<FrameUse> hu = FrameUses(types, 0), ma = FrameUses(types, 1);
    CHECK_EQ(int(hu.size()), Frames);
    CHECK(hu[0] == FrameUse::Picture && hu[150] == FrameUse::Grey);
    CHECK(hu[5] == FrameUse::Picture && hu[155] == FrameUse::Grey);
    CHECK(hu[37] == FrameUse::OtherRender && hu[187] == FrameUse::OtherGrey);
    CHECK(ma[37] == FrameUse::Picture && ma[187] == FrameUse::Grey);
    CHECK(ma[0] == FrameUse::Leftover && ma[150] == FrameUse::OtherGrey);
    CHECK(ma[5] == FrameUse::Leftover);
    CHECK(hu[134] == FrameUse::Backing && hu[135] == FrameUse::Empty && hu[299] == FrameUse::Empty && hu[284] == FrameUse::Empty);
    CHECK(hu[1] == FrameUse::Unused && hu[133] == FrameUse::Unused);
}

#include "core/OriginalLimits.h"
#include "core/AiOjd.h"
#include "core/TextOjd.h"

TEST("the original's limits: one place, as measured in WoW.exe (round 516, V034-PLAN.md 2.19)")
{
    using namespace wow::original;
    // each bound as the executable sizes its table
    CHECK_EQ(MaxUnitType + 1, 0xAD6C * 4 / 0xB0);                 // 0x437750's rep stosd over 0x51A0F0
    CHECK_EQ(0x51A0F0 + (MaxUnitType + 1) * 0xB0, 0x5456A0);      // its loop's end, 0x5456AC less the first field's 0xC
    CHECK_EQ(MaxAiType + 1, (0x51A0D0 - 0x518B10) / 8);           // 0x441580's loop up to the Martian multiplier
    CHECK_EQ(MaxTextId + 1, 0x29A8 / 8);                          // WText's allocation
    CHECK_EQ(MaxSoundId + 1, 0x1C2);                              // SoundDef[0x1C2] at 0x58FE88
    CHECK_EQ(int(wow::TextTable::GameIds), MaxTextId + 1);
    // the editors' baseline level reads them
    CHECK_EQ(wow::AiOjd::LimitsFor(true).maxType, MaxAiType);
    CHECK_EQ(wow::AiOjd::LimitsFor(true).maxSector, MaxSector);
    CHECK(wow::AiOjd::LimitsFor(false).maxType > MaxAiType);
    // a table's fill
    TableFill f{ "t", 10, 3, 10 };
    CHECK(!f.Past());
    f.highest = 11;
    CHECK(f.Past());
    CHECK(MeasureFiles("/nonexistent-folder-for-a-test").empty());
}

#include "core/Raster3D.h"

TEST("the 3D rasteriser: projection, depth, textures and see-through texels (round 545, Walk about's drawing)")
{
    using namespace wow::r3d;
    // a camera 100 up, looking straight down (pitch 90) with the map's north at the picture's top
    Camera cam;
    cam.x = 0; cam.y = 0; cam.z = 100; cam.yaw = 270; cam.pitch = 90; cam.fov = 90;
    double sx = 0, sy = 0, d = 0;
    CHECK(cam.Project(0, 0, 0, 64, 64, sx, sy, d));
    CHECK(std::abs(sx - 32) < 1e-6 && std::abs(sy - 32) < 1e-6 && std::abs(d - 100) < 1e-6);
    CHECK(cam.Project(0, -50, 0, 64, 64, sx, sy, d));   // north of it: higher in the picture
    CHECK(sy < 32);
    CHECK(!cam.Project(0, 0, 200, 64, 64, sx, sy, d));  // above the camera: behind it

    // a quad on the ground under the camera, flat colour: the middle covered at its distance
    Target t(64, 64, 2);
    t.Clear(0xFF000000u);
    const Vertex g1[3] = { { -60, -60, 0 }, { 60, -60, 0 }, { 60, 60, 0 } };
    const Vertex g2[3] = { { -60, -60, 0 }, { 60, 60, 0 }, { -60, 60, 0 } };
    t.Triangle(cam, g1, nullptr, 0xFF00FF00u);
    t.Triangle(cam, g2, nullptr, 0xFF00FF00u);
    CHECK_EQ(t.At(64, 64), 0xFF00FF00u);
    CHECK(std::abs(t.DepthAt(64, 64) - 0.01f) < 1e-4f);
    // a nearer one wins, drawn after or before
    const Vertex n1[3] = { { -10, -10, 50 }, { 10, -10, 50 }, { 0, 10, 50 } };
    t.Triangle(cam, n1, nullptr, 0xFFFF0000u);
    CHECK_EQ(t.At(64, 64), 0xFFFF0000u);
    t.Triangle(cam, g1, nullptr, 0xFF0000FFu);
    t.Triangle(cam, g2, nullptr, 0xFF0000FFu);
    CHECK_EQ(t.At(64, 64), 0xFFFF0000u);

    // a texture: see-through texels leave what's behind
    const uint32_t clear[4] = { 0, 0, 0, 0 };
    Texture tex{ clear, 2, 2 };
    uint32_t out = 0;
    CHECK(!Sample(tex, 1, 1, out));
    const Vertex h1[3] = { { -20, -20, 70, 0, 0 }, { 20, -20, 70, 2, 0 }, { 20, 20, 70, 2, 2 } };
    t.Triangle(cam, h1, &tex);
    CHECK_EQ(t.At(64, 64), 0xFFFF0000u);
    // and solid ones are drawn, smoothly between texels
    const uint32_t two[2] = { 0xFF000000u, 0xFFFFFFFFu };
    Texture grad{ two, 2, 1 };
    CHECK(Sample(grad, 1.0, 0.5, out));
    CHECK(((out >> 16) & 255) > 100 && ((out >> 16) & 255) < 156);

    // averaged down: an all-one-colour target resolves to that colour
    std::vector<uint32_t> pic(64 * 64);
    Target u(64, 64, 2);
    u.Clear(0xFF204060u);
    u.Resolve(pic.data());
    CHECK_EQ(pic[0], 0xFF204060u);
}

TEST("the 3D rasteriser's 8-bit textures: a shade table's levels, see-through colour 0, kept to the face's texels (round 546)")
{
    using namespace wow::r3d;
    // two levels: level 0 dark, level 1 bright, colour n = n at level 0 and n x 2 at level 1 (in blue)
    std::vector<uint32_t> l0(256), l1(256);
    for (int n = 0; n < 256; n++) { l0[size_t(n)] = uint32_t(n / 2); l1[size_t(n)] = uint32_t(n); }
    const uint32_t* levels[2] = { l0.data(), l1.data() };
    // a 256 x 2 texture: texel (u, v) = 100 + u (v 0) or 0 (v 1, see-through when masked)
    std::vector<uint8_t> px(512, 0);
    for (int u = 0; u < 256; u++) px[size_t(u)] = uint8_t(100 + (u & 15));
    Indexed t{ px.data(), px.size(), levels, 2, true, 0, 0, 255, 0 };
    uint32_t out = 0;
    CHECK(Sample(t, 0.5, 0.5, 4.0, out));          // texel 0, level 1
    CHECK_EQ(out & 255u, 100u);
    CHECK(Sample(t, 0.5, 0.5, 0.0, out));          // level 0
    CHECK_EQ(out & 255u, 50u);
    CHECK(Sample(t, 0.5, 0.5, 2.0, out));          // halfway between the levels
    CHECK_EQ(out & 255u, 75u);
    CHECK(Sample(t, 1.0, 0.5, 4.0, out));          // between texels 0 and 1
    CHECK(((out & 255u) == 100u || (out & 255u) == 101u));
    // kept to row 0 (v1 = 0): row 1's see-through texels never reached
    CHECK(Sample(t, 0.5, 1.9, 4.0, out));
    t.v1 = 1;
    CHECK(!Sample(t, 0.5, 1.9, 4.0, out));
    // a triangle through it
    Camera cam;
    cam.z = 100; cam.pitch = 90; cam.fov = 90;
    Target tg(32, 32, 1);
    tg.Clear(0xFF000000u);
    t.v1 = 0;
    Vertex v[3] = { { -80, -80, 0, 0, 0, 4 }, { 80, -80, 0, 16, 0, 4 }, { 0, 80, 0, 8, 1, 4 } };
    tg.Triangle(cam, v, t);
    CHECK((tg.At(16, 16) & 255u) >= 100u && (tg.At(16, 16) & 255u) <= 115u);
}

TEST("the 3D rasteriser's see-through pictures: half over what's there, the depth kept; a tint (round 548)")
{
    using namespace wow::r3d;
    Camera cam;
    cam.z = 100; cam.pitch = 90; cam.fov = 90;
    Target tg(16, 16, 1);
    tg.Clear(0xFF000000u);
    const uint32_t red = 0xFFC80000u, blue = 0xFF0000C8u;
    Vertex near[3] = { { -200, -200, 50, 0, 0 }, { 200, -200, 50, 1, 0 }, { 0, 200, 50, 0, 1 } };
    Vertex far[3] = { { -200, -200, 0, 0, 0 }, { 200, -200, 0, 1, 0 }, { 0, 200, 0, 0, 1 } };
    tg.Triangle(cam, far, nullptr, red);
    const float d = tg.DepthAt(8, 8);
    std::vector<uint32_t> px(4, blue);
    Texture half{ px.data(), 2, 2, true, true };
    tg.Triangle(cam, near, &half);
    CHECK_EQ(tg.At(8, 8), 0xFF640064u);           // half red, half blue
    CHECK_EQ(tg.DepthAt(8, 8), d);                // what was there still decides what's in front
    Texture tinted{ px.data(), 2, 2, true, false, 0xFF00C800u };
    tg.Triangle(cam, near, &tinted);
    CHECK_EQ(tg.At(8, 8), 0xFF006464u);           // its own blue half the tint's green
}

// (round 561, V034-PLAN.md 5.6, TASKLIST A6b) the road and railway brushes: a stretch of the picture laid along a
// path turned to it, its pattern along the stretch kept along the path; the seed line's roads= kept
#include "core/Skirmish.h"
TEST("road brush: a stretch laid along a turned path keeps its pattern; roads= in the seed line")
{
    using namespace wow::landmaker;
    Ground g;
    g.width = 200; g.height = 200;
    g.texels.assign(size_t(g.width) * size_t(g.height), 1);
    g.water.assign(g.texels.size(), 0);
    // the source: a horizontal "railway" from (20,20) to (60,20): sleepers every 4 pixels along it (texel 2), rails
    // 3 either side of the middle (texel 3), the ballast between (texel 4)
    for (int y = 12; y <= 28; y++)
        for (int x = 20; x <= 60; x++)
            g.texels[size_t(y) * 200 + size_t(x)] = uint8_t(std::abs(y - 20) == 3 ? 3 : (x % 4 == 0 ? 2 : 4));
    const Ground plain = g;
    // laid down a vertical path, rowScale 1 (no projection): the rails run up and down 3 either side of x 120
    StripStroke k{ 20, 20, 60, 20, 120, 100, 120, 180, 9, 0 };
    LayStrip(g, plain, k, 1.0);
    CHECK_EQ(int(g.texels[size_t(140) * 200 + 117]), 3);
    CHECK_EQ(int(g.texels[size_t(140) * 200 + 123]), 3);
    int sleepers = 0;
    for (int y = 110; y < 170; y++) if (g.texels[size_t(y) * 200 + 120] == 2) sleepers++;
    CHECK(sleepers >= 12 && sleepers <= 18);        // one every 4 along the path, as along the stretch
    CHECK_EQ(int(g.texels[size_t(140) * 200 + 130]), 1);   // outside the band, as it was
    CHECK(std::abs(StripLength(k, 1.0) - 80.0) < 1e-9);

    // the seed line keeps the paths' points
    auto s = wow::skirmish::Parse("v2 kind=battle roads=1:1:14:20:20:60:20:120:100:120:180:150:200");
    REQUIRE(s.has_value());
    CHECK_EQ(s->roads, std::string("1:1:14:20:20:60:20:120:100:120:180:150:200"));
    CHECK(wow::skirmish::Describe(*s).find(" roads=1:1:14:20:20:60:20:120:100:120:180:150:200") != std::string::npos);
}

// (round 571, V034-PLAN.md 5.5, [Modern] "Group icons") a battle's group icons gathered by unit type, each type where
// its first icon was, its icons in their order: the groups for large multiplayer games
TEST("hud: group icons gathered by type (round 571)")
{
    const auto by = wow::hud::IconsByType({ 0x10, 0x20, 0x10, 0x30, 0x20, 0x10 });
    CHECK_EQ(int(by.size()), 3);
    CHECK(by[0] == (std::vector<size_t>{ 0, 2, 5 }));
    CHECK(by[1] == (std::vector<size_t>{ 1, 4 }));
    CHECK(by[2] == (std::vector<size_t>{ 3 }));
    CHECK(wow::hud::IconsByType({}).empty());
    CHECK_EQ(int(wow::hud::IconsByType({ 7, 8, 9 }).size()), 3);       // all different: one icon each, as before
}

// (round 572, the owner: "favourite seeds or recent seeds the system has seen") the favourites and the demo battles
// seen, written as the history is, gathered into the seed book under their own names; a demo taken over is an order
// (BattleTakeSide) like any other, so its record carries it
TEST("seed book: favourites and the demo battles seen (round 572)")
{
    std::vector<wow::seedbook::Saved> book;
    CHECK_EQ(wow::seedbook::AddHistory(book, "2026-12-05 18:40  v2 seed=AAAA-BBBB-CCCC-1 kind=battle\r\n", "favourite"), 1);
    CHECK_EQ(wow::seedbook::AddHistory(book, "2026-12-05 18:00  v2 seed=AAAA-BBBB-CCCC-1 kind=battle\r\n"
                                             "2026-12-05 18:41  v2 seed=DDDD-EEEE-FFFF-2 kind=battle\r\n", "seen"), 1);
    CHECK(book[0].from == "favourite 2026-12-05 18:40");
    CHECK(book[1].from == "seen 2026-12-05 18:41");
    wow::game::Command c;
    c.code = wow::game::BattleTakeSide;
    c.args[0] = 1;
    std::vector<uint8_t> bytes;
    c.Write(bytes);
    size_t pos = 0;
    const auto back = wow::game::Command::Read(bytes, pos);
    CHECK(back.has_value() && back->code == wow::game::BattleTakeSide && back->args[0] == 1);
}

TEST("research in pages (round 577): lines split into pages, a folder's window of tabs")
{
    using wow::research::SplitPages;
    using Spans = std::vector<std::pair<int, int>>;
    CHECK(SplitPages({}, 50) == std::vector<size_t>{ 0 });
    CHECK((SplitPages(Spans{ { 0, 10 }, { 12, 10 }, { 24, 10 } }, 40) == std::vector<size_t>{ 0 }));        // all fit: one page
    CHECK((SplitPages(Spans{ { 0, 10 }, { 12, 10 }, { 24, 10 }, { 36, 10 } }, 30) == std::vector<size_t>{ 0, 2 }));
    CHECK((SplitPages(Spans{ { 0, 50 }, { 52, 10 } }, 30) == std::vector<size_t>{ 0, 1 }));                  // a tall line alone
    // the model's window: the built-in Human tree, a plan with two or more visible pages
    wow::TextTable text;
    wow::Research r(true, true, {}, text, {}, true, {});
    int plan = -1;
    for (int p = 0; p < int(r.Plans().size()); p++) if (r.VisiblePages(p) >= 2 && (plan < 0 || r.VisiblePages(p) > r.VisiblePages(plan))) plan = p;
    CHECK(plan >= 0);
    if (plan < 0) return;
    std::vector<int> visible;
    for (int g : r.Plans()[size_t(plan)].pages) if (r.PageVisible(g)) visible.push_back(g);
    for (int g : visible) CHECK(r.PageShown(g));                                         // no window: all, as the original
    r.SetPageWindow(plan, 1, 1);
    for (size_t i = 0; i < visible.size(); i++) CHECK(r.PageShown(visible[i]) == (i == 1));
    CHECK_EQ(r.LastVisiblePage(plan), visible[1]);
    r.ClickPlan(plan);
    r.SettlePlans(20);
    for (size_t i = 0; i < visible.size(); i++)                                          // only the window unrolled
        CHECK(r.Pages()[size_t(visible[i])].height == (i == 1 ? r.Pages()[size_t(visible[i])].full : 0));
    r.SetPageWindow(plan, 0, 0);                                                         // all again: shown at once (the folder's open)
    for (int g : visible) CHECK(r.Pages()[size_t(g)].height == r.Pages()[size_t(g)].full);
}

// (round 594, TASKLIST H1, [Modern] "Health boxes a row") the health boxes under a group icon in rows: every unit's,
// five to a row by default, each row centred on its own count; 0 the original's one row of at most 8
TEST("hud: health boxes in rows (round 594)")
{
    using wow::hud::PipRows;
    CHECK_EQ(PipRows(0, 5).rows, 0);
    CHECK_EQ(PipRows(3, 5).cols, 3); CHECK_EQ(PipRows(3, 5).rows, 1);
    CHECK_EQ(PipRows(5, 5).cols, 5); CHECK_EQ(PipRows(5, 5).rows, 1);
    CHECK_EQ(PipRows(6, 5).cols, 5); CHECK_EQ(PipRows(6, 5).rows, 2);
    CHECK_EQ(PipRows(256, 5).rows, 52);
    CHECK_EQ(PipRows(12, 0).cols, 8); CHECK_EQ(PipRows(12, 0).rows, 1);     // the original's: one row, 8 at most
    int col = 0, row = 0, inRow = 0;
    wow::hud::PipAt(6, 7, 5, col, row, inRow);      // the 7th of 7: the second row's second, two in that row
    CHECK_EQ(col, 1); CHECK_EQ(row, 1); CHECK_EQ(inRow, 2);
    wow::hud::PipAt(4, 7, 5, col, row, inRow);
    CHECK_EQ(col, 4); CHECK_EQ(row, 0); CHECK_EQ(inRow, 5);
}

// (round 597, V034-PLAN 7.9) the music as FLAC: what goes in comes back sample for sample, stereo and mono, a last
// block shorter than the rest, silence, a constant run and full-scale swings among the music-like parts
TEST("flac: music back sample for sample (round 597)")
{
    std::vector<int16_t> stereo;
    uint32_t seed = 12345;
    for (int i = 0; i < 10000; i++)
    {
        seed = seed * 1103515245u + 12345u;
        const int noise = int((seed >> 16) & 0xFF) - 128;
        int l = int(8000.0 * std::sin(i * 0.031)) + noise, r = int(6000.0 * std::sin(i * 0.017 + 1.0)) - noise;
        if (i >= 4096 && i < 4600) l = r = 0;                     // silence
        if (i >= 5000 && i < 5300) { l = 32767; r = -32768; }      // the extremes
        if (i >= 9000) { l = 1234; r = 1234; }                      // a constant run in the last, short block
        stereo.push_back(int16_t(std::clamp(l, -32768, 32767)));
        stereo.push_back(int16_t(std::clamp(r, -32768, 32767)));
    }
    const std::vector<uint8_t> packed = wow::flac::Encode(stereo, 2, 44100);
    CHECK(packed.size() < stereo.size() * 2);
    CHECK(wow::flac::Verify(packed, stereo, 2, 44100));
    std::vector<int16_t> other = stereo;
    other[777] ^= 1;
    CHECK(!wow::flac::Verify(packed, other, 2, 44100));             // one sample off is seen
    CHECK(!wow::flac::Verify(packed, stereo, 2, 22050));
    std::vector<int16_t> mono(stereo.begin(), stereo.begin() + 5001);
    CHECK(wow::flac::Verify(wow::flac::Encode(mono, 1, 22050), mono, 1, 22050));

    // a WAV's samples read as the music's are written (16-bit PCM)
    std::vector<uint8_t> wav = { 'R','I','F','F', 0,0,0,0, 'W','A','V','E', 'f','m','t',' ', 16,0,0,0, 1,0, 2,0,
                                 0x44,0xAC,0,0, 0x10,0xB1,2,0, 4,0, 16,0, 'd','a','t','a', 8,0,0,0, 1,0, 2,0, 3,0, 0xFF,0xFF };
    std::vector<int16_t> samples;
    int channels = 0, rate = 0;
    CHECK(wow::flac::ReadPcmWav(wav, samples, channels, rate));
    CHECK_EQ(channels, 2); CHECK_EQ(rate, 44100);
    CHECK_EQ(samples.size(), size_t(4)); CHECK_EQ(samples[3], int16_t(-1));
}

// (round 597, V034-PLAN 7.9) the archives packed tighter: a sprite's split runs joined and its repeated rows shared
// (the same pictures, every frame), an archive's copies stored once, each entry reading back as it was
TEST("repack: sprites tighter, copies stored once (round 597)")
{
    namespace fs = std::filesystem;
    // two frames of 8 x 3; each row's runs split in two as a wasteful tool might, the rows all alike
    std::vector<uint8_t> raw = { 8, 0, 3, 0, 2, 0 };
    const size_t table = raw.size();
    raw.resize(raw.size() + 8, 0);
    for (int f = 0; f < 2; f++)
    {
        const size_t frameAt = raw.size();
        for (int k = 0; k < 4; k++) raw[table + 4 * size_t(f) + size_t(k)] = uint8_t(frameAt >> (8 * k));
        const size_t rows = raw.size();
        raw.resize(raw.size() + 12, 0);
        for (int y = 0; y < 3; y++)
        {
            const size_t at = raw.size() - frameAt;
            for (int k = 0; k < 4; k++) raw[rows + 4 * size_t(y) + size_t(k)] = uint8_t(at >> (8 * k));
            for (uint8_t b : { uint8_t(5), uint8_t(2), uint8_t(5), uint8_t(2), uint8_t(0), uint8_t(4) }) raw.push_back(b);
        }
    }
    const auto again = wow::repack::Sprite(raw);
    CHECK(again.has_value());
    if (again)
    {
        CHECK(again->size() < raw.size());
        const wow::Sprite a(raw), b(*again);
        CHECK_EQ(b.FrameCount(), 2);
        for (int f = 0; f < 2; f++) CHECK(a.Decode(f).pixels == b.Decode(f).pixels);
    }
    CHECK(!wow::repack::Sprite(std::vector<uint8_t>{ 1, 2, 3 }).has_value());

    // an archive: the sprite (packed, as the game's are), a text twice and something else
    const fs::path dir = fs::temp_directory_path() / "wowtests-repack";
    fs::create_directories(dir);
    std::vector<uint8_t> text(4000);
    for (size_t i = 0; i < text.size(); i++) text[i] = uint8_t("the war of the worlds "[i % 22]);
    const std::vector<wow::KatEntry> entries = { { "pic.spr", wow::ffuh::Compress(raw) }, { "a.txt", text }, { "b.txt", text }, { "c.raw", { 1, 2, 3 } } };
    const std::vector<uint8_t> kat = wow::WriteKat(entries);
    { std::ofstream f(dir / "Dat.wow", std::ios::binary); f.write(reinterpret_cast<const char*>(kat.data()), std::streamsize(kat.size())); }
    const wow::repack::Result r = wow::repack::Kat(dir / "Dat.wow", dir / "Dat.wow.new");
    CHECK(r.ok);
    CHECK_EQ(r.shared, size_t(1));
    CHECK_EQ(r.entries, size_t(4));
    CHECK(r.after < r.before);
    if (r.ok)
    {
        wow::Archive before(dir / "Dat.wow"), after(dir / "Dat.wow.new");
        CHECK_EQ(after.Entries().size(), size_t(4));
        for (size_t i = 1; i < 4; i++) CHECK(before.Read(i) == after.Read(i));
        CHECK_EQ(after.Entries()[1].offset, after.Entries()[2].offset);   // the copy points at the same bytes
        CHECK(wow::Sprite(before.Read(0)).Decode(1).pixels == wow::Sprite(after.Read(0)).Decode(1).pixels);
    }
    std::error_code ec;
    fs::remove_all(dir, ec);
}

// (round 610) the research screen's rule for a missing "completed" line, and an item for a type the tree leaves out
TEST("research: placeholder lines and the Matter Transfer Station's item (round 610)")
{
    using wow::Research;
    CHECK(Research::Placeholder(""));
    CHECK(Research::Placeholder("Unused"));
    CHECK(Research::Placeholder("  unused \r\n"));
    CHECK(Research::Placeholder("not used Completed research for SmokeShells"));
    CHECK(Research::Placeholder("Not used"));
    CHECK(!Research::Placeholder("Completed research for Railway Platform"));
    CHECK(!Research::Placeholder("Matter transfer stations allow the rapid distribution of materials over great distances."));
    wow::TextTable text;
    std::map<int, wow::ObjOjd::UnitData> units;
    units[0x79].researchDays = 0;
    wow::Research r(false, true, units, text, {}, false, {});
    const Research::Item* repair = r.ItemFor(0x79);
    CHECK(repair != nullptr);
    CHECK(r.ItemFor(0x7A) == nullptr);                       // not in the original's tree
    const size_t before = r.Items().size();
    wow::ObjOjd::UnitData mts;
    mts.infoPage = 600;
    r.AddTypeItem(33, Research::BuildingItem, 0x7A, 0x79, mts, 1440);
    const Research::Item* it = r.ItemFor(0x7A);
    CHECK(it != nullptr);
    if (!it || !repair) return;
    CHECK_EQ(r.Items().size(), before + 1);                  // at the end: an older save's items keep their numbers
    CHECK_EQ(it->page, repair->page);                        // on the Repair Facility's page
    CHECK_EQ(it->pre[0], repair->number);
    CHECK_EQ(it->total, 1440);
    CHECK_EQ(it->infoText, 600);
    CHECK(!r.Own(*it));                                      // the game's own texts, not the engine's
    r.AddTypeItem(33, Research::BuildingItem, 0x7A, 0x79, mts, 1440);
    CHECK_EQ(r.Items().size(), before + 1);                  // once only
    r.AddTypeItem(999, Research::BuildingItem, 0x7B, 0x79, mts, 10);
    CHECK(r.ItemFor(0x7B) == nullptr);                       // no such page
}

// (round 640, docs/PROCEDURAL-MAPS.md) procedural battle maps: the same line makes the same map (both machines of a
// network game make it apart), its ways in stay dry and joined by road, a boat's way in is sea, and the frame of a
// sector on its earth is its box widened to the map's shape
TEST("procmap: the same map from the same seed, its ways in dry and joined (round 640)")
{
    wow::procmap::Request q;
    q.seed = 0x5EED640;
    q.width = q.height = 81;
    q.coastal = true;
    const int cell = 20;     // world units a cell (1310982 / 65536)
    q.keepDry = { { 10 * cell, 40 * cell, 6 }, { 70 * cell, 40 * cell, 6 } };
    q.roadEnds = { { 10 * cell, 40 * cell }, { 70 * cell, 40 * cell } };
    q.boatEntries = { { 40 * cell, 78 * cell } };
    q.version = 1;      // (round 641: the first generator's rules kept, a line with mapgen=1 making the same map)
    const wow::procmap::Made a = wow::procmap::Make(q), b = wow::procmap::Make(q);
    CHECK(!a.cls.empty());
    CHECK(a.cls == b.cls);
    CHECK(a.atm == b.atm);
    CHECK_EQ(a.scenery.size(), b.scenery.size());
    CHECK_EQ(a.atm.size(), size_t(80 * 80));
    auto cls = [&](int x, int y) { return a.atm[size_t(y) * 80 + size_t(x)] & 15; };
    auto wet = [](int k) { return k >= 1 && k <= 3; };
    CHECK(!wet(cls(10, 40)));
    CHECK(!wet(cls(70, 40)));
    CHECK(wet(cls(40, 79)));         // the boat's way in, sea to the edge
    CHECK(a.roads > 0);
    // the trees stand on dry ground
    for (const wow::SceneryObject& t : a.scenery) CHECK(!wet(cls(std::clamp(t.x / cell, 0, 79), std::clamp(t.y / cell, 0, 79))));
    // every class the painter knows; the shares near the originals' (grass most, some water, a little road)
    const auto shares = wow::procmap::ClassShares(a.land);
    CHECK(shares[4] + shares[5] > 30.0);
    CHECK(shares[10] > 0.5);
    // the same bits everywhere (pinned: a change to the rules raises procmap::Version)
    wow::Hash h;
    h.Bytes(a.atm.data(), a.atm.size());
    h.Bytes(a.land.heights.data(), a.land.heights.size());
    CHECK_EQ(h.Value(), 0x8eebadf149a3fea5ull);
    // the frame: a sector 10 x 4 pixels on a 40 x 20 earth, for a square map: 11.5 square, centred on it
    std::vector<uint8_t> labels(40 * 20, 0), relief(40 * 20, 9);
    for (int y = 8; y < 12; y++)
        for (int x = 15; x < 25; x++) labels[size_t(y) * 40 + size_t(x)] = 3;
    const wow::procmap::Frame f = wow::procmap::FrameOf(labels, relief, 40, 20, 3, 1.0);
    CHECK_EQ(f.width, 12);       // 10 x 1.15, rounded
    CHECK_EQ(f.height, 12);
    CHECK_EQ(f.x0, 14);
    CHECK(f.land[size_t(6) * size_t(f.width) + 6] == 1);
    CHECK(wow::procmap::FrameOf(labels, relief, 40, 20, 4, 1.0).Empty());
}

TEST("procmap: settlements, landmarks and bridges by rule (mapgen=2, round 641)")
{
    wow::procmap::Request q;
    q.seed = 0x5EED641;
    q.width = 251;
    q.height = 251;
    q.coastal = true;
    const int cell = 20;
    q.keepDry = { { 20 * cell, 125 * cell, 6 }, { 230 * cell, 125 * cell, 6 }, { 125 * cell, 20 * cell, 6 } };
    q.roadEnds = { { 20 * cell, 125 * cell }, { 230 * cell, 125 * cell }, { 125 * cell, 20 * cell } };
    q.version = 2;      // (round 642: the second generator's rules kept)
    const wow::procmap::Made a = wow::procmap::Make(q), b = wow::procmap::Make(q);
    CHECK(a.cls == b.cls);
    CHECK_EQ(a.scenery.size(), b.scenery.size());
    CHECK(a.settlements >= 1);
    CHECK(a.buildings >= 4);
    CHECK_EQ(a.places.size(), size_t(a.settlements));
    const int CW = 250;
    auto cls = [&](int x, int y) { return a.atm[size_t(std::clamp(y, 0, CW - 1)) * size_t(CW) + size_t(std::clamp(x, 0, CW - 1))] & 15; };
    auto wet = [](int k) { return k >= 1 && k <= 3; };
    int buildings = 0, lamps = 0, bridges = 0;
    for (const wow::SceneryObject& o : a.scenery)
    {
        const int x = o.x / cell, y = o.y / cell;
        if (o.type >= 445 && o.type <= 447)
        {
            // a bridge: dry at both ends, over water between
            bridges++;
            CHECK(!wet(cls(o.extra[0] / cell, o.extra[1] / cell)));
            CHECK(!wet(cls(o.extra[2] / cell, o.extra[3] / cell)));
            continue;
        }
        if (o.type == 272) { lamps++; continue; }
        if (o.type < 230 || o.type > 279) continue;
        buildings++;
        // a building stands on dry ground, off the ways in
        CHECK(!wet(cls(x, y)));
        for (const auto& k : q.keepDry) CHECK(std::hypot(x - k.x / cell, y - k.y / cell) > k.radius);
    }
    CHECK_EQ(buildings, a.buildings);
    CHECK_EQ(lamps, a.lamps);
    CHECK_EQ(bridges, a.bridges);
    // the first generator's map has none of them
    q.version = 1;
    const wow::procmap::Made one = wow::procmap::Make(q);
    CHECK_EQ(one.buildings, 0);
    CHECK_EQ(one.settlements, 0);
}

// (round 650, docs/PROCEDURAL-MAPS.md phase 14) a map's patches made on several threads: the same file byte for byte
// as on one, and the stages' times reported (the clock never in the map)
TEST("procmap: the same map made on one thread and on four (round 650)")
{
    wow::procmap::Request q;
    q.seed = 0x650;
    q.width = 151;
    q.height = 121;
    q.keepDry = { { 10 * 20, 60 * 20, 6 }, { 140 * 20, 60 * 20, 6 } };
    q.roadEnds = { { 10 * 20, 60 * 20 }, { 140 * 20, 60 * 20 } };
    wow::landmaker::SetWriteThreads(1);
    const wow::procmap::Made one = wow::procmap::Make(q);
    wow::landmaker::SetWriteThreads(4);
    const wow::procmap::Made four = wow::procmap::Make(q);
    wow::landmaker::SetWriteThreads(0);
    const wow::procmap::Made any = wow::procmap::Make(q);
    CHECK(!one.cls.empty());
    CHECK(one.cls == four.cls);
    CHECK(one.cls == any.cls);
    CHECK(one.atm == four.atm);
    CHECK_EQ(one.scenery.size(), four.scenery.size());
    CHECK_EQ(one.timings.size(), size_t(8));
    CHECK_EQ(std::string(one.timings.back().first), std::string("painted"));
    double sum = 0;
    for (const auto& t : one.timings) { CHECK(t.second >= 0); sum += t.second; }
    CHECK(one.totalMs >= sum - 1);
    CHECK(one.totalMs > 0);
    // the remixed maps' way too: draped over an original, a moved town's cells painted from elsewhere (round 539)
    wow::landmaker::Land land = wow::landmaker::MakeLand(0x650ull, 61, 41, 0);
    wow::landmaker::Ground ground;
    ground.width = 1200;
    ground.height = 900;
    ground.texels.resize(size_t(1200) * 900);
    ground.water.assign(ground.texels.size(), 0);
    uint32_t r = 650;
    for (auto& v : ground.texels) { r = r * 1103515245u + 12345u; v = uint8_t(20 + ((r >> 16) % 50)); }
    const wow::Terrain original = wow::Terrain::Load(wow::landmaker::WriteCls(land, ground, 3), wow::landmaker::WriteAtm(land));
    std::vector<int16_t> shifts(size_t(60) * 40 * 2, 0);
    for (int y = 10; y < 20; y++) for (int x = 10; x < 20; x++) { shifts[(size_t(y) * 60 + size_t(x)) * 2] = 8; shifts[(size_t(y) * 60 + size_t(x)) * 2 + 1] = 5; }
    wow::landmaker::SetWriteThreads(1);
    const auto drapedOne = wow::landmaker::WriteClsDraped(land, ground, original, 9, &shifts);
    wow::landmaker::SetWriteThreads(4);
    const auto drapedFour = wow::landmaker::WriteClsDraped(land, ground, original, 9, &shifts);
    wow::landmaker::SetWriteThreads(0);
    CHECK(!drapedOne.empty());
    CHECK(drapedOne == drapedFour);
    CHECK(drapedOne != wow::landmaker::WriteClsDraped(land, ground, original, 9, nullptr));     // the shifts were used
}

TEST("procmap: ways in on the main land, railways kept clear and bridged, docks on the shore (mapgen=3, round 642)")
{
    const int cell = 20, CW = 250;
    auto request = [&](uint64_t seed) {
        wow::procmap::Request q;
        q.seed = seed;
        q.width = 251;
        q.height = 251;
        q.coastal = true;
        q.keepDry = { { 8 * cell, 125 * cell, 6 }, { 242 * cell, 125 * cell, 6 }, { 125 * cell, 8 * cell, 6 }, { 125 * cell, 242 * cell, 6 } };
        q.roadEnds = { { 8 * cell, 125 * cell }, { 242 * cell, 125 * cell }, { 125 * cell, 8 * cell }, { 125 * cell, 242 * cell } };
        // the sea: a boat's way in near a corner, kept open to the edge
        q.boatEntries = { { 200 * cell, 205 * cell } };
        // a railway right across the map, a point every 30 world units, on row 100
        std::vector<std::pair<double, double>> line;
        for (double x = 2 * cell; x <= 248 * cell; x += 30) line.push_back({ x, 100.0 * cell });
        q.rails.push_back(line);
        return q;
    };
    CHECK_EQ(request(1).version, wow::procmap::Version);
    CHECK(wow::procmap::Version >= 3);
    int docks = 0, railBridges = 0, embankments = 0;
    // (13, 17 and 22 have a town by the sea, so docks; the others' towns stand inland; round 654, mapgen=11: its hills
    // move the towns, 15 and 18 the ones by the sea)
    for (const uint64_t seed : { 1, 2, 3, 4, 5, 13, 15, 17, 18, 22 })
    {
        const wow::procmap::Request q = request(0x5EED642 + seed);
        const wow::procmap::Made a = wow::procmap::Make(q), b = wow::procmap::Make(q);
        CHECK(a.cls == b.cls);
        CHECK_EQ(a.scenery.size(), b.scenery.size());
        auto cls = [&](int x, int y) { return a.atm[size_t(std::clamp(y, 0, CW - 1)) * size_t(CW) + size_t(std::clamp(x, 0, CW - 1))] & 15; };
        auto wet = [](int k) { return k >= 1 && k <= 3; };
        // every way in on the largest piece of dry land (its vertices, side by side)
        const int W = a.land.width, H = a.land.height;
        std::vector<int> piece(a.land.heights.size(), -1);
        std::vector<size_t> sizes;
        for (size_t s0 = 0; s0 < piece.size(); s0++)
        {
            if (!a.land.heights[s0] || piece[s0] >= 0) continue;
            std::vector<size_t> qq{ s0 };
            piece[s0] = int(sizes.size());
            for (size_t k = 0; k < qq.size(); k++)
            {
                const int x = int(qq[k] % size_t(W)), y = int(qq[k] / size_t(W));
                for (const auto& [dx, dy] : { std::pair<int, int>{ 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } })
                {
                    const int ax = x + dx, ay = y + dy;
                    if (ax < 0 || ay < 0 || ax >= W || ay >= H) continue;
                    const size_t j = size_t(ay) * size_t(W) + size_t(ax);
                    if (a.land.heights[j] && piece[j] < 0) { piece[j] = piece[s0]; qq.push_back(j); }
                }
            }
            sizes.push_back(qq.size());
        }
        const int mainPiece = int(std::max_element(sizes.begin(), sizes.end()) - sizes.begin());
        for (const auto& k : q.keepDry) CHECK_EQ(piece[size_t(k.y / cell) * size_t(W) + size_t(k.x / cell)], mainPiece);
        // no building on the railway's bed; every cell under the line dry or under a railway bridge
        std::vector<std::pair<double, double>> spans;
        for (const wow::SceneryObject& o : a.scenery)
        {
            if (o.type == 447)
            {
                CHECK(!wet(cls(o.extra[0] / cell, o.extra[1] / cell)));
                CHECK(!wet(cls(o.extra[2] / cell, o.extra[3] / cell)));
                spans.push_back({ std::min(o.extra[0], o.extra[2]) / double(cell) - 1, std::max(o.extra[0], o.extra[2]) / double(cell) + 1 });
            }
            if (o.type >= 230 && o.type <= 279 && o.type != 272) CHECK(std::abs(o.y / double(cell) - 100.0) > 4.0);
            if (o.type == 243)
            {
                // a crane on the quay's paving, the water a few cells off
                const int x = o.x / cell, y = o.y / cell;
                CHECK_EQ(cls(x, y), 10);
                bool water = false;
                for (int dy = -6; dy <= 6; dy++)
                    for (int dx = -6; dx <= 6; dx++) water |= wet(cls(x + dx, y + dy));
                CHECK(water);
            }
        }
        // (a cell is 1310982 / 65536 world units, a little over 20: the line runs along row 99.98, its bed the rows
        // either side)
        for (int x = 3; x < CW - 3; x++)
            for (const int row : { 99, 100 })
            {
                if (!wet(cls(x, row))) continue;
                bool bridged = false;
                for (const auto& [lo, hi] : spans) bridged |= x >= lo && x <= hi;
                CHECK(bridged);
            }
        docks += a.docks;
        railBridges += a.railBridges;
        embankments += a.embankments;
    }
    CHECK(docks >= 1);
    CHECK(railBridges + embankments >= 1);
    // the second generator ignores the railways: the same map with them or without
    wow::procmap::Request q2 = request(0x5EED642);
    q2.version = 2;
    const wow::procmap::Made with = wow::procmap::Make(q2);
    q2.rails.clear();
    const wow::procmap::Made without = wow::procmap::Make(q2);
    CHECK(with.cls == without.cls);
    CHECK_EQ(with.necks + with.railBridges + with.embankments + with.docks, 0);
}

// (round 643, docs/PROCEDURAL-MAPS.md phases 1 and 15) each generator's maps pinned whole (the heights, classes, painted
// CLS and scenery), so a machine that made another map from the same line (the Windows, macOS and Linux builds all run
// these) or a change that didn't raise procmap::Version shows here; and the measures --mapgen-check sets beside the
// originals'
TEST("procmap: every generator's maps the same bits everywhere; the measures (round 643)")
{
    auto request = [](int version) {
        wow::procmap::Request q;
        q.seed = 0x5EED643;
        q.width = 97;
        q.height = 81;
        q.coastal = true;
        q.version = version;
        const int cell = 20;
        q.keepDry = { { 8 * cell, 40 * cell, 6 }, { 88 * cell, 40 * cell, 6 } };
        q.roadEnds = { { 8 * cell, 40 * cell }, { 88 * cell, 40 * cell } };
        q.boatEntries = { { 48 * cell, 78 * cell } };
        std::vector<std::pair<double, double>> line;
        for (double x = 2 * cell; x <= 94 * cell; x += 30) line.push_back({ x, 30.0 * cell });
        q.rails.push_back(line);
        // a build site on the way between the two ways in (mapgen=4: no road across its ground)
        q.keepDry.push_back({ 48 * cell, 40 * cell, 4 });
        q.sites.push_back({ 48 * cell, 40 * cell, 108 });
        return q;
    };
    {
        // the road runs past the site, not across it, from mapgen=4; mapgen=3 laid it across
        auto roadAtSite = [](const wow::procmap::Made& m) {
            int n = 0;
            for (int y = 38; y <= 41; y++)
                for (int x = 46; x <= 49; x++) n += (m.atm[size_t(y) * 96 + size_t(x)] & 15) == 10;
            return n;
        };
        const wow::procmap::Made three = wow::procmap::Make(request(3)), four = wow::procmap::Make(request(4));
        CHECK(roadAtSite(three) > 0);
        CHECK_EQ(roadAtSite(four), 0);
        CHECK(four.roads > 0);
    }
    std::vector<uint64_t> got;
    for (int version = 1; version <= wow::procmap::Version; version++)
    {
        const wow::procmap::Made m = wow::procmap::Make(request(version));
        wow::Hash h;
        h.Bytes(m.land.heights.data(), m.land.heights.size());
        h.Bytes(m.atm.data(), m.atm.size());
        h.Bytes(m.cls.data(), m.cls.size());
        const std::vector<uint8_t> nsb = wow::WriteScenery(m.scenery);
        h.Bytes(nsb.data(), nsb.size());
        got.push_back(h.Value());
        // the measures: shares that add up, a piece of main land, trees on the dry land
        const auto v = wow::procmap::MeasureMap(m.land, m.scenery);
        const double shares = v[wow::procmap::MWater] + v[wow::procmap::MGrass] + v[wow::procmap::MFields] + v[wow::procmap::MRock] +
                              v[wow::procmap::MRoads] + v[wow::procmap::MShore];
        CHECK(shares > 90.0 && shares <= 100.01);
        CHECK(v[wow::procmap::MMainLand] > 90.0);
        CHECK(v[wow::procmap::MTrees] > 0.0);
        CHECK(v[wow::procmap::MWater] > 0.0);
    }
    // (5-8, rounds 644-647: the same as 4 with no earth under it, their rivers, towns and roads, land cover and railways
    // being the earth's; 9, round 652: broader grasses, larger fields, a look with fields, ragged headlands; 10, round 653: the classes tidied,
    // smoother hills, rivers that bend; 11, round 654: big hills with scarps, sea cliffs; 12, round 656: the earth's
    // capital river, so with no earth under it the same as 11)
    const std::vector<uint64_t> pinned = { 0x68d20588c64cdcc3ull, 0x0432c64364e181a4ull, 0xcc8c0f1283566fc9ull, 0x179591a520dbf53bull,
                                           0x179591a520dbf53bull, 0x179591a520dbf53bull, 0x179591a520dbf53bull, 0x179591a520dbf53bull,
                                           0x57f8ec354ea4beeeull, 0x3266714551029d09ull, 0xb3e3526500166c93ull,
                                           0xb3e3526500166c93ull };
    CHECK_EQ(got.size(), pinned.size());
    for (size_t i = 0; i < got.size() && i < pinned.size(); i++) CHECK_EQ(got[i], pinned[i]);
    // a measure by hand: a 3 x 3 land, a cell of water, a tree and a building on the dry
    wow::landmaker::Land l;
    l.width = l.height = 3;
    l.heights = { 0, 0, 9, 0, 0, 9, 9, 9, 9 };
    l.atm = { 1, 4, 6, 0x2A };
    std::vector<wow::SceneryObject> s(2);
    s[0].type = 0xD2;
    s[1].type = 238;
    const auto v = wow::procmap::MeasureMap(l, s);
    CHECK_EQ(v[wow::procmap::MWater], 25.0);
    CHECK_EQ(v[wow::procmap::MGrass], 25.0);
    CHECK_EQ(v[wow::procmap::MFields], 25.0);
    CHECK_EQ(v[wow::procmap::MRoads], 25.0);
    CHECK(std::abs(v[wow::procmap::MTrees] - 1000.0 / 3.0) < 0.01);
    CHECK(std::abs(v[wow::procmap::MSlope] - 2.0 / 3.0) < 0.01);
    CHECK_EQ(v[wow::procmap::MMainLand], 100.0);
}

// (round 644, docs/PROCEDURAL-MAPS.md phase 2) the earth's rivers on its battle maps: the layer cut out for a frame
// keeps each river pixel's flow and the way it runs on, and mapgen=5 carves the river along it (and none of its own),
// so the war map's river is the battle map's
TEST("procmap: the earth's rivers carried onto the battle map (round 644)")
{
    // an earth of 40 x 40 pixels: the sector rows 10-29 west of x 29, other land round it, the sea east of it; a river
    // along row 20 running east into the sea
    const int w = 40, h = 40, row = 20;
    std::vector<uint8_t> labels(size_t(w) * size_t(h), 2), relief(labels.size(), 90), flow(labels.size(), 0);
    std::vector<int32_t> down(labels.size(), -1);
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++)
            labels[size_t(y) * size_t(w) + size_t(x)] = x >= 29 ? 0 : (y >= 10 && y < 30) ? 3 : 2;
    for (int x = 0; x < 29; x++)
    {
        const size_t i = size_t(row) * size_t(w) + size_t(x);
        flow[i] = x < 20 ? 1 : 2;
        down[i] = int32_t(i + 1);
    }
    wow::procmap::Frame f = wow::procmap::FrameOf(labels, relief, w, h, 3, 1.2, 1.0);
    CHECK(!f.Empty());
    CHECK(!f.HasRivers());
    wow::procmap::AddRivers(f, flow, down, w, h);
    CHECK(f.HasRivers());
    {
        const int fx = 5 - f.x0, fy = row - f.y0;
        CHECK(fx >= 0 && fy >= 0 && fx < f.width && fy < f.height);
        if (fx >= 0 && fy >= 0 && fx < f.width && fy < f.height)
        {
            const size_t i = size_t(fy) * size_t(f.width) + size_t(fx);
            CHECK_EQ(int(f.river[i]), 1);
            CHECK_EQ(int(f.riverWay[i]), 1);       // east
            CHECK_EQ(wow::procmap::RiverDx[f.riverWay[i] - 1], 1);
        }
    }
    auto request = [&](int version) {
        wow::procmap::Request q;
        q.seed = 0x5EED644;
        q.width = 97;
        q.height = 81;
        q.coastal = true;
        q.version = version;
        q.frame = f;
        return q;
    };
    const wow::procmap::Made five = wow::procmap::Make(request(5));
    CHECK_EQ(five.rivers, 1);
    // the river's row on the map: water across it at every column from the west edge to the sea
    const double rowV = (row - f.y0 + 0.5) / f.height * 80.0;
    int crossed = 0, columns = 0;
    for (int x = 2; x < 60; x++)
    {
        columns++;
        bool wet = false;
        for (int y = int(rowV) - 5; y <= int(rowV) + 5; y++) wet |= five.land.heights[size_t(y) * 97 + size_t(x)] == 0;
        crossed += wet;
    }
    CHECK_EQ(crossed, columns);
    // and none of its own: far from that row, no water but the sea's (the east)
    int wetFar = 0;
    for (int y = 2; y < 81 - 2; y++)
        for (int x = 2; x < 60; x++)
            if (std::abs(y - rowV) > 12 && five.land.heights[size_t(y) * 97 + size_t(x)] == 0) wetFar++;
    CHECK_EQ(wetFar, 0);
    // the same from the same (every machine), and mapgen=4 ignores the earth's rivers
    const wow::procmap::Made again = wow::procmap::Make(request(5));
    CHECK(again.land.heights == five.land.heights && again.atm == five.atm);
    const wow::procmap::Made four = wow::procmap::Make(request(4));
    CHECK(four.land.heights != five.land.heights);
}

// (round 646, phase 2) the earth's land cover on the battle map: the frame keeps the cover under it, and mapgen=7 lays
// fields where it's fields, crags where it's rock and woods where it's woods (and mapgen=6 doesn't look at it)
TEST("procmap: the earth's land cover carried onto the battle map (round 646)")
{
    // an earth of 40 x 40 pixels, all one sector of land but a sea east of x 34; its cover in three bands from west to
    // east: fields (x < 12), rock (12-21), woods (22 on)
    const int w = 40, h = 40;
    std::vector<uint8_t> labels(size_t(w) * size_t(h), 3), relief(labels.size(), 90), cover(labels.size(), 0);
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++)
        {
            const size_t i = size_t(y) * size_t(w) + size_t(x);
            if (x >= 34) { labels[i] = 0; continue; }
            cover[i] = x < 12 ? 2 : x < 22 ? 4 : 5;
        }
    wow::procmap::Frame f = wow::procmap::FrameOf(labels, relief, w, h, 3, 1.0, 1.0);
    wow::procmap::AddCover(f, cover, w, h);
    CHECK_EQ(f.cover.size(), size_t(f.width) * size_t(f.height));
    auto request = [&](int version) {
        wow::procmap::Request q;
        q.seed = 0x5EED646;
        q.width = 97;
        q.height = 97;
        q.coastal = true;
        q.version = version;
        q.frame = f;
        return q;
    };
    // each band's share of fields (6, 14), rock (8, 9) and trees, by the cells under it
    auto bands = [&](const wow::procmap::Made& m) {
        std::array<std::array<double, 3>, 3> out{};     // [band][fields, rock, trees]
        std::array<int, 3> cells{};
        auto bandOf = [&](double cx) {
            const double px = f.x0 + (cx + 0.5) / 96.0 * f.width;
            return px < 11 ? 0 : px >= 13 && px < 20 ? 1 : px >= 23 && px < 33 ? 2 : -1;
        };
        for (int y = 0; y < 96; y++)
            for (int x = 0; x < 96; x++)
            {
                const int b = bandOf(x);
                if (b < 0) continue;
                const int k = m.atm[size_t(y) * 96 + size_t(x)] & 15;
                if (k >= 1 && k <= 3) continue;
                cells[size_t(b)]++;
                out[size_t(b)][0] += k == 6 || k == 14;
                out[size_t(b)][1] += k == 8 || k == 9;
            }
        const double cellWorld = 1310982 / 65536.0;
        for (const auto& o : m.scenery)
            if (o.type >= 0xD0 && o.type <= 0xDF)
                if (const int b = bandOf(o.x / cellWorld); b >= 0) out[size_t(b)][2] += 1;
        for (int b = 0; b < 3; b++)
            for (int k = 0; k < 3; k++) out[size_t(b)][size_t(k)] /= std::max(1, cells[size_t(b)]);
        return out;
    };
    const wow::procmap::Made seven = wow::procmap::Make(request(7));
    const auto s7 = bands(seven);
    CHECK(s7[0][0] > 0.5);                       // fields where the earth has fields
    CHECK(s7[1][0] < 0.05 && s7[2][0] < 0.05);    // and not elsewhere
    CHECK(s7[1][1] > 0.15);                      // crags where it's rock
    CHECK(s7[0][1] < 0.05 && s7[2][1] < 0.05);
    CHECK(s7[2][2] > s7[0][2] * 4 && s7[2][2] > s7[1][2] * 4);     // the woods where it's woods
    const wow::procmap::Made again = wow::procmap::Make(request(7));
    CHECK(again.atm == seven.atm && again.scenery.size() == seven.scenery.size());
    // mapgen=6 never looks at the cover: the same with it or without
    wow::procmap::Request six = request(6), bare = request(6);
    bare.frame.cover.clear();
    CHECK(wow::procmap::Make(six).atm == wow::procmap::Make(bare).atm);
}

// (round 652, mapgen=9, the owner: "Improve maps first") the same earth as round 646's: the crags stand up where the
// earth has rock, the ground changes class between neighbours less often (broader patches), and the fields and the
// crags stay where the earth puts them; mapgen=8's maps the same as before
TEST("procmap: crags raised on rock, broader patches (mapgen=9, round 652)")
{
    const int w = 40, h = 40;
    std::vector<uint8_t> labels(size_t(w) * size_t(h), 3), relief(labels.size(), 90), cover(labels.size(), 0);
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++)
        {
            const size_t i = size_t(y) * size_t(w) + size_t(x);
            if (x >= 34) { labels[i] = 0; continue; }
            cover[i] = x < 12 ? 2 : x < 22 ? 4 : 5;
        }
    wow::procmap::Frame f = wow::procmap::FrameOf(labels, relief, w, h, 3, 1.0, 1.0);
    wow::procmap::AddCover(f, cover, w, h);
    auto make = [&](int version) {
        wow::procmap::Request q;
        q.seed = 0x5EED652;
        q.width = 97;
        q.height = 97;
        q.coastal = true;
        q.version = version;
        q.frame = f;
        return wow::procmap::Make(q);
    };
    const wow::procmap::Made eight = make(8), nine = make(9);
    auto pxOf = [&](double cx) { return f.x0 + (cx + 0.5) / 96.0 * f.width; };
    // the rock band's mean height (its land vertices), the fields band's share of fields, and how often two neighbouring
    // land cells (not water, road or rock) differ in class
    auto measure = [&](const wow::procmap::Made& m, double& rockHeight, double& fields, double& changes) {
        double hs = 0;
        int hn = 0;
        for (int y = 0; y < 97; y++)
            for (int x = 0; x < 97; x++)
            {
                const double px = pxOf(x - 0.5);
                if (px >= 14 && px < 19 && m.land.heights[size_t(y) * 97 + size_t(x)] > 0) { hs += m.land.heights[size_t(y) * 97 + size_t(x)]; hn++; }
            }
        rockHeight = hs / std::max(1, hn);
        int fc = 0, fn = 0, diff = 0, pairs = 0;
        auto plain = [](int k) { return k >= 4 && k != 8 && k != 9 && k != 10 && k != 12 && k != 13; };
        for (int y = 0; y < 96; y++)
            for (int x = 0; x < 96; x++)
            {
                const int k = m.atm[size_t(y) * 96 + size_t(x)] & 15;
                if (pxOf(x) < 11 && k > 3) { fn++; fc += k == 6 || k == 14; }
                if (x + 1 < 96 && plain(k))
                {
                    const int r = m.atm[size_t(y) * 96 + size_t(x) + 1] & 15;
                    if (plain(r)) { pairs++; diff += r != k; }
                }
            }
        fields = double(fc) / std::max(1, fn);
        changes = double(diff) / std::max(1, pairs);
    };
    double h8, f8, c8, h9, f9, c9;
    measure(eight, h8, f8, c8);
    measure(nine, h9, f9, c9);
    CHECK(h9 > h8 + 10.0);          // the crags stand up
    CHECK(f9 > 0.5);                // fields where the earth has fields
    CHECK(c9 < c8);                 // broader patches
    CHECK(nine.classCells[8] + nine.classCells[9] > 0);
    CHECK(make(9).atm == nine.atm); // the same each time
}

// (round 653, mapgen=10, the owner: "Improve maps more") the classes tidied as the originals': no piece of rock smaller
// than 8 cells, of brown or meadow than 16, of farmland (fields and ploughland) than 150 unless it holds a way in;
// and the land more level than mapgen=9's (the originals' a third level)
TEST("procmap: the classes tidied, the land more level (mapgen=10, round 653)")
{
    for (const uint64_t seed : { 0x5EED653ull, 0x5EED654ull, 0x5EED655ull })
    {
        auto make = [&](int version) {
            wow::procmap::Request q;
            q.seed = seed;
            q.width = 129;
            q.height = 129;
            q.coastal = true;
            q.version = version;
            return wow::procmap::Make(q);
        };
        const wow::procmap::Made nine = make(9), ten = make(10);
        const int CW = 128, CH = 128;
        auto groupOf = [](int k) { return k == 8 || k == 9 ? 1 : k == 6 || k == 14 ? 2 : k == 7 ? 3 : k == 15 ? 4 : 0; };
        auto smallest = [&](const wow::procmap::Made& m, int group) {
            std::vector<int> seen(size_t(CW) * size_t(CH), 0);
            int least = 1 << 30;
            for (size_t s0 = 0; s0 < seen.size(); s0++)
            {
                if (seen[s0] || groupOf(m.atm[s0] & 15) != group) continue;
                std::vector<size_t> st{ s0 };
                seen[s0] = 1;
                int n = 0;
                while (!st.empty())
                {
                    const size_t c = st.back();
                    st.pop_back();
                    n++;
                    const int x = int(c % CW), y = int(c / CW);
                    for (const auto& [dx, dy] : { std::pair<int, int>{ 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } })
                    {
                        const int ax = x + dx, ay = y + dy;
                        if (ax < 0 || ay < 0 || ax >= CW || ay >= CH) continue;
                        const size_t j = size_t(ay) * CW + size_t(ax);
                        if (!seen[j] && groupOf(m.atm[j] & 15) == group) { seen[j] = 1; st.push_back(j); }
                    }
                }
                least = std::min(least, n);
            }
            return least;
        };
        CHECK(smallest(ten, 1) >= 8);
        CHECK(smallest(ten, 3) >= 16);
        CHECK(smallest(ten, 4) >= 16);
        auto level = [&](const wow::procmap::Made& m) {
            int flat = 0, land = 0;
            for (uint8_t b : m.atm)
                if ((b & 15) > 3) { land++; flat += (b >> 4) == 0; }
            return double(flat) / std::max(1, land);
        };
        CHECK(level(ten) > level(nine));
        CHECK(make(10).atm == ten.atm);
    }
}

// (round 654, mapgen=11, the owner: "Hills and cliffs first"; "the same way the original has a special stepped circle in
// the grampian mountains and the humans a big river") a few big hills with a scarp of slope 6 and more (no map before
// had a cell over 4); a Martian home on a level ring stepped down 28 at a time; a Human home with a broad river past
// its HQ, the HQ dry; mapgen 10 the same with or without a home
TEST("procmap: big hills, cliffs, and the homes as London and the Grampians (mapgen=11, round 654)")
{
    for (const uint64_t seed : { 0x5EED654ull, 0x5EED655ull, 0x5EED656ull })
    {
        auto make = [&](int version, int capital) {
            wow::procmap::Request q;
            q.seed = seed;
            q.width = 161;
            q.height = 161;
            q.coastal = true;
            q.version = version;
            const double cw = q.cell / 65536.0;
            const int hx = int(80 * cw), hy = int(70 * cw);
            q.keepDry.push_back({ hx, hy, 4 });
            q.sites.push_back({ hx, hy, capital == 1 ? 278 : 830 });
            q.roadEnds.push_back({ hx, hy });
            q.keepDry.push_back({ int(6 * cw), int(80 * cw), 6 });
            q.roadEnds.push_back({ int(6 * cw), int(80 * cw) });
            q.capital = capital;
            q.capitalX = hx;
            q.capitalY = hy;
            q.capitalReach = int(6 * cw);
            return wow::procmap::Make(q);
        };
        auto steepest = [](const wow::procmap::Made& m) {
            int most = 0;
            for (uint8_t b : m.atm) if ((b & 15) > 3) most = std::max(most, b >> 4);
            return most;
        };
        const wow::procmap::Made ten = make(10, 0), eleven = make(11, 0);
        CHECK(steepest(ten) <= 4);
        CHECK(steepest(eleven) >= 6);
        CHECK(make(11, 0).atm == eleven.atm);
        CHECK(make(10, 1).atm == ten.atm);      // (a home is nothing to mapgen 10)
        // the Grampians: the plateau level, each ring 28 lower than the one inside it (most of the way round: a road
        // climbing it, or the sea, takes a few places)
        const wow::procmap::Made mars = make(11, 2);
        CHECK_EQ(mars.capitalRings, 3);
        const int W = 161, cx = 80, cy = 70;
        auto at = [&](const wow::procmap::Made& m, int x, int y) { return int(m.land.heights[size_t(y) * W + size_t(x)]); };
        const int top = at(mars, cx, cy);
        CHECK(top > 84);
        auto round = [&](double r, int want) {
            int same = 0, dry = 0;
            for (int k = 0; k < 24; k++)
            {
                const double a = 6.283185307179586 * k / 24;
                const int x = cx + int(std::lround(r * std::cos(a))), y = cy + int(std::lround(r * std::sin(a)));
                if (!at(mars, x, y)) continue;
                dry++;
                same += at(mars, x, y) == want;
            }
            return dry ? double(same) / dry : 1.0;
        };
        CHECK(round(8.0, top) >= 0.75);
        const double R0 = 14.0;     // (the reach is 6 cells: the plateau's least, 14)
        for (int k = 1; k <= 3; k++) CHECK(round(R0 + (k - 1) * 4 + 2, top - 28 * k) >= 0.6);
        // London: water within 30 vertices of the HQ, the HQ itself dry
        const wow::procmap::Made london = make(11, 1);
        CHECK(london.capitalRiver > 100);
        CHECK(at(london, cx, cy) > 0);
        bool water = false;
        for (int y = cy - 30; y <= cy + 30 && !water; y++)
            for (int x = cx - 30; x <= cx + 30; x++)
                if (x >= 0 && y >= 0 && x < W && y < W && !at(london, x, y)) { water = true; break; }
        CHECK(water);
    }
}

// (round 651, phase 16's gates) the match measure: a map made matching its frame agrees with it, the same map against
// the frame turned a quarter much less; a frame all land against a map with
// water gets no coast distance (its coast on one only), and the map's thin water (its rivers) isn't counted as coast
TEST("procmap: the match measure of a map against its war map frame (round 651)")
{
    const int w = 40, h = 40;
    std::vector<uint8_t> labels(size_t(w) * size_t(h), 3), relief(labels.size(), 0);
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++)
        {
            const size_t i = size_t(y) * size_t(w) + size_t(x);
            relief[i] = uint8_t(40 + 4 * x);           // rising to the east, toward the sea
            if (x >= 28) labels[i] = 0;
        }
    const wow::procmap::Frame f = wow::procmap::FrameOf(labels, relief, w, h, 3, 1.0, 1.0);
    wow::procmap::Request q;
    q.seed = 0x5EED651;
    q.width = 97;
    q.height = 97;
    q.coastal = true;
    q.version = 8;
    q.frame = f;
    const wow::procmap::Made made = wow::procmap::Make(q);
    const wow::procmap::MatchMeasure m = wow::procmap::MatchFrame(f, made.land);
    CHECK(m.landAgree > 85.0);
    CHECK(m.coastDistance >= 0.0 && m.coastDistance < 0.15 * f.width);
    CHECK(m.relief > 0.3);
    CHECK_EQ(wow::procmap::MatchFrame(f, made.land).landAgree, m.landAgree);     // the same each time
    // the frame turned a quarter (it's square: its sea, east and past the earth's west edge, then north and south):
    // the made map agrees much less
    CHECK_EQ(f.width, f.height);
    wow::procmap::Frame other = f;
    for (int y = 0; y < f.height; y++)
        for (int x = 0; x < f.width; x++)
            other.land[size_t(y) * size_t(f.width) + size_t(x)] = f.land[size_t(x) * size_t(f.width) + size_t(y)];
    const wow::procmap::MatchMeasure o = wow::procmap::MatchFrame(other, made.land);
    CHECK(o.landAgree < m.landAgree - 20.0);
    CHECK(o.coastDistance > m.coastDistance);
    // a frame all land against the map with its sea: the coast is on the map's side only
    wow::procmap::Frame dry = f;
    std::fill(dry.land.begin(), dry.land.end(), uint8_t(1));
    CHECK_EQ(wow::procmap::MatchFrame(dry, made.land).coastDistance, -1.0);
    // a map all land but a river two cells wide down its middle against the all-land frame: no coast either side
    wow::landmaker::Land river = made.land;
    const int CW = river.width - 1, CH = river.height - 1;
    for (int r = 0; r < CH; r++)
        for (int c = 0; c < CW; c++) river.atm[size_t(r) * size_t(CW) + size_t(c)] = uint8_t(c == CW / 2 || c == CW / 2 + 1 ? 1 : 4);
    const wow::procmap::MatchMeasure rv = wow::procmap::MatchFrame(dry, river);
    CHECK(rv.landAgree > 95.0);
    CHECK_EQ(rv.coastDistance, 0.0);
}

// (round 647, phase 2) the earth's railways on the battle map: the frame keeps the pieces over it, in its own pixels;
// FrameRailsWorld turns them to world units inside the map, a point about every 30; and a railway laid over a map clears
// the buildings and tree circles from its bed and leaves the rest (the owner: "I found a building on the railway")
TEST("procmap: the earth's railways cut out for a battle map, and cleared of buildings (round 647)")
{
    const int w = 40, h = 40;
    std::vector<uint8_t> labels(size_t(w) * size_t(h), 2), relief(labels.size(), 90);
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) labels[size_t(y) * size_t(w) + size_t(x)] = x >= 29 ? 0 : (y >= 10 && y < 30) ? 3 : 2;
    wow::procmap::Frame f = wow::procmap::FrameOf(labels, relief, w, h, 3, 1.2, 1.0);
    CHECK(!f.Empty());
    // a line straight across the earth along row 20 (through the sector), one far away (row 2), one along row 20 that
    // lies wholly east of the frame (over the sea)
    std::vector<std::array<double, 2>> across, away, shy;
    for (int x = 0; x <= 39; x++) across.push_back({ x + 0.5, 20.5 });
    for (int x = 0; x <= 39; x++) away.push_back({ x + 0.5, 2.5 });
    for (int x = 33; x <= 39; x++) shy.push_back({ x + 0.5, 20.5 });
    wow::procmap::AddRails(f, { across, away, shy });
    CHECK_EQ(f.rails.size(), size_t(1));
    if (f.rails.size() == 1)
        for (const auto& [x, y] : f.rails[0])
        {
            CHECK(x >= -2 && y >= -2 && x <= f.width + 2 && y <= f.height + 2);
            CHECK(std::abs(y - (20.5 - f.y0)) < 1e-9);
        }
    const int32_t cell = 1310982;
    const double cw = cell / 65536.0, size = 96 * cw;
    const auto world = wow::procmap::FrameRailsWorld(f, 97, 97, cell);
    CHECK_EQ(world.size(), size_t(1));
    if (world.size() == 1)
    {
        const auto& run = world[0];
        CHECK(run.size() >= 10);
        for (const auto& [x, y] : run) CHECK(x >= 8 - 1e-6 && y >= 8 - 1e-6 && x <= size - 8 + 1e-6 && y <= size - 8 + 1e-6);
        // from where it starts (the earth's pixel 0.5, by the map's west edge) to the map's east edge (it goes on past
        // the frame), its points 30 apart or a little less
        const double sx = 96 * cw / f.width;
        CHECK(std::abs(run.front().first - (0.5 - f.x0) * sx) < 1e-6 && run.back().first > size - 9);
        for (size_t k = 1; k < run.size(); k++)
        {
            const double d = std::hypot(run[k].first - run[k - 1].first, run[k].second - run[k - 1].second);
            CHECK(d > 15 && d <= 30.0001);
        }
    }
    // no rails, none; an empty frame, none
    wow::procmap::Frame bare = f;
    bare.rails.clear();
    CHECK(wow::procmap::FrameRailsWorld(bare, 97, 97, cell).empty());
    // ClearOfLines: a railway along y = 400; a building on it and a tree circle by it go, a building 200 away, a tree
    // circle 100 away and a bush on the line stay
    wow::railways::Line line;
    for (int x = 0; x <= 20; x++) line.points.push_back({ x * 50.0, 400.0 });
    std::vector<wow::SceneryObject> list(5);
    list[0].type = 240; list[0].x = 300; list[0].y = 410;
    list[1].type = 0xD0; list[1].x = 500; list[1].y = 440;
    list[2].type = 240; list[2].x = 300; list[2].y = 600;
    list[3].type = 0xD0; list[3].x = 500; list[3].y = 500;
    list[4].type = 0x70; list[4].x = 600; list[4].y = 400;
    CHECK_EQ(wow::railways::ClearOfLines(list, { line }, 60.0, cw), size_t(2));
    CHECK_EQ(list.size(), size_t(3));
    if (list.size() == 3)
    {
        CHECK_EQ(list[0].y, 600);
        CHECK_EQ(list[1].y, 500);
        CHECK_EQ(int(list[2].type), 0x70);
    }
    CHECK_EQ(wow::railways::ClearOfLines(list, {}, 60.0, cw), size_t(0));
}

// (round 645, phase 2) the earth's towns and roads on the battle map: the frame keeps the places and the roads on it,
// and mapgen=6 lays a road along the earth's and its settlement at the earth's place (and no others)
TEST("procmap: the earth's towns and roads carried onto the battle map (round 645)")
{
    // an earth of 40 x 40 pixels: the sector rows 10-29 west of x 29, other land round it, the sea east of it; a road
    // along row 18 from the west edge to a village at 14,18
    const int w = 40, h = 40;
    std::vector<uint8_t> labels(size_t(w) * size_t(h), 2), relief(labels.size(), 90);
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) labels[size_t(y) * size_t(w) + size_t(x)] = x >= 29 ? 0 : (y >= 10 && y < 30) ? 3 : 2;
    std::vector<int32_t> road;
    for (int x = 0; x <= 14; x++) road.push_back(int32_t(18 * w + x));
    wow::procmap::Frame f = wow::procmap::FrameOf(labels, relief, w, h, 3, 1.2, 1.0);
    wow::procmap::AddTowns(f, { { 14, 18, 1 }, { 39, 39, 2 } }, { road }, w, h);
    CHECK_EQ(f.places.size(), size_t(1));       // (the one off the frame left out)
    CHECK_EQ(f.roads.size(), size_t(1));
    if (f.places.size() == 1)
    {
        CHECK_EQ(f.places[0].kind, 1);
        CHECK(std::abs(f.places[0].x - (14 - f.x0 + 0.5)) < 1e-9);
    }
    auto request = [&](int version) {
        wow::procmap::Request q;
        q.seed = 0x5EED645;
        q.width = 97;
        q.height = 81;
        q.coastal = true;
        q.version = version;
        q.frame = f;
        return q;
    };
    const wow::procmap::Made six = wow::procmap::Make(request(6));
    CHECK_EQ(six.settlements, 1);
    // the road: along the row from the west edge, nearly every column of it has road within three cells
    const double rowC = (18 - f.y0 + 0.5) / f.height * 80.0, endC = (14 - f.x0 + 0.5) / f.width * 96.0;
    int roadCols = 0, cols = 0;
    for (int x = 1; x < int(endC) - 2; x++)
    {
        cols++;
        bool road10 = false;
        for (int y = int(rowC) - 3; y <= int(rowC) + 3; y++) road10 |= (six.atm[size_t(y) * 96 + size_t(x)] & 15) == 10;
        roadCols += road10;
    }
    CHECK(roadCols >= cols * 9 / 10);
    // the village within ten cells of the earth's place
    if (!six.places.empty())
        CHECK(std::hypot(six.places[0].first - endC, six.places[0].second - rowC) <= 11.0);
    const wow::procmap::Made again = wow::procmap::Make(request(6));
    CHECK(again.atm == six.atm && again.scenery.size() == six.scenery.size());
}
