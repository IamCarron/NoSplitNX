#pragma once
#include "../common/rom_identity.h"
// The game picker of the all-games download (one program for every game): finds the players'
// ROMs, reads each one's name and icon from the ROM itself (every DS game carries a 32x32 icon
// and its title in its banner), and draws the list. Kept free of any platform so that it can be
// drawn into a picture on a PC as well; the Switch shows it with switch_platform.cpp before the
// game's window opens.
#include <algorithm>
#include <climits>
#include <filesystem>
#include "config_lines.h"
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <utility>
#include <cmath>
#include <ctime>
#include <vector>
#include <dirent.h>
#include "ssr_os.h"
#include "gamecode.h"
#include "ds_hack_profiles.h"
#include <sys/stat.h>

#include <chrono>
#include <functional>
#include "ui.h"
#include "switch_platform.h"
#include "launcher_font.h"
// (JPEG and PNG pictures for the list: the program that draws it defines STB_IMAGE_IMPLEMENTATION
// with STBI_ONLY_JPEG and STBI_ONLY_PNG before including this, in one file.)
#include "thirdparty/stb_image.h"

namespace Launcher
{

inline float AnimTime()
{
    static const auto start = std::chrono::steady_clock::now();
    const auto now = std::chrono::steady_clock::now();
    return std::chrono::duration<float>(now - start).count();
}

inline int ModernTextWidth(const std::string& text, int targetH)
{
    return Canvas::ModernTextWidth(text, targetH);
}

inline void ModernText(Canvas& c, int x, int y, const std::string& text, int targetH, uint32_t colour, bool shadow = false)
{
    c.ModernText(x, y, text, targetH, colour, shadow);
}

// The consoles the list has games of, in the order its sections and tabs come in.
enum Platform { DS, GBA, GB, PLATFORMS };
inline const char* PlatformName(int p) { return p == DS ? "DS" : p == GBA ? "GBA" : "GB/GBC"; }
// The tabs along the top: ALL (every section, each under its console's heading), then one per
// console.
constexpr int TABS = 1 + PLATFORMS;
inline const char* TabName(int t) { return t <= 0 ? "ALL" : PlatformName(t - 1); }
inline bool InTab(int platform, int tab) { return tab <= 0 || tab == platform + 1; }

struct Game
{
    int platform = DS;
    std::string rom;      // the ROM's full path
    std::string folder;   // where its save (and a funcs.txt of the player's own) live
    RomIdentity::Identity identity;
    std::string code;     // the game code, e.g. IREO
    std::string name;     // as shown, e.g. POKEMON BLACK 2
    std::string saveName; // e.g. black2.sav
    bool known = false;   // one of the games this program plays
    bool hasSave = false;
    bool hasIcon = false;
    uint32_t icon[32 * 32] = {}; // ARGB, transparent where the icon is
    // A larger picture for the game, if the player has one (FindArt): ARGB, Art x Art pixels.
    std::vector<uint32_t> art;
    // Set when the same game is also in another folder: this one's folder, shown under it.
    std::string where;
    // A game on its way (AddComingSoon): its tile says so and it cannot be played.
    bool comingSoon = false;
    // A ROM hack (or custom non-vanilla ROM): gets its own save and never collides with vanilla HOME icons.
    bool hack = false;
};

// The size the larger pictures are kept at (the tiles of the list at 720 lines).
constexpr int Art = 224;

// The games this program plays, in the order the list shows them.
struct KnownGame
{
    const char* code;
    const char* name;
    const char* save;
};
inline const KnownGame* Known(const std::string& code)
{
    static const KnownGame games[] = {
        { "IRBO", "Pokemon Black", "black.sav" },
        { "IRBS", "Pokemon Black (ES)", "black-es.sav" },
        { "IRBF", "Pokemon Black (FR)", "black-fr.sav" },
        { "IRAO", "Pokemon White", "white.sav" },
        { "IRAS", "Pokemon White (ES)", "white-es.sav" },
        { "IRAF", "Pokemon White (FR)", "white-fr.sav" },
        { "IREO", "Pokemon Black 2", "black2.sav" },
        { "IRES", "Pokemon Black 2 (ES)", "black2-es.sav" },
        { "IREF", "Pokemon Black 2 (FR)", "black2-fr.sav" },
        { "IRDO", "Pokemon White 2", "white2.sav" },
        { "IRDS", "Pokemon White 2 (ES)", "white2-es.sav" },
        { "IRDF", "Pokemon White 2 (FR)", "white2-fr.sav" },
        { "IPKE", "Pokemon HeartGold", "heartgold.sav" },
        { "IPKF", "Pokemon HeartGold (FR)", "heartgold-fr.sav" },
        { "IPGE", "Pokemon SoulSilver", "soulsilver.sav" },
        { "IPGF", "Pokemon SoulSilver (FR)", "soulsilver-fr.sav" },
        { "CPUE", "Pokemon Platinum", "platinum.sav" },
        { "ADAE", "Pokemon Diamond (Experimental)", "diamond.sav" },
        { "APAE", "Pokemon Pearl (Experimental)", "pearl.sav" },
        { "CPUS", "Pokemon Platinum (ES)", "platinum-es.sav" },
        { "IPGS", "Pokemon SoulSilver (ES)", "soulsilver-es.sav" },
        { "IPKS", "Pokemon HeartGold (ES)", "heartgold-es.sav" },
        { "ADAS", "Pokemon Diamond (ES, Experimental)", "diamond-es.sav" },
        { "APAF", "Pokemon Pearl (FR, Experimental)", "pearl-fr.sav" },
        { "APAS", "Pokemon Pearl (ES, Experimental)", "pearl-es.sav" },
        { "APAD", "Pokemon Pearl (DE, Experimental)", "pearl-de.sav" },
        { "ADAD", "Pokemon Diamond (DE, Experimental)", "diamond-de.sav" },
        { "ADAI", "Pokemon Diamond (IT, Experimental)", "diamond-it.sav" },
        { "IPKI", "Pokemon HeartGold (IT)", "heartgold-it.sav" },
        { "CPUF", "Pokemon Platinum (FR)", "platinum-fr.sav" },
    };
    for (const KnownGame& g : games)
        if (code == g.code) return &g;
    static const std::vector<KnownGame> regional = [] {
        std::vector<KnownGame> result;
        for (const auto& p : RegionalProfiles::profiles) result.push_back({p.code,p.name,p.save});
        return result;
    }();
    for (const auto& g : regional) if (code == g.code) return &g;
    static const std::vector<KnownGame> hacks = [] {
        std::vector<KnownGame> list;
        for (const auto& p : DsHackProfiles::profiles) list.push_back({p.code, p.name, p.save});
        return list;
    }();
    for (const auto& g : hacks) if (code == g.code) return &g;
    return nullptr;
}
inline int Order(const std::string& code)
{
    // (DS, then GBA: Emerald, Ultra Violet (UV22: its own code here, as FireRed's is BPRE too),
    // FireRed, LeafGreen.)
    static const char* order[] = { "IRBO", "IRAO", "IREO", "IRDO", "IPKE", "IPGE", "CPUE", "ADAE", "APAE", "BPEE", "UV22", "BPRE", "BPGE" };
    const std::string base = BaseGameCode(code);
    const int n = (int)(sizeof order / sizeof order[0]);
    for (int i = 0; i < n; i++)
        if (base == order[i]) return i;
    return n;
}

// Returns the English base code if a code's first 3 letters match a known DS Pokémon game.
inline const char* HackBaseCode(const std::string& code)
{
    if (code.size() != 4) return nullptr;
    if (code.rfind("IRB", 0) == 0) return "IRBO";
    if (code.rfind("IRA", 0) == 0) return "IRAO";
    if (code.rfind("IRE", 0) == 0) return "IREO";
    if (code.rfind("IRD", 0) == 0) return "IRDO";
    if (code.rfind("IPG", 0) == 0) return "IPGE";
    if (code.rfind("IPK", 0) == 0) return "IPKE";
    if (code.rfind("CPU", 0) == 0) return "CPUE";
    if (code.rfind("ADA", 0) == 0) return "ADAE";
    if (code.rfind("APA", 0) == 0) return "APAE";
    return nullptr;
}

inline bool IsCustomHackTitle(const std::string& name)
{
    std::string upper;
    for (char c : name) upper += (char)toupper((unsigned char)c);
    static const char* const tags[] = {
        "BLAZE", "VOLT", "RENEGADE", "SACRED", "STORM", "REDUX", "RANDOM", "HACK",
        "KAIZO", "VINTAGE", "MOON", "SUN", "SHINING", "LUMINESCENT", "PLUS", "DARK"
    };
    for (const char* tag : tags)
        if (upper.find(tag) != std::string::npos) return true;
    return false;
}

// A name as the list has it (POKEMON EMERALD) as a title: Pokemon Emerald (FireRed and LeafGreen
// as they are spelt).
inline std::string TitleCase(const std::string& name)
{
    std::string out = ToNiceTitle(name);
    struct Fix { const char* word; size_t pos; };
    for (const Fix& f : std::initializer_list<Fix>{
             { "Soulsilver", 4 }, { "Heartgold", 5 }, { "Firered", 4 }, { "Leafgreen", 4 } })
    {
        const size_t at = out.find(f.word);
        if (at != std::string::npos) out[at + f.pos] = (char)toupper((unsigned char)out[at + f.pos]);
    }
    return out;
}

inline bool EndsWithNds(const std::string& name)
{
    if (name.size() < 4) return false;
    std::string ext = name.substr(name.size() - 4);
    for (char& c : ext) c = (char)tolower((unsigned char)c);
    return ext == ".nds";
}

// Reads a ROM's game code, title and icon. False if it is not a DS ROM.
inline bool ReadGame(const std::string& rom, const std::string& folder, Game& g)
{
    FILE* f = fopen(rom.c_str(), "rb");
    if (!f) return false;
    struct stat info;
    if (fstat(fileno(f), &info) != 0 || !S_ISREG(info.st_mode) || info.st_size < 0x200) { fclose(f); return false; }
    uint8_t header[0x70];
    bool ok = fread(header, 1, sizeof header, f) == sizeof header;
    g = Game();
    g.rom = rom;
    g.folder = folder;
    g.identity = RomIdentity::Identify(f, (size_t)info.st_size);
    bool underPlatinum = false;
    if (ok)
    {
        g.code.assign((const char*)header + 0x0C, 4);
        for (char c : g.code)
            if (c < 0x20 || c > 0x7E) ok = false;
        if (ok && DsHackProfiles::HeartGoldUnderPlatinum(header, [&](uint32_t at, uint8_t* to, size_t n) {
                return (uint64_t)at + n <= (uint64_t)info.st_size && fseek(f, (long)at, SEEK_SET) == 0 && fread(to, 1, n, f) == n;
            }))
        {
            g.code = DsHackProfiles::kHeartGoldUnderPlatinum;
            underPlatinum = true;
        }
    }
    // The banner: version, CRCs, then the icon's 4-bit pixels (4x4 tiles of 8x8), its 16
    // colours (BGR555, the first transparent) and the title in six languages (UTF-16).
    const uint32_t banner = ok ? header[0x68] | header[0x69] << 8 | header[0x6A] << 16 | (uint32_t)header[0x6B] << 24 : 0;
    uint8_t ban[0x440];
    if (ok && banner >= 0x200 && (uint64_t)banner + sizeof ban <= (uint64_t)info.st_size && fseek(f, (long)banner, SEEK_SET) == 0 && fread(ban, 1, sizeof ban, f) == sizeof ban)
    {
        uint32_t pal[16];
        for (int i = 0; i < 16; i++)
        {
            const uint16_t c = (uint16_t)(ban[0x220 + 2 * i] | ban[0x221 + 2 * i] << 8);
            const uint32_t r = (c & 31) * 255 / 31, gr = (c >> 5 & 31) * 255 / 31, b = (c >> 10 & 31) * 255 / 31;
            pal[i] = (i ? 0xFF000000u : 0u) | r << 16 | gr << 8 | b;
        }
        for (int ty = 0; ty < 4; ty++)
            for (int tx = 0; tx < 4; tx++)
                for (int y = 0; y < 8; y++)
                    for (int x = 0; x < 8; x++)
                    {
                        const uint8_t byte = ban[0x20 + (ty * 4 + tx) * 32 + y * 4 + x / 2];
                        g.icon[(ty * 8 + y) * 32 + tx * 8 + x] = pal[x & 1 ? byte >> 4 : byte & 15];
                    }
        g.hasIcon = true;
        // The English title's first line, for a game this program does not know.
        for (int i = 0; i < 64; i++)
        {
            const uint16_t ch = (uint16_t)(ban[0x340 + 2 * i] | ban[0x341 + 2 * i] << 8);
            if (ch == 0 || ch == '\n') break;
            g.name += ch == 0xE9 ? 'E' : ch < 0x80 ? (char)ch : ' ';
        }
    }
    fclose(f);
    if (!ok) return false;

    // Check for companion code override file (.code beside the ROM or in the saves folder)
    // allowing hacks with custom IDs (like BB2E, VW2E, etc.) to specify their base game profile:
    const std::string romBase = rom.substr(rom.find_last_of('/') + 1);
    const size_t dot = romBase.find_last_of('.');
    const std::string stem = (dot != std::string::npos) ? romBase.substr(0, dot) : romBase;
    const std::string romDir = (rom.find_last_of('/') != std::string::npos) ? rom.substr(0, rom.find_last_of('/')) : folder;
    for (const std::string& path : { romDir + "/" + stem + ".code", folder + "/" + stem + ".code" })
    {
        FILE* cf = fopen(path.c_str(), "r");
        if (cf)
        {
            char codeBuf[16] = {};
            if (fscanf(cf, "%4s", codeBuf) == 1 && strlen(codeBuf) == 4)
                g.code = codeBuf;
            fclose(cf);
            break;
        }
    }

    const std::string banTitle = g.name;
    const auto* namedHack = DsHackProfiles::Match(header, sizeof header);
    const KnownGame* k = Known(g.identity.build ? g.identity.familyCode : g.code);
    if (DsHackProfiles::Find(g.code) && !namedHack && !g.identity.build) k = nullptr;
    if (g.identity.boundlessCandidate && !g.identity.build) {
        g.name = "Boundless Black 2 (unsupported build)";
        g.saveName = stem + ".sav";
        return true;
    }
    if (!k)
    {
        if (const char* base = HackBaseCode(g.code))
            k = Known(base);
    }

    const bool isHack = g.identity.build || namedHack || underPlatinum ||
                        (!Known(g.code) && HackBaseCode(g.code) != nullptr) ||
                        IsCustomHackTitle(banTitle) || IsCustomHackTitle(stem);
    g.hack = isHack;

    if (k)
    {
        g.known = true;
        if (g.identity.build)
            g.name = std::string("Boundless Black 2 v") + g.identity.build->version;
        else if (isHack && !banTitle.empty() && IsCustomHackTitle(banTitle))
            g.name = banTitle;
        else if (isHack && IsCustomHackTitle(stem))
            g.name = stem;
        else if (namedHack || underPlatinum)
            g.name = !banTitle.empty() ? banTitle : (!stem.empty() ? stem : std::string(k->name));
        else
            g.name = k->name;
        g.saveName = namedHack ? std::string(namedHack->save) : k->save;
    }
    else
    {
        if (g.name.empty()) g.name = stem;
        g.saveName = stem + ".sav";
    }
    for (char& c : g.name) c = (char)toupper((unsigned char)c);

    struct stat st;
    // For ROM hacks or games with existing custom saves, isolate save files so vanilla playthroughs
    // are never overwritten:
    if (stat((folder + "/" + stem + ".sav").c_str(), &st) == 0)
    {
        g.saveName = stem + ".sav";
        g.hasSave = true;
    }
    else if (isHack)
    {
        if (namedHack && !g.identity.build)
            g.saveName = namedHack->save;
        else if (namedHack && stat((folder + "/" + namedHack->save).c_str(), &st) == 0)
            g.saveName = namedHack->save;
        else
            g.saveName = stem + ".sav";
        g.hasSave = stat((folder + "/" + g.saveName).c_str(), &st) == 0;
    }
    else
    {
        g.hasSave = stat((folder + "/" + g.saveName).c_str(), &st) == 0;
        if (!g.hasSave)
        {
            // If the regional save name does not exist yet, look for common existing alternatives
            // (such as <rom_stem>.sav, the unregionalised name e.g. black2.sav, or game.sav):
            const size_t dash = g.saveName.find('-');
            const std::string baseSave = (dash != std::string::npos) ? g.saveName.substr(0, dash) + ".sav" : "";
            for (const std::string& candidate : { stem + ".sav", baseSave, std::string("game.sav") })
            {
                if (!candidate.empty() && candidate != g.saveName &&
                    stat((folder + "/" + candidate).c_str(), &st) == 0)
                {
                    g.saveName = candidate;
                    g.hasSave = true;
                    break;
                }
            }
        }
    }
    return true;
}

// A JPEG or PNG picture, scaled to Art x Art (each pixel the average of the ones it covers).
inline bool ImageAllowed(const unsigned char* data, size_t size)
{
    int w = 0, h = 0, n = 0;
    return data && size > 0 && size <= (16u << 20) && size <= INT_MAX &&
        stbi_info_from_memory(data, (int)size, &w, &h, &n) && w > 0 && h > 0 &&
        w <= 8192 && h <= 8192 && (uint64_t)w * h <= 16000000;
}

inline bool LoadArt(const unsigned char* data, size_t size, std::vector<uint32_t>& out)
{
    if (!ImageAllowed(data, size)) return false;
    int w = 0, h = 0, n = 0;
    unsigned char* px = stbi_load_from_memory(data, (int)size, &w, &h, &n, 4);
    if (!px) return false;
    out.assign((size_t)Art * Art, 0);
    for (int y = 0; y < Art; y++)
        for (int x = 0; x < Art; x++)
        {
            const int x0 = x * w / Art, x1 = std::max(x0 + 1, (x + 1) * w / Art);
            const int y0 = y * h / Art, y1 = std::max(y0 + 1, (y + 1) * h / Art);
            uint32_t sum[4] = {}, count = 0;
            for (int yy = y0; yy < y1; yy++)
                for (int xx = x0; xx < x1; xx++)
                {
                    const unsigned char* p = px + ((size_t)yy * w + xx) * 4;
                    for (int c = 0; c < 4; c++) sum[c] += p[c];
                    count++;
                }
            out[(size_t)y * Art + x] = (sum[3] / count) << 24 | (sum[0] / count) << 16 | (sum[1] / count) << 8 | sum[2] / count;
        }
    stbi_image_free(px);
    return true;
}

inline bool ReadFile(const std::string& path, std::vector<unsigned char>& data, long offset = 0, long size = -1)
{
    FILE* f = fopen(path.c_str(), "rb");
    if (!f) return false;
    if (size < 0)
    {
        fseek(f, 0, SEEK_END);
        size = ftell(f) - offset;
    }
    bool ok = size > 0 && size < (16 << 20) && fseek(f, offset, SEEK_SET) == 0;
    if (ok)
    {
        data.resize((size_t)size);
        ok = fread(data.data(), 1, data.size(), f) == data.size();
    }
    fclose(f);
    return ok;
}

// The icon a Switch homebrew program carries (its Homebrew Menu icon, a JPEG), from a .nro file.
inline bool NroIcon(const std::string& nro, std::vector<unsigned char>& jpeg)
{
    std::vector<unsigned char> head;
    if (!ReadFile(nro, head, 0, 0x20) || memcmp(head.data() + 0x10, "NRO0", 4) != 0) return false;
    const long size = head[0x18] | head[0x19] << 8 | head[0x1A] << 16 | (long)head[0x1B] << 24;
    std::vector<unsigned char> aset;
    if (!ReadFile(nro, aset, size, 0x38) || memcmp(aset.data(), "ASET", 4) != 0) return false;
    uint64_t off = 0, len = 0;
    for (int i = 7; i >= 0; i--)
    {
        off = off << 8 | aset[0x08 + i];
        len = len << 8 | aset[0x10 + i];
    }
    return len > 0 && ReadFile(nro, jpeg, size + (long)off, (long)len);
}

// The game's larger picture, from the first of: <list folder>/icons/<game code>.jpg or .png (e.g.
// icons/IREO.jpg), a picture with the ROM's name (Black 2.nds: Black 2.jpg or .png), icon.jpg in
// the game's folder, or the Homebrew Menu icon of a one-game program (.nro) in its folder (not in
// the list's own folder: that one is the all-games program, whose icon is no game's). The
// downloads hold none: these are the player's own.
// Square ARGB pixels (side n) at side m: smooth both ways (bilinear when larger, the average of
// the pixels covered when smaller), with the colours weighted by their opacity.
inline std::vector<uint32_t> ResizeArt(const std::vector<uint32_t>& src, int n, int m)
{
    std::vector<uint32_t> out((size_t)m * m);
    auto at = [&](int x, int y) { return src[(size_t)std::min(n - 1, std::max(0, y)) * n + std::min(n - 1, std::max(0, x))]; };
    for (int y = 0; y < m; y++)
        for (int x = 0; x < m; x++)
        {
            double acc[4] = {}, wsum = 0;
            auto add = [&](uint32_t p, double w) {
                const double al = (p >> 24) / 255.0;
                acc[0] += w * al * ((p >> 16) & 255);
                acc[1] += w * al * ((p >> 8) & 255);
                acc[2] += w * al * (p & 255);
                acc[3] += w * (p >> 24);
                wsum += w;
            };
            if (m >= n)
            {
                const double fx = (x + 0.5) * n / m - 0.5, fy = (y + 0.5) * n / m - 0.5;
                const int x0 = (int)std::floor(fx), y0 = (int)std::floor(fy);
                const double tx = fx - x0, ty = fy - y0;
                add(at(x0, y0), (1 - tx) * (1 - ty));
                add(at(x0 + 1, y0), tx * (1 - ty));
                add(at(x0, y0 + 1), (1 - tx) * ty);
                add(at(x0 + 1, y0 + 1), tx * ty);
            }
            else
            {
                const int sx0 = x * n / m, sx1 = std::max(sx0 + 1, (x + 1) * n / m);
                const int sy0 = y * n / m, sy1 = std::max(sy0 + 1, (y + 1) * n / m);
                for (int sy = sy0; sy < sy1; sy++)
                    for (int sx = sx0; sx < sx1; sx++) add(at(sx, sy), 1);
            }
            const double alpha = acc[3] / wsum;
            const double k = alpha > 0 ? 255.0 / (alpha * wsum) : 0;
            auto c = [&](double v) { return (uint32_t)std::min(255.0, std::max(0.0, v * k + 0.5)); };
            out[(size_t)y * m + x] = ((uint32_t)std::min(255.0, alpha + 0.5) << 24) | (c(acc[0]) << 16) | (c(acc[1]) << 8) | c(acc[2]);
        }
    return out;
}

// The game's picture at side m, for an icon outside the list (desktop shortcuts, HOME Menu
// entries): its box art or picture, else its DS icon (sharp, as a pixel picture). Empty when it
// has neither.
inline std::vector<uint32_t> GamePicture(const Game& g, int m)
{
    if (!g.art.empty()) return ResizeArt(g.art, Art, m);
    if (!g.hasIcon) return {};
    std::vector<uint32_t> out((size_t)m * m);
    for (int y = 0; y < m; y++)
        for (int x = 0; x < m; x++) out[(size_t)y * m + x] = g.icon[(y * 32 / m) * 32 + x * 32 / m];
    return out;
}

inline void FindArt(Game& g, const std::string& listFolder)
{
    std::vector<unsigned char> data;
    const size_t slash = g.rom.find_last_of('/');
    const size_t dot = g.rom.find_last_of('.');
    const std::string romDir = (slash != std::string::npos) ? g.rom.substr(0, slash) : "";
    const std::string base = (dot != std::string::npos && (slash == std::string::npos || dot > slash))
                           ? g.rom.substr(0, dot) : g.rom;
    const std::string stem = (slash != std::string::npos) ? base.substr(slash + 1) : base;
    std::string upperCode = g.code;
    for (char& c : upperCode) c = (char)toupper((unsigned char)c);
    std::vector<std::string> candidates = {
        listFolder + "/icons/" + g.code + ".jpg",
        listFolder + "/icons/" + g.code + ".png",
    };
    if (upperCode != g.code)
    {
        candidates.push_back(listFolder + "/icons/" + upperCode + ".jpg");
        candidates.push_back(listFolder + "/icons/" + upperCode + ".png");
    }
    if (!stem.empty())
    {
        candidates.push_back(listFolder + "/icons/" + stem + ".jpg");
        candidates.push_back(listFolder + "/icons/" + stem + ".png");
        if (!romDir.empty() && romDir != listFolder)
        {
            candidates.push_back(romDir + "/icons/" + stem + ".jpg");
            candidates.push_back(romDir + "/icons/" + stem + ".png");
        }
        if (!g.folder.empty() && g.folder != listFolder && g.folder != romDir)
        {
            candidates.push_back(g.folder + "/icons/" + stem + ".jpg");
            candidates.push_back(g.folder + "/icons/" + stem + ".png");
        }
    }
    candidates.push_back(base + ".jpg");
    candidates.push_back(base + ".png");
    candidates.push_back(g.folder + "/icon.jpg");
    candidates.push_back(g.folder + "/icon.png");
    for (const std::string& path : candidates)
        if (ReadFile(path, data) && LoadArt(data.data(), data.size(), g.art)) return;
    if (g.folder == listFolder) return;
    if (DIR* d = opendir(g.folder.c_str()))
    {
        std::vector<std::string> nros;
        while (dirent* e = readdir(d))
        {
            const std::string n = e->d_name;
            if (n.size() > 4 && n.compare(n.size() - 4, 4, ".nro") == 0) nros.push_back(g.folder + "/" + n);
        }
        closedir(d);
        std::sort(nros.begin(), nros.end());
        for (const std::string& nro : nros)
            if (NroIcon(nro, data) && LoadArt(data.data(), data.size(), g.art)) return;
    }
}

// The folders right inside dir (not deeper), by name; "." and ".." and hidden ones left out.
inline std::vector<std::string> SubFolders(const std::string& dir)
{
    std::vector<std::string> out;
    if (DIR* d = opendir(dir.c_str()))
    {
        while (dirent* e = readdir(d))
        {
            if (e->d_name[0] == '.') continue;
            const std::string p = dir + "/" + e->d_name;
            struct stat st;
            if (stat(p.c_str(), &st) == 0 && S_ISDIR(st.st_mode)) out.push_back(p);
        }
        closedir(d);
    }
    std::sort(out.begin(), out.end());
    return out;
}

// The ROMs in a folder (and in its roms/ folder, plus 1-level subfolders); their saves go in the
// folder itself.
inline void ScanFolder(const std::string& folder, std::vector<Game>& out, bool subfolder = true)
{
    std::vector<std::string> dirs = { folder };
    if (subfolder)
    {
        dirs.push_back(folder + "/roms");
        for (const std::string& sub : SubFolders(folder + "/roms")) dirs.push_back(sub);
    }
    for (const std::string& dir : dirs)
    {
        if (dir.empty()) continue;
        DIR* d = opendir(dir.c_str());
        if (!d) continue;
        std::vector<std::string> names;
        while (dirent* e = readdir(d))
            if (EndsWithNds(e->d_name)) names.push_back(e->d_name);
        closedir(d);
        std::sort(names.begin(), names.end());
        for (const std::string& n : names)
        {
            Game g;
            if (ReadGame(dir + "/" + n, folder, g)) out.push_back(g);
        }
    }
}

// By console (the list's sections), then known games first, in the list's order, then the rest
// by name.
inline void Sort(std::vector<Game>& games)
{
    std::stable_sort(games.begin(), games.end(), [](const Game& a, const Game& b) {
        if (a.platform != b.platform) return a.platform < b.platform;
        const int oa = Order(a.identity.build ? a.identity.familyCode : a.code), ob = Order(b.identity.build ? b.identity.familyCode : b.code);
        if (oa != ob) return oa < ob;
        return a.name < b.name;
    });
}

// The list's colours (ARGB): Neutral graphite charcoal with crisp white text and Poké Ball crimson accents.
struct Theme
{
    uint32_t bg = 0xFF0D0D11, band = 0xFF14141A, bandLine = 0xFFE53945, title = 0xFFFFFFFF;
    uint32_t tile = 0xFF1A1A22, frame = 0xFFE53945;
    uint32_t name = 0xFFD4D4DC, nameSel = 0xFFFFFFFF, sub = 0xFF8A8A96, subSel = 0xFFE53945, bad = 0xFFE0242C;
    uint32_t hint = 0xFF9898A4;
    int bandLineH = 1;       // the band's line, in font pixels
    int frameW = 2;          // the chosen game's frame, in font pixels
    uint32_t selBar = 0;     // a bar under the chosen game's name (0: none)
    bool pokemon = false;
    struct Background* background = nullptr; // a picture behind the list (BACKGROUND: YOUR PICTURE)
};

// The player's own picture behind the list (background.jpg or .png beside the saves folder; on
// the Switch, with the saves): kept as read, and once fitted to the canvas, darkened so the
// names stay readable.
struct Background
{
    std::vector<uint32_t> px;
    int w = 0, h = 0;
    std::vector<uint32_t> fit;
    int fw = 0, fh = 0;
    uint64_t gen = 1;
    // The picture covering a w x h canvas (cut at the sides or top and bottom), or nullptr.
    const uint32_t* Fitted(int cw, int ch)
    {
        if (px.empty() || cw <= 0 || ch <= 0) return nullptr;
        if (fw == cw && fh == ch) return fit.data();
        fit.assign((size_t)cw * ch, 0);
        const double sc = std::max((double)cw / w, (double)ch / h);
        const int ox = (int)((w * sc - cw) / 2), oy = (int)((h * sc - ch) / 2);
        for (int y = 0; y < ch; y++)
        {
            const int sy = std::min(h - 1, (int)((y + oy) / sc));
            for (int x = 0; x < cw; x++)
            {
                const uint32_t p = px[(size_t)sy * w + std::min(w - 1, (int)((x + ox) / sc))];
                // (A third of its brightness: the grey names stayed hard to read on a bright one
                // at two fifths.)
                const uint32_t r = (p >> 16 & 0xFF) / 3, g = (p >> 8 & 0xFF) / 3, b = (p & 0xFF) / 3;
                fit[(size_t)y * cw + x] = 0xFF000000u | r << 16 | g << 8 | b;
            }
        }
        fw = cw;
        fh = ch;
        return fit.data();
    }
};

// The accent colour of the list (COLOUR on the settings page): the band's line, the chosen
// game's frame and its save line.
inline Theme ThemeNamed(const std::string& colour)
{
    Theme t;
    t.bandLine = t.frame = t.subSel = AccentNamed(colour); // (ui.h; red when not set)
    return t;
}

// Isolates duplicate clean DS ROMs sharing one game code and save so neither overwrites the other (df243ca6).
inline void SplitSharedSaves(std::vector<Game>& games, const std::function<std::string(const Game&, const std::string&)>& savePath)
{
    for (size_t i = 0; i < games.size(); i++)
    {
        Game& g = games[i];
        if (g.platform != DS || !g.known || g.hack || g.identity.build) continue;
        // See if an earlier non-hack DS game in the same folder already owns this saveName.
        bool duplicate = false;
        for (size_t j = 0; j < i; j++)
        {
            const Game& o = games[j];
            if (o.platform == DS && o.known && !o.hack && !o.identity.build &&
                o.code == g.code && o.folder == g.folder && o.saveName == g.saveName)
            {
                duplicate = true;
                break;
            }
        }
        if (!duplicate) continue;
        const std::string romBase = g.rom.substr(g.rom.find_last_of("/\\") + 1);
        const size_t dot = romBase.find_last_of('.');
        const std::string stem = dot != std::string::npos ? romBase.substr(0, dot) : romBase;
        const std::string oldSaveName = g.saveName;
        g.hack = true;
        g.name = stem;
        for (char& c : g.name) c = (char)toupper((unsigned char)c);
        g.saveName = stem + ".sav";
        const std::string own = savePath(g, g.saveName);
        const std::string base = savePath(g, oldSaveName);
        struct stat st;
        if (stat(own.c_str(), &st) != 0 && stat(base.c_str(), &st) == 0)
        {
            FILE* in = fopen(base.c_str(), "rb");
            FILE* out = in ? fopen(own.c_str(), "wb") : nullptr;
            bool ok = in && out;
            if (ok)
            {
                char buf[65536];
                size_t n;
                while ((n = fread(buf, 1, sizeof buf, in)) > 0)
                    if (fwrite(buf, 1, n, out) != n) { ok = false; break; }
            }
            if (in) fclose(in);
            if (out) fclose(out);
            if (!ok) remove(own.c_str());
            else fprintf(stderr, "[launcher] %s: shared %s with another ROM; copied to %s\n", g.rom.c_str(), base.c_str(), own.c_str());
        }
        g.hasSave = stat(own.c_str(), &st) == 0;
        fprintf(stderr, "[launcher] %s: another ROM of %s is in the list; this one plays as a hack\n", g.rom.c_str(), g.code.c_str());
    }
}

// A setting's value in a settings file ("" when it has none).
inline std::string ConfigValue(const std::string& cfg, const char* key)
{
    std::string out;
    const size_t n = strlen(key);
    const bool read = ConfigLines::ForEach(cfg, [&](const std::string& line) {
        if (line.size() > n && !line.compare(0, n, key) && line[n] == '=') out = line.substr(n + 1);
    });
    return read ? out : std::string();
}

// Replaces `key=value` in a settings file while keeping every other line (empty value removes the key).
inline bool SetConfigLine(const std::string& cfg, const std::string& key, const std::string& value)
{
    std::vector<std::string> lines;
    if (!ConfigLines::Read(cfg, lines)) return false;
    bool found = false;
    std::vector<std::string> out;
    out.reserve(lines.size() + 1);
    for (const std::string& l : lines)
    {
        if (l.size() > key.size() && !l.compare(0, key.size(), key) && l[key.size()] == '=')
        {
            if (!value.empty() && !found) { out.push_back(key + "=" + value); found = true; }
        }
        else out.push_back(l);
    }
    if (!found && !value.empty()) out.push_back(key + "=" + value);
    const auto path = std::filesystem::u8path(cfg);
    if (!path.parent_path().empty())
    {
        std::error_code ec;
        std::filesystem::create_directories(path.parent_path(), ec);
    }
    const std::string tmp = cfg + ".tmp";
    FILE* f = fopen(tmp.c_str(), "wb");
    if (!f) return false;
    bool ok = true;
    for (const std::string& l : out)
        if (fprintf(f, "%s\n", l.c_str()) < 0) { ok = false; break; }
    ok = fclose(f) == 0 && ok;
    if (!ok) { std::error_code ec; std::filesystem::remove(std::filesystem::u8path(tmp), ec); return false; }
    std::error_code ec;
    std::filesystem::rename(std::filesystem::u8path(tmp), path, ec);
    if (ec)
    {
        std::filesystem::remove(path, ec);
        ec.clear();
        std::filesystem::rename(std::filesystem::u8path(tmp), path, ec);
    }
    return !ec;
}

// Sets or replaces `key=val` inside a settings file while keeping every other line.
inline void SetConfigValue(const std::string& cfg, const char* key, const std::string& val)
{
    if (cfg.empty() || !key || !key[0]) return;
    SetConfigLine(cfg, key, val);
}

// Writes multiple key=value pairs in a settings file while preserving all other lines.
inline void SetConfigValues(const std::string& cfg, const std::vector<std::pair<std::string, std::string>>& values)
{
    std::vector<std::string> lines;
    const bool read = ConfigLines::ForEach(cfg, [&](const std::string& line) {
        bool set = false;
        for (const auto& kv : values)
            set |= line.size() > kv.first.size() && !line.compare(0, kv.first.size(), kv.first) && line[kv.first.size()] == '=';
        if (!set && !line.empty()) lines.push_back(line);
    });
    if (!read)
    {
        fprintf(stderr, "[launcher] settings could not be read: %s\n", cfg.c_str());
        return;
    }
    for (const auto& kv : values)
        if (!kv.second.empty()) lines.push_back(kv.first + "=" + kv.second);
    const auto path = std::filesystem::u8path(cfg);
    if (!path.parent_path().empty())
    {
        std::error_code ec;
        std::filesystem::create_directories(path.parent_path(), ec);
    }
    const std::string tmp = cfg + ".tmp";
    FILE* f = fopen(tmp.c_str(), "wb");
    if (!f) return;
    bool ok = true;
    for (const std::string& l : lines)
        if (fprintf(f, "%s\n", l.c_str()) < 0) { ok = false; break; }
    ok = fclose(f) == 0 && ok;
    if (!ok) { std::error_code ec; std::filesystem::remove(std::filesystem::u8path(tmp), ec); return; }
    std::error_code ec;
    std::filesystem::rename(std::filesystem::u8path(tmp), path, ec);
    if (ec)
    {
        std::filesystem::remove(path, ec);
        ec.clear();
        std::filesystem::rename(std::filesystem::u8path(tmp), path, ec);
    }
}

// The GBA games (Pokemon GBA Widescreen, built in) take the DS games' settings where both have
// one: written into its gba-settings.ini in `dataDir` as a GBA game starts, the others there (its
// WIDESCREEN shape, FAST FORWARD SPEED) left as they are. SMOOTH SCALING ON is its SMOOTH; OFF
// keeps its SHARP or WHOLE PIXELS, whichever was chosen there (SHARP to start: it fills the screen;
// WHOLE PIXELS, the crispest, leaves a border, which its WIDESCREEN 18:9 keeps to the top and
// bottom at 720p). FPS COUNTER, VOLUME and, but on the Switch, CONTROLLER BUTTONS as they are.
inline void SyncGbaSettings(const std::string& cfg, const std::string& dataDir)
{
    std::vector<std::pair<std::string, std::string>> set;
    const std::string ini = dataDir + "/gba-settings.ini";
    const std::string had = ConfigValue(ini, "scaling");
    set.push_back({ "scaling", ConfigValue(cfg, "smooth") == "1" ? "smooth" : had == "whole" ? "whole" : "sharp" });
    set.push_back({ "show_fps", ConfigValue(cfg, "show_fps") == "1" ? "1" : "0" });
    set.push_back({ "fast_button", ConfigValue(cfg, "fast_button") == "toggle" ? "toggle" : "hold" });
    set.push_back({ "gba_start", ConfigValue(cfg, "start_button") == "ds" ? "start" : "menu" });
    const std::string lang = ConfigValue(cfg, "list_lang");
    const std::string picked = !lang.empty() ? lang : ConfigValue(cfg, "language");
    set.push_back({ "language", !picked.empty() ? picked : UiLang::Codes[UiLang::lang] });
    const std::string fast = ConfigValue(cfg, "fast_lock");
    if (fast == "0" || fast == "1") set.push_back({ "fast_lock", fast });
    set.push_back({ "auto_state", ConfigValue(cfg, "auto_state") == "1" ? "1" : "0" });
    set.push_back({ "auto_resume", ConfigValue(cfg, "auto_resume") == "1" ? "1" : "0" });
    const std::string vol = ConfigValue(cfg, "volume");
    set.push_back({ "volume", vol.empty() ? "100" : vol });
#ifndef __SWITCH__
    set.push_back({ "buttons", ConfigValue(cfg, "buttons") == "positions" ? "positions" : "labels" });
#endif
    std::vector<std::string> lines;
    if (FILE* f = fopen(ini.c_str(), "r"))
    {
        char buf[512];
        while (fgets(buf, sizeof buf, f))
        {
            std::string l = buf;
            while (!l.empty() && (l.back() == '\n' || l.back() == '\r')) l.pop_back();
            bool ours = false;
            for (const auto& kv : set) ours |= !l.compare(0, kv.first.size() + 1, kv.first + "=");
            if (!ours && !l.empty()) lines.push_back(l);
        }
        fclose(f);
    }
    for (const auto& kv : set) lines.push_back(kv.first + "=" + kv.second);
    if (FILE* f = fopen(ini.c_str(), "w"))
    {
        for (const std::string& l : lines) fprintf(f, "%s\n", l.c_str());
        fclose(f);
    }
}

// The list's look from the settings file (COLOUR, BACKGROUND): the picture read from `folder`
// (background.jpg or .png), at most 2048 pixels on a side (larger ones are read at a fraction).
inline void LoadLook(const std::string& cfg, const std::string& folder, Theme& t, Background& b)
{
    const std::string language = ConfigValue(cfg, "list_lang");
    UiLang::Set(language.empty() ? ConfigValue(cfg, "language") : language);
    t = ThemeNamed(ConfigValue(cfg, "list_colour"));
    Menu::Accent = t.frame;
    static uint64_t sBgGen = 1;
    b = Background();
    b.gen = ++sBgGen;
    t.background = nullptr;
    if (ConfigValue(cfg, "list_background") != "picture") return;
    std::vector<unsigned char> data;
    for (const std::string& base : { folder + "/icons", folder })
    {
        for (const char* name : { "/background.jpg", "/background.png", "/background.jpeg" })
        {
            if (!ReadFile(base + name, data)) continue;
            if (!ImageAllowed(data.data(), data.size())) continue;
            int w = 0, h = 0, n = 0;
            unsigned char* px = stbi_load_from_memory(data.data(), (int)data.size(), &w, &h, &n, 4);
            if (!px) continue;
            const int step = std::max(1, (std::max(w, h) + 2047) / 2048);
            b.w = std::max(1, w / step);
            b.h = std::max(1, h / step);
            b.px.resize((size_t)b.w * b.h);
            for (int y = 0; y < b.h; y++)
                for (int x = 0; x < b.w; x++)
                {
                    const unsigned char* p = px + ((size_t)y * step * w + (size_t)x * step) * 4;
                    b.px[(size_t)y * b.w + x] = 0xFF000000u | p[0] << 16 | p[1] << 8 | p[2];
                }
            stbi_image_free(px);
            t.background = &b;
            return;
        }
    }
}

// Draw the minimalist unified-widescreen emblem matching the active accent colour.
inline void DrawDsLogo(Canvas& c, int x, int y, int s, uint32_t color)
{
    DrawNoSplitLogo(c, x, y, s, color ? color : 0xFFE53945u);
}

// Draw the compact 3-bar battery meter [ ||| ]
inline void DrawDsBattery(Canvas& c, int x, int y, int s, int level = 3)
{
    const int bw = 15 * s, bh = 8 * s;
    const int nubW = 2 * s, nubH = 4 * s;
    c.OutlineRound(x, y, bw, bh, s, 1, 0xFF888894);
    c.Fill(x + bw, y + (bh - nubH) / 2, nubW, nubH, 0xFF888894);
    const uint32_t barColor = (level <= 1) ? 0xFFFF3B30 : 0xFF00E676;
    const int barW = 3 * s, barH = bh - 4 * s;
    for (int i = 0; i < level; i++)
        c.Fill(x + 2 * s + i * (barW + s), y + 2 * s, barW, barH, barColor);
}

// Linearly blend two ARGB colours (tNum / tDen from a toward b) with opaque alpha.
inline uint32_t MixArgb(uint32_t a, uint32_t b, int tNum, int tDen)
{
    const int inv = tDen - tNum;
    const uint32_t r = (((a >> 16) & 0xFF) * inv + ((b >> 16) & 0xFF) * tNum) / tDen;
    const uint32_t g = (((a >> 8) & 0xFF) * inv + ((b >> 8) & 0xFF) * tNum) / tDen;
    const uint32_t bl = ((a & 0xFF) * inv + (b & 0xFF) * tNum) / tDen;
    return 0xFF000000u | (r << 16) | (g << 8) | bl;
}

inline void DrawDsMesh(Canvas& c, int s, uint32_t accent = 0xFFE53945)
{
    const uint32_t accentRgb = (accent ? accent : 0xFFE53945u) & 0x00FFFFFFu;

    // Soft radial aura clouds behind the hero spotlight and bottom-right corner
    auto drawAura = [&](int cx, int cy, int maxR, uint32_t rgb, int baseAlpha) {
        const int steps = 6;
        for (int i = steps; i >= 1; i--)
        {
            const int rx = (maxR * i) / steps;
            const int ry = (rx * 3) / 4;
            const uint32_t a = (uint32_t)(baseAlpha * (steps - i + 1) / (steps * 2));
            if (a > 0) c.FillRound(cx - rx, cy - ry, rx * 2, ry * 2, ry, (a << 24) | rgb);
        }
    };
    drawAura(c.w * 24 / 100, c.h * 26 / 100, 150 * s, accentRgb, 18);
    drawAura(c.w * 82 / 100, c.h * 74 / 100, 130 * s, accentRgb, 14);

    // Subtle micro-dot surface texture so the dark glass backdrop reads with depth
    const int step = std::max(10, 10 * s);
    const int dot = std::max(1, s / 2);
    for (int y = 0; y < c.h; y += step)
    {
        const int xOff = ((y / step) % 2) * (step / 2);
        for (int x = xOff; x < c.w; x += step)
            c.FillBlend(x, y, dot, dot, 0x0BFFFFFF);
    }

    // Large, whisper-quiet geometric ring watermark anchored in the lower-right corner
    c.DrawGeometricWatermark(c.w - 36 * s, c.h - 24 * s, 92 * s, 0x0C000000u | accentRgb);
}

inline uint64_t MixHash64(uint64_t h, uint64_t v)
{
    h ^= v + 0x9e3779b97f4a7c15ULL + (h << 6) + (h >> 2);
    return h;
}

inline uint64_t HashString64(const std::string& str)
{
    uint64_t h = 14695981039346656037ULL;
    for (unsigned char ch : str) { h ^= ch; h *= 1099511628211ULL; }
    return h;
}

inline uint64_t GameVisualHash(const Game& g)
{
    uint64_t h = HashString64(g.rom);
    h = MixHash64(h, HashString64(g.name));
    h = MixHash64(h, HashString64(g.code));
    h = MixHash64(h, (uint64_t)g.platform | ((uint64_t)g.hasSave << 8) |
                     ((uint64_t)g.hasIcon << 9) | ((uint64_t)g.comingSoon << 10));
    if (g.hasIcon)
    {
        h = MixHash64(h, ((uint64_t)g.icon[0] << 32) | g.icon[1023]);
        h = MixHash64(h, g.icon[528]);
    }
    if (!g.art.empty())
    {
        h = MixHash64(h, g.art.size());
        h = MixHash64(h, ((uint64_t)g.art.front() << 32) | g.art[g.art.size() / 2]);
        h = MixHash64(h, g.art.back());
    }
    return h;
}

inline void FillBackdropCached(Canvas& c, int s, uint32_t bgTop, uint32_t bgBot, uint32_t spotAccent, Background* background)
{
    struct BackdropCache
    {
        int w = 0, h = 0, s = 0;
        uint32_t bgTop = 0, bgBot = 0, spotAccent = 0;
        Background* bgPtr = nullptr;
        uint64_t bgGen = 0;
        size_t bgSize = 0;
        std::vector<uint32_t> px;
    };
    static BackdropCache cache;
    const uint64_t gen = background ? background->gen : 0;
    const size_t bgSz = background ? background->px.size() : 0;
    if (cache.w != c.w || cache.h != c.h || cache.s != s || cache.bgTop != bgTop || cache.bgBot != bgBot ||
        cache.spotAccent != spotAccent || cache.bgPtr != background || cache.bgGen != gen || cache.bgSize != bgSz ||
        cache.px.size() != (size_t)c.w * c.h)
    {
        Canvas tmp;
        tmp.Resize(c.w, c.h);
        tmp.FillGradV(0, 0, c.w, c.h, bgTop, bgBot, 0);
        DrawDsMesh(tmp, s, spotAccent);
        if (background)
            if (const uint32_t* bgPx = background->Fitted(c.w, c.h))
                std::copy(bgPx, bgPx + (size_t)c.w * c.h, tmp.px.begin());
        cache.w = c.w; cache.h = c.h; cache.s = s;
        cache.bgTop = bgTop; cache.bgBot = bgBot; cache.spotAccent = spotAccent;
        cache.bgPtr = background; cache.bgGen = gen; cache.bgSize = bgSz;
        cache.px.swap(tmp.px);
    }
    std::copy_n(cache.px.data(), (size_t)c.w * c.h, c.px.data());
    c.x0d = 0; c.y0d = 0; c.x1d = c.w; c.y1d = c.h;
}

// Draw Nintendo 3DS / Wii U animated corner selection brackets around a focused tile
inline void Draw3dsCornerBrackets(Canvas& c, int x, int y, int w, int h, int s, uint32_t col)
{
    const int len = 7 * s;
    const int thk = std::max(2, s + 1);
    // Top-left
    c.Fill(x, y, len, thk, col);
    c.Fill(x, y, thk, len, col);
    // Top-right
    c.Fill(x + w - len, y, len, thk, col);
    c.Fill(x + w - thk, y, thk, len, col);
    // Bottom-left
    c.Fill(x, y + h - thk, len, thk, col);
    c.Fill(x, y + h - len, thk, len, col);
    // Bottom-right
    c.Fill(x + w - len, y + h - thk, len, thk, col);
    c.Fill(x + w - thk, y + h - len, thk, len, col);
}

// Draw a physical Nintendo DS / GBA / 3DS Game Cartridge with printed sticker frame around the 32x32 ROM icon
inline void DrawPhysicalCartridge(Canvas& c, int cx, int cy, int cw, int ch, int platform, const uint32_t* icon32,
                                  const std::string& code, const std::string& name, int s, int iconScale)
{
    const bool isGba = (platform == GBA);
    const bool isGb = (platform == GB);
    const int rad = std::max(3, 3 * s);

    // Drop shadow behind cartridge body
    c.ShadowRound(cx, cy, cw, ch, rad, s, 85);

    // Molded cartridge shell (Neutral graphite charcoal for DS, Violet-charcoal for GBA, Emerald-charcoal for GB/GBC)
    const uint32_t shellTop = isGba ? 0xFF2B2738 : isGb ? 0xFF21322E : 0xFF2C2C35;
    const uint32_t shellBot = isGba ? 0xFF1A1724 : isGb ? 0xFF14211D : 0xFF1A1A20;
    const uint32_t shellBorder = isGba ? 0xFF4F4668 : isGb ? 0xFF3E6C5B : 0xFF474754;
    c.FillGradV(cx, cy, cw, ch, shellTop, shellBot, rad);
    c.OutlineRound(cx, cy, cw, ch, rad, 1, shellBorder);

    // Top-left / top-right cartridge bevel notch & side grip ribs
    c.Fill(cx + 3 * s, cy + s, cw - 6 * s, std::max(1, s), 0x24FFFFFF);
    c.Fill(cx + s, cy + 5 * s, std::max(1, s), ch - 10 * s, 0x22000000);
    c.Fill(cx + cw - 2 * s, cy + 5 * s, std::max(1, s), ch - 10 * s, 0x22000000);

    // Gold PCB contact teeth peeking at bottom center of cartridge
    const int pinsW = cw / 2;
    const int pinsX = cx + (cw - pinsW) / 2;
    const int pinsH = std::max(2, 2 * s);
    c.Fill(pinsX, cy + ch - pinsH - s, pinsW, pinsH, 0xFF101015);
    for (int px = pinsX + s; px < pinsX + pinsW - s; px += 2 * s)
        c.Fill(px, cy + ch - pinsH - s, std::max(1, s), pinsH, 0xFFD4AF37);

    // Inner Recessed Cartridge Sticker Label
    const int padX = 4 * s;
    const int padTop = 3 * s;
    const int padBot = 5 * s;
    const int stX = cx + padX;
    const int stY = cy + padTop;
    const int stW = cw - padX * 2;
    const int stH = ch - padTop - padBot;
    const int stRad = std::max(2, 2 * s);

    c.FillGradV(stX, stY, stW, stH, 0xFF1C1C24, 0xFF121218, stRad);
    c.OutlineRound(stX, stY, stW, stH, stRad, 1, 0xFF444452);

    // Subtle console colour strip across the top of the sticker
    const int hdrH = std::max(6, 5 * s);
    const uint32_t hdrCol = isGba ? 0xFF534775u : platform == GB ? 0xFF266E56u : 0xFF343440u;
    c.FillRound(stX + s, stY + s, stW - 2 * s, hdrH, std::max(1, stRad - 1), hdrCol);
    const char* hdrText = isGba ? "GBA" : platform == GB ? "GB / GBC" : "DUAL SCREEN";
    const int hdrFontH = std::max(10, 3 * s + 1);
    const int htw = ModernTextWidth(hdrText, hdrFontH);
    if (htw < stW - 2 * s)
        ModernText(c, stX + (stW - htw) / 2, stY + s + (hdrH - hdrFontH) / 2, hdrText, hdrFontH, 0xFFFFFFFF);

    // Deep graphite recess behind the 32x32 ROM artwork
    const int artX = stX + s;
    const int artY = stY + s + hdrH;
    const int artW = stW - 2 * s;
    const int artH = stH - 2 * s - hdrH;
    c.Fill(artX, artY, artW, artH, 0xFF0E0E12);

    const int iconSz = 32 * iconScale;
    const int ix = artX + (artW - iconSz) / 2;
    const int iy = artY + (artH - iconSz) / 2;

    if (icon32)
    {
        c.OutlineRound(ix - 1, iy - 1, iconSz + 2, iconSz + 2, 1, 1, 0xFF343440);
        for (int py = 0; py < 32; py++)
        {
            for (int px = 0; px < 32; px++)
            {
                const uint32_t p = icon32[py * 32 + px];
                if ((p >> 24) >= 0x40)
                    c.Fill(ix + px * iconScale, iy + py * iconScale, iconScale, iconScale, p | 0xFF000000u);
                else
                {
                    const uint32_t bg = ((px / 4 + py / 4) & 1) ? 0xFF18181F : 0xFF131319;
                    c.Fill(ix + px * iconScale, iy + py * iconScale, iconScale, iconScale, bg);
                }
            }
        }
    }
    else
    {
        std::string initials;
        for (char ch : name)
            if (isupper((unsigned char)ch) && initials.size() < 4) initials += ch;
        if (initials.empty() && !code.empty()) initials = code;
        const int is = 18 * s / 3;
        const int iw = ModernTextWidth(initials, is);
        ModernText(c, artX + (artW - iw) / 2, artY + (artH - is) / 2, initials, is, 0xFFCBD5E1, true);
    }
}

// Shorten a game title for compact card footers (e.g. "Pokémon Edición Negra" -> "Edición Negra")
inline std::string ShortCardTitle(const std::string& rawName)
{
    std::string nice = TitleCase(rawName);
    for (const char* pfx : { "Pokémon ", "Pokemon " })
    {
        const size_t n = strlen(pfx);
        if (nice.size() > n + 2 && !nice.compare(0, n, pfx))
        {
            nice = nice.substr(n);
            break;
        }
    }
    return nice;
}

// Renders the Nintendo 3DS / DSi / Wii U Upper Showcase Screen (3D Bevel Display + Cartridge Showcase + Launch Panel)
// Subtle game-specific accent colour so each Pokemon title feels distinctive on its card and banner.
inline uint32_t GameAccentTint(const std::string& name, int platform)
{
    std::string lo;
    lo.reserve(name.size());
    for (unsigned char ch : name) lo += (char)tolower(ch);
    if (lo.find("soulsilver") != std::string::npos || lo.find("plata") != std::string::npos || lo.find("argent") != std::string::npos) return 0xFFD4D4DC;
    if (lo.find("heartgold") != std::string::npos || lo.find("oro") != std::string::npos || lo.find("or ") != std::string::npos) return 0xFFD9A441;
    if (lo.find("platinum") != std::string::npos || lo.find("platino") != std::string::npos || lo.find("platine") != std::string::npos) return 0xFF64B5F6;
    if (lo.find("black") != std::string::npos || lo.find("negr") != std::string::npos || lo.find("noir") != std::string::npos || lo.find("schwarz") != std::string::npos) return 0xFF8C8C9A;
    if (lo.find("white") != std::string::npos || lo.find("blanc") != std::string::npos || lo.find("weiss") != std::string::npos) return 0xFFE4E4EC;
    if (lo.find("emerald") != std::string::npos || lo.find("esmeralda") != std::string::npos || lo.find("emeraude") != std::string::npos || lo.find("smaragd") != std::string::npos) return 0xFF4CA889;
    if (lo.find("firered") != std::string::npos || lo.find("rojo") != std::string::npos || lo.find("rouge") != std::string::npos || lo.find("feuerrot") != std::string::npos || lo.find("ruby") != std::string::npos) return 0xFFD16B6B;
    if (lo.find("leafgreen") != std::string::npos || lo.find("hoja") != std::string::npos || lo.find("vert") != std::string::npos || lo.find("blatt") != std::string::npos) return 0xFF5EAA7B;
    if (lo.find("diamond") != std::string::npos || lo.find("diamant") != std::string::npos) return 0xFF6EA8DE;
    if (lo.find("pearl") != std::string::npos || lo.find("perla") != std::string::npos || lo.find("perle") != std::string::npos) return 0xFFC78FB2;
    if (lo.find("yellow") != std::string::npos || lo.find("amarill") != std::string::npos || lo.find("jaune") != std::string::npos || lo.find("gelb") != std::string::npos) return 0xFFD9AE28;
    if (lo.find("crystal") != std::string::npos || lo.find("cristal") != std::string::npos || lo.find("kristall") != std::string::npos) return 0xFF4CA4D8;
    if (lo.find("gold") != std::string::npos) return 0xFFD4A02A;
    if (lo.find("silver") != std::string::npos) return 0xFFD4D4DC;
    if (lo.find("blue") != std::string::npos || lo.find("azul") != std::string::npos) return 0xFF3B74D4;
    if (lo.find("red") != std::string::npos) return 0xFFE53945;
    return platform == GBA ? 0xFF8C7DB5 : platform == GB ? 0xFF56A87C : 0xFFE53945;
}

inline void DrawRoundedCoverArt(Canvas& c, int artX, int artY, int artW, int artH, int artRad, const std::vector<uint32_t>& art)
{
    if (art.empty() || artW <= 0 || artH <= 0) return;
    c.FillRound(artX, artY, artW, artH, artRad, 0xFF0E0E12);
    for (int py = 0; py < artH; py++)
    {
        const int cy = artY + py;
        if (cy < 0 || cy >= c.h) continue;
        int ix0 = 0, ix1 = artW;
        Canvas::RoundedSpan(artW, artH, artRad, py, ix0, ix1);
        if (ix0 >= ix1) continue;
        const uint32_t* row = &art[(size_t)(py * Art / artH) * Art];
        for (int px = ix0; px < ix1; px++)
        {
            const int cx = artX + px;
            if (cx < 0 || cx >= c.w) continue;
            const uint32_t p = row[px * Art / artW];
            if ((p >> 24) >= 0x80) c.px[(size_t)cy * c.w + cx] = p | 0xFF000000u;
        }
    }
}

inline void DrawDsiTopBannerEqualizer(Canvas& c, int x, int y, int w, int h, int s, uint32_t platAccent, float t, const float* musicBands = nullptr)
{
    const int rightPanelW = 78 * s;
    const int rpx = x + w - rightPanelW - 4 * s;
    const int rpy = y + 4 * s;
    const int rph = h - 8 * s;
    const int barsCount = 9;
    const int barW = 2 * s, barGap = s;
    const int barsTotalW = barsCount * barW + (barsCount - 1) * barGap;
    const int barsX = rpx + (rightPanelW - barsTotalW) / 2;
    const int barsBaseY = rpy + rph / 2 + 2 * s;
    for (int b = 0; b < barsCount; b++)
    {
        const float wave = musicBands
            ? std::clamp(musicBands[b], 0.08f, 1.0f)
            : (0.42f + 0.55f * fabsf(sinf(t * 3.8f + b * 0.65f)));
        const int bh = std::max(2 * s, (int)(wave * (musicBands ? 9 : 7) * s));
        const uint32_t barCol = (musicBands && wave > 0.62f) ? MixArgb(platAccent, 0xFFFFFFFFu, 36, 100) : platAccent;
        c.FillRound(barsX + b * (barW + barGap), barsBaseY - bh, barW, bh, 1, barCol);
    }
}

inline void DrawDsiTopBannerImpl(Canvas& c, int x, int y, int w, int h, const Game& g, int s, uint32_t accent,
                                 int gameIdx, int totalGames, const float* musicBands, float t,
                                 bool drawStatic, bool drawCart, bool drawBars)
{
    const bool isGba = (g.platform == GBA);
    const bool isGb = (g.platform == GB);
    const uint32_t gameTint = GameAccentTint(g.name, g.platform);
    const uint32_t baseTheme = accent ? accent : (isGba ? 0xFF8C7DB5u : isGb ? 0xFF56A87Cu : 0xFFE53945u);
    const uint32_t platAccent = MixArgb(baseTheme, gameTint ? gameTint : baseTheme, 20, 100);

    const int artSz = h - 8 * s;
    const int artW = !g.art.empty() ? artSz : (artSz - 2 * s);
    const int artX = x + 6 * s;

    if (drawStatic)
    {
        // Clean frosted graphite Hero Card with subtle game-accent aura
        const int rad = std::max(4, 5 * s);
        const uint32_t glassTop = (MixArgb(0xFF1A1A21u, platAccent, 10, 100) & 0x00FFFFFFu) | 0xEE000000u;
        const uint32_t glassBot = (MixArgb(0xFF101015u, platAccent, 5, 100) & 0x00FFFFFFu) | 0xF2000000u;
        const uint32_t glassBd = MixArgb(0xFF30303Bu, platAccent, 24, 100);
        c.ShadowRound(x, y, w, h, rad, 2 * s, 90);
        c.GlowRound(x, y, w, h, rad, 2 * s, (platAccent & 0x00FFFFFFu) | 0x16000000u);
        c.FillGlass(x, y, w, h, rad, glassTop, glassBot, glassBd, 1);
        c.Fill(x + rad, y + 1, std::max(0, w - 2 * rad), 1, (platAccent & 0x00FFFFFFu) | 0x55000000u);

        // Subtle clipped concentric ring watermark behind the right side of the Hero Card
        c.DrawGeometricWatermark(x + w - 62 * s, y + h / 2 + 6 * s, 54 * s,
                                (platAccent & 0x00FFFFFFu) | 0x14000000u,
                                x + 2, y + 2, x + w - 2, y + h - 2);

        if (!g.art.empty())
        {
            const int artY = y + 4 * s;
            const int mRad = std::max(3, 4 * s);
            c.GlowRound(artX - s, artY - s, artW + 2 * s, artSz + 2 * s, 4 * s, 2 * s, (platAccent & 0x00FFFFFFu) | 0x1E000000u);
            c.ShadowRound(artX, artY, artW, artSz, mRad, s, 80);
            DrawRoundedCoverArt(c, artX, artY, artW, artSz, mRad, g.art);
            c.OutlineRound(artX, artY, artW, artSz, mRad, 1, (platAccent & 0x00FFFFFFu) | 0x66000000u);
        }

        // Center: Eyebrow ("NINTENDO DS · NTR-IPKE"), Bold Game Title, and 2 Borderless Frosted Pills
        const int contentX = artX + artW + 8 * s;
        const int rightPanelW = 78 * s;
        const int rpx = x + w - rightPanelW - 4 * s;
        const int maxTextW = std::max(40, rpx - contentX - 10 * s);

        std::string serial = (isGb ? "CGB-" : isGba ? "AGB-" : "NTR-")
                           + (isGba && g.code.rfind("GBA-", 0) == 0 ? g.code.substr(4) : g.code);
        for (char& ch : serial) ch = (char)toupper((unsigned char)ch);
        const std::string subName = isGba ? "GBA" : isGb ? "GB / GBC" : "DS";
        const std::string subHeader = g.code.empty() ? subName : (subName + "  ·  " + serial);
        const int subFontH = std::max(13, 4 * s + 2);

        std::string title = TitleCase(g.name);
        int titleH = std::max(26, 12 * s);
        while (titleH > 18 && ModernTextWidth(title, titleH) > maxTextW) --titleH;

        const int pillH = 11 * s;
        const int metaFontH = std::max(14, 5 * s);
        const int totalTextH = subFontH + 2 * s + titleH + 4 * s + pillH;
        const int startY = y + (h - totalTextH) / 2;

        ModernText(c, contentX, startY, subHeader, subFontH, MixArgb(0xFFE4E4ECu, platAccent, 48, 100), true);

        const int titleY = startY + subFontH + 2 * s;
        ModernText(c, contentX, titleY, title, titleH, 0xFFFFFFFF, true);

        int curX = contentX;
        const int pillY = titleY + titleH + 4 * s;
        auto drawFrostedPill = [&](const std::string& label, uint32_t bgCol, uint32_t textCol, bool greenDot = false) {
            const int tw = ModernTextWidth(label, metaFontH);
            const int dotExtra = greenDot ? (6 * s) : 0;
            const int pw = tw + dotExtra + 8 * s;
            if (curX + pw > rpx - 6 * s) return;
            c.FillRound(curX, pillY, pw, pillH, 3 * s, bgCol);
            int textX = curX + 4 * s;
            if (greenDot)
            {
                const int dsz = std::max(4, 2 * s);
                c.FillRound(curX + 4 * s, pillY + (pillH - dsz) / 2, dsz, dsz, dsz / 2, 0xFF4ADE80);
                textX += dotExtra;
            }
            ModernText(c, textX, pillY + (pillH - metaFontH) / 2, label, metaFontH, textCol);
            curX += pw + 4 * s;
        };

        const std::string modeTag = ToNiceTitle(UiLang::Tr(isGba ? "WIDESCREEN" : "WIDESCREEN 3D"));
        drawFrostedPill(modeTag, (platAccent & 0x00FFFFFFu) | 0x26000000u, MixArgb(0xFFE8E8F0u, platAccent, 26, 100));

        const std::string rawStatus = g.comingSoon ? UiLang::Tr("COMING SOON") : !g.known ? UiLang::Tr("NOT PLAYABLE") : g.hasSave ? UiLang::Tr("SAVE FOUND") : UiLang::Tr("NEW GAME");
        const std::string status = ToNiceTitle(rawStatus);
        const uint32_t statusFg = !g.known && !g.comingSoon ? 0xFFFCA5A5 : g.comingSoon ? 0xFFC4B5FD : g.hasSave ? 0xFF86EFAC : 0xFFFDE68A;
        const uint32_t statusBg = !g.known && !g.comingSoon ? 0x24EF4444 : g.comingSoon ? 0x248B5CF6 : g.hasSave ? 0x2234D399 : 0x24FBBF24;
        drawFrostedPill(status, statusBg, statusFg, g.known && !g.comingSoon && g.hasSave);

        // Subtle open vertical hairline dividing metadata from launch CTA column
        const int rpy = y + 4 * s;
        const int rph = h - 8 * s;
        c.FillBlend(rpx - 4 * s, y + 6 * s, 1, h - 12 * s, 0x20FFFFFF);

        if (totalGames > 0 && gameIdx >= 0)
        {
            char countBuf[32];
            snprintf(countBuf, sizeof(countBuf), "%02d / %02d", gameIdx + 1, totalGames);
            const std::string countStr = countBuf;
            const int countFontH = std::max(13, 4 * s + 2);
            const int cw = ModernTextWidth(countStr, countFontH);
            ModernText(c, rpx + (rightPanelW - cw) / 2, rpy + 2 * s, countStr, countFontH, 0xFF9898A4, true);
        }

        // Gradient Launch CTA Pill ("A  Jugar")
        const std::string playText = ToNiceTitle(UiLang::Tr("PLAY"));
        const int playFontH = std::max(16, 5 * s + 2);
        const int badgeW = c.ButtonBadgeWidth("A", s);
        const int playTextW = ModernTextWidth(playText, playFontH);
        const int playH = 13 * s;
        const int playW = std::min(rightPanelW - 4 * s, badgeW + 4 * s + playTextW + 12 * s);
        const int playX = rpx + (rightPanelW - playW) / 2;
        const int playY = rpy + rph - playH - 2 * s;
        const int playRad = std::max(3, 3 * s);
        const uint32_t ctaAccent = baseTheme;
        c.GlowRound(playX, playY, playW, playH, playRad, s, (ctaAccent & 0x00FFFFFFu) | 0x42000000u);
        c.FillGradV(playX, playY, playW, playH,
                    MixArgb(ctaAccent, 0xFFFFFFFFu, 14, 100),
                    MixArgb(ctaAccent, 0xFF141418u, 28, 100), playRad);
        c.OutlineRound(playX, playY, playW, playH, playRad, 1, MixArgb(ctaAccent, 0xFFFFFFFFu, 38, 100));
        const int innerW = badgeW + 4 * s + playTextW;
        const int innerX = playX + (playW - innerW) / 2;
        c.DrawButtonBadge(innerX, playY + (playH - 11 * s) / 2, "A", s, 0xFF141418u, 0xFFFFFFFFu, 0xDDFFFFFFu);
        ModernText(c, innerX + badgeW + 4 * s, playY + (playH - playFontH) / 2, playText, playFontH, 0xFFFFFFFFu, true);
    }

    if (drawCart && g.art.empty())
    {
        const int artY = y + 4 * s + (int)(1.5f * sinf(t * 3.0f));
        c.GlowRound(artX - s, artY - s, artW + 2 * s, artSz + 2 * s, 4 * s, 2 * s, (platAccent & 0x00FFFFFFu) | 0x1E000000u);
        DrawPhysicalCartridge(c, artX, artY, artW, artSz, g.platform, g.hasIcon ? g.icon : nullptr, g.code, g.name, s, 2);
    }

    if (drawBars)
        DrawDsiTopBannerEqualizer(c, x, y, w, h, s, platAccent, t, musicBands);
}

inline void DrawDsiTopBanner(Canvas& c, int x, int y, int w, int h, const Game& g, int s, uint32_t accent, int gameIdx = 0, int totalGames = 0, const float* musicBands = nullptr)
{
    DrawDsiTopBannerImpl(c, x, y, w, h, g, s, accent, gameIdx, totalGames, musicBands, AnimTime(), true, true, true);
}

// Renders a glossy Wii U / Nintendo 3DS Channel Plaza Tile with physical cartridge & title footer
inline void DrawCartridgeCase(Canvas& c, int x, int y, int tileW, int tileH, int platform, const uint32_t* icon32,
                              const std::string& code, const std::string& name, int s, bool hasSave = false, bool sel = false)
{
    const bool isGba = (platform == GBA);
    const uint32_t accent = GameAccentTint(name, platform);

    // Neutral graphite charcoal gradient across platforms so cards sit cleanly on dark surface
    const uint32_t baseTop = sel ? 0xFF1D1D24u : 0xFF16161Cu;
    const uint32_t baseBot = 0xFF0D0D11u;
    const uint32_t gradTop = MixArgb(baseTop, accent, sel ? 14 : 8, 100);
    const uint32_t gradBot = MixArgb(baseBot, accent, sel ? 5 : 2, 100);
    const int rad = std::max(4, 5 * s);
    c.FillGradV(x, y, tileW, tileH, gradTop, gradBot, rad);
    c.OutlineRound(x, y, tileW, tileH, rad, 1, sel ? MixArgb(0xFFE8E8F0u, accent, 44, 100) : MixArgb(0xFF2C2C36u, accent, 14, 100));

    // Top jewel hairline highlight
    c.Fill(x + rad, y + 1, std::max(0, tileW - 2 * rad), std::max(1, s / 2 + 1), (accent & 0x00FFFFFFu) | (sel ? 0xAA000000u : 0x48000000u));

    // Borderless frosted platform badge in top-left
    const char* badge = isGba ? "GBA" : platform == GB ? "GB/C" : "NDS";
    const uint32_t badgeBg = isGba ? 0x882A243Au : platform == GB ? 0x88193227u : 0x881A1A22u;
    const uint32_t badgeCol = isGba ? 0xFFE4DDFCu : 0xFFEAEAF2u;
    const int badgeH = 11 * s;
    const int badgeFontH = std::max(13, 5 * s);
    const int badgeW = ModernTextWidth(badge, badgeFontH) + 8 * s;
    const int bx = x + 5 * s, by = y + 5 * s;
    c.FillRound(bx, by, badgeW, badgeH, 3 * s, badgeBg);
    ModernText(c, bx + 4 * s, by + (badgeH - badgeFontH) / 2, badge, badgeFontH, badgeCol, true);

    // Save status LED in top-right corner when a save file exists
    if (hasSave)
    {
        const int dotR = std::max(3, 2 * s + 1);
        const int dx = x + tileW - 6 * s - dotR * 2;
        const int dy = by + (badgeH - dotR * 2) / 2;
        c.FillRound(dx - s, dy - s, (dotR + s) * 2, (dotR + s) * 2, dotR + s, 0x3834D399);
        c.FillRound(dx, dy, dotR * 2, dotR * 2, dotR, 0xFF4ADE80);
        const int spec = std::max(1, dotR / 2);
        c.FillRound(dx + spec, dy + spec, spec + 1, spec + 1, spec, 0xAAFFFFFF);
    }

    // Physical Cartridge Silhouette sized cleanly between the badge row and smooth gradient footer
    const int footerH = 26 * s;
    const int topClearY = by + badgeH + 3 * s;
    const int availCartW = std::max(40 * s, tileW - 14 * s);
    const int availCartH = std::max(40 * s, (y + tileH - footerH - 3 * s) - topClearY);
    int iconScale = 5;
    while (iconScale > 2 && (32 * iconScale + 12 * s > availCartW || 32 * iconScale + 18 * s > availCartH))
        --iconScale;
    const int iconSz = 32 * iconScale;
    const int cartW = iconSz + 12 * s;
    const int cartH = iconSz + 18 * s;
    const int cx = x + (tileW - cartW) / 2;
    const int cy = topClearY + std::max(0, (availCartH - cartH) / 2);

    const uint32_t glowCol = (accent & 0x00FFFFFFu) | (sel ? 0x2C000000u : 0x16000000u);
    c.GlowRound(cx - 2 * s, cy - 2 * s, cartW + 4 * s, cartH + 4 * s, 4 * s, 3 * s, glowCol);
    DrawPhysicalCartridge(c, cx, cy, cartW, cartH, platform, icon32, code, name, s, iconScale);

    // Smooth gradient frosted bottom scrim (no hard boxy divider) with title and serial
    const int fy = y + tileH - footerH;
    const int scrimFade = 10 * s;
    for (int row = 0; row < footerH + scrimFade - 2; row++)
    {
        const int py = fy - scrimFade + row;
        const uint32_t alpha = (row < scrimFade)
            ? (uint32_t)(row * 165 / std::max(1, scrimFade))
            : (uint32_t)(165 + (row - scrimFade) * 55 / std::max(1, footerH));
        c.FillBlend(x + 1, py, tileW - 2, 1, (std::min<uint32_t>(225, alpha) << 24) | 0x000A0A0Eu);
    }

    std::string cardTitle = ShortCardTitle(name);
    int nameFontH = std::max(18, (tileW >= 300 ? 9 : 8) * s);
    while (nameFontH > std::max(13, 5 * s) && ModernTextWidth(cardTitle, nameFontH) > tileW - 10 * s)
        --nameFontH;
    if (ModernTextWidth(cardTitle, nameFontH) > tileW - 10 * s)
    {
        while (cardTitle.size() > 4 && ModernTextWidth(cardTitle + "...", nameFontH) > tileW - 10 * s)
        {
            while (!cardTitle.empty() && ((unsigned char)cardTitle.back() & 0xC0) == 0x80) cardTitle.pop_back();
            if (!cardTitle.empty()) cardTitle.pop_back();
        }
        cardTitle += "...";
    }
    const int nw = ModernTextWidth(cardTitle, nameFontH);
    ModernText(c, x + (tileW - nw) / 2, fy + 3 * s, cardTitle, nameFontH, sel ? 0xFFFFFFFF : 0xFFE6E6EE, true);

    std::string serial = (platform == GB ? "CGB-" : isGba ? "AGB-" : "NTR-") +
                         (isGba && code.rfind("GBA-", 0) == 0 ? code.substr(4) : code);
    for (char& ch : serial) ch = (char)toupper((unsigned char)ch);
    const int serH = std::max(12, 4 * s + 1);
    if (ModernTextWidth(serial, serH) > tileW - 10 * s)
    {
        while (serial.size() > 6 && ModernTextWidth(serial + "...", serH) > tileW - 10 * s)
            serial.pop_back();
        serial += "...";
    }
    const int swidth = ModernTextWidth(serial, serH);
    ModernText(c, x + (tileW - swidth) / 2, fy + 3 * s + nameFontH + s, serial, serH, sel ? MixArgb(0xFFEAEAF0u, accent, 45, 100) : 0xFF8A8A96);
}

// Where the list's parts go on a canvas: the unified top bar (on wide screens) or header + tabs,
// the Poké-Modern hero showcase card, and the centered horizontal cover carousel below.
struct Grid
{
    int w = 0, h = 0;
    int s = 1;
    int bandH = 0;                    // Top header bar height
    int tabsY = 0, tabsH = 0;         // Category tabs bar
    int bannerY = 0, bannerH = 0;     // Upper Hero Showcase Card
    int carouselY = 0;                // Lower Cover Carousel Y
    int tile = 0;                     // Card width (dynamically scaled in MakeView)
    int tileH = 0;                    // Card height (dynamically scaled in MakeView)
    int colGap = 0;                   // Gap between cards
    int labelH = 0;                   // Height reserved below card
    int dockH = 0;                    // Bottom controller dock height
    int top = 0, bottom = 0;
};
inline bool InlineHeaderTabs(const Canvas& c)
{
    return c.w >= 1180 && c.w > c.h;
}
inline int HeaderHeight(const Canvas& c, int s)
{
    return (c.h > c.w) ? 43 * s : (InlineHeaderTabs(c) ? 18 * s : 16 * s);
}
inline int TabStep(const Canvas& c, int s)
{
    return InlineHeaderTabs(c) ? std::max(36 * s, 96) : (22 * 6 * s / 3);
}
inline Grid Layout(const Canvas& c)
{
    Grid g;
    g.w = c.w;
    g.h = c.h;
    g.s = std::max(1, std::min(c.w, c.h) / 240); // 3 at 720 lines
    g.colGap = 9 * g.s;
    g.labelH = 8 * g.s;
    g.bandH = HeaderHeight(c, g.s);
    if (InlineHeaderTabs(c))
    {
        g.tabsY = 3 * g.s;
        g.tabsH = 12 * g.s;
        g.bannerY = g.bandH + 6 * g.s;
        g.bannerH = 46 * g.s;
    }
    else
    {
        g.tabsY = g.bandH + 2 * g.s;
        g.tabsH = 15 * g.s;
        g.bannerY = g.tabsY + g.tabsH + 3 * g.s;
        g.bannerH = 44 * g.s;
    }
    g.dockH = 20 * g.s;
    g.bottom = c.h - g.dockH;
    g.tile = 84 * g.s;
    g.tileH = 100 * g.s;
    const int stageTop = g.bannerY + g.bannerH + 3 * g.s;
    const int stageH = g.bottom - stageTop - g.labelH;
    g.carouselY = stageTop + std::max(0, (stageH - g.tileH) / 2);
    g.top = g.carouselY;
    return g;
}

// What one tab shows: the horizontal carousel spots of games belonging to this tab.
struct View
{
    struct Spot { int game, x, y, section; };
    struct Head { int platform, y; bool empty; };
    Grid g;
    int tab = 0;
    std::vector<Spot> spots;
    std::vector<Head> heads;
    int width = 0;
    int height = 0;
    int SpotOf(int game) const
    {
        for (size_t k = 0; k < spots.size(); k++)
            if (spots[k].game == game) return (int)k;
        return -1;
    }
};
inline View MakeView(const Canvas& c, const std::vector<Game>& games, int tab)
{
    View v;
    v.g = Layout(c);
    v.tab = tab;
    Grid& g = v.g;
    std::vector<int> mine;
    for (size_t i = 0; i < games.size(); i++)
        if (InTab(games[i].platform, tab))
            mine.push_back((int)i);

    if (mine.empty())
    {
        v.heads.push_back({ tab <= 0 ? DS : tab - 1, g.carouselY, true });
        v.width = 0;
        v.height = 0;
        return v;
    }

    // Dynamically scale card dimensions so 1-4 games expand to fill the 1280x720 Wii U / 3DS stage!
    const int s = g.s;
    const int stageTop = g.bannerY + g.bannerH + 4 * s;
    const int availH = std::max(60 * s, g.bottom - stageTop - g.labelH - 4 * s);
    const int availW = c.w - 44 * s;
    const int n = (int)mine.size();

    if (n <= 3)
    {
        g.colGap = 12 * s; // 36px at 720p
        g.tile = std::min(116 * s, (availW - (n - 1) * g.colGap) / std::max(1, n)); // 348px at 720p
        g.tileH = std::min(108 * s, availH);                                         // 324px at 720p
    }
    else if (n == 4)
    {
        g.colGap = 8 * s;  // 24px at 720p
        g.tile = (availW - 3 * g.colGap) / 4;                                        // ~268px at 720p
        g.tileH = std::min(104 * s, availH);                                         // 312px at 720p
    }
    else
    {
        g.colGap = 8 * s;
        g.tile = 84 * s;                                                             // 252px at 720p
        g.tileH = std::min(100 * s, availH);                                         // 300px at 720p
    }
    g.carouselY = stageTop + std::max(0, (g.bottom - stageTop - g.labelH - g.tileH) / 2);
    g.top = g.carouselY;

    const int totalW = n * g.tile + (n - 1) * g.colGap;
    const int startX = (totalW <= c.w - 36 * s) ? (c.w - totalW) / 2 : 22 * s;

    for (size_t k = 0; k < mine.size(); k++)
    {
        const int x = startX + (int)k * (g.tile + g.colGap);
        v.spots.push_back({ mine[k], x, g.carouselY, games[mine[k]].platform });
    }
    v.width = totalW;
    v.height = g.tileH + g.labelH;
    return v;
}

// Maximum horizontal carousel scroll offset for a view.
inline int MaxScroll(const View& v)
{
    if (v.spots.empty()) return 0;
    const Grid& g = v.g;
    const int screenW = g.w > 0 ? g.w : 1280;
    if (v.width <= screenW - 48 * g.s) return 0;
    return std::max(0, v.spots.back().x + g.tile - screenW + 24 * g.s);
}

// Keeps the chosen game in view by centering it horizontally in the carousel.
inline void FollowSelection(const View& v, int selected, int& scroll, bool follow = true)
{
    if (v.spots.empty()) { scroll = 0; return; }
    const Grid& g = v.g;
    const int screenW = g.w > 0 ? g.w : 1280;
    const int maxScroll = MaxScroll(v);
    if (maxScroll == 0)
    {
        const int diff = 0 - scroll;
        if (std::abs(diff) <= 2) scroll = 0;
        else scroll += diff / 3;
        return;
    }
    const int k = follow ? v.SpotOf(selected) : -1;
    if (k >= 0)
    {
        const int cardCenterX = v.spots[k].x + g.tile / 2;
        int targetScroll = cardCenterX - screenW / 2;
        targetScroll = std::max(0, std::min(targetScroll, maxScroll));
        const int diff = targetScroll - scroll;
        if (std::abs(diff) <= 2) scroll = targetScroll;
        else scroll += diff / 3;
    }
}

// The game whose card in the horizontal carousel is at x, y on the canvas, or -1.
inline int TileAt(const View& v, int scroll, int x, int y)
{
    const Grid& g = v.g;
    if (y < g.carouselY || y >= g.carouselY + g.tileH + g.labelH) return -1;
    for (const View::Spot& sp : v.spots)
    {
        const int tx = sp.x - scroll;
        if (x >= tx && x < tx + g.tile) return sp.game;
    }
    return -1;
}

// Where the tabs are drawn and which one is at x, y, or -1.
inline int TabX(const Canvas& c, const Grid& g, int t)
{
    const int step = TabStep(c, g.s);
    return c.w / 2 + (t * 2 - (TABS - 1)) * step / 2;
}
inline int TabAt(const Canvas& c, int x, int y)
{
    const Grid g = Layout(c);
    if (y < g.tabsY - 3 * g.s || y >= g.tabsY + g.tabsH + 3 * g.s) return -1;
    const int step = TabStep(c, g.s);
    for (int t = 0; t < TABS; t++)
        if (std::abs(x - TabX(c, g, t)) < step / 2) return t;
    return -1;
}

inline bool SettingsPillRect(const Canvas& c, int& px, int& py, int& pw, int& ph)
{
    const Grid g = Layout(c);
    const int s = g.s;
    if (c.w < 640) return false;
    const int bandH = g.bandH;
    const std::string label = "Y: " + ToNiceTitle(UiLang::Tr("SETTINGS"));
    const int fontH = std::max(12, 5 * s - 1);
    pw = ModernTextWidth(label, fontH) + 10 * s;
    ph = 11 * s;
    const int reservedRight = 68 * s;
    px = c.w - reservedRight - pw - 10 * s;
    py = (bandH - ph) / 2;
    if (InlineHeaderTabs(c))
    {
        const int segRight = c.w / 2 + (TABS * TabStep(c, s) + 8 * s) / 2 + 16 * s;
        return px > segRight;
    }
    return px >= c.w / 2 - 40 * s;
}

inline bool TapInSettingsPill(const Canvas& c, int x, int y)
{
    int px = 0, py = 0, pw = 0, ph = 0;
    if (!SettingsPillRect(c, px, py, pw, ph)) return false;
    const int s = Layout(c).s;
    return x >= px - 4 * s && x < px + pw + 4 * s && y >= py - 3 * s && y < py + ph + 3 * s;
}

inline bool TapInBannerPlay(const Canvas& c, int x, int y)
{
    const Grid g = Layout(c);
    if (g.bannerH <= 0) return false;
    const int s = g.s;
    const int bx = 24 * s, bw = c.w - 48 * s;
    const int rightPanelW = 78 * s;
    const int rpx = bx + bw - rightPanelW - 4 * s;
    const int rpy = g.bannerY + 4 * s;
    const int rph = g.bannerH - 8 * s;
    return x >= rpx && x < rpx + rightPanelW && y >= rpy && y < rpy + rph;
}

inline int CarouselArrowAt(const Canvas& c, const View& v, int scroll, int x, int y)
{
    const int s = v.g.s;
    const int arrW = 13 * s, arrH = 22 * s;
    const int arrY = v.g.carouselY + (v.g.tileH - arrH) / 2;
    if (y < arrY - 6 * s || y >= arrY + arrH + 6 * s) return 0;
    if (scroll > 0 && x >= 2 * s && x < 22 * s + arrW) return -1;
    if (scroll + c.w < v.width + 24 * s && x >= c.w - arrW - 22 * s && x < c.w - 2 * s) return 1;
    return 0;
}

inline bool SettingsBackPillRect(const Canvas& c, int& px, int& py, int& pw, int& ph)
{
    if (c.w < 640) return false;
    const int s = std::max(1, std::min(c.w, c.h) / 240);
    const int bandH = (c.h > c.w ? 43 : 22) * s;
    const std::string label = "B: " + ToNiceTitle(UiLang::Tr("BACK"));
    const int fontH = std::max(13, 5 * s);
    pw = ModernTextWidth(label, fontH) + 10 * s;
    ph = 12 * s;
    px = 27 * s;
    py = (bandH - ph) / 2;
    return true;
}

inline bool TapInSettingsBack(const Canvas& c, int x, int y)
{
    int px = 0, py = 0, pw = 0, ph = 0;
    if (!SettingsBackPillRect(c, px, py, pw, ph)) return false;
    const int s = std::max(1, std::min(c.w, c.h) / 240);
    return x >= px - 4 * s && x < px + pw + 6 * s && y >= py - 4 * s && y < py + ph + 4 * s;
}

// Step in carousel: Left (1) and Right (2) traverse the games in the carousel;
// Up (3) jumps seamlessly up to the category tabs bar; Down (4) stays on card.
inline int Step(const View& v, int selected, int dir)
{
    const int k = v.SpotOf(selected);
    if (k < 0) return v.spots.empty() ? -1 : v.spots[0].game;
    if (dir == 1) return k > 0 ? v.spots[k - 1].game : selected;
    if (dir == 2) return k + 1 < (int)v.spots.size() ? v.spots[k + 1].game : selected;
    if (dir == 3) return -1; // up to category tabs!
    return selected;
}

// A tab's own first game (when the one chosen is not in it), or -1 when it has none.
inline int FirstIn(const View& v) { return v.spots.empty() ? -1 : v.spots[0].game; }

// The list, drawn over the whole canvas (1280x720 on the Switch): the title band, the tabs, then
// the tab's games as tiles, each the game's picture (or its DS icon, enlarged) with its name and
// whether it has a save, under each console's heading on ALL. selected: -1 for none. scroll is
// kept so the chosen game is in view (follow false: as it is, a finger having scrolled the list).
// hint: the line along the bottom (the Switch's buttons when empty). onTabs: the tabs are chosen
// (up from the first row of games; left and right then change the tab), the shown one framed.
inline void Draw(Canvas& c, const std::vector<Game>& games, int tab, int selected, int& scroll, const std::string& note,
                 const std::string& hintText = std::string(), const Theme& th = Theme(), bool follow = true, bool onTabs = false,
                 const float* musicBands = nullptr)
{
    const View v = MakeView(c, games, tab);
    const Grid& grid = v.g;
    const int s = grid.s;
    const bool hasSelected = !games.empty() && selected >= 0 && selected < (int)games.size();
    const uint32_t heroAccent = hasSelected ? GameAccentTint(games[selected].name, games[selected].platform) : th.frame;
    // Keep the chosen theme dominant (85% frame, 15% game tint) so active accents stay vivid and cohesive.
    const uint32_t spotAccent = !hasSelected ? th.frame : MixArgb(th.frame, heroAccent, 15, 100);
    const uint32_t bgTop = (th.bg == 0xFF0D0D11) ? 0xFF131318 : th.bg;
    const uint32_t bgBot = 0xFF09090C;

    const int bandH = grid.bandH;
    const int tabStep = TabStep(c, s);
    const int segW = TABS * tabStep + 8 * s;
    const int segX = (c.w - segW) / 2;
    const int segY = grid.tabsY - s;
    const int segH = grid.tabsH + 2 * s;
    const int dockH = 18 * s;
    const uint64_t bgGen = th.background ? th.background->gen : 0;
    const size_t bgSize = th.background ? th.background->px.size() : 0;
    const uint64_t hintHash = note.empty() ? HashString64(hintText) : 0;

    // Cache the static chrome layer (backdrop, top header, tabs shell, and static dock bar).
    struct ChromeCache
    {
        int w = 0, h = 0, s = 0, lang = -1;
        uint32_t bgTop = 0, bgBot = 0, spotAccent = 0, frame = 0, title = 0, hint = 0;
        const Background* bgPtr = nullptr;
        uint64_t bgGen = 0, hintHash = 0;
        size_t bgSize = 0;
        bool noteEmpty = true;
        std::vector<uint32_t> px;
    };
    static ChromeCache chrome;
    if (chrome.w != c.w || chrome.h != c.h || chrome.s != s || chrome.lang != UiLang::lang ||
        chrome.bgTop != bgTop || chrome.bgBot != bgBot || chrome.spotAccent != spotAccent ||
        chrome.frame != th.frame || chrome.title != th.title || chrome.hint != th.hint ||
        chrome.bgPtr != th.background || chrome.bgGen != bgGen || chrome.bgSize != bgSize ||
        chrome.noteEmpty != note.empty() || chrome.hintHash != hintHash || chrome.px.size() != (size_t)c.w * c.h)
    {
        Canvas cc;
        cc.Resize(c.w, c.h);
        FillBackdropCached(cc, s, bgTop, bgBot, spotAccent, th.background);

        // Unified Poké-Modern graphite top bar with vector logo, settings pill & tabs container
        cc.FillGradV(0, 0, cc.w, bandH, 0xFF17171D, 0xFF101015, 0);
        cc.FillBlend(0, bandH, cc.w, std::max(1, s / 2), (spotAccent & 0x00FFFFFFu) | 0x45000000u);
        cc.FillBlend(0, bandH + 1, cc.w, 2 * s, 0x3A000000);

        const int logoH = 9 * s, logoW = 11 * s;
        DrawDsLogo(cc, 12 * s, (bandH - logoH) / 2, s, spotAccent);
        const std::string title = "NoSplitNX";
        const int topFontH = std::max(20, 8 * s);
        const int titleX = 12 * s + logoW + 5 * s;
        cc.ModernText(titleX, (bandH - topFontH) / 2, title, topFontH, th.title, true);
        const int titleW = cc.ModernTextWidth(title, topFontH);

        {
            int sx = 0, sy = 0, sw = 0, sh = 0;
            if (SettingsPillRect(cc, sx, sy, sw, sh) && sx > titleX + titleW + 8 * s)
            {
                const std::string settLabel = "Y: " + ToNiceTitle(UiLang::Tr("SETTINGS"));
                const int settFontH = std::max(12, 5 * s - 1);
                cc.FillGlass(sx, sy, sw, sh, 3 * s, 0xCC22222B, 0xCC16161D, 0xFF383844, 1);
                cc.ModernText(sx + 5 * s, sy + (sh - settFontH) / 2, settLabel, settFontH, 0xFFE8E8F0, true);
            }
        }

        cc.FillGlass(segX, segY, segW, segH, std::max(3, 4 * s), 0x9015151B, 0x900E0E12, 0x24FFFFFF, 1);
        const int badgeH = 12 * s;
        cc.DrawButtonBadge(segX - cc.ButtonBadgeWidth("L", s) - 5 * s, segY + (segH - badgeH) / 2, "L", s, 0xFF23232C, 0xFFE8E8F0, 0xFF3D3D4A);
        cc.DrawButtonBadge(segX + segW + 5 * s, segY + (segH - badgeH) / 2, "R", s, 0xFF23232C, 0xFFE8E8F0, 0xFF3D3D4A);

        cc.FillGlass(0, cc.h - dockH, cc.w, dockH, 0, 0xEE131319, 0xF40A0A0E, 0x22FFFFFF, 1);
        cc.FillBlend(0, cc.h - dockH, cc.w, 1, (spotAccent & 0x00FFFFFFu) | 0x60000000u);

        if (note.empty())
        {
            struct DockItem { const char* badge; const char* label; };
            static const DockItem items[] = {
                { "A", "PLAY" }, { "Y", "SETTINGS" }, { "X", "RANDOM" }, { "L/R", "TABS" }, { "+", "QUIT" }
            };
            const int itemCount = 5;
            const int bh = 12 * s;
            const int dockFontH = std::max(16, 5 * s + 2);
            int totalW = 0;
            int widths[itemCount];
            for (int i = 0; i < itemCount; i++)
            {
                const std::string trLabel = ToNiceTitle(UiLang::Tr(items[i].label));
                const int bw = cc.ButtonBadgeWidth(items[i].badge, s);
                widths[i] = bw + ModernTextWidth(trLabel, dockFontH) + 6 * s;
                totalW += widths[i];
            }
            const int itemGap = 14 * s;
            totalW += (itemCount - 1) * itemGap;

            if (totalW <= cc.w - 16 * s)
            {
                int dx = (cc.w - totalW) / 2;
                const int by = cc.h - dockH + (dockH - bh) / 2;
                for (int i = 0; i < itemCount; i++)
                {
                    const std::string trLabel = ToNiceTitle(UiLang::Tr(items[i].label));
                    const int bw = cc.ButtonBadgeWidth(items[i].badge, s);
                    cc.DrawButtonBadge(dx, by, items[i].badge, s, 0xFF24242D, 0xFFFFFFFF, 0xFF3E3E4B);
                    ModernText(cc, dx + bw + 5 * s, by + (bh - dockFontH) / 2, trLabel, dockFontH, 0xFFDCDCE4, true);
                    dx += widths[i] + itemGap;
                }
            }
            else
            {
                const std::string fallbackHint = "A: " + ToNiceTitle(UiLang::Tr("PLAY"))
                    + "   Y: " + ToNiceTitle(UiLang::Tr("SETTINGS"))
                    + "   X: " + ToNiceTitle(UiLang::Tr("RANDOM"))
                    + "   L / R: " + ToNiceTitle(UiLang::Tr("TABS"))
                    + "   +: " + ToNiceTitle(UiLang::Tr("QUIT"));
                const std::string hint = !hintText.empty() ? ToNiceSentence(UiLang::Tr(hintText)) : fallbackHint;
                int hintH = 13;
                while (hintH > 9 && ModernTextWidth(hint, hintH) > cc.w - 16 * s) --hintH;
                ModernText(cc, (cc.w - ModernTextWidth(hint, hintH)) / 2, cc.h - 13 * s, hint, hintH, th.hint);
            }
        }

        chrome.w = c.w; chrome.h = c.h; chrome.s = s; chrome.lang = UiLang::lang;
        chrome.bgTop = bgTop; chrome.bgBot = bgBot; chrome.spotAccent = spotAccent;
        chrome.frame = th.frame; chrome.title = th.title; chrome.hint = th.hint;
        chrome.bgPtr = th.background; chrome.bgGen = bgGen; chrome.bgSize = bgSize;
        chrome.noteEmpty = note.empty(); chrome.hintHash = hintHash;
        chrome.px.swap(cc.px);
    }

    std::copy_n(chrome.px.data(), (size_t)c.w * c.h, c.px.data());
    c.x0d = 0; c.y0d = 0; c.x1d = c.w; c.y1d = c.h;

    // Right: Frameless dark-glass Date, Time & 3-bar battery capsule
    int yr = 0, mo = 0, dy = 0, hr = 0, mn = 0, sc = 0;
    bool haveTime = false;
#ifdef __SWITCH__
    haveTime = SwitchPlatform::LocalTime(yr, mo, dy, hr, mn, sc);
#else
    time_t raw = time(nullptr);
    if (tm* lt = localtime(&raw))
    {
        yr = lt->tm_year + 1900; mo = lt->tm_mon + 1; dy = lt->tm_mday;
        hr = lt->tm_hour; mn = lt->tm_min; sc = lt->tm_sec;
        haveTime = true;
    }
#endif
    (void)yr; (void)sc;
    const float t = AnimTime();
    const float pulse = 0.5f + 0.5f * sinf(t * 3.5f);
    const int floatY = (int)(2.5f * sinf(t * 2.8f));

    if (haveTime)
    {
        char dateBuf[16], timeBuf[16];
        snprintf(dateBuf, sizeof(dateBuf), "%02d/%02d", mo, dy);
        snprintf(timeBuf, sizeof(timeBuf), "%02d:%02d", hr, mn);
        const std::string dateStr = dateBuf;
        const std::string timeStr = timeBuf;
        const int dateFontH = std::max(10, 4 * s);
        const int timeFontH = std::max(12, 5 * s - 1);
        const int dateW = ModernTextWidth(dateStr, dateFontH);
        const int timeW = ModernTextWidth(timeStr, timeFontH);
        const int clockH = 11 * s;
        const int clockW = dateW + timeW + 30 * s;
        const int clockX = c.w - clockW - 10 * s;
        const int clockY = (bandH - clockH) / 2;
        c.FillRound(clockX, clockY, clockW, clockH, 3 * s, 0x80181820);
        c.OutlineRound(clockX, clockY, clockW, clockH, 3 * s, 1, 0x28FFFFFF);
        ModernText(c, clockX + 4 * s, clockY + (clockH - dateFontH) / 2, dateStr, dateFontH, 0xFF9898A4);
        c.FillBlend(clockX + 7 * s + dateW, clockY + 3 * s, 1, clockH - 6 * s, 0x26FFFFFF);
        ModernText(c, clockX + 10 * s + dateW, clockY + (clockH - timeFontH) / 2, timeStr, timeFontH, th.title, true);
        DrawDsBattery(c, clockX + clockW - 17 * s, clockY + (clockH - 8 * s) / 2, s, 3);
    }

    // Hero Showcase Card (static backdrop+artwork+metadata cached per selected game)
    if (grid.bannerH > 0 && hasSelected)
    {
        const int spotIdx = v.SpotOf(selected);
        const int hx = 24 * s, hy = grid.bannerY, hw = c.w - 48 * s, hh = grid.bannerH;
        const Game& hg = games[selected];
        const uint64_t hgHash = GameVisualHash(hg);
        const int pad = 2 * s + 1;
        const int rx0 = std::max(0, hx - pad), ry0 = std::max(0, hy - pad);
        const int rx1 = std::min(c.w, hx + hw + pad), ry1 = std::min(c.h, hy + hh + pad);
        const int rw = rx1 - rx0, rh = ry1 - ry0;

        struct HeroCache
        {
            int w = 0, h = 0, s = 0, lang = -1, hx = 0, hy = 0, hw = 0, hh = 0, spotIdx = -1, total = -1;
            uint32_t spotAccent = 0, bgTop = 0, bgBot = 0, frame = 0;
            const Background* bgPtr = nullptr;
            uint64_t bgGen = 0, gHash = 0;
            size_t bgSize = 0;
            int snapX = 0, snapY = 0, snapW = 0, snapH = 0;
            int cartW = 0, cartH = 0;
            std::vector<uint32_t> snapPx;
            std::vector<uint32_t> cartPx;
        };
        static HeroCache hero;
        const int totalSpots = (int)v.spots.size();
        const int showIdx = spotIdx >= 0 ? spotIdx : 0;
        if (hero.w != c.w || hero.h != c.h || hero.s != s || hero.lang != UiLang::lang ||
            hero.hx != hx || hero.hy != hy || hero.hw != hw || hero.hh != hh ||
            hero.spotIdx != showIdx || hero.total != totalSpots ||
            hero.spotAccent != spotAccent || hero.bgTop != bgTop || hero.bgBot != bgBot || hero.frame != th.frame ||
            hero.bgPtr != th.background || hero.bgGen != bgGen || hero.bgSize != bgSize || hero.gHash != hgHash ||
            hero.snapW != rw || hero.snapH != rh)
        {
            Canvas hc;
            hc.Resize(rw, rh);
            for (int yy = 0; yy < rh; yy++)
                std::copy_n(&chrome.px[(size_t)(ry0 + yy) * c.w + rx0], rw, &hc.px[(size_t)yy * rw]);
            DrawDsiTopBannerImpl(hc, hx - rx0, hy - ry0, hw, hh, hg, s, spotAccent, showIdx, totalSpots, nullptr, 0.0f, true, false, false);

            hero.cartPx.clear();
            hero.cartW = hero.cartH = 0;
            if (hg.art.empty())
            {
                const bool isGba = (hg.platform == GBA);
                const bool isGb = (hg.platform == GB);
                const uint32_t gameTint = GameAccentTint(hg.name, hg.platform);
                const uint32_t baseTheme = spotAccent ? spotAccent : (isGba ? 0xFF8C7DB5u : isGb ? 0xFF56A87Cu : 0xFFE53945u);
                const uint32_t platAccent = MixArgb(baseTheme, gameTint ? gameTint : baseTheme, 20, 100);
                const int artSz = hh - 8 * s;
                const int artW = artSz - 2 * s;
                const int cp = 3 * s;
                Canvas mc;
                mc.Resize(artW + 2 * cp, artSz + 2 * cp);
                mc.GlowRound(cp - s, cp - s, artW + 2 * s, artSz + 2 * s, 4 * s, 2 * s, (platAccent & 0x00FFFFFFu) | 0x1E000000u);
                DrawPhysicalCartridge(mc, cp, cp, artW, artSz, hg.platform, hg.hasIcon ? hg.icon : nullptr, hg.code, hg.name, s, 2);
                hero.cartW = mc.w;
                hero.cartH = mc.h;
                hero.cartPx.swap(mc.px);
            }

            hero.w = c.w; hero.h = c.h; hero.s = s; hero.lang = UiLang::lang;
            hero.hx = hx; hero.hy = hy; hero.hw = hw; hero.hh = hh;
            hero.spotIdx = showIdx; hero.total = totalSpots;
            hero.spotAccent = spotAccent; hero.bgTop = bgTop; hero.bgBot = bgBot; hero.frame = th.frame;
            hero.bgPtr = th.background; hero.bgGen = bgGen; hero.bgSize = bgSize; hero.gHash = hgHash;
            hero.snapX = rx0; hero.snapY = ry0; hero.snapW = rw; hero.snapH = rh;
            hero.snapPx.swap(hc.px);
        }

        for (int yy = 0; yy < hero.snapH; yy++)
            std::copy_n(&hero.snapPx[(size_t)yy * hero.snapW], hero.snapW, &c.px[(size_t)(hero.snapY + yy) * c.w + hero.snapX]);

        if (hg.art.empty() && !hero.cartPx.empty())
        {
            const int cp = 3 * s;
            const int cx0 = hx + 6 * s - cp;
            const int cy0 = hy + 4 * s + (int)(1.5f * sinf(t * 3.0f)) - cp;
            for (int yy = std::max(0, -cy0); yy < std::min(hero.cartH, c.h - cy0); yy++)
            {
                const uint32_t* srcRow = &hero.cartPx[(size_t)yy * hero.cartW];
                uint32_t* dstRow = &c.px[(size_t)(cy0 + yy) * c.w];
                for (int xx = std::max(0, -cx0); xx < std::min(hero.cartW, c.w - cx0); xx++)
                {
                    const uint32_t spx = srcRow[xx];
                    const uint32_t sa = spx >> 24;
                    if (sa == 255) dstRow[cx0 + xx] = spx;
                    else if (sa > 0) Canvas::BlendPixel(dstRow[cx0 + xx], spx);
                }
            }
        }

        const bool isGba = (hg.platform == GBA);
        const bool isGb = (hg.platform == GB);
        const uint32_t gameTint = GameAccentTint(hg.name, hg.platform);
        const uint32_t baseTheme = spotAccent ? spotAccent : (isGba ? 0xFF8C7DB5u : isGb ? 0xFF56A87Cu : 0xFFE53945u);
        const uint32_t platAccent = MixArgb(baseTheme, gameTint ? gameTint : baseTheme, 20, 100);
        DrawDsiTopBannerEqualizer(c, hx, hy, hw, hh, s, platAccent, t, musicBands);
    }

    for (int tIdx = 0; tIdx < TABS; tIdx++)
    {
        const std::string name = (tIdx == 0 ? ToNiceTitle(UiLang::Tr("ALL")) : tIdx == 1 ? "DS" : tIdx == 2 ? "GBA" : "GB/C");
        const int tabH = std::max(14, InlineHeaderTabs(c) ? 5 * s : 6 * s);
        const int nameW = ModernTextWidth(name, tabH);
        const int cx = TabX(c, grid, tIdx);
        const int tx = cx - nameW / 2, ty = grid.tabsY + (grid.tabsH - tabH) / 2;
        const int pillW = std::max(nameW + 8 * s, tabStep - 4 * s);
        const int pillX = cx - pillW / 2;
        if (tIdx == tab)
        {
            if (onTabs)
            {
                c.GlowRound(pillX, grid.tabsY, pillW, grid.tabsH, 3 * s, 2 * s, (spotAccent & 0x00FFFFFFu) | 0x44000000u);
                c.FillGlass(pillX, grid.tabsY, pillW, grid.tabsH, 3 * s,
                            MixArgb(0xFF282833u, spotAccent, 38, 100),
                            MixArgb(0xFF1A1A22u, spotAccent, 24, 100),
                            MixArgb(spotAccent, 0xFFEAEAF0u, 30, 100), 1);
                ModernText(c, tx, ty, name, tabH, 0xFFFFFFFF, true);
            }
            else
            {
                c.FillRound(pillX, grid.tabsY, pillW, grid.tabsH, 3 * s, MixArgb(0xFF25252Fu, spotAccent, 24, 100));
                const int barW = std::max(6 * s, pillW - 12 * s);
                const int barH = std::max(2, s - 1);
                c.FillRound(pillX + (pillW - barW) / 2, grid.tabsY + grid.tabsH - barH - 1, barW, barH, barH / 2, spotAccent);
                ModernText(c, tx, ty, name, tabH, 0xFFF8F8FC, true);
            }
        }
        else
        {
            ModernText(c, tx, ty, name, tabH, 0xFF9898A4);
        }
    }

    FollowSelection(v, selected, scroll, follow);
    const int tile = grid.tile, tileH = grid.tileH;
    const int cardRad = std::max(4, 5 * s);

    // Empty state card if the chosen tab has no ROMs installed
    if (v.spots.empty())
    {
        const std::string none = ToNiceSentence(UiLang::Tr("NO GAMES FOUND")) + " (" + PlatformName(tab <= 0 ? DS : tab - 1) + ")";
        const int ew = ModernTextWidth(none, 14) + 24 * s;
        const int eh = 24 * s;
        const int ex = (c.w - ew) / 2, ey = grid.carouselY + (tileH - eh) / 2;
        c.FillRound(ex, ey, ew, eh, 4 * s, 0xDD15151C);
        c.OutlineRound(ex, ey, ew, eh, 4 * s, 1, 0xFF32323E);
        ModernText(c, ex + 12 * s, ey + 6 * s, none, 14, th.hint);
    }

    // Cache rendered carousel cards so scrolling and idle frames blit cached sprites cleanly.
    struct CardEntry
    {
        uint64_t gHash = 0;
        uint32_t thFrame = 0, ringAccent = 0;
        int tile = 0, tileH = 0, s = 0, lang = -1;
        bool sel = false;
        uint64_t lastUse = 0;
        std::vector<uint32_t> px;
    };
    static std::vector<CardEntry> cardCache;
    static uint64_t cardTick = 0;
    const size_t maxCachedCards = 48;

    auto renderOrGetCard = [&](const Game& g, bool sel, uint32_t ringAccent) -> const std::vector<uint32_t>& {
        const uint64_t gh = GameVisualHash(g);
        const uint64_t tick = ++cardTick;
        for (CardEntry& ce : cardCache)
        {
            if (ce.gHash == gh && ce.sel == sel && ce.tile == tile && ce.tileH == tileH &&
                ce.s == s && ce.lang == UiLang::lang && ce.ringAccent == ringAccent &&
                (!g.comingSoon || ce.thFrame == th.frame))
            {
                ce.lastUse = tick;
                return ce.px;
            }
        }
        CardEntry* target = nullptr;
        if (cardCache.size() < maxCachedCards)
        {
            cardCache.emplace_back();
            target = &cardCache.back();
        }
        else
        {
            size_t oldest = 0;
            for (size_t i = 1; i < cardCache.size(); i++)
                if (cardCache[i].lastUse < cardCache[oldest].lastUse) oldest = i;
            target = &cardCache[oldest];
        }

        Canvas tc;
        tc.Resize(tile, tileH);
        const uint32_t cardTop = sel ? 0xFF1C1C23 : 0xFF16161C;
        const uint32_t cardBot = sel ? 0xFF121217 : 0xFF0E0E13;
        const uint32_t cardBorder = sel ? MixArgb(0xFFE8E8F0u, ringAccent, 42, 100) : 0xFF2C2C36;
        tc.FillGlass(0, 0, tile, tileH, cardRad, cardTop, cardBot, cardBorder, 1);

        if (!g.art.empty())
        {
            const int artPad = std::max(2, s / 2 + 1);
            const int artW = tile - 2 * artPad, artH = tileH - 2 * artPad;
            const int artRad = std::max(2, cardRad - artPad);
            DrawRoundedCoverArt(tc, artPad, artPad, artW, artH, artRad, g.art);

            const int scrimH = std::min(artH / 2, 28 * s);
            const int scrimY = artPad + artH - scrimH;
            for (int row = 0; row < scrimH; row++)
            {
                const uint32_t a = (uint32_t)(row * 225 / std::max(1, scrimH));
                tc.FillBlend(artPad, scrimY + row, artW, 1, (a << 24) | 0x000A0A0Eu);
            }
            std::string cardTitle = ShortCardTitle(g.name);
            int nameFontH = std::max(16, (tile >= 300 ? 8 : 7) * s);
            while (nameFontH > std::max(12, 4 * s + 2) && ModernTextWidth(cardTitle, nameFontH) > artW - 10 * s)
                --nameFontH;
            if (ModernTextWidth(cardTitle, nameFontH) > artW - 10 * s)
            {
                while (cardTitle.size() > 4 && ModernTextWidth(cardTitle + "...", nameFontH) > artW - 10 * s)
                {
                    while (!cardTitle.empty() && ((unsigned char)cardTitle.back() & 0xC0) == 0x80) cardTitle.pop_back();
                    if (!cardTitle.empty()) cardTitle.pop_back();
                }
                cardTitle += "...";
            }
            const int nw = ModernTextWidth(cardTitle, nameFontH);
            ModernText(tc, (tile - nw) / 2, artPad + artH - nameFontH - 5 * s, cardTitle, nameFontH, sel ? 0xFFFFFFFF : 0xFFE6E6EE, true);

            const char* platText = g.platform == GBA ? "GBA" : g.platform == GB ? "GB/C" : "NDS";
            const uint32_t platBg = g.platform == GBA ? 0xCC2A243A : g.platform == GB ? 0xCC193227 : 0xCC181820;
            const int badgeFontH = std::max(12, 4 * s + 2);
            const int bW = ModernTextWidth(platText, badgeFontH) + 8 * s;
            const int bH = 10 * s;
            const int bx = 5 * s, by = 5 * s;
            tc.FillRound(bx, by, bW, bH, 3 * s, platBg);
            ModernText(tc, bx + 4 * s, by + (bH - badgeFontH) / 2, platText, badgeFontH, 0xFFF2F2F6, true);

            if (g.hasSave)
            {
                const int dotR = std::max(3, 2 * s + 1);
                const int dx = tile - 6 * s - dotR * 2;
                const int dy = by + (bH - dotR * 2) / 2;
                tc.FillRound(dx - s, dy - s, (dotR + s) * 2, (dotR + s) * 2, dotR + s, 0x3834D399);
                tc.FillRound(dx, dy, dotR * 2, dotR * 2, dotR, 0xFF4ADE80);
            }
        }
        else
        {
            DrawCartridgeCase(tc, 0, 0, tile, tileH, g.platform, g.hasIcon ? g.icon : nullptr, g.code, g.name, s, g.hasSave, sel);
        }

        if (g.comingSoon)
        {
            tc.FillBlend(0, 0, tile, tileH, 0xAA08080C);
            const std::string soon = UiLang::Tr("COMING SOON");
            const int soonH = 16;
            const int bannerH = 16 * s;
            const int bannerY = (tileH - bannerH) / 2;
            tc.FillRound(2 * s, bannerY, tile - 4 * s, bannerH, 3 * s, 0xF016161D);
            tc.OutlineRound(2 * s, bannerY, tile - 4 * s, bannerH, 3 * s, 1, th.frame);
            ModernText(tc, (tile - ModernTextWidth(soon, soonH)) / 2, bannerY + 3 * s, soon, soonH, th.title, true);
        }

        target->gHash = gh;
        target->thFrame = th.frame;
        target->ringAccent = ringAccent;
        target->tile = tile;
        target->tileH = tileH;
        target->s = s;
        target->lang = UiLang::lang;
        target->sel = sel;
        target->lastUse = tick;
        target->px.swap(tc.px);
        return target->px;
    };

    // Poké-Modern Game Cards Carousel (crisp single focus border, full-bleed covers, smooth bottom title scrim)
    for (const View::Spot& sp : v.spots)
    {
        const bool sel = (sp.game == selected);
        const int x = sp.x - scroll;
        const int y = sp.y - (sel ? (3 * s + floatY) : 0);
        if (x + tile < -20 * s || x > c.w + 20 * s) continue;
        const Game& g = games[sp.game];
        const uint32_t cardAccent = GameAccentTint(g.name, g.platform);
        const uint32_t ringAccent = sel ? MixArgb(spotAccent, cardAccent ? cardAccent : spotAccent, 32, 100) : cardAccent;

        if (sel)
        {
            const uint32_t glowAlpha = (uint32_t)(30 + 18 * pulse) << 24;
            c.ShadowRound(x - s, y + 2 * s, tile + 2 * s, tileH + 2 * s, cardRad + s, 3 * s, 100);
            c.GlowRound(x - s, y - s, tile + 2 * s, tileH + 2 * s, cardRad + s, (int)((2.5f + 1.5f * pulse) * s), (ringAccent & 0x00FFFFFF) | glowAlpha);
            c.OutlineRound(x - s, y - s, tile + 2 * s, tileH + 2 * s, cardRad + s, std::max(2, s),
                           MixArgb(ringAccent, 0xFFF8F8FCu, 22, 100));
        }
        else
        {
            c.ShadowRound(x, y + s, tile, tileH, cardRad, s, 60);
        }

        const std::vector<uint32_t>& cardPx = renderOrGetCard(g, sel, ringAccent);
        const int yStart = std::max(0, -y), yEnd = std::min(tileH, c.h - y);
        for (int dy = yStart; dy < yEnd; dy++)
        {
            int dx0 = 0, dx1 = tile;
            Canvas::RoundedSpan(tile, tileH, cardRad, dy, dx0, dx1);
            const int sx0 = std::max(dx0, -x), sx1 = std::min(dx1, c.w - x);
            if (sx1 > sx0)
                std::copy_n(&cardPx[(size_t)dy * tile + sx0], sx1 - sx0, &c.px[(size_t)(y + dy) * c.w + (x + sx0)]);
        }

        // Subtle glowing selection bar centered directly beneath the focused card
        if (sel)
        {
            const int dotW = (int)((24.0f + 4.0f * pulse) * s);
            const int dotH = std::max(2, s + 1);
            c.FillRound(x + (tile - dotW) / 2, sp.y + tileH + 4 * s, dotW, dotH, dotH / 2, (ringAccent & 0x00FFFFFFu) | 0xDD000000u);
        }
    }

    // Floating Carousel Navigation Chevrons
    const int arrowFloat = (int)(2.5f * sinf(t * 4.0f));
    if (scroll > 0)
    {
        const int arrW = 14 * s, arrH = 22 * s;
        const int arrX = 6 * s + arrowFloat, arrY = grid.carouselY + (tileH - arrH) / 2;
        c.ShadowRound(arrX, arrY, arrW, arrH, 4 * s, s, 85);
        c.FillGlass(arrX, arrY, arrW, arrH, 4 * s, 0xE81C1C24, 0xE8121218, 0xFF3A3A46, 1);
        c.DrawChevron(arrX + arrW / 2, arrY + arrH / 2, std::max(2, s + 1), false, 0xFFFFFFFF);
    }
    if (scroll + c.w < v.width + 24 * s)
    {
        const int arrW = 14 * s, arrH = 22 * s;
        const int arrX = c.w - arrW - 6 * s - arrowFloat, arrY = grid.carouselY + (tileH - arrH) / 2;
        c.ShadowRound(arrX, arrY, arrW, arrH, 4 * s, s, 85);
        c.FillGlass(arrX, arrY, arrW, arrH, 4 * s, 0xE81C1C24, 0xE8121218, 0xFF3A3A46, 1);
        c.DrawChevron(arrX + arrW / 2, arrY + arrH / 2, std::max(2, s + 1), true, 0xFFFFFFFF);
    }

    if (!note.empty())
    {
        const std::string trNote = ToNiceSentence(UiLang::Tr(note));
        int noteH = 14;
        while (noteH > 10 && ModernTextWidth(trNote, noteH) > c.w - 32 * s) --noteH;
        const int nw = ModernTextWidth(trNote, noteH) + 16 * s;
        const int nh = 14 * s;
        const int nx = (c.w - nw) / 2, ny = c.h - dockH + (dockH - nh) / 2;
        c.FillRound(nx, ny, nw, nh, 3 * s, 0xEE1C1C24);
        c.OutlineRound(nx, ny, nw, nh, 3 * s, 1, th.frame);
        ModernText(c, nx + 8 * s, ny + (nh - noteH) / 2, trNote, noteH, th.title, true);
    }
}

// The settings page (Y on the Switch's list, H or a controller's Y on a PC's): the pause menu's
// options with what each does, set here before playing. They are written to the same settings
// file the games read (main.cpp, Settings: keys, values and defaults must stay in step with it),
// a line at a time, leaving the others as they are. Entries without a key are what can only be
// done in the pause menu. The list's font has capitals, digits and : - + . / < > ! ( ) only.
struct Setting
{
    const char* key;  // nullptr: told about, not set here; "!...": something to do, not stored
    const char* name;
    std::vector<std::pair<std::string, std::string>> values; // stored, shown
    std::string def;  // the stored value when the file has none ("": the game decides, AUTO)
    const char* text;
};
inline std::vector<Setting> SettingsList()
{
    const std::vector<std::pair<std::string, std::string>> onOff = { { "1", "ON" }, { "0", "OFF" } };
    std::vector<Setting> l;
#if defined(__APPLE__)
    l.push_back({ "!updates", "CHECK FOR UPDATES", { { "", "CHECK" } }, "",
                  "CHECKS GITHUB FOR A NEW VERSION. WHEN THERE IS ONE: CHOOSE AGAIN TO OPEN ITS PAGE AND DOWNLOAD IT THERE." });
#elif defined(__SWITCH__) && defined(SSR_ALL_GAMES)
    l.push_back({ "!updates", "CHECK FOR UPDATES", { { "", "CHECK" } }, "",
                  "CHECKS GITHUB FOR A NEW VERSION. CHOOSE AGAIN TO INSTALL IT: IT IS CHECKED AGAINST THE RELEASE SHA256SUMS.TXT "
                  "AND THE OLD .NRO IS KEPT IN THE UPDATE FOLDER. YOUR ROMS / SAVES AND SETTINGS STAY AS THEY ARE." });
    l.push_back({ "update_channel", "UPDATE CHANNEL", { { "stable", "STABLE" }, { "beta", "BETA" } }, "stable",
                  "STABLE: ONLY FINAL RELEASES. BETA: ALSO RECEIVES PRE-RELEASE BUILDS TO TEST NEW FEATURES EARLY." });
#elif !defined(__SWITCH__)
    l.push_back({ "!updates", "CHECK FOR UPDATES", { { "", "CHECK" } }, "",
                  "CHECKS GITHUB FOR A NEW VERSION. CHOOSE AGAIN TO INSTALL IT: IT IS CHECKED AGAINST THE RELEASE SHA256SUMS.TXT "
                  "AND THE OLD VERSION IS KEPT IN THE UPDATE FOLDER. YOUR ROMS / SAVES AND SETTINGS STAY AS THEY ARE." });
    l.push_back({ "update_channel", "UPDATE CHANNEL", { { "stable", "STABLE" }, { "beta", "BETA" } }, "stable",
                  "STABLE: ONLY FINAL RELEASES. BETA: ALSO RECEIVES PRE-RELEASE BUILDS TO TEST NEW FEATURES EARLY." });
#endif

    l.push_back({ "view", "SCREEN LAYOUT", { { "merged", "MERGED" }, { "hybrid", "HYBRID" }, { "side", "SIDE" }, { "vertical", "VERTICAL" }, { "top", "TOP" }, { "bottom", "BOTTOM" } }, "merged",
                  "MERGED: THE ONE WIDESCREEN PICTURE. THE OTHERS SHOW THE TWO DS SCREENS LAID OUT AS ON OTHER EMULATORS." });
    l.push_back({ "large_screen", "LARGE SCREEN", { { "auto", "AUTO" }, { "top", "TOP" }, { "bottom", "BOTTOM" } }, "auto",
                  "FOR THE LAYOUTS WITH A LARGE AND A SMALL SCREEN: WHICH ONE IS LARGE. AUTO FOLLOWS WHAT THE GAME IS DOING." });
    l.push_back({ "battle_layout", "BATTLE LAYOUT", { { "", "SAME" }, { "merged", "WIDESCREEN" }, { "hybrid", "BIG + SMALL" }, { "side", "SIDE BY SIDE" }, { "vertical", "STACKED" }, { "top", "TOP ONLY" }, { "bottom", "BOTTOM ONLY" } }, "",
                  "SCREEN LAYOUT DURING BATTLES. SAME KEEPS YOUR SCREEN LAYOUT; PICK ANOTHER TO SWITCH AUTOMATICALLY WHEN A BATTLE STARTS AND BACK WHEN IT ENDS." });
#ifdef __SWITCH__
    // (The first start's 60 FPS and WORLD DETAIL depend on the game: SoulSilver and HeartGold
    // start lighter. Until either is set, AUTO.)
    l.push_back({ "fps60", "60 FPS", onOff, "", "ON: THE 3D WORLD GETS IN-BETWEEN FRAMES AND MOVES AT 60 FRAMES A SECOND (THE GAMES DRAW IT AT 30). OFF: 30 AS ON A DS." });
#else
    // (A PC, and the Android app: no BORDERLESS FULLSCREEN, WORLD ON GPU or STICK TOUCH CURSOR
    // there, which is always full screen, draws the world with the processor and has a touch
    // screen.)
    l.push_back({ "fps60", "60 FPS", onOff, "1", "ON: THE 3D WORLD GETS IN-BETWEEN FRAMES AND MOVES AT 60 FRAMES A SECOND (THE GAMES DRAW IT AT 30). OFF: 30 AS ON A DS." });
    l.push_back({ "fullscreen", "BORDERLESS FULLSCREEN", onOff, "1", "ON: FILLS YOUR SCREEN AS A BORDERLESS WINDOW AT ITS OWN RESOLUTION. SWITCHING TO OTHER WINDOWS IS INSTANT. F11 DOES THE SAME." });
#endif
    l.push_back({ "smooth", "SMOOTH SCALING", onOff, "0", "ON: THE PICTURE IS SOFTENED AS IT IS SCALED UP TO YOUR SCREEN. OFF: SHARP PIXELS." });
    l.push_back({ "fast_button", "FAST FORWARD BUTTON", { { "hold", "HOLD" }, { "toggle", "TOGGLE" } }, "hold",
                  "HOLD: RELEASE TO STOP. TOGGLE: PRESS ONCE TO START AND AGAIN TO STOP. APPLIES TO KEYBOARD, CONTROLLER AND ON-SCREEN FAST FORWARD." });
#ifdef __SWITCH__
    l.push_back({ "switch_ff", "FAST FORWARD (EXPERIMENTAL)", onOff, "0",
                  "EXPERIMENTAL ON SWITCH: TURNS ON FAST FORWARD (HOLD OR TOGGLE ZR BY DEFAULT). WHILE FAST FORWARD IS ACTIVE, WIDESCREEN 3D TEMPORARILY SWITCHES TO STANDARD DS RESOLUTION SO SPEED STAYS SMOOTH WITHOUT RAISING CONSOLE CLOCKS." });
#endif
    l.push_back({ "wide", "WIDESCREEN WORLD", onOff, "1", "ON: THE 3D WORLD IS DRAWN OUT TO THE SIDES OF THE 16:9 SCREEN. OFF: ONLY AS WIDE AS A DS SCREEN." });
#ifdef __SWITCH__
    l.push_back({ "wide_lines", "WORLD DETAIL", { { "192", "192" }, { "288", "288" }, { "384", "384" }, { "540", "540" }, { "720", "720" } }, "",
                  "HOW MANY LINES THE WIDE 3D WORLD IS DRAWN WITH. 720 IS FULL SHARPNESS ON THE SWITCH. LOWER IS LIGHTER ON THE CONSOLE." });
#else
    l.push_back({ "wide_lines", "3D RESOLUTION", { { "192", "192P (DS)" }, { "288", "288P" }, { "384", "384P" }, { "540", "540P" }, { "720", "720P" }, { "1080", "1080P" }, { "1440", "1440P (2K)" }, { "2160", "2160P (4K)" } },
#ifdef __APPLE__
                  "720", // (drawn by the processor on a Mac)
#else
                  "1080",
#endif

                  "HOW SHARP THE 3D WORLD IS. PICK YOUR SCREEN RESOLUTION OR LOWER IF YOUR PC CANNOT KEEP UP. SPRITES AND TEXT KEEP THEIR DS PIXELS." });
#ifndef __APPLE__ // (a Mac's OpenGL stops at 4.1: the processor draws the world)
    l.push_back({ "wide_gpu", "WORLD ON GPU", onOff, "1", "ON: THE WIDE 3D WORLD IS DRAWN BY YOUR GRAPHICS CARD (OPENGL 4.3). TURN IT OFF IF THE WORLD LOOKS WRONG OR THE GAME WILL NOT START: THE PROCESSOR THEN DRAWS IT (THAT WANTS A FAST PC)." });
#endif
#endif
    l.push_back({ "show_fps", "FPS COUNTER", onOff, "0", "SHOWS THE FRAMES A SECOND IN A CORNER." });
    l.push_back({ "volume", "VOLUME", { { "0", "OFF" }, { "10", "10%" }, { "20", "20%" }, { "30", "30%" }, { "40", "40%" }, { "50", "50%" }, { "60", "60%" }, { "70", "70%" }, { "80", "80%" }, { "90", "90%" }, { "100", "100%" } }, "100",
                  "THE GAME'S SOUND AND MUSIC. OFF FOR NONE. ALSO IN THE PAUSE MENU WHILE YOU PLAY." });
#if defined(__SWITCH__) && defined(SSR_ALL_GAMES)
    // (frontend/switch_forwarder.cpp, made by the game list: switch_platform.cpp.)
    l.push_back({ "!forwarders", "HOME MENU ICONS", { { "", "INSTALL" } }, "",
                  "PUTS AN ICON FOR EACH GAME IN THIS LIST ON THE HOME MENU WITH ITS PICTURE. IT STARTS THAT GAME STRAIGHT AWAY. MADE ON THIS CONSOLE: NO PC OR KEYS FILE NEEDED. LIKE ANY FORWARDER THE ICONS NEED SIGPATCHES TO START. INSTALL AGAIN AFTER ADDING GAMES. REMOVE ONE IN THE HOME MENU (OPTIONS / DELETE SOFTWARE)." });
    l.push_back({ "!covers", "DOWNLOAD COVERS", { { "", "DOWNLOAD" } }, "",
                  "DOWNLOADS MISSING COVERS INTO ICONS/ WHEN ONLINE (LIBRETRO THUMBNAILS; PUT A FREE STEAMGRIDDB API KEY IN SGDB_API_KEY.TXT FOR ROM HACK COVERS)." });
#endif
    // The interface's language (UiLang, ui_lang.h), shown first among DISPLAY's options.
    l.insert(l.begin(), { "list_lang", "LANGUAGE", UiLang::Choices(), "auto",
                          "THE LANGUAGE OF THE GAME LIST, THE SETTINGS AND THE PAUSE MENU (NOT OF THE GAMES)." });
    // The game list's own look (GAME LIST: ThemeNamed, Background).
    l.push_back({ "list_colour", "COLOUR", { { "red", "RED" }, { "blue", "BLUE" }, { "green", "GREEN" }, { "purple", "PURPLE" },
                  { "gold", "GOLD" }, { "pink", "PINK" }, { "teal", "TEAL" } }, "red",
                  "THE GAME LIST'S COLOUR: ITS LINES, THE FRAME ROUND THE CHOSEN GAME AND THE TABS." });
#ifdef __SWITCH__
    l.push_back({ "list_background", "BACKGROUND", { { "plain", "PLAIN" }, { "picture", "YOUR PICTURE" } }, "plain",
                  "YOUR PICTURE: PUT A PICTURE NAMED BACKGROUND.JPG OR BACKGROUND.PNG IN /SWITCH/NOSPLITNX/ (WITH YOUR SAVES). BEST AT 1280 X 720 OR 1920 X 1080 (16:9); ANY SIZE WORKS, CUT TO FILL THE SCREEN. IT IS SHOWN DARKENED BEHIND THE GAMES." });
#else
    l.push_back({ "list_background", "BACKGROUND", { { "plain", "PLAIN" }, { "picture", "YOUR PICTURE" } }, "plain",
                  "YOUR PICTURE: PUT A PICTURE NAMED BACKGROUND.JPG OR BACKGROUND.PNG BESIDE YOUR SAVES FOLDER. BEST AT 1920 X 1080 (16:9); ANY SIZE WORKS, CUT TO FILL THE SCREEN. IT IS SHOWN DARKENED BEHIND THE GAMES." });
#endif
#if !defined(__SWITCH__)
    // RetroAchievements from the game list too (pc_launcher.cpp: the login, as the pause menu's).
    l.push_back({ "ra", "RETROACHIEVEMENTS", onOff, "0",
                  "ON: YOUR RETROACHIEVEMENTS ACCOUNT FOLLOWS THE GAMES YOU PLAY AND UNLOCKS POP UP AS YOU PLAY (CASUAL MODE: SAVE STATES AND FAST FORWARD STILL WORK; PAUSED WHILE A CHEAT IS ON)." });
    l.push_back({ "!ra_login", "ACCOUNT", { { "", "LOG IN" } }, "",
                  "LOG IN WITH YOUR RETROACHIEVEMENTS USER NAME AND PASSWORD (A FREE ACCOUNT FROM RETROACHIEVEMENTS.ORG). THE PASSWORD IS SENT ONCE AND NOT KEPT. CHOSEN AGAIN WHEN LOGGED IN: LOG OUT." });
#endif
#ifdef __SWITCH__
    l.push_back({ "!keys", "KEYS AND BUTTONS", { { "", "CHANGE" } }, "",
                  "GIVE ANY DS BUTTON / THE PAUSE MENU / FAST FORWARD / SWAP SCREENS / SAVE STATE / LOAD STATE ANOTHER BUTTON (ANY CONTROLLER: PRO / JOY-CON OR ONE ADDED WITH SYS-CON OR MISSIONCONTROL). GIVING ONE A BUTTON ANOTHER ONE HAD SWAPS THE TWO. SAVE STATE AND LOAD STATE START NOT SET. ALSO IN THE PAUSE MENU (CONTROLS). THIS LIST FOLLOWS THE ONES YOU CHANGE." });
#else
    l.push_back({ "!keys", "KEYS AND BUTTONS", { { "", "CHANGE" } }, "",
                  "GIVE ANY DS BUTTON / THE PAUSE MENU / FAST FORWARD / SWAP SCREENS / SAVE STATE / LOAD STATE ANOTHER KEY OR CONTROLLER BUTTON. GIVING ONE A KEY OR BUTTON ANOTHER ONE HAD SWAPS THE TWO. SAVE STATE STARTS AS F5 AND LOAD STATE AS F8 (NOT SET ON A CONTROLLER). ALSO IN THE PAUSE MENU (CONTROLS). THIS LIST FOLLOWS THE ONES YOU CHANGE (A PLAYS / B GOES BACK / Y OPENS THESE SETTINGS)." });
#endif
    return l;
}

// Words to lines of at most `chars` characters.
inline std::vector<std::string> Wrap(const std::string& text, int chars)
{
    return UiLang::Wrap(text, chars * 6);
}

struct SettingsGroup
{
    const char* key;  // its row in the list of groups (a "!" key: chosen, not stored)
    const char* name;
    const char* text;
};
inline const std::vector<SettingsGroup>& SettingsGroups()
{
    static const std::vector<SettingsGroup> g = {
        // (What each holds is listed under it: its options' names, ShowGroups.)
        { "!group0", "DISPLAY", "" },
        { "!group1", "SOUND", "" },
        { "!group2", "GRAPHICS", "" },
        { "!group3", "CONTROLS", "" },
        { "!group4", "SHORTCUTS", "" },
        { "!group5", "GAME LIST", "" },
        { "!group6", "RETROACHIEVEMENTS", "" },
        { "!group7", "HELP", "" },
    };
    return g;
}
// Which group an option is in (SettingsGroups).
inline int GroupOf(const Setting& s)
{
    if (s.key && (!strcmp(s.key, "!updates") || !strcmp(s.key, "update_channel"))) return 7;
    if (!s.key) return !strcmp(s.name, "KEYS AND BUTTONS") ? 3 : 7;
    if (!strcmp(s.key, "list_lang")) return 0;
    if (!strcmp(s.key, "!covers")) return 5;
    if (!strncmp(s.key, "list_", 5)) return 5;
    if (!strcmp(s.key, "ra") || !strcmp(s.key, "!ra_login")) return 6;
    static const char* display[] = { "view", "large_screen", "fullscreen", "smooth", "battle_buttons", "show_fps" };
    static const char* controls[] = { "start_button", "buttons", "pad_touch", "fast_button" };
    for (const char* k : display)
        if (!strcmp(s.key, k)) return 0;
    if (!strcmp(s.key, "volume")) return 1;
    for (const char* k : controls)
        if (!strcmp(s.key, k)) return 3;
    if (!strcmp(s.key, "!keys")) return 3;
    if (s.key[0] == '!') return 4; // (DESKTOP SHORTCUTS, HOME MENU ICONS)
    return 2;
}

struct SettingsPage
{
    std::string path;
    std::vector<Setting> all = SettingsList();
    std::vector<Setting> items; // what is shown: the groups, or one group's options
    int group = -1;             // the group shown, -1: the list of groups
    int groupLang = -1;         // UiLang::lang when groupText[] was last built
    std::string groupText[8];   // (the groups' lines: their options' names)
    std::vector<std::string> lines; // the file, as it is
    int selected = 0, scroll = 0;
    // Draw keeps the chosen option in view while follow is set (the keys and the D-pad); a
    // finger scrolling the page clears it. Draw also notes, for taps (ItemAt), where each
    // option's name line is and how tall a line is.
    bool follow = true;
    int lineH = 20;
    int lastCardBottom = 0;
    std::vector<std::pair<int, int>> rows; // (option, the top of its name line)

