#include "Log.h"
#include <windows.h>
#include <cstdio>
#include <cstdarg>
#include <mutex>

namespace
{
    std::mutex g_mutex;
    FILE* g_file = nullptr;

    std::string LogFilePath()
    {
        char modulePath[MAX_PATH]{};
        HMODULE hSelf = nullptr;
        GetModuleHandleExA(
            GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
            reinterpret_cast<LPCSTR>(&LogFilePath), &hSelf);
        GetModuleFileNameA(hSelf, modulePath, MAX_PATH);

        std::string path(modulePath);
        size_t slash = path.find_last_of("\\/");
        std::string dir = (slash == std::string::npos) ? "." : path.substr(0, slash);
        return dir + "\\CleanGameHook.log";
    }
}

namespace Log
{
    void Init()
    {
        std::lock_guard<std::mutex> lock(g_mutex);
        if (g_file)
            return;
        AllocConsole();
        FILE* dummy = nullptr;
        freopen_s(&dummy, "CONOUT$", "w", stdout);
        fopen_s(&g_file, LogFilePath().c_str(), "a");
    }

    void Info(const char* fmt, ...)
    {
        std::lock_guard<std::mutex> lock(g_mutex);

        char buf[1024];
        va_list args;
        va_start(args, fmt);
        vsnprintf(buf, sizeof(buf), fmt, args);
        va_end(args);

        SYSTEMTIME t;
        GetLocalTime(&t);
        printf("[%02u:%02u:%02u] %s\n", t.wHour, t.wMinute, t.wSecond, buf);
        if (g_file)
        {
            fprintf(g_file, "[%04u-%02u-%02u %02u:%02u:%02u] %s\n",
                t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond, buf);
            fflush(g_file);
        }
    }
}
