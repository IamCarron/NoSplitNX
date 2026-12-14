#pragma once
#include "../common/rom_identity.h"
#include <array>
#include <cassert>

// Forge the CRC of an all-zero synthetic ARM9 buffer. This exercises successful
// recognition without distributing a single byte from the game.
struct IdentityFixture
{
    std::array<uint8_t, 0x200> header{};
    std::vector<uint8_t> arm9;
    const RomIdentity::Build& build;
    static void Put(uint8_t* dst, uint32_t value)
    {
        for (int i = 0; i < 4; ++i) dst[i] = value >> (i * 8);
    }
    explicit IdentityFixture(const RomIdentity::Build& b) : arm9(b.arm9Size), build(b)
    {
        memcpy(header.data(), "POKEMON B2", 10);
        memcpy(header.data() + 12, "IMWE", 4);
        Put(header.data() + 0x20, b.arm9Offset);
        Put(header.data() + 0x2C, b.arm9Size);
        uint32_t basis[32]{}, masks[32]{};
        const uint8_t zeros[4]{};
        for (unsigned bit = 0; bit < 32; ++bit)
        {
            uint8_t tail[4]{};
            tail[bit / 8] = 1u << (bit % 8);
            uint32_t value = RomIdentity::Crc32(tail, 4) ^ RomIdentity::Crc32(zeros, 4);
            uint32_t mask = 1u << bit;
            for (int pivot = 31; pivot >= 0; --pivot)
            {
                if (!(value & (1u << pivot))) continue;
                if (basis[pivot]) { value ^= basis[pivot]; mask ^= masks[pivot]; }
                else { basis[pivot] = value; masks[pivot] = mask; break; }
            }
        }
        uint32_t delta = b.arm9Crc ^ RomIdentity::Crc32(arm9.data() + b.crcFrom, arm9.size() - b.crcFrom), patch = 0;
        for (int bit = 31; bit >= 0; --bit)
            if (delta & (1u << bit)) { assert(basis[bit]); delta ^= basis[bit]; patch ^= masks[bit]; }
        assert(!delta);
        Put(arm9.data() + arm9.size() - 4, patch);
        assert(RomIdentity::Crc32(arm9.data() + b.crcFrom, arm9.size() - b.crcFrom) == b.arm9Crc);
    }
    bool Read(size_t at, void* dst, size_t n) const
    {
        if (at == 0 && n <= header.size()) { memcpy(dst, header.data(), n); return true; }
        if (at == build.arm9Offset && n == arm9.size()) { memcpy(dst, arm9.data(), n); return true; }
        return false;
    }
    RomIdentity::Identity Identify(size_t length = 512u << 20) const
    {
        return RomIdentity::Identify(length, [&](size_t at, void* dst, size_t n) { return Read(at, dst, n); });
    }
};
