#include "../pokedaisy/ds/ds_bridge.h"
#include <array>
#include <cassert>
#include <cstring>
#include <filesystem>

int main(int argc, char** argv)
{
    assert(argc == 2);
    const std::filesystem::path dir(argv[1]);
    assert(!std::filesystem::exists(dir));
    std::array<uint8_t, 0x200> rom{};
    memcpy(rom.data(), "POKEMON B2", 10);
    rom[0x23] = 0x1D;
    PdDs::Bridge bridge;
    for (const char* code : {"IMWE", "IREO"})
    {
        memcpy(rom.data() + 12, code, 4);
        assert(!bridge.Load(rom.data(), rom.size(), dir.string(), "en"));
        bridge.ToggleCompanion(); bridge.ToggleQuickMenu();
        assert(!bridge.Supported() && !bridge.AnyMenuOpen() && !bridge.BattleStripActive());
        assert(!std::filesystem::exists(dir));
    }
    // Retail Black 2 still has its existing Companion support.
    rom[0x23] = 0; rom[0x21] = 0x40;
    assert(bridge.Load(rom.data(), rom.size(), dir.string(), "en"));
    assert(bridge.Supported());
    bridge.Unload();
    std::filesystem::remove_all(dir);
}
