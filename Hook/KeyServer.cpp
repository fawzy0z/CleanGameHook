#include "KeyServer.h"
#include "Targets.h"
#include "Log.h"
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <cstdio>
#include <string>
#include <thread>

#pragma comment(lib, "ws2_32.lib")

namespace
{
    std::string KDataPath()
    {
        char modulePath[MAX_PATH]{};
        HMODULE hSelf = nullptr;
        GetModuleHandleExA(
            GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
            reinterpret_cast<LPCSTR>(&KDataPath), &hSelf);
        GetModuleFileNameA(hSelf, modulePath, MAX_PATH);
        std::string path(modulePath);
        size_t slash = path.find_last_of("\\/");
        std::string dir = (slash == std::string::npos) ? "." : path.substr(0, slash);
        return dir + "\\kdata.dat";
    }

    bool SendFile(SOCKET client, const char* path)
    {
        FILE* f = nullptr;
        fopen_s(&f, path, "rb");
        if (!f)
        {
            Log::Info("[KeyServer] %s not found", path);
            return false;
        }

        fseek(f, 0, SEEK_END);
        long size = ftell(f);
        fseek(f, 0, SEEK_SET);

        int32_t lenPrefix = size;
        if (send(client, reinterpret_cast<const char*>(&lenPrefix), sizeof(lenPrefix), 0) != sizeof(lenPrefix))
        {
            Log::Info("[KeyServer] failed to send length prefix");
            fclose(f);
            return false;
        }

        char buf[1416];
        long sent = 0;
        while (sent < size)
        {
            Sleep(80); // matches the original's pacing
            long remaining = size - sent;
            int chunk = static_cast<int>(remaining < static_cast<long>(sizeof(buf)) ? remaining : static_cast<long>(sizeof(buf)));
            size_t got = fread(buf, 1, chunk, f);
            if (got == 0) break;
            int result = send(client, buf, static_cast<int>(got), 0);
            if (result == SOCKET_ERROR)
            {
                Log::Info("[KeyServer] send error %d after %ld bytes", WSAGetLastError(), sent);
                fclose(f);
                return false;
            }
            sent += static_cast<long>(got);
        }
        fclose(f);
        Log::Info("[KeyServer] sent %ld/%ld bytes", sent, size);
        return sent == size;
    }

    void HandleClient(SOCKET client)
    {
        SendFile(client, KDataPath().c_str());
        Sleep(5000);
        shutdown(client, SD_BOTH);
        closesocket(client);
    }

    void ServerLoop()
    {
        WSADATA wsaData;
        if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0)
        {
            Log::Info("[KeyServer] WSAStartup failed");
            return;
        }

        SOCKET listener = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
        if (listener == INVALID_SOCKET)
        {
            Log::Info("[KeyServer] socket() failed: %d", WSAGetLastError());
            return;
        }

        BOOL reuse = TRUE;
        setsockopt(listener, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<const char*>(&reuse), sizeof(reuse));

        sockaddr_in addr{};
        addr.sin_family = AF_INET;
        addr.sin_addr.s_addr = htonl(INADDR_ANY);
        addr.sin_port = htons(Targets::KeyServerPort);

        if (bind(listener, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) == SOCKET_ERROR)
        {
            Log::Info("[KeyServer] bind(0.0.0.0:%d) failed: %d", Targets::KeyServerPort, WSAGetLastError());
            closesocket(listener);
            return;
        }

        if (listen(listener, 10) == SOCKET_ERROR)
        {
            Log::Info("[KeyServer] listen() failed: %d", WSAGetLastError());
            closesocket(listener);
            return;
        }

        Log::Info("[KeyServer] listening on 0.0.0.0:%d", Targets::KeyServerPort);
        while (true)
        {
            sockaddr_in clientAddr{};
            int clientAddrLen = sizeof(clientAddr);
            SOCKET client = accept(listener, reinterpret_cast<sockaddr*>(&clientAddr), &clientAddrLen);
            if (client == INVALID_SOCKET)
            {
                Log::Info("[KeyServer] accept() failed: %d", WSAGetLastError());
                continue;
            }
            Log::Info("[KeyServer] client connected");
            HandleClient(client);
        }
    }
}

namespace KeyServer
{
    void StartBackgroundThread()
    {
        std::thread(ServerLoop).detach();
    }
}
