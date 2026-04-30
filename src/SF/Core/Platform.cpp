
// Platform.cpp
#include "SF/Core/Platform.h"
#include <SDL3/SDL.h> 
#include <string>  

#ifdef SDL_PLATFORM_WINDOWS
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#undef CreateWindow
#endif   


namespace SF {
// add additional dll path
void InitDLLPath(const char* additionalDllDir)
{

#ifdef _WIN32
    char currentPath[32767];
    GetEnvironmentVariableA("PATH", currentPath, sizeof(currentPath));
    
    std::string newPath = std::string("Engine;");
    if (additionalDllDir)
    {
        newPath += std::string(additionalDllDir) + ";";
    }
    newPath += currentPath;
    
    SetEnvironmentVariableA("PATH", newPath.c_str());
#endif
}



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

} // namespace SF
