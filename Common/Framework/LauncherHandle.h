#pragma once

#include <windows.h>
#include <stdlib.h>

// Local launcher/client command-line context, never a network identifier.
enum { LAUNCHER_HANDLE_TEXT_CAPACITY = 32 };

inline void LauncherWindowToText(HWND window, char (&text)[LAUNCHER_HANDLE_TEXT_CAPACITY])
{
    _ui64toa(static_cast<unsigned __int64>(reinterpret_cast<UINT_PTR>(window)), text, 10);
}

inline HWND LauncherWindowFromText(const char* text)
{
    return reinterpret_cast<HWND>(static_cast<UINT_PTR>(_strtoui64(text, NULL, 10)));
}
