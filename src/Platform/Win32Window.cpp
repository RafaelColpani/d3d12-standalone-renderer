#include "Platform/Win32Window.h"

#pragma region WindowConfiguration

namespace
{

constexpr wchar_t kWindowClassName[] =
    L"D3D12StandaloneRendererWindow";

constexpr DWORD kWindowStyle =
    WS_OVERLAPPED |
    WS_CAPTION |
    WS_SYSMENU |
    WS_MINIMIZEBOX;

} // namespace

#pragma endregion

#pragma region WindowLifecycle

Win32Window::~Win32Window()
{
    // Destroy the native window if it is still alive.
    if (m_hwnd != nullptr)
    {
        DestroyWindow(m_hwnd);
    }
}

bool Win32Window::Create(
    HINSTANCE instance,
    UINT width,
    UINT height,
    const wchar_t* title
)
{
    if (
        instance == nullptr ||
        width == 0 ||
        height == 0 ||
        title == nullptr ||
        m_hwnd != nullptr
    )
    {
        return false;
    }

    m_isRunning = true;

    WNDCLASSEXW windowClass{};
    windowClass.cbSize = sizeof(windowClass);
    windowClass.lpfnWndProc = &Win32Window::WindowProc;
    windowClass.hInstance = instance;
    windowClass.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    windowClass.lpszClassName = kWindowClassName;

    if (RegisterClassExW(&windowClass) == 0 &&
        GetLastError() != ERROR_CLASS_ALREADY_EXISTS)
    {
        return false;
    }

    // Convert the requested client area into the outer window dimensions.
    RECT windowRect
    {
        0,
        0,
        static_cast<LONG>(width),
        static_cast<LONG>(height)
    };

    if (!AdjustWindowRect(&windowRect, kWindowStyle, FALSE))
    {
        return false;
    }

    m_hwnd = CreateWindowExW(
        0,
        kWindowClassName,
        title,
        kWindowStyle,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        windowRect.right - windowRect.left,
        windowRect.bottom - windowRect.top,
        nullptr,
        nullptr,
        instance,
        this
    );

    if (m_hwnd == nullptr)
    {
        return false;
    }

    ShowWindow(m_hwnd, SW_SHOW);
    return true;
}

#pragma endregion

#pragma region WindowMessages

LRESULT CALLBACK Win32Window::WindowProc(
    HWND hwnd,
    UINT message,
    WPARAM wParam,
    LPARAM lParam
)
{
    if (message == WM_NCCREATE)
    {
        const auto* createInfo =
            reinterpret_cast<const CREATESTRUCTW*>(lParam);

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

    if (window == nullptr)
    {
        return DefWindowProcW(hwnd, message, wParam, lParam);
    }

    const LRESULT result = window->HandleMessage(
        hwnd,
        message,
        wParam,
        lParam
    );

    if (message == WM_NCDESTROY)
    {
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, 0);
    }

    return result;
}

LRESULT Win32Window::HandleMessage(
    HWND hwnd,
    UINT message,
    WPARAM wParam,
    LPARAM lParam
)
{
    switch (message)
    {
        case WM_DESTROY:
        {
            m_hwnd = nullptr;
            m_isRunning = false;
            PostQuitMessage(0);
            return 0;
        }

        default:
            return DefWindowProcW(hwnd, message, wParam, lParam);
    }
}

#pragma endregion

#pragma region MessageLoop

bool Win32Window::ProcessMessages()
{
    MSG message{};

    while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE))
    {
        if (message.message == WM_QUIT)
        {
            m_isRunning = false;
            return false;
        }

        TranslateMessage(&message);
        DispatchMessageW(&message);
    }

    return m_isRunning;
}

#pragma endregion
