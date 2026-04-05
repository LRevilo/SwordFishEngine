
// Platform.cpp
#include "Platform.h"
#include <SDL3/SDL.h>   

#ifdef SDL_PLATFORM_WINDOWS
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#undef CreateWindow
#endif

// windows fix because SDL relative mode doesnt hide the cursor if  
// a mouse button is held down as we transition to this mode...
void ReleaseMouseButtons(SDL_Window* window) {
#ifdef _WIN32

    HWND hwnd = (HWND)SDL_GetPointerProperty(
        SDL_GetWindowProperties(window),
        SDL_PROP_WINDOW_WIN32_HWND_POINTER,
        nullptr);
    if (!hwnd) return;
    SendMessage(hwnd, WM_LBUTTONUP, 0, 0);
    SendMessage(hwnd, WM_RBUTTONUP, 0, 0);
    SendMessage(hwnd, WM_MBUTTONUP, 0, 0);
    SendMessage(hwnd, WM_XBUTTONUP, MAKEWPARAM(0, XBUTTON1), 0);
    SendMessage(hwnd, WM_XBUTTONUP, MAKEWPARAM(0, XBUTTON2), 0);
#endif
}