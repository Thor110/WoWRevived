#include "core/Skirmish.h"

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <sstream>

namespace wow::skirmish
{
    namespace
    {
        uint64_t Fnv(const char* s)
        {
            uint64_t h = 1469598103934665603ull;
            for (; *s; s++) { h ^= uint8_t(*s); h *= 1099511628211ull; }
            return h;
        }
        uint64_t Mix(uint64_t z)
        {
            z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
            z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
            return z ^ (z >> 31);
        }
        constexpr const char* Digits = "0123456789ABCDEFGHJKMNPQRSTVWXYZ";
    }

    Stream::Stream(uint64_t seed, const char* name) : state(Mix(seed ^ Fnv(name))) {}

    uint64_t Stream::Next()
    {
        state += 0x9E3779B97F4A7C15ull;
        return Mix(state);
    }

    int Stream::Below(int n)
    {
        if (n <= 1) return 0;
        // (the remainder's slight bias is part of the format: the same seed must draw the same everywhere)
        return int(Next() % uint64_t(n));
    }

    std::string Code(uint64_t seed)
    {
        // 13 digits of 5 bits (65 bits: the top digit holds 4), most significant first, in groups of 4-4-4-1
        std::string digits;
        for (int i = 12; i >= 0; i--) digits += Digits[(seed >> (5 * i)) & 31];
        return digits.substr(0, 4) + "-" + digits.substr(4, 4) + "-" + digits.substr(8, 4) + "-" + digits.substr(12);
    }

    std::optional<uint64_t> ParseCode(const std::string& text)
    {
        uint64_t v = 0;
        int n = 0;
        for (char c : text)
        {
            if (c == '-' || c == ' ') continue;
            if (c >= 'a' && c <= 'z') c = char(c - 32);
            if (c == 'O') c = '0';
            if (c == 'I' || c == 'L') c = '1';
            int d = -1;
            for (int i = 0; i < 32; i++) if (Digits[i] == c) d = i;
            if (d < 0 || ++n > 13) return std::nullopt;
            v = (v << 5) | uint64_t(d);
        }
        if (n == 0) return std::nullopt;
        return v;
    }

    uint64_t FreshSeed()
    {
        static uint64_t count = 0;
        const uint64_t t = uint64_t(std::chrono::steady_clock::now().time_since_epoch().count()) ^
                           uint64_t(std::chrono::system_clock::now().time_since_epoch().count());
        return Mix(t + 0x9E3779B97F4A7C15ull * ++count);
    }

    uint32_t GameSeed(uint64_t seed) { return uint32_t(Stream(seed, "game").Next() & 0xFFFFFFFFu); }

    std::string Describe(const Settings& s)
    {
        char buf[512];
        std::snprintf(buf, sizeof buf,
                      "v%d seed=%s kind=%s faction=%d civil=%d defends=%d sector=%d from=%d hour=%d size=%d base=%d gen=%d,%d per=%d balance=%d",
                      s.version, Code(s.seed).c_str(), s.kind == Kind::Battle ? "battle" : "warmap", s.faction, s.civilWar, s.defends,
                      s.sector, s.from, s.hour, s.size, s.base, s.generation[0], s.generation[1], s.perObject, s.balance);
        return buf;
    }

    std::optional<Settings> Parse(const std::string& line)
    {
        Settings s;
        std::istringstream in(line);
        std::string word;
        bool any = false;
        while (in >> word)
        {
            if (word.size() > 1 && word[0] == 'v' && word.find('=') == std::string::npos) { s.version = std::atoi(word.c_str() + 1); continue; }
            const size_t eq = word.find('=');
            if (eq == std::string::npos) continue;
            const std::string key = word.substr(0, eq), value = word.substr(eq + 1);
            const int n = std::atoi(value.c_str());
            any = true;
            if (key == "seed") { if (auto v = ParseCode(value)) s.seed = *v; else return std::nullopt; }
            else if (key == "kind") s.kind = value == "warmap" ? Kind::WarMap : Kind::Battle;
            else if (key == "faction") s.faction = n;
            else if (key == "civil") s.civilWar = n;
            else if (key == "defends") s.defends = n;
            else if (key == "sector") s.sector = n;
            else if (key == "from") s.from = n;
            else if (key == "hour") s.hour = n;
            else if (key == "size") s.size = n;
            else if (key == "base") s.base = n;
            else if (key == "gen") { s.generation[0] = n; if (auto c = value.find(','); c != std::string::npos) s.generation[1] = std::atoi(value.c_str() + c + 1); }
            else if (key == "per") s.perObject = n;
            else if (key == "balance") s.balance = n;
        }
        if (!any) return std::nullopt;
        return s;
    }
}
