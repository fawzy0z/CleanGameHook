#include "ConnectRedirect.h"
#include "Targets.h"
#include "Log.h"
#define WIN32_LEAN_AND_MEAN
#define _WINSOCK_DEPRECATED_NO_WARNINGS
#include <winsock2.h>
#include <windows.h>
#include "../third_party/minhook/include/MinHook.h"

#pragma comment(lib, "ws2_32.lib")

namespace
{
    using ConnectFn = int(WSAAPI*)(SOCKET s, const sockaddr* name, int namelen);
    ConnectFn oConnect = nullptr;

    int WSAAPI Detour_Connect(SOCKET s, const sockaddr* name, int namelen)
    {
        if (name && name->sa_family == AF_INET)
        {
            auto* addr = reinterpret_cast<sockaddr_in*>(const_cast<sockaddr*>(name));
            uint16_t port = ntohs(addr->sin_port);

            if (port == Targets::KeyServerPort)
            {
                addr->sin_addr.s_addr = inet_addr("127.0.0.1");
                Log::Info("[ConnRedirect] KeyServer -> 127.0.0.1:%u", port);
            }
            else if (port > Targets::RedirectAbovePort)
            {
                Log::Info("[ConnRedirect] Port %u -> 127.0.0.1", port);
                addr->sin_addr.s_addr = inet_addr("127.0.0.1");
            }
        }
        return oConnect(s, name, namelen);
    }
}

namespace ConnectRedirect
{
    bool Install()
    {
        HMODULE ws2 = LoadLibraryA("ws2_32.dll");
        if (!ws2)
        {
            Log::Info("  [FAIL] ConnectRedirect: ws2_32.dll not loaded");
            return false;
        }

        void* target = reinterpret_cast<void*>(GetProcAddress(ws2, "connect"));
        if (!target)
        {
            Log::Info("  [FAIL] ConnectRedirect: GetProcAddress(connect) failed");
            return false;
        }

        if (MH_CreateHook(target, reinterpret_cast<void*>(&Detour_Connect),
            reinterpret_cast<void**>(&oConnect)) != MH_OK)
        {
            Log::Info("  [FAIL] ConnectRedirect: MH_CreateHook");
            return false;
        }

        if (MH_EnableHook(target) != MH_OK)
        {
            Log::Info("  [FAIL] ConnectRedirect: MH_EnableHook");
            return false;
        }

        Log::Info("  [OK] ConnectRedirect (ws2_32.connect)");
        return true;
    }
}
