#include "NDSCart.h"
#include "host.h"
#include <cassert>
#include <cstring>
#include <cstdlib>
#include <vector>

namespace Host
{
bool StopRequested = false;
int LogLevel = 99;
std::vector<uint8_t> saved;
void SaveDirty(const uint8_t* data, uint32_t length) { saved.assign(data, data + length); }
}

using namespace melonDS;
using namespace melonDS::NDSCart;

namespace melonDS
{
class ARMv5;
// This protocol test never runs a CPU. Fail loudly if a future test does so.
bool RecompRun(ARMv5*) { std::abort(); }
}

// Drive the public cartridge SPI protocol, including the IR pass-through byte.
static void Command(CartCommon& cart, std::initializer_list<uint8_t> bytes)
{
    cart.SPIWrite(0, 0, false);
    uint32_t pos = 1;
    for (uint8_t b : bytes)
    {
        cart.SPIWrite(b, pos, pos == bytes.size());
        ++pos;
    }
}

int main()
{
    auto rom = std::make_unique<u8[]>(0x10000);
    memset(rom.get(), 0, 0x10000);
    ROMListEntry params{}; params.SaveMemType = 6;
    CartRetailIR cart(std::move(rom), 0x10000, 0, 2, false, params, nullptr, 0, nullptr);
    cart.Reset();
    assert(cart.GetSaveMemoryLength() == 0x80000);
    Command(cart, {0x06});
    Command(cart, {0x0A, 0x00, 0x00, 0x00, 0x5A});
    assert(cart.GetSaveMemory()[0] == 0x5A);
    Command(cart, {0x06});
    Command(cart, {0x0A, 0x08, 0x00, 0x00, 0xA5});
    assert(cart.GetSaveMemoryLength() == 0x100000);
    assert(cart.GetSaveMemory()[0] == 0x5A && cart.GetSaveMemory()[0x80000] == 0xA5);
    assert(cart.GetSaveMemory()[0x90000] == 0xFF);
    assert(Host::saved.size() == 0x100000 && Host::saved[0] == 0x5A);

    auto loaded = std::make_unique<u8[]>(0x100000);
    memset(loaded.get(), 0xFF, 0x100000); loaded[0xFFFFF] = 0x37;
    auto rom2 = std::make_unique<u8[]>(0x10000); memset(rom2.get(), 0, 0x10000);
    CartRetailIR existing(std::move(rom2), 0x10000, 0, 2, false, params, std::move(loaded), 0x100000, nullptr);
    assert(existing.GetSaveMemoryLength() == 0x100000 && existing.GetSaveMemory()[0xFFFFF] == 0x37);

    // Unknown Boundless candidates must also be rejected by the core API, even
    // when a host bypasses the launcher's compatibility checks.
    auto unknown = std::make_unique<u8[]>(0x10000); memset(unknown.get(), 0, 0x10000);
    memcpy(unknown.get(), "POKEMON B2", 10); memcpy(unknown.get() + 12, "IMWE", 4);
    assert(!ParseROM(std::move(unknown), 0x10000));
}
