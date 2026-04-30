
#pragma once   
#include "SF/UI/RmlSystemInterface.h"
#include "SF/Core/Log.h"   
#include <SDL3/SDL.h>
#include <SDL3/SDL_timer.h>

namespace SF {

RmlSystemInterface::RmlSystemInterface() {}  

/* Technical Requirement: RmlUi needs elapsed time in seconds for animations/inputs */
double RmlSystemInterface::GetElapsedTime()  {
    return static_cast<double>(SDL_GetTicks()) / 1000.0;
}

/* Redirects RmlUi internal warnings/errors to your console */
bool RmlSystemInterface::LogMessage(Rml::Log::Type type, const Rml::String& message)  {
    switch (type) {
        case Rml::Log::LT_ERROR:   printf("[RmlUi Error] %s\n", message.c_str()); break;
        case Rml::Log::LT_ASSERT:  printf("[RmlUi Assert] %s\n", message.c_str()); break;
        case Rml::Log::LT_WARNING: printf("[RmlUi Warning] %s\n", message.c_str()); break;
        case Rml::Log::LT_INFO:    printf("[RmlUi Info] %s\n", message.c_str()); break;
        default:                   printf("[RmlUi] %s\n", message.c_str()); break;
    }
    return true;
}


void RmlSystemInterface::GenerateSystemCursors() {
            // SDL3 specific system cursor enums
    cursor_map[""] = SDL_CreateSystemCursor(SDL_SYSTEM_CURSOR_DEFAULT);
    cursor_map["arrow"] = SDL_CreateSystemCursor(SDL_SYSTEM_CURSOR_DEFAULT);
    cursor_map["ibeam"] = SDL_CreateSystemCursor(SDL_SYSTEM_CURSOR_TEXT);
    cursor_map["wait"] = SDL_CreateSystemCursor(SDL_SYSTEM_CURSOR_WAIT);
    cursor_map["cross"] = SDL_CreateSystemCursor(SDL_SYSTEM_CURSOR_CROSSHAIR);
    cursor_map["nwse-resize"] = SDL_CreateSystemCursor(SDL_SYSTEM_CURSOR_NWSE_RESIZE);
    cursor_map["nesw-resize"] = SDL_CreateSystemCursor(SDL_SYSTEM_CURSOR_NESW_RESIZE);
    cursor_map["ew-resize"] = SDL_CreateSystemCursor(SDL_SYSTEM_CURSOR_EW_RESIZE);
    cursor_map["ns-resize"] = SDL_CreateSystemCursor(SDL_SYSTEM_CURSOR_NS_RESIZE);
    cursor_map["sizeall"] = SDL_CreateSystemCursor(SDL_SYSTEM_CURSOR_MOVE);
    cursor_map["no"] = SDL_CreateSystemCursor(SDL_SYSTEM_CURSOR_NOT_ALLOWED);
    cursor_map["hand"] = SDL_CreateSystemCursor(SDL_SYSTEM_CURSOR_POINTER); 

    for (auto const& [name, cursor] : cursor_map) {
        if (!cursor) {
            printf("[SDL Error] Failed to create cursor '%s': %s\n", name.c_str(), SDL_GetError());
        }
    }
} 


void RmlSystemInterface::SetMouseCursor(const Rml::String& cursor_name)  {
    
    if (SuppressCursor) {
        SDL_HideCursor();
        return;
    }

    auto iterator = cursor_map.find(cursor_name); 
    if (iterator != cursor_map.end()) {
        SDL_SetCursor(iterator->second);
    } else {
        SDL_SetCursor(cursor_map["arrow"]);
    }
}

RmlSystemInterface::~RmlSystemInterface() {
    for (auto& pair : cursor_map) {
        SDL_DestroyCursor(pair.second);
    }
} 





} // namespace SF
