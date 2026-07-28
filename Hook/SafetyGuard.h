#pragma once

namespace SafetyGuard
{
    // Hashes the running process's own executable (MsgServer.exe, since this
    // DLL only ever gets injected into it) and compares against the exact
    // build this project's hardcoded addresses were reverse-engineered
    // against. All hooking/patching in this DLL is gated on this returning
    // true - a different MsgServer.exe build must not have these addresses
    // silently written to.
    bool IsKnownMsgServerBuild();
}