    // The option whose part of the page (its name and the lines below it) is at y, or -1.
    int ItemAt(int y) const
    {
        int found = -1;
        for (const auto& r : rows)
            if (r.second - lineH / 4 <= y) found = r.first;
        const int bound = lastCardBottom > 0 ? lastCardBottom : (rows.empty() ? 0 : rows.back().second + 6 * lineH);
        if (found >= 0 && !rows.empty() && y > bound) return -1;
        return found;
    }

    void Open(const std::string& cfgPath, bool keepChoice = false)
    {
        path = cfgPath;
        lines.clear();
        if (FILE* f = fopen(path.c_str(), "r"))
        {
            char buf[1024];
            while (fgets(buf, sizeof buf, f))
            {
                std::string l = buf;
                while (!l.empty() && (l.back() == '\n' || l.back() == '\r')) l.pop_back();
                lines.push_back(l);
            }
            fclose(f);
        }
        if (keepChoice) return;
        ShowGroups(0);
    }
    // The list of groups, with group `sel` chosen.
    void ShowGroups(int sel)
    {
        group = -1;
        groupLang = UiLang::lang;
        items.clear();
        int row = 0;
        for (int g = 0; g < (int)SettingsGroups().size(); g++)
        {
            bool any = false;
            for (const Setting& s : all) any |= GroupOf(s) == g;
            if (!any) continue; // (a platform without any of it: no SHORTCUTS on a Mac)
            if (g == sel) row = (int)items.size();
            const SettingsGroup& sg = SettingsGroups()[g];
            std::string names;
            int count = 0;
            for (const Setting& s : all)
            {
                if (GroupOf(s) == g && count < 2)
                {
                    std::string trName = ToNiceTitle(UiLang::Tr(s.name));
                    names += (names.empty() ? "" : ", ") + trName;
                    count++;
                }
            }
            if (!names.empty()) names += "...";
            groupText[g] = names;
            items.push_back({ sg.key, sg.name, { { "", ">" } }, "", groupText[g].c_str() });
        }
        selected = row;
        scroll = 0;
        follow = true;
    }
    // Group g's options.
    void Enter(int g)
    {
        group = g;
        items.clear();
        for (const Setting& s : all)
            if (GroupOf(s) == g) items.push_back(s);
        selected = 0;
        scroll = 0;
        follow = true;
    }
    // B: from a group back to the list of groups; false when already there (the page closes).
    bool Back()
    {
        if (group < 0) return false;
        ShowGroups(group);
        return true;
    }
    std::string Stored(const std::string& key) const
    {
        for (const std::string& l : lines)
            if (l.size() > key.size() && !l.compare(0, key.size(), key) && l[key.size()] == '=') return l.substr(key.size() + 1);
        return "";
    }
    // The index of the shown value (-1: AUTO).
    int ValueIndex(const Setting& s) const
    {
        if (s.key[0] == '!') return 0; // (something to do: its one value is what it says)
        std::string v = Stored(s.key);
        if (v.empty()) v = s.def;
        if (v.empty()) return -1;
        for (size_t i = 0; i < s.values.size(); i++)
            if (s.values[i].first == v) return (int)i;
        // Values the file may hold in other spellings: numbers between the choices (the
        // nearest below), ON/OFF as anything but "0" or "1".
        if (!strcmp(s.key, "wide_lines"))
        {
            int best = 0;
            for (size_t i = 0; i < s.values.size(); i++)
                if (atoi(s.values[i].first.c_str()) <= atoi(v.c_str())) best = (int)i;
            return best;
        }
        for (size_t i = 0; i < s.values.size(); i++)
            if (s.values[i].first == s.def) return (int)i;
        return 0;
    }
    std::string Shown(const Setting& s) const
    {
        const int i = ValueIndex(s);
        return i < 0 ? "AUTO" : s.values[i].second;
    }
    void Move(int d)
    {
        follow = true;
        if (selected + d >= 0 && selected + d < (int)items.size()) selected += d;
    }
    enum ControlKind { CTRL_NONE, CTRL_GROUP, CTRL_ACTION, CTRL_TOGGLE, CTRL_CHOICE };
    static ControlKind KindOf(const Setting& s)
    {
        if (!s.key) return CTRL_NONE;
        if (!strncmp(s.key, "!group", 6)) return CTRL_GROUP;
        if (s.key[0] == '!') return CTRL_ACTION;
        if (s.values.size() == 2 && s.values[0].first == "1" && s.values[1].first == "0") return CTRL_TOGGLE;
        return s.values.size() > 1 ? CTRL_CHOICE : CTRL_ACTION;
    }

