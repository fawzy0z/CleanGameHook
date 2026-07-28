#include "Commands.h"
#include "Targets.h"
#include "Log.h"
#include <windows.h>
#include <cstring>
#include <cstdio>

namespace
{
    // ---- Confirmed vtable offsets on the "inner" session sub-object (ctx+0x10) ----
    constexpr size_t VT_HasGmPermission = 0x230; // () -> bool
    constexpr size_t VT_Reply           = 0x358; // (const char* msg) -> void
    constexpr size_t VT_GetX            = 0x40;  // () -> int
    constexpr size_t VT_GetY            = 0x48;  // () -> int
    constexpr size_t VT_GetMapId        = 0x168; // () -> int

    using BoolMethod = char(__fastcall*)(void* self);
    using ReplyMethod = void(__fastcall*)(void* self, const char* msg);
    using IntMethod = int(__fastcall*)(void* self);
    using TeleportFn = void(__fastcall*)(void* target, int mapId, int x, int y, int flags);
    using FindPlayerFn = void*(__fastcall*)(void* manager, const char* name, int flags);
    using GetSubsystemFn = void*(__fastcall*)(int id);
    using GetPlayerManagerFn = void*(__fastcall*)(void* subsystem);

    const auto Teleport = reinterpret_cast<TeleportFn>(0x1401c55b0);
    const auto GetSubsystem = reinterpret_cast<GetSubsystemFn>(0x140008520);
    const auto GetPlayerManagerFromSubsystem = reinterpret_cast<GetPlayerManagerFn>(0x140087650);

    void* Inner(void* ctx) { return static_cast<char*>(ctx) + 0x10; }

    void* Vtable(void* obj) { return *reinterpret_cast<void**>(obj); }

    bool HasGmPermission(void* ctx)
    {
        void* inner = Inner(ctx);
        auto fn = reinterpret_cast<BoolMethod>(*(reinterpret_cast<void**>(Vtable(inner)) + VT_HasGmPermission / 8));
        return fn(inner) != 0;
    }

    void Reply(void* ctx, const char* msg)
    {
        void* inner = Inner(ctx);
        auto fn = reinterpret_cast<ReplyMethod>(*(reinterpret_cast<void**>(Vtable(inner)) + VT_Reply / 8));
        fn(inner, msg);
    }

    int GetX(void* inner) { return reinterpret_cast<IntMethod>(*(reinterpret_cast<void**>(Vtable(inner)) + VT_GetX / 8))(inner); }
    int GetY(void* inner) { return reinterpret_cast<IntMethod>(*(reinterpret_cast<void**>(Vtable(inner)) + VT_GetY / 8))(inner); }
    int GetMapId(void* inner) { return reinterpret_cast<IntMethod>(*(reinterpret_cast<void**>(Vtable(inner)) + VT_GetMapId / 8))(inner); }

    void* FindPlayerByName(const char* name)
    {
        void* subsystem = GetSubsystem(0xe);
        if (!subsystem) return nullptr;
        void* manager = GetPlayerManagerFromSubsystem(subsystem);
        if (!manager) return nullptr;
        auto find = reinterpret_cast<FindPlayerFn>(*(reinterpret_cast<void**>(Vtable(manager)) + 0x90 / 8));
        return find(manager, name, 0);
    }

    void PatchBytes(uintptr_t address, const unsigned char* bytes, size_t length)
    {
        void* target = reinterpret_cast<void*>(address);
        DWORD oldProtect = 0;
        if (VirtualProtect(target, length, PAGE_EXECUTE_READWRITE, &oldProtect))
        {
            memcpy(target, bytes, length);
            DWORD unused = 0;
            VirtualProtect(target, length, oldProtect, &unused);
        }
    }

    // ---- Command handlers. Signature must match what MsgServer's command
    // dispatcher actually calls with (6 args; only args/ctx are used, but the
    // unused ones must stay in the signature to keep the calling convention
    // correct). ----

