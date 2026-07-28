#pragma once
#include <cstdint>

// Hardcoded absolute addresses inside this exact build of MsgServer.exe,
// confirmed via Ghidra decompilation of both MsgServer.exe and the original
// RevampedHook.dll/EpochHook.dll this session. MsgServer.exe loads at a fixed
// (non-ASLR) base of 0x140000000, so these are stable for THIS build only -
// see SafetyGuard.cpp, which verifies the binary before anything here is used.
namespace Targets
{
    // MinHook function-hook targets.
    constexpr uintptr_t CUser_GetBusiness      = 0x140372ed0; // trivial getter, ForceMerchant override
    constexpr uintptr_t CSlotMgr_GetRewardTime = 0x140255cf0; // slot reward-time map lookup
    constexpr uintptr_t CommandTableRegister   = 0x1402a3280; // registers ~180 built-in GM/debug commands
    constexpr uintptr_t CItemMgr_LockItem      = 0x1403f24a0; // item lock/unlock workflow

    // Already-existing engine API used to add our own commands to the same table.
    using RegisterCommandFn = int(__fastcall*)(void* table, const char* name, void* handler);
    constexpr uintptr_t RegisterCommand = 0x1402a1f10;

    // Direct one-time data patches (not hooks) - confirmed identical addresses
    // used independently by both EpochHook.dll (2018) and RevampedHook.dll (2026).
    constexpr uintptr_t Data_MeteorFirstSocket  = 0x140358472; // int32
    constexpr uintptr_t Data_MeteorSecondSocket = 0x140358572; // int32
    constexpr uintptr_t Data_QualitySocket      = 0x1403577d7; // int32
    constexpr uintptr_t Data_BlowfishKey        = 0x14079ae58; // 16 raw bytes, no null terminator

    // Two "secret" command-prefix strings randomized at startup (hardening).
    constexpr uintptr_t Data_SecretString1 = 0x1406e8b00; // up to 18 bytes incl. leading '/' + null
    constexpr uintptr_t Data_SecretString2 = 0x1406e8b18; // up to 24 bytes incl. leading '/' + null

    // ConnectRedirect port rules.
    constexpr uint16_t KeyServerPort = 9869;   // 0x268d
    constexpr uint16_t RedirectAbovePort = 10000; // 0x2710 - redirect anything strictly greater
}
