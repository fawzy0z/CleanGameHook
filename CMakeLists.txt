cmake_minimum_required(VERSION 3.20)
project(CleanGameHook LANGUAGES CXX C)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(MSVC)
    add_compile_options(/W4 /GS)
endif()

# ---- Vendored MinHook (unmodified, MIT/BSD-style license) ----
add_library(minhook STATIC
    third_party/minhook/src/buffer.c
    third_party/minhook/src/hook.c
    third_party/minhook/src/trampoline.c
    third_party/minhook/src/hde/hde64.c
    third_party/minhook/src/hde/hde32.c
)
target_include_directories(minhook PUBLIC third_party/minhook/include)
target_include_directories(minhook PRIVATE third_party/minhook/src third_party/minhook/src/hde)

# ---- Loader.exe ----
add_executable(Loader Loader/main.cpp)

# ---- Hook.dll ----
add_library(Hook SHARED
    Hook/dllmain.cpp
    Hook/Config.cpp
    Hook/ConfigPatches.cpp
    Hook/Log.cpp
    Hook/SafetyGuard.cpp
    Hook/SecretRandomizer.cpp
    Hook/IdentityCheck.cpp
    Hook/ConnectRedirect.cpp
    Hook/KeyServer.cpp
    Hook/GameHooks.cpp
    Hook/Commands.cpp
)
target_link_libraries(Hook PRIVATE minhook ws2_32 wininet advapi32 bcrypt)
set_target_properties(Hook PROPERTIES OUTPUT_NAME "Hook")
