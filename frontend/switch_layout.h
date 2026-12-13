#pragma once
// Nintendo Switch SD card directory layout and idempotent backwards-compatible migration.
// All runtime, save, state, backup, cheat, icon, configuration and log files stay organised
// inside sdmc:/switch/nosplitnx/ without littering the SD root, /switch/, or roms/.
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

namespace SwitchLayout
{
namespace fs = std::filesystem;

struct Paths
{
    std::string root;
    std::string roms;
    std::string saves;
    std::string states;
    std::string backups;
    std::string cheats;
    std::string icons;
    std::string config;
    std::string cache;
    std::string logs;
    std::string settingsCfg;
    std::string gbaSettingsIni;
    std::string pokedaisyGba;
    std::string pokedaisyDs;
    std::string gameLog;
    std::string prevLog;
};

inline std::string TrimTrailingSlashes(std::string s)
{
    while (s.size() > 1 && (s.back() == '/' || s.back() == '\\'))
    {
        // Keep "sdmc:/" normalized as "sdmc:/" only if nothing follows, otherwise trim.
        if (s == "sdmc:/") break;
        s.pop_back();
    }
    return s;
}

inline std::string LowerAscii(std::string s)
{
    for (char& c : s) c = (char)std::tolower((unsigned char)c);
    return s;
}

// Resolve the NoSplitNX root folder from argv[0].
// If the .nro sits directly in sdmc:/ or sdmc:/switch/, keep all data inside
// sdmc:/switch/nosplitnx so the SD root and /switch/ never receive config/save folders.
inline std::string ResolveRootDir(const char* argv0, const char* fallback = "sdmc:/switch/nosplitnx")
{
    const std::string def = fallback && fallback[0] ? TrimTrailingSlashes(fallback) : "sdmc:/switch/nosplitnx";
    if (!argv0 || strncmp(argv0, "sdmc:/", 6) != 0) return def;
    const std::string self(argv0);
    const size_t slash = self.find_last_of("/\\");
    if (slash == std::string::npos || slash <= 5) return def;
    std::string parent = TrimTrailingSlashes(self.substr(0, slash));
    const std::string low = LowerAscii(parent);
    if (low == "sdmc:" || low == "sdmc:/" || low == "sdmc:/switch") return def;
    return parent;
}

inline Paths MakePaths(const std::string& rootDir)
{
    const std::string r = TrimTrailingSlashes(rootDir.empty() ? "sdmc:/switch/nosplitnx" : rootDir);
    Paths p;
    p.root = r;
    p.roms = r + "/roms";
    p.saves = r + "/saves";
    p.states = r + "/states";
    p.backups = r + "/backups";
    p.cheats = r + "/cheats";
    p.icons = r + "/icons";
    p.config = r + "/config";
    p.cache = p.config + "/cache";
    p.logs = r + "/logs";
    p.settingsCfg = p.config + "/settings.cfg";
    p.gbaSettingsIni = p.config + "/gba-settings.ini";
    p.pokedaisyGba = p.config + "/pokedaisy";
    p.pokedaisyDs = p.config + "/pokedaisy-ds";
    p.gameLog = p.logs + "/game.log";
    p.prevLog = p.logs + "/game-previous.log";
    return p;
}

inline std::string Basename(const std::string& path)
{
    const size_t slash = path.find_last_of("/\\");
    return slash == std::string::npos ? path : path.substr(slash + 1);
}

inline std::string DsQuickStatePath(const std::string& savePath, const std::string& stateDir)
{
    if (stateDir.empty()) return savePath + ".state";
    return TrimTrailingSlashes(stateDir) + "/" + Basename(savePath) + ".state";
}

inline std::string BackupDirFor(const std::string& savePath, const std::string& backupDir)
{
    if (!backupDir.empty()) return TrimTrailingSlashes(backupDir);
    const fs::path p = fs::u8path(savePath);
    return ((p.has_parent_path() ? p.parent_path() : fs::path(".")) / "backups").u8string();
}

namespace detail
{
inline bool MoveFileIfAbsent(const fs::path& src, const fs::path& dst, std::vector<std::string>* notes)
{
    std::error_code ec;
    const auto st = fs::symlink_status(src, ec);
    if (ec || !fs::exists(st) || fs::is_symlink(st) || !fs::is_regular_file(st)) return false;

    const auto dstSt = fs::symlink_status(dst, ec);
    if (ec && ec != std::errc::no_such_file_or_directory) return false;
    if (fs::exists(dstSt))
    {
        if (notes) notes->push_back("[layout] kept existing " + dst.u8string() + " (skipped " + src.u8string() + ")");
        return false;
    }

    if (dst.has_parent_path()) fs::create_directories(dst.parent_path(), ec);
    ec.clear();
    fs::rename(src, dst, ec);
    if (!ec)
    {
        if (notes) notes->push_back("[layout] moved " + src.u8string() + " -> " + dst.u8string());
        return true;
    }

    const uintmax_t srcSize = fs::file_size(src, ec);
    if (ec) return false;
    const fs::path tmp = fs::u8path(dst.u8string() + ".mig-tmp");
    fs::remove(tmp, ec);
    ec.clear();
    if (!fs::copy_file(src, tmp, fs::copy_options::overwrite_existing, ec) || ec)
    {
        std::error_code e2;
        fs::remove(tmp, e2);
        return false;
    }
    const uintmax_t tmpSize = fs::file_size(tmp, ec);
    if (ec || tmpSize != srcSize)
    {
        std::error_code e2;
        fs::remove(tmp, e2);
        return false;
    }
    fs::rename(tmp, dst, ec);
    if (ec)
    {
        std::error_code e2;
        fs::remove(tmp, e2);
        return false;
    }
    fs::remove(src, ec);
    if (notes) notes->push_back("[layout] copied+removed " + src.u8string() + " -> " + dst.u8string());
    return true;
}

inline void MergeDirIfAbsent(const fs::path& srcDir, const fs::path& dstDir, std::vector<std::string>* notes)
{
    std::error_code ec;
    const auto st = fs::symlink_status(srcDir, ec);
    if (ec || !fs::exists(st) || fs::is_symlink(st) || !fs::is_directory(st)) return;
    fs::create_directories(dstDir, ec);

    std::vector<fs::path> children;
    for (fs::directory_iterator it(srcDir, ec), end; !ec && it != end; it.increment(ec))
        children.push_back(it->path());

    for (const fs::path& child : children)
    {
        const auto cst = fs::symlink_status(child, ec);
        if (ec || fs::is_symlink(cst)) continue;
        const fs::path target = dstDir / child.filename();
        if (fs::is_directory(cst))
            MergeDirIfAbsent(child, target, notes);
        else if (fs::is_regular_file(cst))
            MoveFileIfAbsent(child, target, notes);
    }

    ec.clear();
    if (fs::is_empty(srcDir, ec) && !ec) fs::remove(srcDir, ec);
}

inline bool IsDsOrGbaStateName(const std::string& name)
{
    return name.find(".sav.state") != std::string::npos ||
           name.find(".sav.auto") != std::string::npos ||
           name.find(".sav.retry") != std::string::npos ||
           (name.size() >= 3 && name.compare(name.size() - 3, 3, ".ss") == 0) ||
           name.find(".ss.") != std::string::npos;
}

inline bool IsCacheFileName(const std::string& name)
{
    return name == "rom-list.txt" || name == "gba-rom-list.txt" ||
           (name.rfind("gba-rom-list-", 0) == 0 && name.size() > 4 &&
            name.compare(name.size() - 4, 4, ".txt") == 0);
}

inline bool LooksLikeNoSplitConfig(const fs::path& p)
{
    std::ifstream f(p);
    if (!f) return false;
    std::string line;
    int checked = 0;
    while (std::getline(f, line) && checked++ < 64)
    {
        for (const char* prefix : { "wide_lines=", "list_colour=", "list_lang=", "battle_buttons=",
                                    "auto_state=", "auto_resume=", "fps60=", "update_channel=" })
        {
            if (line.rfind(prefix, 0) == 0) return true;
        }
    }
    return false;
}
} // namespace detail

// Create the organised folder hierarchy and migrate any legacy root/saves/roms files into place.
// Safe to run every startup: existing destination files are never overwritten.
inline void Migrate(const std::string& rootDir, const char* argv0 = nullptr, std::vector<std::string>* notes = nullptr)
{
    const Paths p = MakePaths(rootDir);
    std::error_code ec;
    for (const std::string& d : { p.root, p.roms, p.saves, p.states, p.backups, p.cheats, p.icons,
                                  p.config, p.cache, p.pokedaisyGba, p.pokedaisyDs, p.logs })
    {
        fs::create_directories(fs::u8path(d), ec);
        ec.clear();
    }

    const fs::path root = fs::u8path(p.root);
    const fs::path cfg = fs::u8path(p.config);

    // 1. Config files and PokeDaisy data directories from root -> config/
    detail::MoveFileIfAbsent(root / "settings.cfg", fs::u8path(p.settingsCfg), notes);
    detail::MoveFileIfAbsent(root / "ssrecomp.cfg", fs::u8path(p.settingsCfg), notes);
    if (argv0 && argv0[0])
    {
        const fs::path selfParent = fs::u8path(argv0).parent_path();
        const std::string lowParent = LowerAscii(TrimTrailingSlashes(selfParent.u8string()));
        if (!selfParent.empty() && selfParent != root &&
            (lowParent.size() >= 7 && lowParent.compare(lowParent.size() - 7, 7, "/switch") == 0))
        {
            const fs::path legacySwitchCfg = selfParent / "settings.cfg";
            if (detail::LooksLikeNoSplitConfig(legacySwitchCfg))
                detail::MoveFileIfAbsent(legacySwitchCfg, fs::u8path(p.settingsCfg), notes);
        }
    }
    detail::MoveFileIfAbsent(root / "gba-settings.ini", fs::u8path(p.gbaSettingsIni), notes);
    detail::MoveFileIfAbsent(root / "sgdb_api_key.txt", cfg / "sgdb_api_key.txt", notes);
    detail::MoveFileIfAbsent(root / "sgdb.key", cfg / "sgdb.key", notes);
    detail::MergeDirIfAbsent(root / "pokedaisy", fs::u8path(p.pokedaisyGba), notes);
    detail::MergeDirIfAbsent(root / "pokedaisy-ds", fs::u8path(p.pokedaisyDs), notes);

    // 2. Logs -> logs/
    detail::MoveFileIfAbsent(root / "game.log", fs::u8path(p.gameLog), notes);
    detail::MoveFileIfAbsent(root / "game-previous.log", fs::u8path(p.prevLog), notes);

    // 3. Root background image -> icons/
    for (const char* bg : { "background.jpg", "background.png", "background.jpeg" })
        detail::MoveFileIfAbsent(root / bg, fs::u8path(p.icons) / bg, notes);

    // 4. Legacy root runtime markers -> config/cache/
    for (const char* marker : { "start-chosen", "jit-starting", "fastmem-starting" })
        detail::MoveFileIfAbsent(root / marker, fs::u8path(p.cache) / marker, notes);

    // 5. saves/ cleanup: backups -> backups/, states -> states/, rom-list caches -> config/cache/, firmware -> config/
    const fs::path savesDir = fs::u8path(p.saves);
    detail::MergeDirIfAbsent(savesDir / "backups", fs::u8path(p.backups), notes);
    detail::MoveFileIfAbsent(savesDir / "firmware.bin", cfg / "firmware.bin", notes);
    {
        std::vector<fs::path> entries;
        for (fs::directory_iterator it(savesDir, ec), end; !ec && it != end; it.increment(ec))
            entries.push_back(it->path());
        for (const fs::path& item : entries)
        {
            const std::string name = item.filename().u8string();
            if (detail::IsDsOrGbaStateName(name))
                detail::MoveFileIfAbsent(item, fs::u8path(p.states) / name, notes);
            else if (detail::IsCacheFileName(name))
                detail::MoveFileIfAbsent(item, fs::u8path(p.cache) / name, notes);
        }
    }

    // 6. roms/<sub?>/saves and roms/<sub?>/cheats created by older builds -> top-level saves/ & cheats/
    {
        std::vector<fs::path> romDirs;
        ec.clear();
        for (fs::directory_iterator it(fs::u8path(p.roms), ec), end; !ec && it != end; it.increment(ec))
        {
            const auto st = fs::symlink_status(it->path(), ec);
            if (!ec && fs::is_directory(st) && !fs::is_symlink(st)) romDirs.push_back(it->path());
        }
        for (const fs::path& sub : romDirs)
        {
            const fs::path subSaves = sub / "saves";
            if (fs::is_directory(fs::symlink_status(subSaves, ec)))
            {
                detail::MergeDirIfAbsent(subSaves / "backups", fs::u8path(p.backups), notes);
                detail::MergeDirIfAbsent(subSaves / "cheats", fs::u8path(p.cheats), notes);
                std::vector<fs::path> subFiles;
                ec.clear();
                for (fs::directory_iterator it(subSaves, ec), end; !ec && it != end; it.increment(ec))
                    subFiles.push_back(it->path());
                for (const fs::path& f : subFiles)
                {
                    const std::string n = f.filename().u8string();
                    if (detail::IsDsOrGbaStateName(n))
                        detail::MoveFileIfAbsent(f, fs::u8path(p.states) / n, notes);
                    else if (detail::IsCacheFileName(n))
                        detail::MoveFileIfAbsent(f, fs::u8path(p.cache) / n, notes);
                    else
                        detail::MoveFileIfAbsent(f, savesDir / n, notes);
                }
                ec.clear();
                if (fs::is_empty(subSaves, ec) && !ec) fs::remove(subSaves, ec);
            }
            const fs::path subCheats = sub / "cheats";
            if (fs::is_directory(fs::symlink_status(subCheats, ec)))
                detail::MergeDirIfAbsent(subCheats, fs::u8path(p.cheats), notes);
        }
    }

    // 7. Remove leftover empty root update folder if present.
    const fs::path oldUp = root / "update";
    if (fs::is_directory(fs::symlink_status(oldUp, ec)) && fs::is_empty(oldUp, ec))
        fs::remove(oldUp, ec);
}

} // namespace SwitchLayout
