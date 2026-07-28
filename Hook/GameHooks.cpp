#include "GameHooks.h"
#include "Targets.h"
#include "Commands.h"
#include "Log.h"
#include "../third_party/minhook/include/MinHook.h"

namespace
{
    const GameConfig* g_cfg = nullptr;

    // ---- Hook 1: CUser::GetBusiness - Force Merchant override ----
    using GetBusinessFn = int32_t(__fastcall*)(void* self);
    GetBusinessFn oGetBusiness = nullptr;

    int32_t __fastcall Detour_GetBusiness(void* self)
    {
        if (g_cfg->ForceMerchant)
            return 0xff;
        return oGetBusiness(self);
    }

    // ---- Hook 2: slot reward-time lookup ----
    using GetRewardTimeFn = uint8_t(__fastcall*)(void* self, uint32_t key, void* out);
    GetRewardTimeFn oGetRewardTime = nullptr;

    uint8_t __fastcall Detour_GetRewardTime(void* self, uint32_t key, void* out)
    {
        uint8_t result = oGetRewardTime(self, key, out);
        auto* bytes = static_cast<uint8_t*>(out);

        // Sentinels 300/100 mean "leave the engine's own value alone" -
        // matches the original's exact semantics, not an unconditional override.
        if (g_cfg->PrizeRewardMultiply != 300)
            *reinterpret_cast<int32_t*>(bytes + 8) = g_cfg->PrizeRewardMultiply;

        if (g_cfg->ExpRewardTime != 100)
        {
            int32_t base = *reinterpret_cast<int32_t*>(bytes + 8);
            *reinterpret_cast<int32_t*>(bytes + 0x10) = (base / 100) * g_cfg->ExpRewardTime;
        }
        return result;
    }

    // ---- Hook 3: command table registration ----
    using RegisterTableFn = uint8_t(__fastcall*)(void* table);
    RegisterTableFn oRegisterTable = nullptr;

    uint8_t __fastcall Detour_RegisterTable(void* table)
    {
        Commands::RegisterAll(table);
        return oRegisterTable(table); // still register the ~180 built-ins
    }

    // ---- Hook 4: item lock/unlock ----
    using LockItemFn = uint8_t(__fastcall*)(void* self);
    LockItemFn oLockItem = nullptr;

    uint8_t __fastcall Detour_LockItem(void* self)
    {
        if (g_cfg->LockAlwaysSucceeds)
            return 1; // skip the original entirely, matching the original detour
        return oLockItem(self);
    }

    bool CreateAndEnable(uintptr_t target, void* detour, void** original, const char* name)
    {
        MH_STATUS st = MH_CreateHook(reinterpret_cast<void*>(target), detour, original);
        if (st != MH_OK)
        {
            Log::Info("  [FAIL] %s: MH_CreateHook (%d)", name, static_cast<int>(st));
            return false;
        }
        st = MH_EnableHook(reinterpret_cast<void*>(target));
        if (st != MH_OK)
        {
            Log::Info("  [FAIL] %s: MH_EnableHook (%d)", name, static_cast<int>(st));
            return false;
        }
        Log::Info("  [OK] %s", name);
        return true;
    }
}

namespace GameHooks
{
    bool InstallAll(const GameConfig& cfg)
    {
        static GameConfig s_cfg = cfg;
        g_cfg = &s_cfg;

        Log::Info("[HookManager] Applying game hooks...");
        int hooked = 0, failed = 0;

        if (CreateAndEnable(Targets::CUser_GetBusiness, reinterpret_cast<void*>(&Detour_GetBusiness),
            reinterpret_cast<void**>(&oGetBusiness), "CUser::GetBusiness"))
            hooked++; else failed++;

        if (CreateAndEnable(Targets::CSlotMgr_GetRewardTime, reinterpret_cast<void*>(&Detour_GetRewardTime),
            reinterpret_cast<void**>(&oGetRewardTime), "CSlotMgr::GetRewardTime"))
            hooked++; else failed++;

        if (CreateAndEnable(Targets::CommandTableRegister, reinterpret_cast<void*>(&Detour_RegisterTable),
            reinterpret_cast<void**>(&oRegisterTable), "Game::PMCommands"))
            hooked++; else failed++;

        if (CreateAndEnable(Targets::CItemMgr_LockItem, reinterpret_cast<void*>(&Detour_LockItem),
            reinterpret_cast<void**>(&oLockItem), "CItemMgr::LockItem"))
            hooked++; else failed++;

        Log::Info("[HookManager] Complete: %d hooked, %d failed", hooked, failed);
        return failed == 0;
    }
}