    // Stores value index `idx` for the selected option and persists the file. Returns its key.
    const char* SelectIndex(int idx)
    {
        if (selected < 0 || selected >= (int)items.size() || !items[selected].key) return nullptr;
        const Setting& s = items[selected];
        if (s.key[0] == '!') return s.key;
        const int n = (int)s.values.size();
        if (n <= 0) return nullptr;
        const int next = std::clamp(idx, 0, n - 1);
        const std::string line = std::string(s.key) + "=" + s.values[next].first;
        bool found = false;
        for (std::string& l : lines)
            if (l.size() > strlen(s.key) && !l.compare(0, strlen(s.key), s.key) && l[strlen(s.key)] == '=')
            {
                l = line;
                found = true;
            }
        if (!found) lines.push_back(line);
        if (!strcmp(s.key, "list_lang"))
        {
            // Drop any legacy language= entry so DS, GBA and launcher always read one canonical value.
            lines.erase(std::remove_if(lines.begin(), lines.end(), [](const std::string& l) {
                return l.rfind("language=", 0) == 0;
            }), lines.end());
        }
        if (!strcmp(s.key, "wide_lines"))
        {
            // Match the in-game menu: choosing a manual resolution disables automatic
            // lowering, so starting the game honours that choice.
            bool haveBusy = false;
            for (std::string& l : lines)
                if (l.rfind("busy_detail=", 0) == 0) { l = "busy_detail=0"; haveBusy = true; }
            if (!haveBusy) lines.push_back("busy_detail=0");
        }
        const std::string tmp = path + ".tmp";
        if (FILE* f = fopen(tmp.c_str(), "w"))
        {
            bool ok = true;
            for (const std::string& l : lines) if (fprintf(f, "%s\n", l.c_str()) < 0) ok = false;
            ok = fclose(f) == 0 && ok;
            std::error_code ec;
            if (ok)
            {
                std::remove(path.c_str());
                std::filesystem::rename(tmp, path, ec);
                if (ec)
                {
                    if (FILE* f2 = fopen(path.c_str(), "w"))
                    {
                        for (const std::string& l : lines) fprintf(f2, "%s\n", l.c_str());
                        fclose(f2);
                        ec.clear();
                    }
                }
            }
            if (!ok || ec) fprintf(stderr, "[launcher] cannot save settings: %s\n", path.c_str());
        }
        return s.key;
    }

