#pragma once

// Platform.h
void InitDLLPath(const char* additionalDllDir = nullptr);


struct SDL_Window;
void ReleaseMouseButtons(SDL_Window* window);