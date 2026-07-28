#pragma once
#include "Config.h"

// The 4 MinHook function hooks confirmed via decompilation of MsgServer.exe
// and the original RevampedHook.dll: ForceMerchant, slot reward-time tuning,
// the GM command table (see Commands.h), and the item-lock override.
namespace GameHooks
{
    // Requires MH_Initialize() to already have been called. Installs all 4
    // hooks; safe to call only after SafetyGuard::IsKnownMsgServerBuild().
    bool InstallAll(const GameConfig& cfg);
}
