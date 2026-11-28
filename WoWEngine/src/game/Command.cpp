#include "game/Command.h"

namespace wow::game
{
    namespace
    {
        void Put32(std::vector<uint8_t>& out, int32_t v)
        {
            const uint32_t u = uint32_t(v);
            for (int b = 0; b < 4; b++) out.push_back(uint8_t(u >> (8 * b)));
        }
        int32_t Get32(std::span<const uint8_t> d, size_t at)
        {
            return int32_t(uint32_t(d[at]) | uint32_t(d[at + 1]) << 8 | uint32_t(d[at + 2]) << 16 | uint32_t(d[at + 3]) << 24);
        }
    }

    void Command::Write(std::vector<uint8_t>& out) const
    {
        const size_t n = ids.size() < 255 ? ids.size() : 255;
        out.push_back(uint8_t(code));
        out.push_back(uint8_t(code >> 8));
        out.push_back(player);
        out.push_back(uint8_t(n));
        for (int32_t a : args) Put32(out, a);
        for (size_t i = 0; i < n; i++) Put32(out, ids[i]);
    }

    std::optional<Command> Command::Read(std::span<const uint8_t> d, size_t& pos)
    {
        if (pos + 4 + 24 > d.size()) return std::nullopt;
        Command c;
        c.code = uint16_t(d[pos] | d[pos + 1] << 8);
        c.player = d[pos + 2];
        const size_t n = d[pos + 3];
        if (pos + 4 + 24 + 4 * n > d.size()) return std::nullopt;
        for (size_t i = 0; i < 6; i++) c.args[i] = Get32(d, pos + 4 + 4 * i);
        for (size_t i = 0; i < n; i++) c.ids.push_back(Get32(d, pos + 28 + 4 * i));
        pos += 28 + 4 * n;
        return c;
    }
}
