#pragma once

// Reproduces the original's connect() hook: any outbound connection the host
// process makes to the KeyServer port or any port above 10000 gets silently
// redirected to 127.0.0.1. Requires MH_Initialize() already called.
namespace ConnectRedirect
{
    bool Install();
}
