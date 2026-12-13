#pragma once
// PERFECT IVS and NO EVS (party-only DS RAM helper, adapted from PokeDaisy / Gen4-5 party layout, GPL-3.0).
// Keeps every non-egg party Pokemon at 31 IVs and/or 0 EVs when turned on (off by default).
// Verifies current stats against base stats from the ROM's personal NARC before rewriting a Pokemon,
// recalculates HP and stats, and re-encrypts the checksummed data and party tail in RAM.
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#ifndef FULLDEX_NO_MELONDS
#include "NDS.h"
#endif

namespace DsPartyStats
{
inline uint16_t U16(const uint8_t* p) { return (uint16_t)(p[0] | (p[1] << 8)); }
inline uint32_t U32(const uint8_t* p) { return (uint32_t)U16(p) | ((uint32_t)U16(p + 2) << 16); }

inline std::vector<uint8_t> ReadRomFile(const std::string& path, const std::string& nitroPath)
{
    FILE* f = fopen(path.c_str(), "rb");
    if (!f) return {};
    auto readAt = [&](uint64_t off, void* dst, size_t n) -> bool {
        if (fseek(f, (long)off, SEEK_SET) != 0) return false;
        return fread(dst, 1, n, f) == n;
    };
    uint8_t hdr[0x58];
    if (!readAt(0, hdr, sizeof(hdr))) { fclose(f); return {}; }
    const uint32_t fntOff = U32(hdr + 0x40), fntSize = U32(hdr + 0x44);
    const uint32_t fatOff = U32(hdr + 0x48), fatSize = U32(hdr + 0x4C);
    if (fntSize == 0 || fntSize > 0x400000 || fatSize > 0x400000) { fclose(f); return {}; }
    std::vector<uint8_t> fnt(fntSize), fat(fatSize);
    if (!readAt(fntOff, fnt.data(), fnt.size()) || !readAt(fatOff, fat.data(), fat.size())) { fclose(f); return {}; }

    uint16_t dir = 0xF000;
    std::string rem = nitroPath;
    for (int depth = 0; depth < 16; depth++)
    {
        const size_t entry = (size_t)(dir & 0x0FFF) * 8;
        if (entry + 8 > fnt.size()) break;
        size_t pos = U32(fnt.data() + entry);
        uint32_t id = U16(fnt.data() + entry + 4);
        const size_t slash = rem.find('/');
        bool descended = false;
        while (pos < fnt.size())
        {
            const uint8_t tag = fnt[pos++];
            if (!tag) break;
            const size_t n = tag & 127;
            if (pos + n > fnt.size()) { fclose(f); return {}; }
            const std::string name((const char*)fnt.data() + pos, n);
            pos += n;
            if (tag & 128)
            {
                if (pos + 2 > fnt.size()) { fclose(f); return {}; }
                const uint16_t sub = U16(fnt.data() + pos);
                pos += 2;
                if (slash != std::string::npos && name == rem.substr(0, slash))
                {
                    dir = sub;
                    rem = rem.substr(slash + 1);
                    descended = true;
                    break;
                }
            }
            else
            {
                if (slash == std::string::npos && name == rem)
                {
                    if ((size_t)id * 8 + 8 > fat.size()) { fclose(f); return {}; }
                    const uint32_t begin = U32(fat.data() + id * 8);
                    const uint32_t end = U32(fat.data() + id * 8 + 4);
                    if (end < begin || end - begin > 32u * 1024 * 1024) { fclose(f); return {}; }
                    std::vector<uint8_t> out(end - begin);
                    const bool ok = out.empty() || readAt(begin, out.data(), out.size());
                    fclose(f);
                    return ok ? out : std::vector<uint8_t>();
                }
                id++;
            }
        }
        if (!descended) break;
    }
    fclose(f);
    return {};
}

inline std::vector<std::vector<uint8_t>> UnpackNarc(const std::vector<uint8_t>& data)
{
    std::vector<std::vector<uint8_t>> result;
    if (data.size() < 16 || memcmp(data.data(), "NARC", 4) != 0) return result;
    size_t pos = U16(data.data() + 12), fat = 0, img = 0, imgSize = 0;
    uint32_t count = 0;
    for (int i = 0; i < 16 && pos + 8 <= data.size(); i++)
    {
        const uint32_t len = U32(data.data() + pos + 4);
        if (len < 8 || len > data.size() - pos) return {};
        if (memcmp(data.data() + pos, "BTAF", 4) == 0)
        {
            if (len < 12) return {};
            count = U16(data.data() + pos + 8);
            fat = pos + 12;
            if (count > 32768 || (size_t)count * 8 + 12 > len) return {};
        }
        else if (memcmp(data.data() + pos, "GMIF", 4) == 0)
        {
            img = pos + 8;
            imgSize = len - 8;
        }
        pos += len;
    }
    if (!fat || !img) return {};
    for (uint32_t i = 0; i < count; i++)
    {
        const uint32_t a = U32(data.data() + fat + i * 8);
        const uint32_t b = U32(data.data() + fat + i * 8 + 4);
        if (b < a || b > imgSize) return {};
        result.emplace_back(data.begin() + img + a, data.begin() + img + b);
    }
    return result;
}

inline void Crypt(uint8_t* p, size_t count, uint32_t seed)
{
    for (size_t i = 0; i + 1 < count; i += 2)
    {
        seed = seed * 0x41C64E6Du + 0x6073u;
        const uint16_t v = (uint16_t)(U16(p + i) ^ (seed >> 16));
        p[i] = (uint8_t)v;
        p[i + 1] = (uint8_t)(v >> 8);
    }
}

inline int StatFor(int i, int base, int iv, int ev, int level, int nature, bool shedinja)
{
    if (i == 0) return shedinja ? 1 : (2 * base + iv + ev / 4) * level / 100 + level + 10;
    int v = (2 * base + iv + ev / 4) * level / 100 + 5;
    const int up = nature / 5 + 1, down = nature % 5 + 1;
    if (up != down)
    {
        if (i == up) v = v * 110 / 100;
        else if (i == down) v = v * 90 / 100;
    }
    return v;
}

inline std::vector<std::array<int, 6>> BasesFor(const std::vector<std::vector<uint8_t>>& personal, bool gen5, int species, int form)
{
    std::vector<std::array<int, 6>> out;
    auto add = [&](int idx) {
        if (idx > 0 && idx < (int)personal.size() && personal[idx].size() >= 6)
        {
            std::array<int, 6> a{};
            for (int k = 0; k < 6; k++) a[k] = personal[idx][k];
            out.push_back(a);
        }
    };
    add(species);
    if (form > 0 && species > 0 && species < (int)personal.size())
    {
        if (gen5)
        {
            const auto& p = personal[species];
            if (p.size() > 0x20)
            {
                const int start = U16(p.data() + 0x1C);
                if (start > 0) add(start + form - 1);
            }
        }
        else
        {
            for (int i = 494; i < (int)personal.size(); i++) add(i);
        }
    }
    return out;
}

enum EditResult { EDIT_OK, EDIT_UNCHANGED, EDIT_BAD, EDIT_EGG, EDIT_STATS };

inline EditResult KeepMonStats(uint8_t* raw, size_t length, bool gen5, const std::vector<std::vector<uint8_t>>& personal,
                               bool maxIvs, bool zeroEvs, uint32_t& outPid)
{
    outPid = 0;
    if ((!maxIvs && !zeroEvs) || length < (gen5 ? 0xDCu : 0xECu)) return EDIT_BAD;
    const uint32_t pid = U32(raw);
    const uint16_t flags = U16(raw + 4), checksum = U16(raw + 6);
    if (flags & 3) return EDIT_BAD;
    outPid = pid;
    auto sum128 = [](const uint8_t* b) { uint16_t t = 0; for (size_t i = 0; i < 128; i += 2) t += U16(b + i); return t; };

    std::vector<uint8_t> blocks(raw + 8, raw + 136);
    Crypt(blocks.data(), 128, checksum);
    if (sum128(blocks.data()) != checksum) return EDIT_BAD;

    static const char* orders[] = {
        "ABCD", "ABDC", "ACBD", "ACDB", "ADBC", "ADCB",
        "BACD", "BADC", "BCAD", "BCDA", "BDAC", "BDCA",
        "CABD", "CADB", "CBAD", "CBDA", "CDAB", "CDBA",
        "DABC", "DACB", "DBAC", "DBCA", "DCAB", "DCBA"
    };
    const char* order = orders[((pid >> 13) & 31) % 24];
    std::vector<uint8_t> plain(128);
    for (int i = 0; i < 4; i++)
        std::copy(blocks.begin() + i * 32, blocks.begin() + i * 32 + 32, plain.begin() + (order[i] - 'A') * 32);

    uint8_t* A = plain.data();
    uint8_t* B = plain.data() + 32;
    const int species = U16(A);
    uint32_t ivw = U32(B + 16);
    if (species <= 0 || ((ivw >> 30) & 1)) return EDIT_EGG;

    std::vector<uint8_t> stats(raw + 136, raw + length);
    Crypt(stats.data(), stats.size(), pid);
    const int level = stats[4], hp = U16(stats.data() + 6);
    if (level < 1 || level > 100) return EDIT_BAD;

    std::array<int, 6> iv{}, ev{}, old{};
    for (int i = 0; i < 6; i++)
    {
        iv[i] = (int)((ivw >> (i * 5)) & 31);
        ev[i] = A[16 + i];
        old[i] = U16(stats.data() + 8 + i * 2);
    }

    bool needChange = false;
    for (int i = 0; i < 6; i++)
        if ((maxIvs && iv[i] < 31) || (zeroEvs && ev[i] > 0)) needChange = true;
    if (!needChange) return EDIT_UNCHANGED;

    const int nature = gen5 ? (B[25] % 25) : (int)(pid % 25);
    const int form = B[24] >> 3;
    const bool shedinja = species == 292;
    const auto bases = BasesFor(personal, gen5, species, form);
    const std::array<int, 6>* base = nullptr;
    for (const auto& cand : bases)
    {
        bool match = true;
        for (int i = 0; i < 6 && match; i++)
            match = StatFor(i, cand[i], iv[i], ev[i], level, nature, shedinja) == old[i];
        if (match) { base = &cand; break; }
    }
    if (!base) return EDIT_STATS;

    std::array<int, 6> newIv = iv, newEv = ev;
    if (maxIvs) newIv.fill(31);
    if (zeroEvs) newEv.fill(0);
    if (newIv == iv && newEv == ev) return EDIT_UNCHANGED;

    ivw &= 0xC0000000u;
    for (int i = 0; i < 6; i++) ivw |= (uint32_t)newIv[i] << (i * 5);
    B[16] = (uint8_t)ivw; B[17] = (uint8_t)(ivw >> 8);
    B[18] = (uint8_t)(ivw >> 16); B[19] = (uint8_t)(ivw >> 24);
    for (int i = 0; i < 6; i++) A[16 + i] = (uint8_t)newEv[i];

    std::array<int, 6> now{};
    for (int i = 0; i < 6; i++)
        now[i] = StatFor(i, (*base)[i], newIv[i], newEv[i], level, nature, shedinja);
    const int newHp = hp <= 0 ? 0 : std::clamp(hp + now[0] - old[0], 1, now[0]);
    stats[6] = (uint8_t)newHp; stats[7] = (uint8_t)(newHp >> 8);
    for (int i = 0; i < 6; i++)
    {
        stats[8 + i * 2] = (uint8_t)now[i];
        stats[9 + i * 2] = (uint8_t)(now[i] >> 8);
    }

    const uint16_t fresh = sum128(plain.data());
    std::vector<uint8_t> ordered(128);
    for (int i = 0; i < 4; i++)
        std::copy(plain.begin() + (order[i] - 'A') * 32, plain.begin() + (order[i] - 'A') * 32 + 32, ordered.begin() + i * 32);
    raw[6] = (uint8_t)fresh; raw[7] = (uint8_t)(fresh >> 8);
    Crypt(ordered.data(), 128, fresh);
    Crypt(stats.data(), stats.size(), pid);
    std::copy(ordered.begin(), ordered.end(), raw + 8);
    std::copy(stats.begin(), stats.end(), raw + 136);
    return EDIT_OK;
}

class Keeper
{
public:
    bool Init(const std::string& romPath, const std::string& code)
    {
        supported = false;
        gen5 = false;
        pointer = body = party = dex = 0;
        cachedSaveBase = 0;
        findTries = 0;
        refused.clear();
        personal.clear();
        if (code.size() < 3) return false;
        const std::string f = code.substr(0, 3);
        if (f == "IPK" || f == "IPG") { pointer = 0x021D2228; body = 0x10; party = 0x90; dex = 0x12B8; }
        else if (f == "CPU") { pointer = 0x021C0794; body = 0x14; party = 0x98; dex = 0x1328; }
        else if (f == "ADA" || f == "APA") { pointer = 0; body = 0; party = 0x90; dex = 0x12DC; }
        else if (f == "IRB" || f == "IRA") { gen5 = true; pointer = (code == "IRBO") ? 0x020A7298u : (code == "IRAO") ? 0x020A72B8u : 0u; body = 0; party = 0x18E00; dex = 0x21600; }
        else if (f == "IRE" || f == "IRD") { gen5 = true; pointer = 0; body = 0; party = 0x18E00; dex = 0x21400; }
        else return false;

        std::string narcPath;
        if (gen5) narcPath = "a/0/1/6";
        else if (f == "IPK" || f == "IPG") narcPath = "a/0/0/2";
        else if (f == "CPU") narcPath = "poketool/personal/pl_personal.narc";
        else
        {
            if (f == "APA")
            {
                auto p = ReadRomFile(romPath, "poketool/personal/personal_pearl.narc");
                if (!p.empty()) personal = UnpackNarc(p);
            }
            narcPath = "poketool/personal/personal.narc";
        }
        if (personal.empty())
        {
            const auto raw = ReadRomFile(romPath, narcPath);
            if (!raw.empty()) personal = UnpackNarc(raw);
        }
        supported = !personal.empty();
        if (supported)
            fprintf(stderr, "[keep stats] loaded %zu personal records (%s)\n", personal.size(), code.c_str());
        return supported;
    }

