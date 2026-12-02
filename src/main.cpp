#include "Platform/Win32Window.h"
#include "Renderer/D3D12Renderer.h"

#include <cstdlib>
#include <stdexcept>
#include <string>

int main()
{
    constexpr UINT kWindowWidth = 512;
    constexpr UINT kWindowHeight = 512;

    try
    {
        Win32Window window;

        if (!window.Create(
            GetModuleHandleW(nullptr),
            kWindowWidth,
            kWindowHeight,
            L"D3D12 Standalone Renderer"
        ))
        {
            throw std::runtime_error(
                "Failed to create Win32 window. Error: " +
                std::to_string(GetLastError())
            );
        }

        D3D12Renderer renderer;
        renderer.Initialize(
            window.GetHandle(),
            kWindowWidth,
            kWindowHeight
        );

        // Process Windows messages and render while the window is open.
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
            "Renderer Error",
            MB_OK | MB_ICONERROR
        );

        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}
