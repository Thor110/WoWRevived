#include "platform/Music.h"
#include "core/Wav.h"

#include <cctype>
#include <fstream>
#include <iterator>

#include <algorithm>
#include <cstring>
#include <filesystem>
#include <system_error>
#include <vector>

namespace wow
{
    namespace
    {
        uint32_t U32(const uint8_t* p) { return uint32_t(p[0]) | uint32_t(p[1]) << 8 | uint32_t(p[2]) << 16 | uint32_t(p[3]) << 24; }
        uint16_t U16(const uint8_t* p) { return uint16_t(p[0] | p[1] << 8); }
        // fseek with an offset that doesn't fit a long on Windows; 0 when it worked
        int Seek64(std::FILE* f, uint64_t to)
        {
#ifdef _WIN32
            return _fseeki64(f, int64_t(to), SEEK_SET);
#else
            return fseeko(f, off_t(to), SEEK_SET);
#endif
        }
    }

    Music::~Music() { Stop(); }

    bool Music::Play(const std::filesystem::path& wav)
    {
        Stop();
#ifdef _WIN32
        std::FILE* f = _wfopen(wav.c_str(), L"rb");
#else
        std::FILE* f = std::fopen(wav.c_str(), "rb");
#endif
        if (!f)
        {
            SDL_Log("Can't open %s", wav.string().c_str());
            return false;
        }
        // RIFF / WAVE: the "fmt " chunk (PCM, 8 or 16 bits) and the "data" chunk
        uint8_t header[12];
        SDL_AudioSpec spec{};
        uint64_t start = 0;
        uint32_t size = 0;
        bool haveFormat = false, haveData = false;
        // (the chunks are walked with 64-bit offsets and a bound on their number: a length past 2 GB would turn a
        // 32-bit seek backwards and walk the same chunks for ever)
        std::error_code ec;
        const uint64_t fileSize = std::filesystem::file_size(wav, ec);
        if (!ec && std::fread(header, 1, 12, f) == 12 && std::memcmp(header, "RIFF", 4) == 0 && std::memcmp(header + 8, "WAVE", 4) == 0)
        {
            uint8_t chunk[8];
            uint64_t at = 12;
            for (int walked = 0; !haveData && walked < 1000 && at + 8 <= fileSize; walked++)
            {
                if (Seek64(f, at) || std::fread(chunk, 1, 8, f) != 8) break;
                const uint32_t length = U32(chunk + 4);
                if (std::memcmp(chunk, "fmt ", 4) == 0)
                {
                    if (length < 16 || length > 4096) break;
                    std::vector<uint8_t> fmt(length);
                    if (std::fread(fmt.data(), 1, length, f) != length) break;
                    const uint16_t format = U16(&fmt[0]), bits = U16(&fmt[14]);
                    if (format != 1 || (bits != 8 && bits != 16)) break;
                    spec.channels = U16(&fmt[2]);
                    spec.freq = int(U32(&fmt[4]));
                    spec.format = bits == 8 ? SDL_AUDIO_U8 : SDL_AUDIO_S16LE;
                    haveFormat = true;
                }
                else if (std::memcmp(chunk, "data", 4) == 0)
                {
                    start = at + 8;
                    // a length that runs past the file's end (a rip cut short, or 0xFFFFFFFF) is what's there
                    size = uint32_t(std::min<uint64_t>(length, fileSize - start));
                    haveData = true;
                }
                at += 8 + uint64_t(length) + (length & 1);
            }
        }
        if (!haveFormat || !haveData || spec.channels == 0 || spec.freq <= 0)
        {
            SDL_Log("Can't play %s: not a PCM WAV file", wav.string().c_str());
            std::fclose(f);
            return false;
        }
        // the stream starts paused, so nothing's fed until it's all set
        file = f;
        dataStart = start;
        frameSize = std::max(1u, uint32_t(SDL_AUDIO_FRAMESIZE(spec)));
        bytesPerSecond = std::max(1u, frameSize * uint32_t(spec.freq));
        lengthBytes = size - size % frameSize;
        lengthMs = uint32_t(uint64_t(lengthBytes) * 1000 / bytesPerSecond);
        fed = 0;
        paused = false;
        Seek64(f, start);
        stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, Feed, this);
        if (!stream)
        {
            SDL_Log("Can't open the audio device: %s", SDL_GetError());
            std::fclose(f);
            file = nullptr;
            lengthBytes = lengthMs = 0;
            return false;
        }
        SDL_SetAudioStreamGain(stream, volume);
        SDL_ResumeAudioStreamDevice(stream);
        return true;
    }

    bool Music::PlayDecoded(const std::filesystem::path& path)
    {
        Stop();
        std::string why;
        std::vector<uint8_t> data;
        {
            std::ifstream in(path, std::ios::binary);
            data.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
        }
        auto pcm = DecodeAudio(data, 44100, why, 2);
        if (!pcm || pcm->empty())
        {
            SDL_Log("Can't play %s: %s", path.string().c_str(), why.c_str());
            return false;
        }
        memory = std::move(*pcm);
        SDL_AudioSpec spec{ SDL_AUDIO_S16LE, 2, 44100 };
        frameSize = 4;
        bytesPerSecond = 44100 * 4;
        lengthBytes = uint32_t(std::min<size_t>(memory.size() * 2, 0xFFFFFFF0u));
        lengthMs = uint32_t(uint64_t(lengthBytes) * 1000 / bytesPerSecond);
        fed = 0;
        paused = false;
        stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, Feed, this);
        if (!stream)
        {
            SDL_Log("Can't open the audio device: %s", SDL_GetError());
            memory.clear();
            lengthBytes = lengthMs = 0;
            return false;
        }
        SDL_SetAudioStreamGain(stream, volume);
        SDL_ResumeAudioStreamDevice(stream);
        return true;
    }

    bool Music::PlayFile(const std::filesystem::path& path)
    {
        std::string ext = path.extension().string();
        for (char& c : ext) c = char(std::tolower(static_cast<unsigned char>(c)));
        return ext == ".wav" ? (Play(path) || PlayDecoded(path)) : PlayDecoded(path);
    }

    std::optional<std::filesystem::path> Music::Find(const GameFiles& files, const std::string& wavGamePath)
    {
        // each overlay (a mod first) in any of the formats before the game's own folder: a mod's .ogg wins over the
        // game's .wav of the same track
        const std::string stem = wavGamePath.substr(0, wavGamePath.find_last_of('.'));
        static constexpr const char* Exts[] = { ".wav", ".ogg", ".mp3", ".flac" };
        for (const std::filesystem::path& folder : files.Overlays())
            for (const char* ext : Exts)
                if (auto p = GameFiles::ResolveIn(folder, stem + ext)) return p;
        for (const char* ext : Exts)
            if (auto p = GameFiles::ResolveIn(files.Root(), stem + ext)) return p;
        return std::nullopt;
    }

    void SDLCALL Music::Feed(void* self, SDL_AudioStream* stream, int additional, int)
    {
        auto* m = static_cast<Music*>(self);
        if (!m->memory.empty() && additional > 0)
        {
            // (round 367) from memory: as much as is asked, to the end
            const uint32_t want = std::min<uint32_t>(uint32_t(additional) + m->frameSize, m->lengthBytes - m->fed);
            if (want > 0) SDL_PutAudioStreamData(stream, reinterpret_cast<const uint8_t*>(m->memory.data()) + m->fed, int(want));
            m->fed += want;
            if (m->fed >= m->lengthBytes) SDL_FlushAudioStream(stream);
            return;
        }
        if (!m->file || additional <= 0) return;
        uint8_t buffer[16384];
        while (additional > 0 && m->fed < m->lengthBytes)
        {
            uint32_t want = std::min<uint32_t>({ uint32_t(sizeof(buffer)), uint32_t(additional) + m->frameSize, m->lengthBytes - m->fed });
            if (want > m->frameSize) want -= want % m->frameSize;
            const size_t got = std::fread(buffer, 1, want, m->file);
            if (got == 0) { m->fed = m->lengthBytes; break; }    // the file's shorter than it says
            SDL_PutAudioStreamData(stream, buffer, int(got));
            m->fed += uint32_t(got);
            additional -= int(got);
        }
        // the end: what the resampler holds back goes out too
        if (m->fed >= m->lengthBytes) SDL_FlushAudioStream(stream);
    }

    void Music::Stop()
    {
        if (stream) SDL_DestroyAudioStream(stream);     // after this the device won't call Feed again
        stream = nullptr;
        if (file) std::fclose(file);
        file = nullptr;
        memory.clear();
        lengthBytes = lengthMs = fed = 0;
        paused = false;
    }

    void Music::SetPaused(bool p)
    {
        if (!stream || p == paused) return;
        paused = p;
        if (paused) SDL_PauseAudioStreamDevice(stream);
        else SDL_ResumeAudioStreamDevice(stream);
    }

    void Music::SetVolume(float v)
    {
        volume = std::clamp(v, 0.0f, 1.0f);
        if (stream) SDL_SetAudioStreamGain(stream, volume);
    }

    bool Music::Finished() const
    {
        if (!stream) return false;
        SDL_LockAudioStream(stream);
        const bool done = fed >= lengthBytes && SDL_GetAudioStreamQueued(stream) == 0;
        SDL_UnlockAudioStream(stream);
        return done;
    }

    uint32_t Music::PositionMs() const
    {
        if (!stream) return 0;
        SDL_LockAudioStream(stream);
        const int queued = SDL_GetAudioStreamQueued(stream);
        const uint32_t played = fed - std::min<uint32_t>(fed, queued < 0 ? 0u : uint32_t(queued));
        SDL_UnlockAudioStream(stream);
        return uint32_t(uint64_t(played) * 1000 / bytesPerSecond);
    }

    void Music::Seek(int deltaMs)
    {
        if (!stream || (!file && memory.empty())) return;
        const int64_t to = std::clamp<int64_t>(int64_t(PositionMs()) + deltaMs, 0, int64_t(lengthMs));
        uint64_t offset = uint64_t(to) * bytesPerSecond / 1000;
        offset -= offset % frameSize;
        offset = std::min<uint64_t>(offset, lengthBytes);
        SDL_LockAudioStream(stream);
        SDL_ClearAudioStream(stream);
        if (file) Seek64(file, dataStart + offset);
        fed = uint32_t(offset);
        SDL_UnlockAudioStream(stream);
    }
}
