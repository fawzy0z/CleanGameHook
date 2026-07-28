#include <windows.h>
#include "Log.h"
#include "Config.h"
#include "ConfigPatches.h"
#include "SafetyGuard.h"
#include "SecretRandomizer.h"
#include "IdentityCheck.h"
#include "ConnectRedirect.h"
#include "KeyServer.h"
#include "GameHooks.h"
#include "../third_party/minhook/include/MinHook.h"

namespace
{
    using GetSubsystemFn = void*(__fastcall*)(int id);
    const auto GetSubsystem = reinterpret_cast<GetSubsystemFn>(0x140008520);

    bool IsMapGroupReady()
    {
        return GetSubsystem(0xe) != nullptr;
    }

    DWORD WINAPI InitThread(LPVOID)
    {
        Log::Init();
        Log::Info("[Entry] CleanGameHook DLL loaded");

        if (!SafetyGuard::IsKnownMsgServerBuild())
        {
            Log::Info("[Entry] Aborting - unknown MsgServer.exe build, server will not start.");
            return 0;
        }

        GameConfig cfg = Config::Load();
        ConfigPatches::Apply(cfg);

        MH_STATUS mhStatus = MH_Initialize();
        if (mhStatus != MH_OK && mhStatus != MH_ERROR_ALREADY_INITIALIZED)
        {
            Log::Info("[Entry] MH_Initialize failed (%d). Aborting.", static_cast<int>(mhStatus));
            return 0;
        }

        Log::Info("[HookManager] Installing early hooks...");
        ConnectRedirect::Install();
        KeyServer::StartBackgroundThread();
        IdentityCheck::RunIfEnabled(cfg);
        SecretRandomizer::Apply();

        Log::Info("[Entry] Waiting for MapGroup initialization...");
        while (!IsMapGroupReady())
            Sleep(100);
        Log::Info("MapGroup->Initialized");

        GameHooks::InstallAll(cfg);

        Log::Info("----Commands----");
        Log::Info("/reloadgameconfig - Reloads ServerGameConfig.ini");
        Log::Info("scroll destinations: tc, pc, ac, dc, bi, ma");
        Log::Info("Usage: /bring <playername>, /goto <playername>, /hideactions, /showactions");
        return 0;
    }
}

BOOL APIENTRY DllMain(HMODULE hModule, DWORD reason, LPVOID)
{
    if (reason == DLL_PROCESS_ATTACH)
    {
        DisableThreadLibraryCalls(hModule);
        CreateThread(nullptr, 0, InitThread, nullptr, 0, nullptr);
    }
    return TRUE;
}
