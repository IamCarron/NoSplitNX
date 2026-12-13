#pragma once
// The GBA games in the all-games list (launcher.h), from Pokemon GBA Widescreen built in
// (embed.h, SSR_GBA): each as a Launcher::Game of the GBA section, with its box art.
#ifdef SSR_GBA
#include <dirent.h>
#include <map>
#include <string>
#include <sys/stat.h>
#include <vector>

#include "embed.h"
#include "launcher.h"

namespace GbaGames
{

// The game code the list goes by (Launcher::Order, a desktop shortcut's --game): the cartridge's
// own, except Ultra Violet's (a FireRed hack: BPRE too).
inline std::string CodeOf(const std::string& key)
{
    static const struct { const char* key; const char* code; } kCodes[] = {
        { "emerald", "BPEE" }, { "emeraldfr", "BPEF" }, { "emeraldde", "BPED" },
        { "emeraldes", "BPES" }, { "emeraldit", "BPEI" }, { "emeraldjp", "BPEJ" },
        { "ultraviolet", "UV22" },
        { "firered", "BPRE" }, { "fireredfr", "BPRF" }, { "fireredde", "BPRD" },
        { "fireredes", "BPRS" }, { "fireredit", "BPRI" },
        { "leafgreen", "BPGE" }, { "leafgreenfr", "BPGF" }, { "leafgreende", "BPGD" },
        { "leafgreenes", "BPGS" }, { "leafgreenit", "BPGI" },
        { "ruby", "AXVE" }, { "rubyde", "AXVD" }, { "rubyfr", "AXVF" },
        { "rubyes", "AXVS" }, { "rubyit", "AXVI" }, { "rubyjp", "AXVJ" },
        { "sapphire", "AXPE" }, { "sapphirede", "AXPD" }, { "sapphirefr", "AXPF" },
        { "sapphirees", "AXPS" }, { "sapphireit", "AXPI" }, { "sapphirejp", "AXPJ" },
    };
    for (const auto& kv : kCodes)
        if (key == kv.key) return kv.code;
    std::string up = "GBA-";
    for (char c : key) up += (char)toupper((unsigned char)c);
    return up;
}

// Adds the GBA games in roms (saves in saves) to games; their pictures read once (artCache, by
// the ROM's path).
inline void Add(const std::string& roms, const std::string& saves, std::vector<Launcher::Game>& games,
                std::map<std::string, std::vector<uint32_t>>& artCache, const std::string& cacheDir = "")
{
    for (const GbaWide::ListGame& l : GbaWide::Find(roms, saves, cacheDir))
    {
        Launcher::Game g;
        g.platform = l.isGb ? Launcher::GB : Launcher::GBA;
        g.rom = l.file;
        g.folder = saves;
        g.code = l.isGb ? ("GB-" + l.key) : CodeOf(l.key);
        g.name = l.name;
        g.saveName = l.key + ".sav";
        g.known = true; // (any GBA / GB / GBC game plays: with widescreen when supported)
        g.hack = l.hack;
        g.hasSave = l.hasSave;
        auto it = artCache.find(g.rom);
        if (it == artCache.end())
        {
            const unsigned char* jpeg = nullptr;
            size_t size = 0;
            if (!l.art.empty() && GbaWide::Art(l.art, jpeg, size)) Launcher::LoadArt(jpeg, size, g.art);
            it = artCache.emplace(g.rom, g.art).first;
        }
        g.art = it->second;
        games.push_back(std::move(g));
    }
}

// The GBA / GB / GBC games in a roms folder (saves in saves), and in GBA / GB / GBC subfolders
// inside it (any case): all saves go into the main saves folder so roms/ holds ROMs only.
inline void AddWithGbaFolder(const std::string& roms, const std::string& saves, std::vector<Launcher::Game>& games,
                             std::map<std::string, std::vector<uint32_t>>& artCache, const std::string& cacheDir = "")
{
    const size_t before = games.size();
    Add(roms, saves, games, artCache, cacheDir);
    const size_t mine = games.size();
    std::vector<std::pair<std::string, std::string>> subs;
    if (DIR* d = opendir(roms.c_str()))
    {
        while (dirent* e = readdir(d))
        {
            std::string n = e->d_name;
            for (char& ch : n) ch = (char)tolower((unsigned char)ch);
            struct stat st;
            if ((n == "gba" || n == "gb" || n == "gbc") && stat((roms + "/" + e->d_name).c_str(), &st) == 0 && S_ISDIR(st.st_mode))
                subs.push_back({ roms + "/" + e->d_name, n });
        }
        closedir(d);
    }
    for (const auto& sub : subs)
    {
        const size_t from = games.size();
        Add(sub.first, saves, games, artCache, cacheDir);
        const std::string label = sub.second == "gb" ? "IN GB FOLDER" : sub.second == "gbc" ? "IN GBC FOLDER" : "IN GBA FOLDER";
        for (size_t i = from; i < games.size(); i++)
            for (size_t j = before; j < mine; j++)
                if (games[j].code == games[i].code) games[i].where = label;
    }
}

}
#endif
