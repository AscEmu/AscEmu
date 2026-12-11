# Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>

# Builds as one of the AscEmu tools (BUILD_TOOLS) or on its own from this folder.
cmake_minimum_required(VERSION 3.24)
project(AscEmuLauncher LANGUAGES CXX)

if (NOT MSVC)
    message(FATAL_ERROR "The AscEmu Launcher starts the Windows client and builds with Visual Studio only.")
endif ()

if (PROJECT_IS_TOP_LEVEL)
    set(CMAKE_CXX_STANDARD 23)
    set(CMAKE_CXX_STANDARD_REQUIRED ON)
    set(CMAKE_CXX_EXTENSIONS OFF)

    add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/../imgui" imgui)
endif ()

add_subdirectory(src)
