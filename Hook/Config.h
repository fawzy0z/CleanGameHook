#pragma once
#include <string>
#include <cstdint>

// Loads ServerGameConfig.ini using the same section/key names the original
// RevampedHook.dll read, plus a new [Identity] section for the (disabled by
// default) HWID/IP check.
struct GameConfig
{
    // [SlotMachine]
    int32_t ExpRewardTime = 100;        // sentinel: 100 means "leave engine default alone"
    int32_t PrizeRewardMultiply = 300;  // sentinel: 300 means "leave engine default alone"

    // [Items]  (NOTE: the real ServerGameConfig.ini on this deployment uses
    // "AllowRedeemEquip", not "LockAlwaysSucceeds" - RevampedHook.dll itself
    // reads "LockAlwaysSucceeds", which is absent from the actual file, so
    // this hook is currently inert on this exact config. Reproduced as-is;
    // add a LockAlwaysSucceeds=true line to ServerGameConfig.ini to enable it.)
    bool LockAlwaysSucceeds = false;

    // [Upgrade]
    int32_t MeteorFirstSocket = 1200;
    int32_t MeteorSecondSocket = 2400;
    int32_t QualitySocket = 300;

    // [Player]
    bool ForceMerchant = false;

    // [Security]
    std::string BlowfishKey; // expected to be exactly 16 bytes to match the target buffer

    // [Identity] - new section, not present in the original. Disabled by
    // default; the allowlist is whatever the operator puts here, never a
    // hardcoded third-party identifier.
    bool IdentityCheckEnabled = false;
    std::string AllowedHwid;
    std::string AllowedIp;
};

namespace Config
{
    // Looks for ServerGameConfig.ini next to the injected DLL. Returns
    // defaults (matching the original's fallback behavior) if the file or a
    // key is missing.
    GameConfig Load();
}