    // The chosen option's next (d 1) or previous (d -1) value, written to the file. Returns its
    // key, or nullptr.
    const char* Change(int d)
    {
        if (selected < 0 || selected >= (int)items.size() || !items[selected].key) return nullptr;
        const Setting& s = items[selected];
        if (!strncmp(s.key, "!group", 6))
        {
            if (d > 0) Enter(atoi(s.key + 6));
            return nullptr;
        }
        if (s.key[0] == '!') return s.key; // (done by the caller)
        const int n = (int)s.values.size();
        const int i = ValueIndex(s);
        const int next = i < 0 ? (d > 0 ? 0 : n - 1) : (i + d + n) % n;
        return SelectIndex(next);
    }

    static std::vector<std::string> WrapModern(const Canvas& c, const std::string& text, int fontH, int maxPx)
    {
        std::vector<std::string> out;
        if (text.empty()) return out;
        size_t pos = 0;
        std::string cur;
        auto pushCur = [&]() {
            if (!cur.empty()) { out.push_back(cur); cur.clear(); }
        };
        while (pos < text.size())
        {
            while (pos < text.size() && text[pos] == ' ') pos++;
            if (pos >= text.size()) break;
            size_t end = pos;
            while (end < text.size() && text[end] != ' ') end++;
            const std::string word = text.substr(pos, end - pos);
            pos = end;
            if (cur.empty())
            {
                if (c.ModernTextWidth(word, fontH) <= maxPx) cur = word;
                else
                {
                    std::string chunk;
                    for (size_t k = 0; k < word.size(); )
                    {
                        size_t next = k + 1;
                        while (next < word.size() && ((unsigned char)word[next] & 0xC0) == 0x80) next++;
                        const std::string ch = word.substr(k, next - k);
                        if (!chunk.empty() && c.ModernTextWidth(chunk + ch, fontH) > maxPx)
                        {
                            out.push_back(chunk);
                            chunk.clear();
                        }
                        chunk += ch;
                        k = next;
                    }
                    cur = chunk;
                }
            }
            else if (c.ModernTextWidth(cur + " " + word, fontH) <= maxPx)
            {
                cur += " " + word;
            }
            else
            {
                pushCur();
                if (c.ModernTextWidth(word, fontH) <= maxPx) cur = word;
                else out.push_back(word);
            }
        }
        pushCur();
        return out;
    }

