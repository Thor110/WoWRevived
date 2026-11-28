#include "game/Lockstep.h"

#include <algorithm>

namespace wow::game
{
    void Packet::Write(std::vector<uint8_t>& out) const
    {
        auto put = [&](uint64_t v, int bytes) { for (int b = 0; b < bytes; b++) out.push_back(uint8_t(v >> (8 * b))); };
        put(tick, 4);
        put(player, 1);
        put(checkedTick, 4);
        put(checksum, 8);
        const size_t n = std::min<size_t>(commands.size(), 255);
        put(n, 1);
        for (size_t i = 0; i < n; i++) commands[i].Write(out);
    }

    std::optional<Packet> Packet::Read(std::span<const uint8_t> d)
    {
        if (d.size() < 18) return std::nullopt;
        auto get = [&](size_t at, int bytes) { uint64_t v = 0; for (int b = 0; b < bytes; b++) v |= uint64_t(d[at + size_t(b)]) << (8 * b); return v; };
        Packet p;
        p.tick = uint32_t(get(0, 4));
        p.player = uint8_t(get(4, 1));
        p.checkedTick = uint32_t(get(5, 4));
        p.checksum = get(9, 8);
        const size_t n = size_t(get(17, 1));
        size_t pos = 18;
        for (size_t i = 0; i < n; i++)
        {
            auto c = Command::Read(d, pos);
            if (!c) return std::nullopt;
            p.commands.push_back(std::move(*c));
        }
        if (pos != d.size() || p.player > 1) return std::nullopt;
        return p;
    }

    Lockstep::Lockstep(int localPlayer, int d) : local(localPlayer == 1 ? 1 : 0), delay(std::max(1, d))
    {
        // the ticks before the first packets can arrive have no commands from either player
        for (uint32_t t = 1; t <= uint32_t(delay); t++) { mine[t]; theirs[t]; }
        submitted = uint32_t(delay);
    }

    std::optional<Packet> Lockstep::Submit(std::vector<Command> commands, uint64_t checksum)
    {
        const uint32_t tick = next + uint32_t(delay);
        if (tick <= submitted) return std::nullopt;
        submitted = tick;
        for (Command& c : commands) c.player = uint8_t(local);
        Packet p;
        p.tick = tick;
        p.player = uint8_t(local);
        p.checkedTick = next - 1;
        p.checksum = checksum;
        p.commands = commands;
        mine[tick] = std::move(commands);
        if (p.checkedTick > 0) { myChecks[p.checkedTick] = checksum; Compare(p.checkedTick); }
        return p;
    }

    void Lockstep::Receive(Packet p)
    {
        if (p.player == local || p.tick < next) return;     // (its own, or a tick already run)
        for (Command& c : p.commands) c.player = p.player;   // (a player can order only for their own side)
        if (p.checkedTick > 0) { theirChecks[p.checkedTick] = p.checksum; Compare(p.checkedTick); }
        theirs[p.tick] = std::move(p.commands);
    }

    std::optional<std::vector<Command>> Lockstep::Next()
    {
        auto m = mine.find(next);
        auto t = theirs.find(next);
        if (m == mine.end() || t == theirs.end()) return std::nullopt;
        std::vector<Command> out;
        // the host's first, the same order on both machines
        const std::vector<Command>& first = local == 0 ? m->second : t->second;
        const std::vector<Command>& second = local == 0 ? t->second : m->second;
        out.insert(out.end(), first.begin(), first.end());
        out.insert(out.end(), second.begin(), second.end());
        mine.erase(m);
        theirs.erase(t);
        next++;
        return out;
    }

    void Lockstep::Compare(uint32_t tick)
    {
        auto a = myChecks.find(tick), b = theirChecks.find(tick);
        if (a == myChecks.end() || b == theirChecks.end()) return;
        if (a->second != b->second && !desync) desync = tick;
        myChecks.erase(a);
        theirChecks.erase(b);
    }
}
