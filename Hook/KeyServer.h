#pragma once

// Reproduces the original's "KeyServer": a TCP listener that streams
// kdata.dat to any connecting client, on the same port and framing/pacing as
// the original. Runs on its own background thread. kdata.dat itself is not
// regenerated - MsgServer.exe's own internal check expects specific bytes we
// don't control the meaning of; only who serves them is now ours.
namespace KeyServer
{
    void StartBackgroundThread();
}
