# Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>

set(LAUNCHER_SOURCES
    BattleNetStatus.cpp
    BattleNetStatus.hpp
    BuildProfiles.cpp
    BuildProfiles.hpp
    ClientFlavor.hpp
    ClientLocator.cpp
    ClientLocator.hpp
    Ed25519Point.cpp
    Ed25519Point.hpp
    GameLauncher.cpp
    GameLauncher.hpp
    LauncherApp.cpp
    LauncherApp.hpp
    LauncherLog.cpp
    LauncherLog.hpp
    Main.cpp
    Paths.cpp
    Paths.hpp
    PortalConfig.cpp
    PortalConfig.hpp
    ProcessMemory.cpp
    ProcessMemory.hpp
    RegionKeyTable.cpp
    RegionKeyTable.hpp
    RegionKeyMonitor.cpp
    RegionKeyMonitor.hpp
    Resources.hpp
    Resources.rc
    icon.ico
    Settings.cpp
    Settings.hpp
    StatusCallback.hpp
    SystemTrust.cpp
    SystemTrust.hpp
    Text.cpp
    Text.hpp
    Theme.cpp
    TlsProbe.cpp
    TlsProbe.hpp
    AscEmuLauncher.manifest
    Backdrop.cpp
    Backdrop.hpp
    Palette.hpp
    Shading.cpp
    Shading.hpp
    Wordmark.cpp
    Wordmark.hpp
)

add_executable(ascemu_launcher WIN32 ${LAUNCHER_SOURCES})

target_include_directories(ascemu_launcher PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")

target_compile_definitions(ascemu_launcher PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX UNICODE _UNICODE)
target_compile_options(ascemu_launcher PRIVATE /utf-8 /W4 /permissive- /MP)

target_link_libraries(ascemu_launcher PRIVATE imgui crypt32 dwmapi secur32 shell32 version ws2_32)

# static runtime, the launcher is one executable without redistributables
set_target_properties(ascemu_launcher PROPERTIES
    OUTPUT_NAME "AscEmu Launcher"
    MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>"
)

if (PROJECT_IS_TOP_LEVEL)
    set_target_properties(ascemu_launcher PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin/ascemu_launcher")

    # the single executable, ready to be placed next to the client
    set(PUBLISH_DIR "${CMAKE_BINARY_DIR}/publish/ascemu_launcher")
    add_custom_target(ascemu_launcher_publish
        COMMAND "${CMAKE_COMMAND}" -E make_directory "${PUBLISH_DIR}"
        COMMAND "${CMAKE_COMMAND}" -E copy "$<TARGET_FILE:ascemu_launcher>" "${PUBLISH_DIR}"
        DEPENDS ascemu_launcher
        COMMENT "Publishing AscEmu Launcher to ${PUBLISH_DIR}"
        VERBATIM)
else ()
    install(TARGETS ascemu_launcher RUNTIME DESTINATION ${ASCEMU_TOOLS_PATH})
endif ()
