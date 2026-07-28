#include "IdentityCheck.h"
#include "Log.h"
#include <windows.h>
#include <wininet.h>
#include <string>
#include <cstring>

#pragma comment(lib, "wininet.lib")

namespace
{
    std::string ReadMachineGuid()
    {
        HKEY key = nullptr;
        if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\Cryptography", 0,
            KEY_QUERY_VALUE | KEY_WOW64_64KEY, &key) != ERROR_SUCCESS)
            return {};

        char buf[128]{};
        DWORD size = sizeof(buf);
        DWORD type = 0;
        std::string result;
        if (RegQueryValueExA(key, "MachineGuid", nullptr, &type, reinterpret_cast<BYTE*>(buf), &size) == ERROR_SUCCESS
            && type == REG_SZ)
        {
            result.assign(buf, size > 0 && buf[size - 1] == '\0' ? size - 1 : size);
        }
        RegCloseKey(key);
        return result;
    }

    std::string QueryPublicIp()
    {
        std::string result;
        HINTERNET hInternet = InternetOpenA("CleanGameHook", INTERNET_OPEN_TYPE_PRECONFIG, nullptr, nullptr, 0);
        if (!hInternet)
            return result;

        DWORD timeout = 5000;
        InternetSetOptionA(hInternet, INTERNET_OPTION_CONNECT_TIMEOUT, &timeout, sizeof(timeout));
        InternetSetOptionA(hInternet, INTERNET_OPTION_SEND_TIMEOUT, &timeout, sizeof(timeout));
        InternetSetOptionA(hInternet, INTERNET_OPTION_RECEIVE_TIMEOUT, &timeout, sizeof(timeout));

        HINTERNET hUrl = InternetOpenUrlA(hInternet, "http://checkip.amazonaws.com", nullptr, 0,
            INTERNET_FLAG_RELOAD, 0);
        if (hUrl)
        {
            char buf[64]{};
            DWORD read = 0;
            if (InternetReadFile(hUrl, buf, sizeof(buf) - 1, &read) && read > 0)
            {
                buf[read] = '\0';
                result.assign(buf);
                while (!result.empty() && (result.back() == '\n' || result.back() == '\r' || result.back() == ' '))
                    result.pop_back();
            }
            InternetCloseHandle(hUrl);
        }
        InternetCloseHandle(hInternet);
        return result;
    }
}

namespace IdentityCheck
{
    void RunIfEnabled(const GameConfig& cfg)
    {
        if (!cfg.IdentityCheckEnabled)
        {
            Log::Info("[Identity] Check disabled (Identity::EnableCheck=false in ServerGameConfig.ini).");
            return;
        }

        std::string hwid = ReadMachineGuid();
        if (!hwid.empty() && !cfg.AllowedHwid.empty() && _stricmp(hwid.c_str(), cfg.AllowedHwid.c_str()) == 0)
        {
            Log::Info("[Identity] HWID = %s  [OK]", hwid.c_str());
            return;
        }

        std::string ip = QueryPublicIp();
        if (!ip.empty() && !cfg.AllowedIp.empty() && _stricmp(ip.c_str(), cfg.AllowedIp.c_str()) == 0)
        {
            Log::Info("[Identity] IP   = %s  [OK]", ip.c_str());
            return;
        }

        Log::Info("[Identity] FAILED - neither HWID (%s) nor IP (%s) matched the configured allowlist",
            hwid.empty() ? "?" : hwid.c_str(), ip.empty() ? "?" : ip.c_str());
    }
}
