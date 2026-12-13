#pragma once
// GBA GAME IN SLOT 2 (Diamond, Pearl and Platinum; for Pal Park): inserts a GBA game in the
// DS's second slot, as on a DS Lite, so Pal Park can bring its Pokemon over and dual-slot
// Pokemon appear in the wild. Its save is the GBA game's own, backed up before anything is
// written to it and written back as the DS game changes it.
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <memory>
#include <string>
#include <vector>

#include "GBACart.h"
#include "NDS.h"

namespace GbaSlot
{
struct Choice { std::string key, name, rom; };

// The games that read the slot: Diamond, Pearl and Platinum (HeartGold and SoulSilver have no Pal Park from it).
inline bool Takes(const std::string& gameCode)
{
    return gameCode.size() == 4 && (!gameCode.compare(0, 3, "ADA") || !gameCode.compare(0, 3, "APA") || !gameCode.compare(0, 3, "CPU"));
}

// The five games Pal Park takes Pokemon from, as the GBA list found them (its gba-rom-list-*.txt):
// a game's own ROM, not a hack (the DS games don't know a hack's Pokemon).
inline bool PalParkKey(const std::string& k)
{
    for (const char* g : { "ruby", "sapphire", "emerald", "firered", "leafgreen" })
        if (k.rfind(g, 0) == 0) return true;
    return false;
}
inline std::vector<Choice> Find(const std::string& savesDir, const std::string& cacheDir = "")
{
    std::vector<Choice> out;
    auto scanDir = [&](const std::string& dir) {
        if (dir.empty()) return;
        std::error_code ec;
        for (std::filesystem::directory_iterator it(std::filesystem::u8path(dir), ec), end; !ec && it != end; it.increment(ec))
        {
            const std::string n = it->path().filename().u8string();
            if (n.rfind("gba-rom-list", 0) != 0 || n.size() < 4 || n.compare(n.size() - 4, 4, ".txt")) continue;
            std::ifstream f(it->path());
            std::string line;
            while (std::getline(f, line))
            {
                std::vector<std::string> v;
                size_t a = 0;
                for (;;)
                {
                    const size_t t = line.find('\t', a);
                    v.push_back(line.substr(a, t == std::string::npos ? std::string::npos : t - a));
                    if (t == std::string::npos) break;
                    a = t + 1;
                }
                // Support both NoSplitNX's 15-field cache (isGb at [13]) and legacy 13-field cache.
                if ((v.size() != 13 && v.size() != 15) || !v[2].empty() || v[10] != "1" || !PalParkKey(v[4])) continue;
                if (v.size() >= 14 && v[13] == "1") continue;
                bool dup = false;
                for (const Choice& c : out) dup |= c.key == v[4];
                if (!dup && std::filesystem::exists(std::filesystem::u8path(v[1]), ec)) out.push_back({ v[4], v[5], v[1] });
            }
        }
    };
    scanDir(cacheDir);
    if (cacheDir != savesDir) scanDir(savesDir);
    return out;
}

struct State
{
    std::string path;               // the GBA game's save, written to
    std::string backupDir;          // directory for pre-Slot-2 save backups
    std::vector<uint8_t> tail;      // bytes after the save memory in the file (mGBA's clock), kept as they are
    std::vector<uint8_t> pending;   // the save memory as the DS game last left it
    std::vector<uint8_t> written;   // ... as it is in the file (a write of the same is not one)
    bool dirty = false, backedUp = false;
    unsigned quiet = 0;
};
inline State& Now() { static State s; return s; }
inline bool& NoWrite() { static bool b = false; return b; } // (--no-save: the GBA save is never written either)
inline void* Marker() { static int m; return &m; } // (the main console's cart: copies of the console write nothing)

// Called by the core (Platform::WriteGBASave, through Host::GbaSaveDirty) when the cart's save memory changes.
inline void Changed(const uint8_t* data, uint32_t len)
{
    State& s = Now();
    if (s.path.empty()) return;
    if (len == s.written.size() && std::equal(data, data + len, s.written.begin())) { s.pending = s.written; s.dirty = false; return; }
    s.pending.assign(data, data + len);
    s.dirty = true;
    s.quiet = 0;
}
// Written once the writes have stopped for a second (now: at once), after a copy of the file as it was.
inline void Flush(bool now)
{
    State& s = Now();
    if (!s.dirty || s.path.empty() || NoWrite() || (!now && ++s.quiet < 60)) return;
    std::error_code ec;
    const std::filesystem::path p = std::filesystem::u8path(s.path);
    if (!s.backedUp && std::filesystem::exists(p, ec))
    {
        const std::filesystem::path dir = s.backupDir.empty() ? (p.parent_path() / "backups") : std::filesystem::u8path(s.backupDir);
        std::filesystem::create_directories(dir, ec);
        char when[32];
        const time_t t = time(nullptr);
        strftime(when, sizeof when, "%Y%m%d-%H%M%S", localtime(&t));
        std::filesystem::copy_file(p, dir / (p.stem().u8string() + "-before-slot2-" + when + ".sav"), std::filesystem::copy_options::overwrite_existing, ec);
        if (ec) { fprintf(stderr, "[gba slot] no backup of %s (%s): not written\n", s.path.c_str(), ec.message().c_str()); return; }
        s.backedUp = true;
    }
    const std::filesystem::path tmp = std::filesystem::u8path(s.path + ".tmp");
    {
        std::ofstream f(tmp, std::ios::binary);
        f.write((const char*)s.pending.data(), (std::streamsize)s.pending.size());
        if (!s.tail.empty()) f.write((const char*)s.tail.data(), (std::streamsize)s.tail.size());
        if (!f) { fprintf(stderr, "[gba slot] could not write %s\n", s.path.c_str()); return; }
    }
    std::filesystem::rename(tmp, p, ec);
    if (ec) { fprintf(stderr, "[gba slot] could not write %s (%s)\n", s.path.c_str(), ec.message().c_str()); return; }
    s.dirty = false;
    s.written = s.pending;
    fprintf(stderr, "[gba slot] %s written (%zu bytes)\n", s.path.c_str(), s.pending.size());
}

// Takes out what is in the slot (its save written first).
inline void Eject(melonDS::NDS& nds)
{
    Flush(true);
    nds.EjectGBACart();
    Now() = State{};
}
// Puts the game in the slot. False (and the slot empty) when its ROM can't be read.
inline bool Insert(melonDS::NDS& nds, const Choice& c, const std::string& savesDir, const std::string& backupDir = "")
{
    Eject(nds);
    std::ifstream rf(std::filesystem::u8path(c.rom), std::ios::binary);
    std::vector<char> rom((std::istreambuf_iterator<char>(rf)), std::istreambuf_iterator<char>());
    if (rom.size() < 0xC0 || rom.size() > (32u << 20)) { fprintf(stderr, "[gba slot] can't read %s\n", c.rom.c_str()); return false; }
    State s;
    s.path = savesDir + "/" + c.key + ".sav";
    s.backupDir = backupDir;
    std::ifstream sf(std::filesystem::u8path(s.path), std::ios::binary);
    std::vector<char> sav((std::istreambuf_iterator<char>(sf)), std::istreambuf_iterator<char>());
    // (The save memory is 32, 64 or 128 KB; what mGBA puts after it, its clock, is kept for the file.)
    size_t memory = sav.size();
    for (size_t m : { (size_t)0x20000, (size_t)0x10000, (size_t)0x8000 })
        if (sav.size() >= m && sav.size() < m + 0x100) { memory = m; break; }
    s.tail.assign(sav.begin() + (long)memory, sav.end());
    s.written.assign(sav.begin(), sav.begin() + (long)memory);
    auto romData = std::make_unique<melonDS::u8[]>(rom.size());
    memcpy(romData.get(), rom.data(), rom.size());
    std::unique_ptr<melonDS::u8[]> savData;
    if (memory)
    {
        savData = std::make_unique<melonDS::u8[]>(memory);
        memcpy(savData.get(), sav.data(), memory);
    }
    auto cart = melonDS::GBACart::ParseROM(std::move(romData), (melonDS::u32)rom.size(), std::move(savData), (melonDS::u32)memory, Marker());
    if (!cart) { fprintf(stderr, "[gba slot] %s refused by the core\n", c.rom.c_str()); return false; }
    nds.SetGBACart(std::move(cart));
    Now() = s;
    fprintf(stderr, "[gba slot] %s in slot 2 (save %s, %zu bytes)\n", c.name.c_str(), s.path.c_str(), memory);
    return true;
}
}
