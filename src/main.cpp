
#include "Platform/Win32Window.h"
#include "Renderer/D3D12Renderer.h"

#include <stdexcept>
#include <string>
#include <cstdlib>

int main()
{
    constexpr UINT WindowWidth = 512;
    constexpr UINT WindowHeight = 512;

    try
    {
        // Create the Win32 window.
        Win32Window window;

        if (!window.Create(
            GetModuleHandleW(nullptr),
            WindowWidth,
            WindowHeight,
            L"D3D12 Standalone Renderer"
        ))
        {
            throw std::runtime_error(
                "Failed to create Win32 window. Error: " +
                std::to_string(GetLastError())
            );
        }

        // Initialize the Direct3D 12 renderer.
        D3D12Renderer renderer;

        renderer.Initialize(
            window.GetHandle(),
            WindowWidth,
            WindowHeight
        );

        // Main application loop.
        while (window.ProcessMessages())
        {
            renderer.Render();
        }
    }
    
    catch (const std::exception& error)
    {
        MessageBoxA(
            nullptr,
            error.what(),
            "Renderer Initialization Error",
            MB_OK | MB_ICONERROR
        );

        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}
