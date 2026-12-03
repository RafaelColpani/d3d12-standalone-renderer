# D3D12 Standalone Renderer

![C++20](https://img.shields.io/badge/C%2B%2B-20-00599C?logo=cplusplus&logoColor=white)
![Direct3D 12](https://img.shields.io/badge/Direct3D-12-0078D4?logo=windows&logoColor=white)
![Platform](https://img.shields.io/badge/Platform-Windows%2010%2F11%20x64-0078D4?logo=windows&logoColor=white)
![License](https://img.shields.io/github/license/RafaelColpani/d3d12-standalone-renderer)

A learning-focused real-time renderer built from scratch with **C++20**, **Direct3D 12**, and **HLSL**.

Development is organized into incremental milestones, focusing on graphics pipeline implementation, GPU resource management, shader development, and rendering techniques.

<img src="docs/screenshots/first-triangle.PNG" width="400">

## Features

- Native Win32 application window.
- Direct3D 12 device initialization.
- DXGI swap chain with double buffering.
- Command queues, allocators, and command lists.
- CPU/GPU synchronization using fences.
- Vertex buffer creation and GPU resource management.
- Root Signature and Graphics Pipeline State Object (PSO).
- HLSL vertex and pixel shaders compiled with DXC (Shader Model 6.0).
- RGB vertex color interpolation.
- Time-based triangle rotation using HLSL and Root Constants.
- Basic renderer diagnostics displayed in the window title:
    - Swap chain resolution.
    - Frames per second (FPS).
    - Average frame time.


## Rendering Pipeline

The current renderer follows this pipeline:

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

### Roadmap

1. [x] Triangle -> Render a triangle using a custom Vertex Buffer and HLSL shaders.
2. [x] Triangle Rotation -> Implement time-based rotation using HLSL and Root Constants.
3. [x] Basic Renderer Diagnostics -> Display resolution, FPS, and average frame time.
4. [ ] 3D Cube(Vertex Colors & Perspective) -> Render a colored cube using 3D geometry and perspective projection.
5. [ ] Rotating Cube -> Implement animated 3D transformations.
