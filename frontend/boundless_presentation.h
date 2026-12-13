#pragma once
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace BoundlessPresentation
{
// Audio is taken from the live mix, not from a cloned sound processor that
// cannot receive later sound commands. Keep no backlog; join batch boundaries
// with a short ramp while keeping the retained samples at their original pitch.
struct LiveAudio
{
    int tail[2] = {};
    bool haveTail = false;
    double fraction = 0;
    void Reset() { haveTail = false; fraction = 0; }
    int Pull(int16_t* stereo, int count, double seconds, int rate)
    {
        if (count <= 0) return 0;
        fraction += seconds * rate;
        const int want = (int)fraction;
        fraction -= want;
        const int n = std::min(count, want);
        if (n <= 0) return 0;
        const int start = count - n, fade = std::min(n, std::max(1, rate / 500));
        for (int i = 0; i < n; ++i)
            for (int ch = 0; ch < 2; ++ch)
            {
                const int sample = stereo[(size_t)(start + i) * 2 + ch];
                stereo[(size_t)i * 2 + ch] = (int16_t)(haveTail && i < fade ?
                    (tail[ch] * (fade - 1 - i) + sample * (i + 1)) / fade : sample);
            }
        tail[0] = stereo[2*n-2]; tail[1] = stereo[2*n-1]; haveTail = true;
        return n;
    }
};

namespace detail
{
inline uint16_t Le16(const uint8_t* p) { return uint16_t(p[0]) | (uint16_t(p[1]) << 8); }
inline uint32_t Le32(const uint8_t* p) { return Le16(p) | (uint32_t(Le16(p + 2)) << 16); }
inline bool InRange(size_t total, size_t off, size_t len) { return off <= total && len <= total - off; }

inline std::vector<uint8_t> ReadRomFile(const std::vector<uint8_t>& rom, std::string path)
{
    if (rom.size() < 0x200) return {};
    if (!path.empty() && path[0] == '/') path.erase(0, 1);
    const uint32_t fnt = Le32(rom.data() + 0x40), fntSize = Le32(rom.data() + 0x44);
    const uint32_t fat = Le32(rom.data() + 0x48), fatSize = Le32(rom.data() + 0x4C);
    if (fntSize > 0x400000 || !InRange(rom.size(), fnt, fntSize) || !InRange(rom.size(), fat, fatSize)) return {};
    uint16_t dir = 0xF000;
    for (int depth = 0; depth < 32; depth++)
    {
        const size_t entry = (size_t)(dir & 0xFFF) * 8, slash = path.find('/');
        if (!InRange(fntSize, entry, 8)) return {};
        size_t pos = Le32(rom.data() + fnt + entry);
        uint32_t id = Le16(rom.data() + fnt + entry + 4);
        bool descended = false;
        while (pos < fntSize)
        {
            const int tag = rom[fnt + pos++];
            if (!tag) break;
            const size_t n = (size_t)(tag & 127);
            if (!InRange(fntSize, pos, n)) return {};
            const std::string name(reinterpret_cast<const char*>(rom.data() + fnt + pos), n);
            pos += n;
            if (tag & 128)
            {
                if (!InRange(fntSize, pos, 2)) return {};
                const uint16_t sub = Le16(rom.data() + fnt + pos);
                pos += 2;
                if (slash != std::string::npos && name == path.substr(0, slash))
                {
                    dir = sub;
                    path = path.substr(slash + 1);
                    descended = true;
                    break;
                }
            }
            else
            {
                if (slash == std::string::npos && name == path)
                {
                    if (!InRange(fatSize, (size_t)id * 8, 8)) return {};
                    const uint32_t begin = Le32(rom.data() + fat + (size_t)id * 8);
                    const uint32_t end = Le32(rom.data() + fat + (size_t)id * 8 + 4);
                    if (end < begin || end - begin > 96u * 1024u * 1024u || !InRange(rom.size(), begin, end - begin)) return {};
                    return std::vector<uint8_t>(rom.begin() + begin, rom.begin() + end);
                }
                id++;
            }
        }
        if (!descended) return {};
    }
    return {};
}

inline std::vector<std::vector<uint8_t>> UnpackNarc(const std::vector<uint8_t>& data)
{
    std::vector<std::vector<uint8_t>> out;
    if (data.size() < 16 || std::memcmp(data.data(), "NARC", 4) != 0) return out;
    size_t pos = Le16(data.data() + 12), fat = 0, img = 0, imgSize = 0;
    uint32_t count = 0;
    for (int i = 0; i < 16 && InRange(data.size(), pos, 8); i++)
    {
        const uint32_t len = Le32(data.data() + pos + 4);
        if (len < 8 || !InRange(data.size(), pos, len)) return {};
        if (std::memcmp(data.data() + pos, "BTAF", 4) == 0)
        {
            if (len < 12) return {};
            count = Le16(data.data() + pos + 8);
            fat = pos + 12;
            if (count > 32768 || !InRange(len, 12, (size_t)count * 8)) return {};
        }
        if (std::memcmp(data.data() + pos, "GMIF", 4) == 0) { img = pos + 8; imgSize = len - 8; }
        pos += len;
    }
    if (!fat || !img) return {};
    out.reserve(count);
    for (uint32_t i = 0; i < count; i++)
    {
        const uint32_t a = Le32(data.data() + fat + (size_t)i * 8), b = Le32(data.data() + fat + (size_t)i * 8 + 4);
        if (b < a || !InRange(imgSize, a, b - a)) return {};
        out.emplace_back(data.begin() + img + a, data.begin() + img + b);
    }
    return out;
}

inline std::string Gen5Char(uint16_t c)
{
    if (c >= 32 && c < 127) return std::string(1, (char)c);
    if (c == 0x00E9) return "e"; // Pokémon -> Pokemon if needed; ASCII only for location matching
    if (c == 0x00C9) return "E";
    return " ";
}

inline std::vector<std::string> DecodeGen5Text(const std::vector<uint8_t>& file)
{
    std::vector<std::string> result;
    if (file.size() < 16) return result;
    const int count = Le16(file.data() + 2);
    if (count > 8192) return result;
    const size_t section = Le32(file.data() + 12);
    if (!InRange(file.size(), section + 4, (size_t)count * 8)) return result;
    for (int i = 0; i < count; i++)
    {
        const size_t e = section + 4 + (size_t)i * 8;
        const size_t offset = section + Le32(file.data() + e);
        const size_t length = Le16(file.data() + e + 4);
        if (length > 16384 || !InRange(file.size(), offset, length * 2)) { result.emplace_back(); continue; }
        std::vector<uint16_t> codes(length);
        uint16_t key = length ? uint16_t(Le16(file.data() + offset + (length - 1) * 2) ^ 0xFFFFu) : 0;
        for (int j = (int)length - 1; j >= 0; j--)
        {
            codes[(size_t)j] = uint16_t(Le16(file.data() + offset + (size_t)j * 2) ^ key);
            key = uint16_t((key >> 3) | (key << 13));
        }
        std::string line;
        for (size_t j = 0; j < codes.size(); j++)
        {
            const uint16_t c = codes[j];
            if (c == 0xFFFF) break;
            if (c == 0xF000) { if (!InRange(codes.size(), j, 3)) break; j += 2 + codes[j + 2]; continue; }
            if (c == 0xFFFE) { line += ' '; continue; }
            if (c == 0xF100)
            {
                uint32_t bits = 0;
                int have = 0;
                bool end = false;
                for (size_t k = j + 1; k < codes.size() && !end; k++)
                {
                    bits |= uint32_t(codes[k]) << have;
                    have += 16;
                    while (have >= 9)
                    {
                        const int ch = int(bits & 511u);
                        bits >>= 9;
                        have -= 9;
                        if (ch == 511) { end = true; break; }
                        line += Gen5Char((uint16_t)ch);
                    }
                }
                break;
            }
            line += Gen5Char(c);
        }
        while (!line.empty() && line.back() == ' ') line.pop_back();
        result.push_back(std::move(line));
    }
    return result;
}
} // namespace detail

// Classify Black 2 / Boundless zones from the ROM's own location names ("a/0/0/2" bank 109)
// and map header table ("a/0/1/2"): 1 = Castelia Sewers / Desert Resort, 2 = Pokestar Studios.
inline std::vector<uint8_t> LoadFieldAreas(const std::vector<uint8_t>& rom)
{
    std::vector<uint8_t> areas;
    const auto banks = detail::UnpackNarc(detail::ReadRomFile(rom, "a/0/0/2"));
    const auto zones = detail::UnpackNarc(detail::ReadRomFile(rom, "a/0/1/2"));
    if (banks.size() <= 109 || zones.empty() || zones[0].size() % 48 != 0) return areas;
    const auto names = detail::DecodeGen5Text(banks[109]);
    areas.reserve(zones[0].size() / 48);
    for (size_t at = 0; at < zones[0].size(); at += 48)
    {
        const unsigned location = zones[0][at + 0x1A];
        const std::string name = location < names.size() ? names[location] : std::string();
        areas.push_back((name == "Castelia Sewers" || name == "Desert Resort") ? 1
            : name.find("star Studios") != std::string::npos ? 2 : 0);
    }
    return areas;
}
}
