#include "SecretRandomizer.h"
#include "Targets.h"
#include "Log.h"
#include <windows.h>
#include <bcrypt.h>
#include <cstring>

#pragma comment(lib, "bcrypt.lib")

namespace
{
    constexpr char kAlphabet[] = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";
    constexpr size_t kAlphabetLen = sizeof(kAlphabet) - 1;

    void RandomAlnumString(char* out, size_t randomChars)
    {
        out[0] = '/';
        unsigned char raw[32]{};
        BCryptGenRandom(nullptr, raw, static_cast<ULONG>(randomChars), BCRYPT_USE_SYSTEM_PREFERRED_RNG);
        for (size_t i = 0; i < randomChars; i++)
            out[1 + i] = kAlphabet[raw[i] % kAlphabetLen];
        out[1 + randomChars] = '\0';
    }

    void WriteString(uintptr_t address, const char* str, size_t bufferSize)
    {
        void* target = reinterpret_cast<void*>(address);
        DWORD oldProtect = 0;
        if (VirtualProtect(target, bufferSize, PAGE_EXECUTE_READWRITE, &oldProtect))
        {
            memcpy(target, str, strlen(str) + 1);
            DWORD unused = 0;
            VirtualProtect(target, bufferSize, oldProtect, &unused);
        }
    }
}

namespace SecretRandomizer
{
    void Apply()
    {
        char s1[18]{};
        RandomAlnumString(s1, 17);
        WriteString(Targets::Data_SecretString1, s1, sizeof(s1));

        char s2[24]{};
        RandomAlnumString(s2, 22);
        WriteString(Targets::Data_SecretString2, s2, sizeof(s2));

        Log::Info("  [OK] ServerTQCommands (secret command prefixes randomized)");
    }
}
