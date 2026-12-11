# Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>

# Dear ImGui with the Win32 and DirectX 11 backends, the interface of the launcher
add_library(imgui STATIC
    imgui.cpp
    imgui_draw.cpp
    imgui_tables.cpp
    imgui_widgets.cpp
    backends/imgui_impl_win32.cpp
    backends/imgui_impl_dx11.cpp
)

target_include_directories(imgui PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}" "${CMAKE_CURRENT_SOURCE_DIR}/backends")
target_compile_definitions(imgui PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX UNICODE _UNICODE)
target_compile_options(imgui PRIVATE /utf-8 /W0 /MP)
target_link_libraries(imgui PUBLIC d3d11 dxgi)

# static runtime like the launcher that links it
set_target_properties(imgui PROPERTIES MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
