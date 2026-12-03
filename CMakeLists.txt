cmake_minimum_required(VERSION 3.25)
cmake_policy(SET CMP0053 NEW)

project(
    D3D12StandaloneRenderer
    VERSION 0.1.0
    LANGUAGES CXX
)

# --------------------------------------------------
# C++ Configuration
# --------------------------------------------------

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# --------------------------------------------------
# Find DirectX Shader Compiler (DXC)
# --------------------------------------------------

set(DXC_HINTS)
set(ProgramFiles_x86 "$ENV{ProgramFiles\(x86\)}")
set(WINDOWS_KITS_BIN "${ProgramFiles_x86}/Windows Kits/10/bin")

file(GLOB WINDOWS_KIT_VERSIONS
    LIST_DIRECTORIES true
    "${WINDOWS_KITS_BIN}/*"
)

list(SORT WINDOWS_KIT_VERSIONS COMPARE NATURAL ORDER DESCENDING)

foreach(SDK_DIR IN LISTS WINDOWS_KIT_VERSIONS)
    list(APPEND DXC_HINTS "${SDK_DIR}/x64")
endforeach()

if(DEFINED ENV{DXC_PATH} AND NOT "$ENV{DXC_PATH}" STREQUAL "")
    list(APPEND DXC_HINTS "$ENV{DXC_PATH}")
endif()

find_program(DXC_EXECUTABLE
    NAMES dxc.exe dxc
    HINTS ${DXC_HINTS}
)

if(NOT DXC_EXECUTABLE)
    message(FATAL_ERROR
        "DXC was not found. Install the DirectX Shader Compiler or set DXC_EXECUTABLE."
    )
endif()

message(STATUS "DXC found: ${DXC_EXECUTABLE}")

# --------------------------------------------------
# HLSL Shader Compilation
# --------------------------------------------------

set(SHADER_SOURCE "${CMAKE_CURRENT_SOURCE_DIR}/shaders/Triangle.hlsl")
set(SHADER_OUTPUT_DIR "${CMAKE_CURRENT_BINARY_DIR}/shaders")

file(MAKE_DIRECTORY "${SHADER_OUTPUT_DIR}")

set(VERTEX_SHADER_OUTPUT "${SHADER_OUTPUT_DIR}/TriangleVS.dxil")
set(PIXEL_SHADER_OUTPUT "${SHADER_OUTPUT_DIR}/TrianglePS.dxil")

add_custom_command(
    OUTPUT "${VERTEX_SHADER_OUTPUT}"
    COMMAND "${DXC_EXECUTABLE}"
        -E VSMain
        -T vs_6_0
        -Zi
        -Qembed_debug
        -Od
        -Fo "${VERTEX_SHADER_OUTPUT}"
        "${SHADER_SOURCE}"
    DEPENDS "${SHADER_SOURCE}"
    COMMENT "Compiling Triangle Vertex Shader"
    VERBATIM
)

add_custom_command(
    OUTPUT "${PIXEL_SHADER_OUTPUT}"
    COMMAND "${DXC_EXECUTABLE}"
        -E PSMain
        -T ps_6_0
        -Zi
        -Qembed_debug
        -Od
        -Fo "${PIXEL_SHADER_OUTPUT}"
        "${SHADER_SOURCE}"
    DEPENDS "${SHADER_SOURCE}"
    COMMENT "Compiling Triangle Pixel Shader"
    VERBATIM
)

add_custom_target(RendererShaders
    DEPENDS
        "${VERTEX_SHADER_OUTPUT}"
        "${PIXEL_SHADER_OUTPUT}"
)

file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/generated")

configure_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/cmake/BuildConfig.h.in"
    "${CMAKE_CURRENT_BINARY_DIR}/generated/BuildConfig.h"
    @ONLY
)

# --------------------------------------------------
# Renderer Executable
# --------------------------------------------------

add_executable(Renderer
    src/main.cpp
    src/Platform/Win32Window.cpp
    src/Renderer/D3D12Context.cpp
    src/Renderer/D3D12Renderer.cpp
    src/Renderer/Geometry/VertexBuffer.cpp
)

add_dependencies(Renderer RendererShaders)

target_include_directories(Renderer PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
    "${CMAKE_CURRENT_BINARY_DIR}/generated"
)

target_compile_definitions(Renderer PRIVATE
    UNICODE
    _UNICODE
    WIN32_LEAN_AND_MEAN
    NOMINMAX
)

target_link_libraries(Renderer PRIVATE
    d3d12
    dxgi
    dxguid
    user32
)

if(MSVC)
    target_compile_options(Renderer PRIVATE
        /W4
        /permissive-
        /EHsc
    )
endif()
