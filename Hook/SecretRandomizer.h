#pragma once

// Reproduces the original's startup hardening: overwrites two fixed "secret
// command prefix" strings in MsgServer.exe with fresh random values on every
// launch, so a well-known hardcoded default can't be relied on by anyone who
// knows it. The original seeded a Mersenne Twister from GetTickCount() (a
// narrow, guessable window); this version uses BCryptGenRandom (a real CSPRNG)
// for the same externally-visible behavior with a stronger random source.
namespace SecretRandomizer
{
    void Apply();
}
