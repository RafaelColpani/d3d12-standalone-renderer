#pragma once

#include <Windows.h>

class Win32Window
{
public:
    Win32Window() = default;
    ~Win32Window();

    Win32Window(const Win32Window&) = delete;
    Win32Window& operator=(const Win32Window&) = delete;

    bool Create(
        HINSTANCE instance,
        UINT width,
        UINT height,
        const wchar_t* title
    );

    bool ProcessMessages();

    [[nodiscard]] HWND GetHandle() const noexcept
    {
        return m_hwnd;
    }

private:
    static LRESULT CALLBACK WindowProc(
        HWND hwnd,
        UINT message,
        WPARAM wParam,
        LPARAM lParam
    );

    LRESULT HandleMessage(
        HWND hwnd,
        UINT message,
        WPARAM wParam,
        LPARAM lParam
    );

    HINSTANCE m_instance = nullptr;
    HWND m_hwnd = nullptr;
    bool m_isRunning = true;
};
