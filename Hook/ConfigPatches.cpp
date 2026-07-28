#include "ConfigPatches.h"
#include "Targets.h"
#include "Log.h"
#include <windows.h>
#include <cstring>

namespace
{
    bool WriteProtected(uintptr_t address, const void* data, size_t size)
    {
        void* target = reinterpret_cast<void*>(address);
        DWORD oldProtect = 0;
        if (!VirtualProtect(target, size, PAGE_EXECUTE_READWRITE, &oldProtect))
            return false;
        memcpy(target, data, size);
        DWORD unused = 0;
        VirtualProtect(target, size, oldProtect, &unused);
        return true;
    }

    bool WriteInt32(uintptr_t address, int32_t value)
    {
        return WriteProtected(address, &value, sizeof(value));
    }
}

namespace ConfigPatches
{
    void Apply(const GameConfig& cfg)
    {
        if (WriteInt32(Targets::Data_QualitySocket, cfg.QualitySocket))
            Log::Info("[ConfigPatches] QualitySocket patched to %d.", cfg.QualitySocket);

        if (WriteInt32(Targets::Data_MeteorFirstSocket, cfg.MeteorFirstSocket))
            Log::Info("[ConfigPatches] MeteorFirstSocket patched to %d.", cfg.MeteorFirstSocket);

        if (WriteInt32(Targets::Data_MeteorSecondSocket, cfg.MeteorSecondSocket))
            Log::Info("[ConfigPatches] MeteorSecondSocket patched to %d.", cfg.MeteorSecondSocket);

        if (!cfg.BlowfishKey.empty())
        {
            char key[16]{};
            // The target is a fixed 16-byte raw key buffer, not a null-terminated
            // C string - truncate/pad to exactly 16 bytes like the original.
            memcpy(key, cfg.BlowfishKey.data(), min(cfg.BlowfishKey.size(), sizeof(key)));
            if (WriteProtected(Targets::Data_BlowfishKey, key, sizeof(key)))
                Log::Info("[ConfigPatches] BlowfishKey patched (%zu bytes used).", cfg.BlowfishKey.size());
        }
    }
}
