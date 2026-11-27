# D3D12 Standalone Renderer

![C++20](https://img.shields.io/badge/C%2B%2B-20-00599C?logo=cplusplus&logoColor=white)
![Direct3D 12](https://img.shields.io/badge/Direct3D-12-0078D4?logo=windows&logoColor=white)
![Platform](https://img.shields.io/badge/Platform-Windows%2010%2F11%20x64-0078D4?logo=windows&logoColor=white)
![License](https://img.shields.io/github/license/RafaelColpani/d3d12-standalone-renderer)

A learning-focused real-time renderer built from scratch with **C++20**, **Direct3D 12**, and **HLSL**.

The goal is to explore low-level graphics programming, GPU rendering pipelines, shader development, and rendering techniques without relying on existing game engines such as Unreal Engine or Unity. The project is developed incrementally, with each milestone introducing new graphics concepts and rendering systems.

![HLSL triangle](docs/screenshots/first-triangle.PNG)

## Overview

The renderer is a native Windows application that initializes a Direct3D 12 device, compiles HLSL shaders, uploads vertex data to the GPU, and renders a colored triangle through a custom graphics pipeline.

## Features

- Native Win32 application window
- Direct3D 12 device initialization
- DXGI swap chain with double buffering
- Command queues, command allocators, and command lists
- GPU synchronization using fences
- Render Target Views (RTV)
- Custom Pipeline State Object (PSO)
- Root Signature configuration
- Vertex Buffer creation and GPU resource management
- HLSL Vertex and Pixel Shaders
- Shader compilation with DirectX Shader Compiler (DXC)
- RGB vertex color interpolation

## Core Systems

| System | Responsibility |
|--------|----------------|
| **Platform** | Native Windows functionality: window creation and event processing through the Win32 API. |
| **Renderer** | Direct3D 12 initialization, GPU resources, command submission, swap chain presentation, synchronization, and pipeline configuration. |
| **Shaders** | HLSL source files used by the rendering pipeline. |
| **CMake** | Project configuration, C++ compilation, and HLSL shader compilation through DXC. |

## Rendering Pipeline

The triangle is rendered through the following pipeline:

```text
CPU
 │
 ├── Vertex Data
 │
 ├── Vertex Buffer
 │
 └── Command List
       │
       ▼
   Input Assembler
       │
       ▼
   Vertex Shader (HLSL)
       │
       ▼
   Rasterizer
       │
       ▼
   Pixel Shader (HLSL)
       │
       ▼
   Render Target
       │
       ▼
   DXGI Swap Chain
       │
       ▼
    Display
```

## Getting Started

### Requirements

- Windows 10 or 11 (x64)
- Direct3D 12-compatible GPU and driver
- Visual Studio with MSVC C++ Build Tools
- Windows SDK
- CMake 3.25 or newer
- DirectX Shader Compiler (DXC), compatible with Shader Model 6.0

**Optional:** Visual Studio Code with the following extensions:

- [C/C++](https://marketplace.visualstudio.com/items?itemName=ms-vscode.cpptools) (Microsoft)
- [CMake Tools](https://marketplace.visualstudio.com/items?itemName=ms-vscode.cmake-tools) (Microsoft)

### 1. Clone the repository

```bash
git clone https://github.com/RafaelColpani/d3d12-standalone-renderer.git
cd d3d12-standalone-renderer
```

### 2. Configure

```bash
cmake -S . -B build -A x64
```

### 3. Build

```bash
cmake --build build --config Debug
```

HLSL shaders are compiled automatically with DXC during the build.

### 4. Run

With the Visual Studio x64 generator:

```bash
.\build\Debug\Renderer.exe
```

The application opens a native window and renders the triangle.

### DXC Configuration

CMake searches for DXC automatically in the Windows SDK installation directories. For a custom installation, specify the executable directly:

```bash
cmake -S . -B build -A x64 -DDXC_EXECUTABLE="PATH_TO_DXC/dxc.exe"
```
