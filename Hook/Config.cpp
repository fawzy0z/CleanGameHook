#include "Config.h"
#include "Log.h"
#include <windows.h>

namespace
{
    std::string ConfigPath()
    {
        char modulePath[MAX_PATH]{};
        HMODULE hSelf = nullptr;
        GetModuleHandleExA(
            GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
            reinterpret_cast<LPCSTR>(&ConfigPath), &hSelf);
        GetModuleFileNameA(hSelf, modulePath, MAX_PATH);

        std::string path(modulePath);
        size_t slash = path.find_last_of("\\/");
        std::string dir = (slash == std::string::npos) ? "." : path.substr(0, slash);
        return dir + "\\ServerGameConfig.ini";
    }

    std::string ReadString(const char* section, const char* key, const char* def, const std::string& iniPath)
    {
        char buf[512]{};
        GetPrivateProfileStringA(section, key, def, buf, sizeof(buf), iniPath.c_str());
        return std::string(buf);
    }

    int32_t ReadInt(const char* section, const char* key, int32_t def, const std::string& iniPath)
    {
        return static_cast<int32_t>(GetPrivateProfileIntA(section, key, def, iniPath.c_str()));
    }

    bool ReadBool(const char* section, const char* key, bool def, const std::string& iniPath)
    {
        std::string v = ReadString(section, key, def ? "true" : "false", iniPath);
        return _stricmp(v.c_str(), "true") == 0 || v == "1";
    }
}

namespace Config
{
    GameConfig Load()
    {
        GameConfig cfg;
        std::string iniPath = ConfigPath();

        cfg.ExpRewardTime = ReadInt("SlotMachine", "ExpRewardTime", cfg.ExpRewardTime, iniPath);
        cfg.PrizeRewardMultiply = ReadInt("SlotMachine", "PrizeRewardMultiply", cfg.PrizeRewardMultiply, iniPath);

        cfg.LockAlwaysSucceeds = ReadBool("Items", "LockAlwaysSucceeds", cfg.LockAlwaysSucceeds, iniPath);

        cfg.MeteorFirstSocket = ReadInt("Upgrade", "MeteorFirstSocket", cfg.MeteorFirstSocket, iniPath);
        cfg.MeteorSecondSocket = ReadInt("Upgrade", "MeteorSecondSocket", cfg.MeteorSecondSocket, iniPath);
        cfg.QualitySocket = ReadInt("Upgrade", "QualitySocket", cfg.QualitySocket, iniPath);

        cfg.ForceMerchant = ReadBool("Player", "ForceMerchant", cfg.ForceMerchant, iniPath);

        cfg.BlowfishKey = ReadString("Security", "BlowfishKey", "", iniPath);

        cfg.IdentityCheckEnabled = ReadBool("Identity", "EnableCheck", false, iniPath);
        cfg.AllowedHwid = ReadString("Identity", "Hwid", "", iniPath);
        cfg.AllowedIp = ReadString("Identity", "Ip", "", iniPath);

        Log::Info(" ---- Game Server Config ----");
        Log::Info("SlotMachine::ExpRewardTime = %d", cfg.ExpRewardTime);
        Log::Info("SlotMachine::PrizeRewardMultiply = %d", cfg.PrizeRewardMultiply);
        Log::Info("Upgrade::MeteorFirstSocket = %d", cfg.MeteorFirstSocket);
        Log::Info("Upgrade::MeteorSecondSocket = %d", cfg.MeteorSecondSocket);
        Log::Info("Upgrade::QualitySocket = %d", cfg.QualitySocket);
        Log::Info("Player::ForceMerchant = %s", cfg.ForceMerchant ? "True" : "False");
        Log::Info("Items::LockAlwaysSucceeds = %s", cfg.LockAlwaysSucceeds ? "True" : "False");
        Log::Info("Security::BlowfishKey = %s", cfg.BlowfishKey.empty() ? "(not set)" : "(set)");
        Log::Info("Identity::EnableCheck = %s", cfg.IdentityCheckEnabled ? "True" : "False");
        Log::Info(" ----------------------------");

        return cfg;
    }
}
