#pragma once
#include <string>

namespace Log
{
    // Opens/creates the log file next to the DLL. Safe to call multiple times.
    void Init();

    // printf-style logging to console + log file. No named pipes - a plain
    // file is a simpler, equally-inspectable substitute for the original's
    // \\.\pipe\RevampedHookLog.
    void Info(const char* fmt, ...);
}
