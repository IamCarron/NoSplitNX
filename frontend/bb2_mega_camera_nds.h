// Boundless Black 2's Mega Evolution camera (bb2_mega_camera.h): the game's memory, melonDS's.
#pragma once
#include <cstdint>
#include <cstring>

#include "bb2_mega_camera.h"
#include "NDS.h"

struct NdsBb2Memory : Bb2Memory
{
    melonDS::NDS* nds = nullptr;

    uint32_t Read(uint32_t addr) override
    {
        uint32_t v;
        memcpy(&v, &nds->MainRAM[addr & nds->MainRAMMask & ~3u], 4);
        return v;
    }
    void Write(uint32_t addr, uint32_t value) override { nds->ARM9Write32(addr, value); }
    uint32_t* At(uint32_t addr) override
    {
        if (addr & 3) return nullptr;
        auto& cpu = nds->ARM9;
        if ((addr & cpu.DTCMMask) == cpu.DTCMBase) return reinterpret_cast<uint32_t*>(&cpu.DTCM[addr & (melonDS::DTCMPhysicalSize - 1)]);
        if (addr >= 0x02000000 && addr < 0x03000000) return reinterpret_cast<uint32_t*>(&nds->MainRAM[addr & nds->MainRAMMask]);
        return nullptr;
    }
    uint32_t Reg(int r) override { return nds->ARM9.R[r]; }
};
