#pragma once
#include "Config.h"

// One-time direct memory patches into MsgServer.exe's own data section
// (self-process VirtualProtect + write), as opposed to the MinHook function
// hooks in GameHooks.h. These addresses were confirmed independently by two
// separately-compiled tools (EpochHook.dll 2018, RevampedHook.dll 2026)
// targeting the identical locations.
namespace ConfigPatches
{
    void Apply(const GameConfig& cfg);
}
