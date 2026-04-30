#pragma once

struct SDL_Window; 

namespace SF {

// Platform.h
void InitDLLPath(const char* additionalDllDir = nullptr);



void ReleaseMouseButtons(SDL_Window* window);

} // namespace SF
