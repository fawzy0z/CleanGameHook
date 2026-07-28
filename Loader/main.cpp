// CleanGameHook Loader - creates MsgServer.exe suspended and injects Hook.dll
// via the standard LoadLibrary-in-remote-thread technique. No HWID/IP checks,
// no obfuscation - what you see here is everything it does.
#include <windows.h>
#include <string>
#include <cstdio>

namespace
{
    std::string DirectoryOf(const std::string& exePath)
    {
        size_t slash = exePath.find_last_of("\\/");
        return slash == std::string::npos ? "." : exePath.substr(0, slash);
    }

    bool InjectDll(HANDLE hProcess, const std::string& dllPath)
    {
        SIZE_T pathBytes = dllPath.size() + 1;
        void* remoteMem = VirtualAllocEx(hProcess, nullptr, pathBytes, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
        if (!remoteMem)
        {
            printf("[Error] VirtualAllocEx failed (%lu)\n", GetLastError());
            return false;
        }

        if (!WriteProcessMemory(hProcess, remoteMem, dllPath.c_str(), pathBytes, nullptr))
        {
            printf("[Error] WriteProcessMemory failed (%lu)\n", GetLastError());
            return false;
        }

        HMODULE kernel32 = GetModuleHandleA("kernel32.dll");
        auto loadLibraryAddr = reinterpret_cast<LPTHREAD_START_ROUTINE>(GetProcAddress(kernel32, "LoadLibraryA"));

        HANDLE hThread = CreateRemoteThread(hProcess, nullptr, 0, loadLibraryAddr, remoteMem, 0, nullptr);
        if (!hThread)
        {
            printf("[Error] CreateRemoteThread failed (%lu)\n", GetLastError());
            return false;
        }

        WaitForSingleObject(hThread, INFINITE);
        DWORD exitCode = 0;
        GetExitCodeThread(hThread, &exitCode); // exitCode is the loaded HMODULE, 0 on failure
        CloseHandle(hThread);

        return exitCode != 0;
    }
}

int main()
{
    char selfPath[MAX_PATH]{};
    GetModuleFileNameA(nullptr, selfPath, MAX_PATH);
    std::string dir = DirectoryOf(selfPath);

    std::string msgServerPath = dir + "\\MsgServer.exe";
    std::string hookDllPath = dir + "\\Hook.dll";

    if (GetFileAttributesA(msgServerPath.c_str()) == INVALID_FILE_ATTRIBUTES)
    {
        printf("[Error] MsgServer.exe not found at %s\n", msgServerPath.c_str());
        return 1;
    }
    if (GetFileAttributesA(hookDllPath.c_str()) == INVALID_FILE_ATTRIBUTES)
    {
        printf("[Error] Hook.dll not found at %s\n", hookDllPath.c_str());
        return 1;
    }

    STARTUPINFOA si{ sizeof(si) };
    PROCESS_INFORMATION pi{};

    BOOL created = CreateProcessA(
        msgServerPath.c_str(), nullptr, nullptr, nullptr, FALSE,
        CREATE_SUSPENDED, nullptr, dir.c_str(), &si, &pi);

    if (!created)
    {
        printf("[Error] Failed to create MsgServer.exe process (%lu)\n", GetLastError());
        return 1;
    }
    printf("[Loader] Created MsgServer.exe (suspended)\n");

    if (!InjectDll(pi.hProcess, hookDllPath))
    {
        printf("[Error] Failed to inject Hook.dll!\n");
        TerminateProcess(pi.hProcess, 1);
        CloseHandle(pi.hThread);
        CloseHandle(pi.hProcess);
        return 1;
    }
    printf("[Loader] Injected Hook.dll\n");

    ResumeThread(pi.hThread);
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    return 0;
}
