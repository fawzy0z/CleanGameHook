#pragma once
#include "Config.h"

// Reproduces the original's HWID (MachineGuid) + public-IP (checkip.amazonaws.com)
// check and OK/DENY logging. In the original this result was never actually
// consumed by anything (hooks installed regardless of the outcome) - purely a
// logger. Disabled by default here; the allowlist is whatever the operator
// puts in ServerGameConfig.ini's [Identity] section, never a hardcoded
// third-party identifier.
namespace IdentityCheck
{
    void RunIfEnabled(const GameConfig& cfg);
}
