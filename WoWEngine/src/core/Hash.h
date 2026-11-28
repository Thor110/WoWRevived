// A 64-bit FNV-1a hash, for the network game's state checksums (docs/NETWORK.md N0.5): both machines hash the same
// fields in the same order each tick and compare. Floats are hashed by their bits.
#pragma once
#include <cstdint>
#include <cstring>
#include <span>

namespace wow
{
    class Hash
    {
    public:
        void Bytes(const void* data, size_t size)
        {
            const auto* p = static_cast<const uint8_t*>(data);
            for (size_t i = 0; i < size; i++) { value ^= p[i]; value *= 0x100000001B3ull; }
        }
        void Bytes(std::span<const uint8_t> data) { Bytes(data.data(), data.size()); }
        void Int(int64_t v) { Bytes(&v, sizeof v); }
        void Float(float f) { uint32_t bits; std::memcpy(&bits, &f, 4); Bytes(&bits, 4); }
        uint64_t Value() const { return value; }

    private:
        uint64_t value = 0xCBF29CE484222325ull;
    };
}
