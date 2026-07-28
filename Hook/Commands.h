#pragma once

// The 5 extra GM commands the original RevampedHook.dll added on top of
// MsgServer's own ~180 built-in commands, reproduced with the same argument
// shapes and vtable offsets confirmed via decompilation.
namespace Commands
{
    // Registers all 5 into the command table via MsgServer's own
    // RegisterCommand API (Targets::RegisterCommand). Call this from the
    // CommandTableRegister detour, before calling the original.
    void RegisterAll(void* table);
}
