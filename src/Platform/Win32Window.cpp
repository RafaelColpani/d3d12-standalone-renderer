#include "Win32Window.h"
#include <stdexcept>

namespace
{
    constexpr wchar_t WindowClassName[] = L"D3D12StandaloneRendererWindow";

    constexpr DWORD WindowStyle =
        WS_OVERLAPPED |
        WS_CAPTION |
        WS_SYSMENU |
        WS_MINIMIZEBOX;
}

bool Win32Window::Create(
    HINSTANCE instance,
    UINT width,
    UINT height,
    const wchar_t * title
){
    m_instance = instance;
    m_isRunning = true;

    //Register window class
    WNDCLASSEXW windowClass{};

    windowClass.cbSize = sizeof(WNDCLASSEXW);
    windowClass.lpfnWndProc = &Win32Window::WindowProc;
    windowClass.hInstance = m_instance;
    windowClass.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    windowClass.lpszClassName = WindowClassName;

    if(RegisterClassExW(&windowClass) == 0)
    {
        if(GetLastError() != ERROR_CLASS_ALREADY_EXISTS)
        {
            return false;
        }
    }

    //Calculate outer window size
    RECT windowRect
    {
        0,
        0,
        static_cast<LONG>(width),
        static_cast<LONG>(height)
    };

    if(!AdjustWindowRect(
        &windowRect,
        WindowStyle,
        FALSE
    )){
        return false;
    }

    //Create window
    m_hwnd = CreateWindowExW(
        0,
        WindowClassName,
        title,
        WindowStyle,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        windowRect.right - windowRect.left,
        windowRect.bottom - windowRect.top,
        nullptr,
        nullptr,
        m_instance,
        this
    );

    if(m_hwnd == nullptr)
    {
        return false;
    }

    ShowWindow(m_hwnd, SW_SHOW);

    return true;

}

LRESULT CALLBACK Win32Window::WindowProc(
    HWND hwnd,
    UINT message,
    WPARAM wParam,
    LPARAM lParam
){
    // C++ to Win32 window
    if(message == WM_NCCREATE)
    {
        auto* createInfo =
            reinterpret_cast<CREATESTRUCTW*>(lParam);

        auto* window = 
            static_cast<Win32Window*>(createInfo->lpCreateParams);

        SetWindowLongPtrW(
            hwnd,
            GWLP_USERDATA,
            reinterpret_cast<LONG_PTR>(window)
        );
    }

    auto* window = reinterpret_cast<Win32Window*>(
        GetWindowLongPtrW(hwnd, GWLP_USERDATA)
    );

    if(window != nullptr)
    {
        return window->HandleMessage(
            hwnd,
            message,
            wParam,
            lParam
        );
    }

    return DefWindowProcW(
        hwnd,
        message,
        wParam,
        lParam
    );
}

LRESULT Win32Window::HandleMessage(
    HWND hwnd,
    UINT message,
    WPARAM wParam,
    LPARAM lParam
){
    switch(message)
    {
        case WM_DESTROY:
        {
            m_hwnd = nullptr;
            m_isRunning = false;

            PostQuitMessage(0);

            return 0;
        }

        default:
        {
            return DefWindowProcW(
                hwnd,
                message,
                wParam,
                lParam
            );
        }
    }
}

bool Win32Window::ProcessMessages()
{
    MSG message{};

    while (PeekMessageW(
        &message,
        nullptr,
        0,
        0,
        PM_REMOVE
    )){
        if(message.message == WM_QUIT)
        {
            m_isRunning = false;
            return false;
        }

        TranslateMessage(&message);
        DispatchMessage(&message);
    }

    return m_isRunning;
}