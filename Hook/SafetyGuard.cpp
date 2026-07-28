#include "SafetyGuard.h"
#include "Log.h"
#include <windows.h>
#include <bcrypt.h>
#include <vector>
#include <string>
#include <cstdio>

#pragma comment(lib, "bcrypt.lib")

namespace
{
    // SHA256 of the exact MsgServer.exe build this project's target
    // addresses (Targets.h) were reverse-engineered against.
    constexpr const char* kExpectedSha256 =
        "0d80d25a586e8a5616f6d9f720ee27410f1421519521f9f7beaf9d5375e5fb89";

    bool ComputeSelfExeSha256(std::string& outHex)
    {
        char path[MAX_PATH]{};
        if (GetModuleFileNameA(nullptr, path, MAX_PATH) == 0)
            return false;

        HANDLE hFile = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ, nullptr,
            OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (hFile == INVALID_HANDLE_VALUE)
            return false;

        LARGE_INTEGER size{};
        GetFileSizeEx(hFile, &size);
        std::vector<unsigned char> data(static_cast<size_t>(size.QuadPart));

        DWORD read = 0;
        BOOL ok = ReadFile(hFile, data.data(), static_cast<DWORD>(data.size()), &read, nullptr);
        CloseHandle(hFile);
        if (!ok || read != data.size())
            return false;

        BCRYPT_ALG_HANDLE alg = nullptr;
        if (BCryptOpenAlgorithmProvider(&alg, BCRYPT_SHA256_ALGORITHM, nullptr, 0) != 0)
            return false;

        unsigned char hash[32]{};
        NTSTATUS status = BCryptHash(alg, nullptr, 0, data.data(), static_cast<ULONG>(data.size()), hash, sizeof(hash));
        BCryptCloseAlgorithmProvider(alg, 0);
        if (status != 0)
            return false;

        char hex[65]{};
        for (int i = 0; i < 32; i++)
            sprintf_s(hex + i * 2, 3, "%02x", hash[i]);
        outHex.assign(hex, 64);
        return true;
    }
}

namespace SafetyGuard
{
    bool IsKnownMsgServerBuild()
    {
        std::string hex;
        if (!ComputeSelfExeSha256(hex))
        {
            Log::Info("[SafetyGuard] Could not hash host process executable - refusing to hook.");
            return false;
        }

        if (_stricmp(hex.c_str(), kExpectedSha256) != 0)
        {
            Log::Info("[SafetyGuard] Host executable does not match the known MsgServer.exe build.");
            Log::Info("[SafetyGuard] Expected %s, got %s.", kExpectedSha256, hex.c_str());
            Log::Info("[SafetyGuard] Refusing to install any hooks or memory patches.");
            return false;
        }

        Log::Info("[SafetyGuard] Host executable matches the known MsgServer.exe build.");
        return true;
    }
}