    // Over the whole canvas: the options with their values (the chosen one marked), each with
    // what it does below it, kept in view as the choice moves.
    void Draw(Canvas& c, const std::string& hint, const Theme& th = Theme())
    {
        if (group < 0 && groupLang != UiLang::lang && !items.empty())
        {
            const int selGroup = (selected >= 0 && selected < (int)items.size() && items[selected].key &&
                                  !strncmp(items[selected].key, "!group", 6)) ? atoi(items[selected].key + 6) : 0;
            ShowGroups(selGroup);
        }
        const int s = std::max(1, std::min(c.w, c.h) / 240);
        const int ts = s; // full scale on handheld/console (3 at 720 lines, 4 at 1080)
        const int bandH = (c.h > c.w ? 43 : 22) * s;
        const uint32_t bgTop = (th.bg == 0xFF0D0D11) ? 0xFF131318 : th.bg;
        FillBackdropCached(c, s, bgTop, 0xFF09090C, th.frame, th.background);
        c.FillGradV(0, 0, c.w, bandH, 0xFF17171D, th.band, 0);
        c.Fill(0, bandH, c.w, th.bandLineH * s, th.bandLine);
        c.FillBlend(0, bandH + th.bandLineH * s, c.w, 2 * s, 0x33000000);
        const int logoH = 9 * s;
        DrawDsLogo(c, 10 * s, (bandH - logoH) / 2, s, th.frame);
        const std::string title = group < 0 ? ToNiceTitle(UiLang::Tr("SETTINGS")) : ToNiceTitle(UiLang::Tr("SETTINGS")) + ": " + ToNiceTitle(UiLang::Tr(SettingsGroups()[group].name));
        const int titleH = std::max(22, 8 * s);
        const int tw = c.ModernTextWidth(title, titleH);
        c.ModernText((c.w - tw) / 2, (bandH - titleH) / 2, title, titleH, th.title);
        {
            int bx = 0, by = 0, bw = 0, bh = 0;
            if (SettingsBackPillRect(c, bx, by, bw, bh) && bx + bw + 8 * s < (c.w - tw) / 2)
            {
                const std::string backLbl = "B: " + ToNiceTitle(UiLang::Tr("BACK"));
                const int backFontH = std::max(13, 5 * s);
                c.FillGlass(bx, by, bw, bh, 3 * s, 0xEE22222B, 0xEE16161D, th.frame, 1);
                c.ModernText(bx + 5 * s, by + (bh - backFontH) / 2, backLbl, backFontH, th.title, true);
            }
        }
        if (!items.empty() && c.w >= 480)
        {
            const std::string countStr = std::to_string(selected + 1) + " / " + std::to_string(items.size());
            const int cntFontH = std::max(14, 5 * s + 1);
            const int cntW = c.ModernTextWidth(countStr, cntFontH);
            const int pillW = cntW + 10 * s;
            const int pillH = 12 * s;
            const int px = c.w - pillW - 10 * s;
            const int py = (bandH - pillH) / 2;
            if (px > (c.w + tw) / 2 + 8 * s)
            {
                c.FillRound(px, py, pillW, pillH, pillH / 2, 0xCC1A1A22);
                c.OutlineRound(px, py, pillW, pillH, pillH / 2, 1, 0xFF383844);
                c.ModernText(px + 5 * s, py + (pillH - cntFontH) / 2, countStr, cntFontH, th.subSel, false);
            }
        }
        const int width = std::min(c.w - 24 * s, 1080);
        const int x = (c.w - width) / 2;
        struct Line { std::string text, value; int item; bool name; int h; };
        std::vector<Line> out;
        int selFirst = 0, selLast = 0;
        bool infoHeading = false;
        const int nameFontH = std::max(20, 9 * ts);
        const int descFontH = std::max(15, 6 * ts + 1);
        lineH = std::max(28, (UiLang::Tall() ? 18 : 16) * ts);
        const int descLineH = descFontH + std::max(4, 2 * ts);
        const int cardPadBot = std::max(3, 2 * ts);
        const int gapH = std::max(8, 5 * ts);
        const int descMaxPx = std::max(80, width - 22 * ts);
        for (int i = 0; i < (int)items.size(); i++)
        {
            const Setting& e = items[i];
            if (!e.key && !infoHeading)
            {
                out.push_back({ "", "", -1, false, gapH });
                infoHeading = true;
            }
            if (i == selected) selFirst = (int)out.size();
            const std::string value = e.key ? Shown(e) : "";
            const ControlKind kind = KindOf(e);
            const std::string niceVal = kind == CTRL_GROUP ? "" : ToNiceTitle(UiLang::Tr(value));
            const std::string niceName = ToNiceTitle(UiLang::Tr(e.name));
            const int extraCtrlW = kind == CTRL_TOGGLE ? 19 * ts : (kind == CTRL_CHOICE || kind == CTRL_ACTION ? 8 * ts : 0);
            const int ctrlW = value.empty() ? 0 : (kind == CTRL_GROUP ? 14 * ts : c.ModernTextWidth(niceVal, nameFontH) + 14 * ts + extraCtrlW);
            const int valReserve = ctrlW + (ctrlW > 0 ? 12 * ts : 0);
            const bool stacked = c.ModernTextWidth(niceName, nameFontH) + valReserve + 14 * ts > width;
            out.push_back({ niceName, stacked ? "" : value, i, true, lineH });
            if (stacked && !value.empty() && kind != CTRL_GROUP)
                for (const std::string& l : WrapModern(c, niceVal, descFontH, descMaxPx))
                    out.push_back({ l, "", i, false, descLineH });
            const std::string descTr = UiLang::Tr(e.text);
            const std::string niceDesc = group < 0 ? ToNiceTitle(descTr) : ToNiceSentence(descTr);
            for (const std::string& l : WrapModern(c, niceDesc, descFontH, descMaxPx))
                out.push_back({ l, "", i, false, descLineH });
            out.push_back({ "", "", i, false, cardPadBot });
            if (i == selected) selLast = (int)out.size() - 1;
            if (i + 1 < (int)items.size())
                out.push_back({ "", "", -1, false, gapH });
        }
        int top = (c.h > c.w ? 48 : 30) * s;
        const int dockH = 18 * s;
        const int bottom = c.h - dockH - 3 * s;
        const int availH = std::max(lineH, bottom - top);
        if (follow && !out.empty())
        {
            if (selFirst < scroll) scroll = selFirst;
            auto spanH = [&](int a, int b) {
                int sum = 0;
                for (int k = a; k <= b && k < (int)out.size(); k++) sum += out[k].h;
                return sum;
            };
            while (scroll < selFirst && spanH(scroll, selLast) > availH)
            {
                const int curIt = out[scroll].item;
                while (scroll < selFirst && out[scroll].item == curIt) scroll++;
                while (scroll < selFirst && out[scroll].item < 0) scroll++;
            }
            if (spanH(scroll, selLast) > availH && selFirst > scroll) scroll = selFirst;
        }
        int totalH = 0;
        for (const Line& l : out) totalH += l.h;
        if (group < 0 && totalH < availH)
        {
            top = top + std::max(0, (availH - totalH) / 2);
            scroll = 0;
        }
        else if (!out.empty())
        {
            scroll = std::clamp(scroll, 0, (int)out.size() - 1);
            // Pull scroll up if the tail leaves unused space at the bottom.
            while (scroll > 0)
            {
                int prev = scroll - 1;
                while (prev > 0 && out[prev].item < 0) prev--;
                const int prevIt = out[prev].item;
                while (prev > 0 && out[prev - 1].item == prevIt) prev--;
                int rem = 0;
                for (int k = prev; k < (int)out.size(); k++) rem += out[k].h;
                if (rem <= availH) scroll = prev;
                else break;
            }
        }
        rows.clear();
        lastCardBottom = 0;

        // Draw elevated frosted glass cards behind each visible item group before drawing text.
        const int cardRad = std::max(3, 4 * ts);
        const float t = AnimTime();
        const float pulse = 0.5f + 0.5f * sinf(t * 3.5f);
        int scanY = top;
        int endIdx = scroll;
        for (int i = scroll; i < (int)out.size(); )
        {
            if (out[i].item < 0)
            {
                if (scanY + out[i].h > bottom) break;
                scanY += out[i].h;
                i++;
                endIdx = i;
                continue;
            }
            const int it = out[i].item;
            int j = i;
            int cardTextH = 0;
            while (j < (int)out.size() && out[j].item == it)
            {
                cardTextH += out[j].h;
                j++;
            }
            if (scanY + cardTextH > bottom && i > scroll) break;
            if (scanY + out[i].h > bottom) break;
            int visJ = i;
            int visH = 0;
            while (visJ < j && scanY + visH + out[visJ].h <= bottom)
            {
                visH += out[visJ].h;
                visJ++;
            }
            const int cardY = scanY - 2 * ts;
            const int cardH = visH + 2 * ts;
            const bool sel = it == selected;
            if (sel)
            {
                const uint32_t glowCol = (th.frame & 0x00FFFFFF) | ((uint32_t)(22 + 16 * pulse) << 24);
                const uint32_t selTop = MixArgb(0xFF22222Cu, th.frame, 12, 100);
                const uint32_t selBot = MixArgb(0xFF16161Du, th.frame, 7, 100);
                const uint32_t selBd  = MixArgb(th.frame, 0xFFEAEAF0u, 32, 100);
                const uint32_t barCol = MixArgb(th.frame, 0xFFF4F4F8u, 20, 100);
                c.GlowRound(x - 6 * ts, cardY, width + 12 * ts, cardH, cardRad, 3 * ts, glowCol);
                c.FillGlass(x - 6 * ts, cardY, width + 12 * ts, cardH, cardRad, selTop, selBot, selBd, 1);
                c.FillRound(x - 4 * ts, cardY + 2 * ts, std::max(2, 2 * ts), cardH - 4 * ts, ts, barCol);
            }
            else
            {
                c.FillGlass(x - 6 * ts, cardY, width + 12 * ts, cardH, cardRad, 0xC0181820, 0xC0101015, 0xFF2A2A34, 1);
            }
            lastCardBottom = cardY + cardH;
            scanY += visH;
            endIdx = visJ;
            i = j;
            if (visJ < j) break;
        }

        int y = top;
        for (int i = scroll; i < endIdx; y += out[i].h, i++)
        {
            const Line& l = out[i];
            if (l.name) rows.push_back({ l.item, y });
            const bool sel = l.item == selected && l.item >= 0;
            if (l.name)
            {
                const bool info = !items[l.item].key;
                c.ModernText(x + 6 * ts, y + (l.h - nameFontH) / 2, l.text, nameFontH, info ? th.hint : sel ? th.nameSel : th.subSel);
                if (!l.value.empty())
                {
                    const Setting& item = items[l.item];
                    const ControlKind kind = KindOf(item);
                    const int pillH = std::max(nameFontH + 4 * ts, l.h - 4 * ts);
                    const int pillY = y + (l.h - pillH) / 2;
                    const int pillPadX = 6 * ts;
                    const int chevS = std::max(1, ts);
                    auto drawRightChevron = [&](int cx, int cy, uint32_t col) {
                        for (int r = -2; r <= 2; r++)
                            c.Fill(cx + (2 - std::abs(r)) * chevS, cy + r * chevS, chevS, chevS, col);
                    };
                    auto drawDownCaret = [&](int cx, int cy, uint32_t col) {
                        c.Fill(cx, cy - chevS, 5 * chevS, chevS, col);
                        c.Fill(cx + chevS, cy, 3 * chevS, chevS, col);
                        c.Fill(cx + 2 * chevS, cy + chevS, chevS, chevS, col);
                    };

                    if (kind == CTRL_GROUP)
                    {
                        const int pillW = 12 * ts;
                        const int pillX = x + width - pillW - 2 * ts;
                        const int pillRad = std::max(3, pillH / 3);
                        c.FillRound(pillX, pillY, pillW, pillH, pillRad, sel ? MixArgb(0xFF282832u, th.frame, 35, 100) : 0xB01B1B22u);
                        c.OutlineRound(pillX, pillY, pillW, pillH, pillRad, 1, sel ? th.frame : 0x803B3B48u);
                        drawRightChevron(pillX + pillW / 2 - (3 * chevS) / 2, pillY + pillH / 2, sel ? 0xFFFFFFFFu : th.subSel);
                    }
                    else if (kind == CTRL_TOGGLE)
                    {
                        const std::string v = ToNiceTitle(UiLang::Tr(l.value));
                        const int valW = c.ModernTextWidth(v, nameFontH);
                        const int trackW = 15 * ts;
                        const int trackH = std::max(7 * ts, std::min(pillH - 3 * ts, 9 * ts));
                        const int trackGap = 5 * ts;
                        const int pillW = pillPadX + valW + trackGap + trackW + pillPadX;
                        const int pillX = x + width - pillW - 2 * ts;
                        const int pillRad = std::max(3, pillH / 3);
                        const bool isOn = (l.value == "ON");
                        const bool isOff = (l.value == "OFF");
                        const uint32_t pillBg = sel ? 0xFF282832u : 0xA818181Fu;
                        const uint32_t pillBd = sel ? MixArgb(0xFFFFFFFFu, th.frame, 60, 100) : 0x803B3B48u;
                        c.FillRound(pillX, pillY, pillW, pillH, pillRad, pillBg);
                        c.OutlineRound(pillX, pillY, pillW, pillH, pillRad, 1, pillBd);
                        c.ModernText(pillX + pillPadX, y + (l.h - nameFontH) / 2, v, nameFontH, isOn ? 0xFFFFFFFFu : sel ? 0xFFEAEAF0u : th.subSel);
                        const int tx = pillX + pillPadX + valW + trackGap;
                        const int ty = pillY + (pillH - trackH) / 2;
                        const uint32_t trkCol = isOn ? th.frame : isOff ? 0xFF34343Eu : MixArgb(0xFF34343Eu, th.frame, 55, 100);
                        c.FillRound(tx, ty, trackW, trackH, trackH / 2, trkCol);
                        c.OutlineRound(tx, ty, trackW, trackH, trackH / 2, 1, isOn ? MixArgb(th.frame, 0xFFFFFFFFu, 25, 100) : 0xFF4E4E5Cu);
                        const int knob = std::max(4, trackH - 3 * std::max(1, ts / 2));
                        const int kx = isOn ? (tx + trackW - knob - (trackH - knob) / 2) : isOff ? (tx + (trackH - knob) / 2) : (tx + (trackW - knob) / 2);
                        c.FillRound(kx, ty + (trackH - knob) / 2, knob, knob, knob / 2, isOn ? 0xFFFFFFFFu : 0xFFD4D4DCu);
                    }
                    else if (kind == CTRL_ACTION)
                    {
                        const std::string v = ToNiceTitle(UiLang::Tr(l.value));
                        const int valW = c.ModernTextWidth(v, nameFontH);
                        const int chevGap = 5 * ts;
                        const int pillW = pillPadX + valW + chevGap + 3 * chevS + pillPadX;
                        const int pillX = x + width - pillW - 2 * ts;
                        const int pillRad = std::max(3, pillH / 3);
                        const uint32_t pillBg = sel ? MixArgb(0xFF282832u, th.frame, 55, 100) : 0xB01C1C24u;
                        const uint32_t pillBd = sel ? 0xFFFFFFFFu : MixArgb(0xFF3E3E4Cu, th.frame, 45, 100);
                        c.FillRound(pillX, pillY, pillW, pillH, pillRad, pillBg);
                        c.OutlineRound(pillX, pillY, pillW, pillH, pillRad, 1, pillBd);
                        c.ModernText(pillX + pillPadX, y + (l.h - nameFontH) / 2, v, nameFontH, sel ? 0xFFFFFFFFu : 0xFFE8E8F0u, sel);
                        drawRightChevron(pillX + pillPadX + valW + chevGap, pillY + pillH / 2, sel ? 0xFFFFFFFFu : th.frame);
                    }
                    else
                    {
                        const std::string v = ToNiceTitle(UiLang::Tr(l.value));
                        const int valW = c.ModernTextWidth(v, nameFontH);
                        const int caretGap = 5 * ts;
                        const int pillW = pillPadX + valW + caretGap + 5 * chevS + pillPadX;
                        const int pillX = x + width - pillW - 2 * ts;
                        const int pillRad = std::max(3, pillH / 3);
                        const uint32_t pillBg = sel ? MixArgb(0xFF282832u, th.frame, 30, 100) : 0xA818181Fu;
                        const uint32_t pillBd = sel ? th.frame : 0x803B3B48u;
                        c.FillRound(pillX, pillY, pillW, pillH, pillRad, pillBg);
                        c.OutlineRound(pillX, pillY, pillW, pillH, pillRad, 1, pillBd);
                        c.ModernText(pillX + pillPadX, y + (l.h - nameFontH) / 2, v, nameFontH, sel ? 0xFFFFFFFFu : th.name);
                        drawDownCaret(pillX + pillPadX + valW + caretGap, pillY + pillH / 2, sel ? th.frame : th.subSel);
                    }
                }
            }
            else if (!l.text.empty())
            {
                c.ModernText(x + 12 * ts, y + (l.h - descFontH) / 2, l.text, descFontH, sel ? 0xFFD8E4F8 : th.sub);
            }
        }
        if (scroll > 0) c.FillRound(c.w / 2 - 12 * s, top - 4 * s, 24 * s, s + 1, std::max(1, s / 2), th.frame);
        if (endIdx < (int)out.size()) c.FillRound(c.w / 2 - 12 * s, bottom + s, 24 * s, s + 1, std::max(1, s / 2), th.frame);
        c.FillGlass(0, c.h - dockH, c.w, dockH, 0, 0xFA141926, 0xFA0B0E16, 0xFF28344C, 1);

        struct DockItem { const char* badge; const char* label; };
        const DockItem dockItems[] = {
            { "A", group < 0 ? "OPEN" : "CHANGE" }, { "B", "BACK" }
        };
        const int itemCount = 2;
        const int bh = 12 * s;
        const int dockFontH = std::max(16, 5 * s + 2);
        int totalW = 0;
        int widths[itemCount];
        for (int i = 0; i < itemCount; i++)
        {
            const std::string niceLabel = ToNiceTitle(UiLang::Tr(dockItems[i].label));
            const int bw = c.ButtonBadgeWidth(dockItems[i].badge, s);
            widths[i] = bw + c.ModernTextWidth(niceLabel, dockFontH) + 6 * s;
            totalW += widths[i];
        }
        const int itemGap = 16 * s;
        totalW += (itemCount - 1) * itemGap;

        if (totalW <= c.w - 16 * s)
        {
            int dx = (c.w - totalW) / 2;
            const int by = c.h - dockH + (dockH - bh) / 2;
            for (int i = 0; i < itemCount; i++)
            {
                c.DrawButtonBadge(dx, by, dockItems[i].badge, s, 0xFF222B3D, 0xFFFFFFFF, 0xFF3D4B66);
                const std::string niceLabel = ToNiceTitle(UiLang::Tr(dockItems[i].label));
                const int bw = c.ButtonBadgeWidth(dockItems[i].badge, s);
                c.ModernText(dx + bw + 5 * s, by + (bh - dockFontH) / 2, niceLabel, dockFontH, 0xFFD8E2F0);
                dx += widths[i] + itemGap;
            }
        }
        else
        {
            const int hintH = std::max(11, 4 * s);
            const std::string niceHint = ToNiceTitle(UiLang::Tr(hint));
            const int hw = c.ModernTextWidth(niceHint, hintH);
            c.ModernText((c.w - hw) / 2, c.h - dockH + (dockH - hintH) / 2, niceHint, hintH, th.pokemon ? 0xFFDBE9FAu : th.hint);
        }
    }
};

// Centered frosted-glass modal dialog drawn over a full-screen scrim so synchronous status
// updates (e.g. checking/downloading/installing updates or icons) always appear cleanly in front.
inline void DrawStatusModal(Canvas& c, const std::string& title, const std::string& message,
                            const std::string& detail = std::string(), const std::string& hint = std::string(),
                            bool busy = false, int progressPct = -1, const Theme& th = Theme())
{
    const int s = std::max(1, std::min(c.w, c.h) / 240);
    c.FillBlend(0, 0, c.w, c.h, 0xC8050812);

    const int mw = std::min(c.w - 28 * s, 210 * s);
    const int innerW = std::max(120, mw - 24 * s);
    const int titleH = std::max(18, 7 * s);
    const int msgH = std::max(16, 6 * s);
    const int detH = std::max(14, 5 * s);
    const int hintH = std::max(13, 5 * s);

    const std::string trTitle = title.empty() ? std::string() : ToNiceTitle(UiLang::Tr(title));
    const std::string trMsg = message.empty() ? std::string() : ToNiceSentence(UiLang::Tr(message));
    const std::string trDet = detail.empty() ? std::string() : ToNiceSentence(UiLang::Tr(detail));
    const std::string trHint = (busy || hint.empty()) ? std::string() : ToNiceTitle(UiLang::Tr(hint));

    const int charMax = std::max(24, innerW / std::max(6, msgH / 2));
    const std::vector<std::string> msgLines = trMsg.empty() ? std::vector<std::string>{} : Wrap(trMsg, charMax);
    const std::vector<std::string> detLines = trDet.empty() ? std::vector<std::string>{} : Wrap(trDet, charMax + 6);
    int usedMsgH = msgH;
    for (const std::string& line : msgLines)
        while (usedMsgH > 12 && ModernTextWidth(line, usedMsgH) > innerW) --usedMsgH;
    int usedDetH = detH;
    for (const std::string& line : detLines)
        while (usedDetH > 10 && ModernTextWidth(line, usedDetH) > innerW) --usedDetH;

    int mh = 18 * s;
    if (!trTitle.empty()) mh += titleH + 8 * s;
    if (!msgLines.empty()) mh += (int)msgLines.size() * (usedMsgH + 4 * s) + 4 * s;
    if (busy || progressPct >= 0) mh += 10 * s;
    if (!detLines.empty()) mh += (int)detLines.size() * (usedDetH + 3 * s) + 4 * s;
    if (!trHint.empty()) mh += hintH + 10 * s;
    mh = std::min(c.h - 24 * s, std::max(mh, 54 * s));

    const int mx = (c.w - mw) / 2;
    const int my = (c.h - mh) / 2;
    const int rad = std::max(6, 5 * s);

    c.ShadowRound(mx, my, mw, mh, rad, 3 * s, 140);
    c.GlowRound(mx, my, mw, mh, rad, 2 * s, (th.frame & 0x00FFFFFFu) | 0x44000000u);
    c.FillGlass(mx, my, mw, mh, rad, 0xFC1E2A3F, 0xFC101726, th.frame, std::max(1, s / 2 + 1));
    c.FillRound(mx + 6 * s, my + s + 1, mw - 12 * s, std::max(2, s), std::max(1, s / 2), th.frame);

    int y = my + 10 * s;
    if (!trTitle.empty())
    {
        const int tw = ModernTextWidth(trTitle, titleH);
        ModernText(c, mx + (mw - tw) / 2, y, trTitle, titleH, th.title, true);
        y += titleH + 6 * s;
        c.Fill(mx + 14 * s, y - 3 * s, mw - 28 * s, 1, 0x44FFFFFF);
    }

    for (const std::string& line : msgLines)
    {
        const int lw = ModernTextWidth(line, usedMsgH);
        ModernText(c, mx + std::max(12 * s, (mw - lw) / 2), y, line, usedMsgH, 0xFFFFFFFF, true);
        y += usedMsgH + 4 * s;
    }

    if (progressPct >= 0)
    {
        const int pct = std::min(100, std::max(0, progressPct));
        const int barW = mw - 32 * s;
        const int barH = std::max(6, 3 * s);
        const int barX = mx + (mw - barW) / 2;
        const int barY = y + 2 * s;
        c.FillRound(barX, barY, barW, barH, barH / 2, 0xFF0E1524);
        c.OutlineRound(barX, barY, barW, barH, barH / 2, 1, 0xFF334766);
        const int fillW = barW * pct / 100;
        if (fillW > barH / 2)
            c.FillRound(barX, barY, fillW, barH, barH / 2, th.frame);
        y += barH + 7 * s;
    }
    else if (busy)
    {
        const float t = AnimTime();
        const int dotR = std::max(3, s + 1);
        const int dotGap = 7 * s;
        const int dotsW = 3 * dotR * 2 + 2 * (dotGap - dotR * 2);
        const int dx0 = mx + (mw - dotsW) / 2;
        const int dy = y + 2 * s;
        for (int i = 0; i < 3; i++)
        {
            const float ph = 0.45f + 0.55f * fabsf(sinf(t * 4.2f - i * 0.7f));
            const uint8_t a = (uint8_t)(90 + ph * 165);
            const uint32_t col = (th.frame & 0x00FFFFFFu) | ((uint32_t)a << 24);
            c.FillRound(dx0 + i * dotGap, dy, dotR * 2, dotR * 2, dotR, col);
        }
        y += dotR * 2 + 7 * s;
    }

    for (const std::string& line : detLines)
    {
        const int lw = ModernTextWidth(line, usedDetH);
        ModernText(c, mx + std::max(12 * s, (mw - lw) / 2), y, line, usedDetH, th.sub, false);
        y += usedDetH + 3 * s;
    }

    if (!trHint.empty())
    {
        const int pillH = hintH + 6 * s;
        const int pillW = ModernTextWidth(trHint, hintH) + 14 * s;
        const int px = mx + (mw - pillW) / 2;
        const int py = my + mh - pillH - 7 * s;
        c.FillRound(px, py, pillW, pillH, pillH / 2, 0xFF1A253B);
        c.OutlineRound(px, py, pillW, pillH, pillH / 2, 1, 0xFF3E5278);
        ModernText(c, px + 7 * s, py + (pillH - hintH) / 2, trHint, hintH, th.title, false);
    }
}

}
