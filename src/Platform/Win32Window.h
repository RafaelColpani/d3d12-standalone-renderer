#pragma once

#include <Windows.h>

class Win32Window
{
    public:
        //register and create window
        bool Create(
            HINSTANCE instance,
            UINT width,
            UINT height,
            const wchar_t * title
        );
    
        bool ProcessMessages();

        HWND GetHandle() const
        {
            return m_hwnd;
        }

    private:
        //receive messages sent by Windows
        static LRESULT CALLBACK WindowProc(
            HWND hwnd,
            UINT message, 
            WPARAM wPAram,
            LPARAM lParam
        );

        LRESULT HandleMessage(
            HWND hwnd,
            UINT message, 
            WPARAM wPAram,
            LPARAM lParam
        );

        HINSTANCE m_instance = nullptr;
        HWND m_hwnd = nullptr; //window identifier - Swap Chain

        bool m_isRunning = true;
};