    bool Supported() const { return supported; }
    void ClearRefused() { refused.clear(); cachedSaveBase = 0; }

#ifndef FULLDEX_NO_MELONDS
    void Tick(melonDS::NDS& nds, bool perfectIvs, bool noEvs, bool inBattle)
    {
        if (!supported || (!perfectIvs && !noEvs) || inBattle) return;
        const size_t ramSize = (size_t)nds.MainRAMMask + 1;
        auto inRam = [&](uint32_t addr, size_t n) -> bool {
            return addr >= 0x02000000 && addr - 0x02000000 <= ramSize && n <= ramSize - (addr - 0x02000000);
        };
        auto read32 = [&](uint32_t addr) -> uint32_t {
            if (!inRam(addr, 4)) return 0;
            return U32(nds.MainRAM + (addr - 0x02000000));
        };
        auto holdsSave = [&](uint32_t base) -> bool {
            if (!inRam(base, party + 8) || !inRam(base, dex + 4)) return false;
            const uint32_t maxC = read32(base + party), cnt = read32(base + party + 4);
            return maxC == 6 && cnt >= 1 && cnt <= 6 && read32(base + dex) == 0xBEEFCAFEu;
        };

        uint32_t base = 0;
        if (pointer)
        {
            uint32_t p = read32(pointer);
            if (gen5)
            {
                p = inRam(p, 0x14) ? read32(p + 0x10) : 0;
                p = inRam(p, 0x38) ? read32(p + 0x34) : 0;
            }
            if (p && inRam(p, gen5 ? 0x24000 : 0x20000)) base = p + body;
            if (base && (!inRam(base + party, 4) || read32(base + party) != 6)) base = 0;
        }
        if (!base)
        {
            if (cachedSaveBase && holdsSave(cachedSaveBase)) base = cachedSaveBase;
            else
            {
                cachedSaveBase = 0;
                if ((findTries++ & 1) == 0)
                {
                    for (uint32_t a = 0x02000000; a + 8 <= 0x02000000 + ramSize; a += 4)
                    {
                        if (read32(a) != 6) continue;
                        const uint32_t cnt = read32(a + 4);
                        if (cnt < 1 || cnt > 6 || a < 0x02000000 + party) continue;
                        const uint32_t cand = a - party;
                        if (holdsSave(cand)) { cachedSaveBase = base = cand; break; }
                    }
                }
            }
        }
        if (!base || !inRam(base + party, 8)) return;
        const uint32_t count = read32(base + party + 4);
        if (read32(base + party) != 6 || count == 0 || count > 6) return;
        const size_t stride = gen5 ? 0xDC : 0xEC;
        if (!inRam(base + party + 8, count * stride)) return;

        bool changed = false;
        for (uint32_t i = 0; i < count; i++)
        {
            const uint32_t at = base + party + 8 + i * (uint32_t)stride;
            std::vector<uint8_t> raw(stride);
            memcpy(raw.data(), nds.MainRAM + (at - 0x02000000), stride);
            uint32_t pid = 0;
            const EditResult res = KeepMonStats(raw.data(), raw.size(), gen5, personal, perfectIvs, noEvs, pid);
            if (res == EDIT_OK)
            {
                memcpy(nds.MainRAM + (at - 0x02000000), raw.data(), stride);
                changed = true;
            }
            else if (res == EDIT_STATS && pid && std::find(refused.begin(), refused.end(), pid) == refused.end())
            {
                refused.push_back(pid);
                fprintf(stderr, "[keep stats] party %u left as it is (unrecognized stats)\n", i);
            }
        }
        if (changed)
            fprintf(stderr, "[keep stats] party kept at%s%s\n", perfectIvs ? " perfect IVs" : "", noEvs ? " no EVs" : "");
    }
#endif

private:
    bool supported = false, gen5 = false;
    uint32_t pointer = 0, body = 0, party = 0, dex = 0;
    uint32_t cachedSaveBase = 0, findTries = 0;
    std::vector<uint32_t> refused;
    std::vector<std::vector<uint8_t>> personal;
};
}
