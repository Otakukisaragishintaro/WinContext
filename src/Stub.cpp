// WinContext source: Copyright (c) 2026 Otakukisaragishintaro.
// Reuse is governed by the WinContext Non-Commercial Attribution License (WNCAL) 1.0.
// Any permitted redistribution must credit Otakukisaragishintaro and link to
// https://github.com/Otakukisaragishintaro/WinContext. Resale and commercial use
// are prohibited without prior written permission. See the repository LICENSE.

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

// Minimal sparse-package identity host. Explorer activates the COM provider
// from ContextMenu.dll; this process intentionally performs no background work.

// Sparse-package identity host.
// File Explorer activates the separate COM shell extension DLL.
int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int) {
    return 0;
}
