
cmake_minimum_required(VERSION 3.25)

project(
    D3D12StandaloneRenderer
    VERSION 0.1.0
    LANGUAGES CXX
)

# C++ standard
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Executable
add_executable(Renderer
    src/main.cpp
)

# Windows definitions
target_compile_definitions(Renderer PRIVATE
    UNICODE
    _UNICODE
    WIN32_LEAN_AND_MEAN
    NOMINMAX
)

# Direct3D 12 libraries from Windows SDK
target_link_libraries(Renderer PRIVATE
    d3d12
    dxgi
    dxguid
)

# Compiler warnings
if(MSVC)
    target_compile_options(Renderer PRIVATE
        /W4
        /permissive-
    )
endif()
