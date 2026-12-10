#define WIN32_LEAN_AND_MEAN
#include <windows.h>

// Minimal sparse-package identity host. Explorer activates the COM provider
// from ContextMenu.dll; this process intentionally performs no background work.

// Sparse-package identity host.
// File Explorer activates the separate COM shell extension DLL.
int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int) {
    return 0;
}
