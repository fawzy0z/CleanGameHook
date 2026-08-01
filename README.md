# CleanGameHook

CleanGameHook is a Windows C++ project that builds:

- `Hook.dll` — the DLL loaded into `MsgServer.exe`.
- `Loader.exe` — starts `MsgServer.exe` suspended, injects `Hook.dll`, and resumes it.

MinHook is included in `third_party/minhook` and is built as part of the project.

## Requirements

- Windows
- Visual Studio 2019 or newer with the **Desktop development with C++** workload
- CMake 3.20 or newer
- A `MsgServer.exe` build compatible with the generated binaries (32-bit and 64-bit processes cannot be mixed)

## Build

From a PowerShell or Developer Command Prompt in the project directory:

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release
```

For a 32-bit target, use `-A Win32` instead. Use the same architecture as `MsgServer.exe`.

The release binaries are written to:

```text
build/Release/Hook.dll
build/Release/Loader.exe
```

## Installation and running

1. Build the project using the instructions above.
2. Create a deployment directory containing `MsgServer.exe`.
3. Copy `Hook.dll` and `Loader.exe` from `build/Release` into that same directory.
4. Optionally copy `ServerGameConfig.ini` into the same directory. The hook searches for this file next to `Hook.dll`.
5. Run `Loader.exe` from the deployment directory. It expects `MsgServer.exe` and `Hook.dll` beside it.

The loader prints errors to the console if either file is missing or DLL injection fails. Ensure the loader and target process use the same elevation level and architecture. Only use this project with software and environments you are authorized to modify.

## Configuration

`ServerGameConfig.ini` is optional; built-in defaults are used when the file or a setting is missing. Supported settings are:

```ini
[SlotMachine]
ExpRewardTime=100
PrizeRewardMultiply=300

[Items]
LockAlwaysSucceeds=false

[Upgrade]
MeteorFirstSocket=1200
MeteorSecondSocket=2400
QualitySocket=300

[Player]
ForceMerchant=false

[Security]
BlowfishKey=

[Identity]
EnableCheck=false
Hwid=
Ip=
```

The identity check is disabled by default. Do not enable it without supplying the intended allowlisted values. Keep deployment-specific configuration out of source control.

## Repository layout

```text
Hook/                 DLL source and configuration handling
Loader/               Process launcher and DLL loader
third_party/minhook/  Vendored MinHook dependency
CMakeLists.txt        Build definition
```

## License and third-party code

Review the license and attribution files in `third_party/minhook` before redistributing builds.
