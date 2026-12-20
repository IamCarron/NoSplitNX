#pragma once

// Build fingerprints adapted from PokeDaisy's BoundlessBlack2.kt
// (Lidor Itzhari, GPL-3.0, d006d66a6758). No game bytes are stored here.
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace RomIdentity
{
struct Build
{
    const char* version;
    uint32_t arm9Crc, arm9Size;
    uint32_t arm9Offset = 0x1D0DA000;
    uint32_t crcFrom = 0;
    uint32_t newSpecies = 0;
};

// Known English Boundless Black 2 builds verified against PokeDaisy's BoundlessBlack2 table.
inline constexpr Build BoundlessBuilds[] = {
    {"1.0", 0xA36811EF, 0x900A4, 0x1D0DA000, 0, 0xA3DD2},
    {"1.0.8", 0x5790C029, 0x900A4, 0x1D0DA000, 0, 0xA3E46},
    {"1.0.9", 0xE9603220, 0x902A4, 0x1D0DA000, 0, 0xA3E46},
    {"1.0.9 Overworld", 0x15CCAF85, 0x91564, 0x1D0DA000, 0, 0xA3E46},
    {"1.0.9 Definitive", 0x4D66F901, 0x93D90, 0x1D0DA000, 0x4000, 0xA3E46},
    {"1.0.10", 0x11BBA091, 0x910A4, 0x1D0DA000, 0, 0xA3ED2},
    {"1.1.0", 0x33D61749, 0x920A4, 0x1D176000, 0, 0xA4462}
};

struct Identity
{
    std::string originalCode, familyCode;
    const Build* build = nullptr;
    bool boundlessCandidate = false;
    uint32_t saveBytes = 0;
};

inline uint32_t Word(const uint8_t* p)
{
    return uint32_t(p[0]) | uint32_t(p[1]) << 8 | uint32_t(p[2]) << 16 | uint32_t(p[3]) << 24;
}

inline uint32_t Crc32(const uint8_t* p, size_t n)
{
    uint32_t crc = ~0u;
    for (size_t i = 0; i < n; ++i)
    {
        crc ^= p[i];
        for (int bit = 0; bit < 8; ++bit)
            crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1)));
    }
    return ~crc;
}

// The reader must fill the requested range or fail. The launcher reads only the
// stored ARM9, rather than copying or hashing the entire 512 MiB cartridge.
template<class Read> Identity Identify(size_t length, Read read)
{
    Identity id;
    uint8_t header[0x30];
    if (length < sizeof header || !read(0, header, sizeof header)) return id;
    id.originalCode.assign(reinterpret_cast<const char*>(header + 12), 4);
    id.familyCode = id.originalCode;
    const bool title = !std::memcmp(header, "POKEMON B2", 10);
    const bool code = id.originalCode == "IMWE" || id.originalCode == "IREO";
    const uint32_t offset = Word(header + 0x20), size = Word(header + 0x2C);
    id.boundlessCandidate = title && code && (id.originalCode == "IMWE" || offset >= 0x10000000);
    if (!id.boundlessCandidate || length != (512u << 20) || header[0x1E] != 0) return id;
    bool knownRange = false;
    for (const auto& build : BoundlessBuilds)
        knownRange |= build.arm9Offset == offset && build.arm9Size == size;
    if (!knownRange || offset > length || size > length - offset) return id;

    std::vector<uint8_t> arm9(size);
    if (!read(offset, arm9.data(), arm9.size())) return id;
    uint32_t fullCrc = 0;
    bool haveFullCrc = false;
    for (const auto& build : BoundlessBuilds)
    {
        if (build.arm9Offset != offset || build.arm9Size != size || build.crcFrom >= size) continue;
        uint32_t crc;
        if (build.crcFrom == 0)
        {
            if (!haveFullCrc) { fullCrc = Crc32(arm9.data(), arm9.size()); haveFullCrc = true; }
            crc = fullCrc;
        }
        else
        {
            crc = Crc32(arm9.data() + build.crcFrom, arm9.size() - build.crcFrom);
        }
        if (build.arm9Crc != crc) continue;
        id.build = &build;
        id.familyCode = "IREO";
        id.saveBytes = 1u << 20;
        break;
    }
    return id;
}

inline Identity Identify(const uint8_t* data, size_t size)
{
    return Identify(size, [&](size_t at, void* dst, size_t n) {
        if (!data || at > size || n > size - at) return false;
        std::memcpy(dst, data + at, n);
        return true;
    });
}

inline Identity Identify(FILE* file, size_t size)
{
    if (!file) return {};
    const long previous = ftell(file);
    const auto id = Identify(size, [&](size_t at, void* dst, size_t n) {
        return fseek(file, static_cast<long>(at), SEEK_SET) == 0 && fread(dst, 1, n, file) == n;
    });
    if (previous >= 0) fseek(file, previous, SEEK_SET);
    return id;
}
}