    void __fastcall Cmd_Scroll(void* p1, void* p2, char* args, void* p4, void* p5, void* ctx)
    {
        if (!HasGmPermission(ctx)) return;
        void* inner = Inner(ctx);

        if (!args || !*args)
        {
            Reply(ctx, "scroll destinations: tc, pc, ac, dc, bi, ma");
            return;
        }

        struct Dest { const char* code; int map; int x; int y; };
        static const Dest dests[] = {
            {"tc", 0x3ea, 0x12d, 0x118},
            {"pc", 0x3f3, 0xb8,  0x113},
            {"ac", 0x3fc, 0x237, 0x237},
            {"dc", 0x3e8, 0x1f6, 0x28f},
            {"bi", 0x3f7, 0x2d5, 0x23e},
            {"ma", 0x40c, 0xd3,  0xc4},
        };

        for (const auto& d : dests)
        {
            if (strncmp(args, d.code, 2) == 0)
            {
                Teleport(inner, d.map, d.x, d.y, 0);
                return;
            }
        }
        Reply(ctx, "scroll destinations: tc, pc, ac, dc, bi, ma");
    }

    void __fastcall Cmd_Bring(void* p1, void* p2, char* args, void* p4, void* p5, void* ctx)
    {
        if (!HasGmPermission(ctx)) return;
        void* inner = Inner(ctx);

        if (!args || !*args) { Reply(ctx, "Usage: /bring <playername>"); return; }

        void* target = FindPlayerByName(args);
        if (!target) { Reply(ctx, "Target not found."); return; }

        // Bring the target to my (the GM's) current location.
        Teleport(target, GetMapId(inner), GetX(inner), GetY(inner), 0);
    }

    void __fastcall Cmd_Goto(void* p1, void* p2, char* args, void* p4, void* p5, void* ctx)
    {
        if (!HasGmPermission(ctx)) return;

        if (!args || !*args) { Reply(ctx, "Usage: /goto <playername>"); return; }

        void* target = FindPlayerByName(args);
        if (!target) { Reply(ctx, "Target not found."); return; }

        void* targetInner = Inner(target);
        // Teleport myself to the target's current location.
        Teleport(ctx, GetMapId(targetInner), GetX(targetInner), GetY(targetInner), 0);
    }

    // Toggles a conditional jump (JZ, visible) <-> unconditional jump (JMP,
    // hidden) at a fixed MsgServer.exe address that gates whether GM actions
    // get reported to some internal monitoring log ("PMS"). Reproduced
    // exactly as the original - see project notes: this specific pair of
    // commands lets a GM hide their own actions from that log, which is
    // worth being aware of even though it's being kept per your instruction
    // to preserve full parity.
    constexpr uintptr_t PmsGateAddress = 0x140146154;
    constexpr unsigned char HideActionsBytes[6]  = {0xE9, 0x83, 0x01, 0x00, 0x00, 0x90};
    constexpr unsigned char ShowActionsBytes[6]  = {0x0F, 0x84, 0x82, 0x01, 0x00, 0x00};

    void __fastcall Cmd_HideActions(void* p1, void* p2, char* args, void* p4, void* p5, void* ctx)
    {
        if (!HasGmPermission(ctx)) return;
        PatchBytes(PmsGateAddress, HideActionsBytes, sizeof(HideActionsBytes));
        Reply(ctx, "Actions are now hidden from PMS");
    }

    void __fastcall Cmd_ShowActions(void* p1, void* p2, char* args, void* p4, void* p5, void* ctx)
    {
        if (!HasGmPermission(ctx)) return;
        PatchBytes(PmsGateAddress, ShowActionsBytes, sizeof(ShowActionsBytes));
        Reply(ctx, "Actions are now visible to PMS");
    }
}

namespace Commands
{
    void RegisterAll(void* table)
    {
        auto registerFn = reinterpret_cast<Targets::RegisterCommandFn>(Targets::RegisterCommand);
        registerFn(table, "scroll", reinterpret_cast<void*>(&Cmd_Scroll));
        registerFn(table, "bring", reinterpret_cast<void*>(&Cmd_Bring));
        registerFn(table, "goto", reinterpret_cast<void*>(&Cmd_Goto));
        registerFn(table, "hideactions", reinterpret_cast<void*>(&Cmd_HideActions));
        registerFn(table, "showactions", reinterpret_cast<void*>(&Cmd_ShowActions));
        Log::Info("[Commands] Registered 5 in-game commands");
    }
}
