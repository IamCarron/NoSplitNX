#pragma once
// Named DS hacks that changed their cartridge code. Never rewrite the player's ROM.
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>
#include <string>

namespace DsHackProfiles
{
struct Profile
{
    const char *code, *base, *title, *name, *save;
    uint32_t saveMemType; // melonDS flash type; Boundless uses an expanded 1 MiB save.
};
inline constexpr Profile profiles[] = {
    { "IMWE", "IREO", "POKEMON B2", "Pokemon Boundless Black 2", "boundless-black2.sav", 7 },
};
inline const Profile* Find(const std::string& code)
{
    for (const auto& p : profiles) if (code == p.code) return &p;
    return nullptr;
}
inline const Profile* Match(const uint8_t* header, size_t size)
{
    if (!header || size < 0x20) return nullptr;
    for (const auto& p : profiles)
        // IMWE is also a real non-Pokemon cartridge: the code alone is not enough.
        if (!std::memcmp(header + 12, p.code, 4) &&
            !std::memcmp(header, p.title, std::strlen(p.title)) &&
            header[std::strlen(p.title)] == 0) return &p;
    return nullptr;
}
// A HeartGold hack that reports Platinum's game code (#286: Light Platinum DS, made on the Spanish
// HeartGold, keeps CPUE): told by its file system, whose root has HeartGold's numbered data folder "a"
// and no "battle" folder, as Platinum's has. It plays as the game it was made on (kHeartGoldUnderPlatinum),
// as a hack of it. header: the ROM's first 0x48 bytes or more; read(offset, buffer, size) reads the ROM.
inline constexpr const char* kHeartGoldUnderPlatinum = "IPKS";
template <class Read>
inline bool HeartGoldUnderPlatinum(const uint8_t* header, Read read)
{
    if (!header || std::memcmp(header + 12, "CPU", 3) != 0) return false;
    auto u32 = [](const uint8_t* p) { return uint32_t(p[0]) | uint32_t(p[1]) << 8 | uint32_t(p[2]) << 16 | uint32_t(p[3]) << 24; };
    const uint32_t fnt = u32(header + 0x40), size = u32(header + 0x44);
    if (size < 8 || size > 0x100000) return false;
    std::vector<uint8_t> t(size);
    if (!read(fnt, t.data(), (size_t)size)) return false;
    bool numbered = false, battle = false;
    // (The root's entries: a length byte (bit 7: a folder, then its id), the name; 0 ends them.)
    for (uint32_t at = u32(t.data()); at < size;)
    {
        const uint8_t len = t[at++];
        const uint32_t n = len & 0x7F;
        if (!len || at + n > size) break;
        const std::string name(reinterpret_cast<const char*>(&t[at]), n);
        at += n;
        if (!(len & 0x80)) continue;
        at += 2;
        numbered |= name == "a";
        battle |= name == "battle";
    }
    return numbered && !battle;
}
// Gives a ROM in memory the code it plays with (see HeartGoldUnderPlatinum), with its header's CRC
// made right again. True if it was changed.
inline bool FixHeartGoldUnderPlatinum(std::vector<uint8_t>& rom)
{
    if (rom.size() < 0x200 || !HeartGoldUnderPlatinum(rom.data(), [&](uint32_t at, uint8_t* to, size_t n) {
            if ((uint64_t)at + n > rom.size()) return false;
            std::memcpy(to, &rom[at], n);
            return true;
        })) return false;
    std::memcpy(&rom[12], kHeartGoldUnderPlatinum, 4);
    uint16_t crc = 0xFFFF;
    for (size_t i = 0; i < 0x15E; i++)
    {
        crc ^= rom[i];
        for (int b = 0; b < 8; b++) crc = crc & 1 ? (uint16_t)(crc >> 1 ^ 0xA001) : (uint16_t)(crc >> 1);
    }
    rom[0x15E] = (uint8_t)crc;
    rom[0x15F] = (uint8_t)(crc >> 8);
    return true;
}
// The game code a ROM file plays with: its header's, or kHeartGoldUnderPlatinum for such a hack. "" if
// it cannot be read.
inline std::string PlayedCode(const std::string& path)
{
    std::string code;
    FILE* f = fopen(path.c_str(), "rb");
    if (!f) return code;
    uint8_t header[0x48];
    if (fread(header, 1, sizeof header, f) == sizeof header)
    {
        code.assign(reinterpret_cast<const char*>(header) + 12, 4);
        if (HeartGoldUnderPlatinum(header, [&](uint32_t at, uint8_t* to, size_t n) {
                return fseek(f, (long)at, SEEK_SET) == 0 && fread(to, 1, n, f) == n;
            }))
            code = kHeartGoldUnderPlatinum;
    }
    fclose(f);
    return code;
}
inline uint32_t CartridgeCode(const Profile& p)
{
    const auto* c = reinterpret_cast<const unsigned char*>(p.base);
    return uint32_t(c[0]) | uint32_t(c[1]) << 8 | uint32_t(c[2]) << 16 | uint32_t(c[3]) << 24;
}
// Regional games still need their own table; only named hacks reuse a base table.
inline std::string FunctionCode(const std::string& code)
{
    const auto* p = Find(code);
    return p ? p->base : code;
}
}
