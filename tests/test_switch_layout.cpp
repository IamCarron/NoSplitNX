#include "switch_layout.h"
#include "save_backups.h"
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

namespace fs = std::filesystem;

static void WriteFile(const fs::path& p, const std::string& content)
{
    fs::create_directories(p.parent_path());
    std::ofstream f(p, std::ios::binary);
    f << content;
}

static std::string ReadFileStr(const fs::path& p)
{
    std::ifstream f(p, std::ios::binary);
    return std::string((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
}

int main()
{
    // 1. ResolveRootDir never puts folders directly into SD root or /switch/.
    assert(SwitchLayout::ResolveRootDir("sdmc:/switch/nosplitnx/nosplitnx.nro") == "sdmc:/switch/nosplitnx");
    assert(SwitchLayout::ResolveRootDir("sdmc:/switch/nosplitnx.nro") == "sdmc:/switch/nosplitnx");
    assert(SwitchLayout::ResolveRootDir("sdmc:/nosplitnx.nro") == "sdmc:/switch/nosplitnx");
    assert(SwitchLayout::ResolveRootDir("sdmc:/switch/custom-nsx/nosplitnx.nro") == "sdmc:/switch/custom-nsx");
    assert(SwitchLayout::ResolveRootDir(nullptr) == "sdmc:/switch/nosplitnx");

    // 2. DsQuickStatePath and BackupDirFor preserve default non-Switch behaviour and support custom dirs.
    assert(SwitchLayout::DsQuickStatePath("/tmp/saves/black2.sav", "") == "/tmp/saves/black2.sav.state");
    assert(SwitchLayout::DsQuickStatePath("/tmp/saves/black2.sav", "/tmp/states") == "/tmp/states/black2.sav.state");
    assert(SwitchLayout::BackupDirFor("/tmp/saves/black2.sav", "") == "/tmp/saves/backups");
    assert(SwitchLayout::BackupDirFor("/tmp/saves/black2.sav", "/tmp/backups/") == "/tmp/backups");

    const fs::path tmp = fs::temp_directory_path() / "nosplitnx_switch_layout_test";
    fs::remove_all(tmp);
    const fs::path switchDir = tmp / "switch";
    const fs::path root = switchDir / "nosplitnx";

    // 3. Legacy layout migration without losing or overwriting data.
    WriteFile(root / "settings.cfg", "list_colour=crimson\nauto_state=1\n");
    WriteFile(root / "ssrecomp.cfg", "list_colour=blue\n");
    WriteFile(switchDir / "settings.cfg", "wide_lines=720\n");
    WriteFile(root / "gba-settings.ini", "scaling=sharp\n");
    WriteFile(root / "sgdb_api_key.txt", "my-secret-key\n");
    WriteFile(root / "pokedaisy/settings.ini", "hud=1\n");
    WriteFile(root / "pokedaisy-ds/settings.ini", "hud=0\n");
    WriteFile(root / "game.log", "new log");
    WriteFile(root / "game-previous.log", "old log");
    WriteFile(root / "background.png", "bgbytes");
    WriteFile(root / "start-chosen", "1");
    WriteFile(root / "jit-starting", "1");
    WriteFile(root / "fastmem-starting", "1");

    WriteFile(root / "saves/black2.sav", "MAIN_B2_SAVE_DATA");
    WriteFile(root / "saves/firmware.bin", "FWDATA");
    WriteFile(root / "saves/backups/black2-20261201-100000.sav", "OLD_B2_SAVE");
    WriteFile(root / "saves/black2.sav.state", "QUICK");
    WriteFile(root / "saves/black2.sav.state.slot1", "SLOT1");
    WriteFile(root / "saves/black2.sav.state.slot1.bmp", "BMP1");
    WriteFile(root / "saves/black2.sav.state.auto-deadbeef-512", "AUTO");
    WriteFile(root / "saves/black2.sav.retry", "RETRY");
    WriteFile(root / "saves/gba-rom-list-1234abcd.txt", "cache");
    WriteFile(root / "saves/rom-list.txt", "cache2");

    WriteFile(root / "roms/GBA/emerald.gba", "ROMBYTES");
    WriteFile(root / "roms/GBA/saves/emerald.sav", "EMERALD_SAVE");
    WriteFile(root / "roms/GBA/saves/backups/emerald-20261201-090000.sav", "OLD_EM");
    WriteFile(root / "roms/GBA/cheats/emerald-on.txt", "INSTANT TEXT\n");

    std::vector<std::string> notes;
    const std::string fakeSelf = (switchDir / "nosplitnx.nro").u8string();
    SwitchLayout::Migrate(root.u8string(), fakeSelf.c_str(), &notes);

    // Verify organised layout destinations.
    assert(ReadFileStr(root / "config/settings.cfg") == "list_colour=crimson\nauto_state=1\n");
    assert(ReadFileStr(root / "config/gba-settings.ini") == "scaling=sharp\n");
    assert(ReadFileStr(root / "config/sgdb_api_key.txt") == "my-secret-key\n");
    assert(ReadFileStr(root / "config/pokedaisy/settings.ini") == "hud=1\n");
    assert(ReadFileStr(root / "config/pokedaisy-ds/settings.ini") == "hud=0\n");
    assert(ReadFileStr(root / "config/firmware.bin") == "FWDATA");
    assert(ReadFileStr(root / "config/cache/gba-rom-list-1234abcd.txt") == "cache");
    assert(ReadFileStr(root / "config/cache/rom-list.txt") == "cache2");
    assert(ReadFileStr(root / "config/cache/start-chosen") == "1");
    assert(ReadFileStr(root / "config/cache/jit-starting") == "1");
    assert(ReadFileStr(root / "config/cache/fastmem-starting") == "1");
    assert(ReadFileStr(root / "logs/game.log") == "new log");
    assert(ReadFileStr(root / "logs/game-previous.log") == "old log");
    assert(ReadFileStr(root / "icons/background.png") == "bgbytes");

    assert(ReadFileStr(root / "saves/black2.sav") == "MAIN_B2_SAVE_DATA");
    assert(ReadFileStr(root / "saves/emerald.sav") == "EMERALD_SAVE");
    assert(ReadFileStr(root / "backups/black2-20261201-100000.sav") == "OLD_B2_SAVE");
    assert(ReadFileStr(root / "backups/emerald-20261201-090000.sav") == "OLD_EM");
    assert(ReadFileStr(root / "states/black2.sav.state") == "QUICK");
    assert(ReadFileStr(root / "states/black2.sav.state.slot1") == "SLOT1");
    assert(ReadFileStr(root / "states/black2.sav.state.slot1.bmp") == "BMP1");
    assert(ReadFileStr(root / "states/black2.sav.state.auto-deadbeef-512") == "AUTO");
    assert(ReadFileStr(root / "states/black2.sav.retry") == "RETRY");
    assert(ReadFileStr(root / "cheats/emerald-on.txt") == "INSTANT TEXT\n");

    // Verify roms/GBA has no stray saves/ or cheats/ left behind, and root is clean.
    assert(!fs::exists(root / "roms/GBA/saves"));
    assert(!fs::exists(root / "roms/GBA/cheats"));
    assert(!fs::exists(root / "saves/backups"));
    assert(!fs::exists(root / "saves/black2.sav.state"));
    assert(!fs::exists(root / "saves/gba-rom-list-1234abcd.txt"));
    assert(!fs::exists(root / "settings.cfg"));
    assert(!fs::exists(root / "pokedaisy"));
    assert(!fs::exists(root / "pokedaisy-ds"));
    assert(!fs::exists(root / "game.log"));

    // 4. Verify non-overwrite safety and idempotency when newer target files exist.
    WriteFile(root / "settings.cfg", "list_colour=stale\n");
    WriteFile(root / "config/settings.cfg", "list_colour=fresh\n");
    std::vector<std::string> secondNotes;
    SwitchLayout::Migrate(root.u8string(), fakeSelf.c_str(), &secondNotes);
    assert(ReadFileStr(root / "config/settings.cfg") == "list_colour=fresh\n");

    // 5. Verify SaveBackups::List and Restore work with custom backups/ directory.
    const auto entries = SaveBackups::List((root / "saves/black2.sav").u8string(), (root / "backups").u8string());
    assert(entries.size() == 1);
    std::vector<unsigned char> restored;
    std::string err;
    assert(SaveBackups::Restore((root / "saves/black2.sav").u8string(), entries[0].path, 11, restored, err, (root / "backups").u8string()));
    assert(ReadFileStr(root / "saves/black2.sav") == "OLD_B2_SAVE");

    // 6. Verify legacy switch/settings.cfg migration when config/settings.cfg didn't exist yet.
    fs::remove(root / "settings.cfg");
    fs::remove(root / "ssrecomp.cfg");
    fs::remove(root / "config/settings.cfg");
    SwitchLayout::Migrate(root.u8string(), fakeSelf.c_str(), nullptr);
    assert(ReadFileStr(root / "config/settings.cfg") == "wide_lines=720\n");
    assert(!fs::exists(switchDir / "settings.cfg"));

    fs::remove_all(tmp);
    std::cout << "SwitchLayout tests passed\n";
    return 0;
}
