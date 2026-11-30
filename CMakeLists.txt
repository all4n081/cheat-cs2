cmake_minimum_required(VERSION 3.20)
project(cs2_ext CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(IMGUI_DIR ${CMAKE_SOURCE_DIR}/third_party/imgui)  # v1.91.5 (git tag), ver README

add_executable(cs2_ext
    src/main.cpp
    src/config/Offsets.cpp
    src/mem/Process.cpp
    src/game/Game.cpp
    src/features/Aim.cpp
    src/features/Esp.cpp
    src/overlay/Overlay.cpp
    src/ui/Menu.cpp
    ${IMGUI_DIR}/imgui.cpp
    ${IMGUI_DIR}/imgui_draw.cpp
    ${IMGUI_DIR}/imgui_tables.cpp
    ${IMGUI_DIR}/imgui_widgets.cpp
    ${IMGUI_DIR}/backends/imgui_impl_win32.cpp
    ${IMGUI_DIR}/backends/imgui_impl_dx11.cpp)

target_include_directories(cs2_ext PRIVATE src ${IMGUI_DIR})
target_compile_definitions(cs2_ext PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX UNICODE _UNICODE)
target_link_libraries(cs2_ext PRIVATE d3d11 dxgi dwmapi d3dcompiler user32 gdi32 ole32)

if(MSVC)
    target_compile_options(cs2_ext PRIVATE /W4 /permissive- /utf-8)
else()
    target_compile_options(cs2_ext PRIVATE -Wall -Wextra)
    target_link_options(cs2_ext PRIVATE -static -static-libgcc -static-libstdc++)
endif()
