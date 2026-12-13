// Shared state between the frontend and the Platform implementation.
#pragma once
#include <cstdint>

#include <string>

namespace Host
{
extern bool StopRequested;
extern int LogLevel;

// Called by the core whenever cartridge save memory changes.
void SaveDirty(const uint8_t* data, uint32_t len);
// The same for the GBA game in slot 2 (gba_slot.h); userdata tells the main console's cart from a copy's.
void GbaSaveDirty(const uint8_t* data, uint32_t len, void* userdata);
// The DS firmware's file (firmware.bin beside the saves), or empty: not kept (tests). See MakeConsole.
extern std::string FirmwarePath;
}

// The microphone (platform.cpp): open while the game listens; blow, a loud noise heard while set.
#include <atomic>
namespace FulldexMic { extern std::atomic<bool> open, blow; }
