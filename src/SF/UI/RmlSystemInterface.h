#pragma once
#include "SF/Core/Log.h"   
#include <RmlUi/Core/SystemInterface.h>
#include <SDL3/SDL.h>
#include <SDL3/SDL_timer.h>

namespace SF {

 

class RmlSystemInterface : public Rml::SystemInterface {
public: 
    RmlSystemInterface();
    ~RmlSystemInterface(); 


    /* Technical Requirement: RmlUi needs elapsed time in seconds for animations/inputs */
    double GetElapsedTime();

    /* Redirects RmlUi internal warnings/errors to your console */
    bool LogMessage(Rml::Log::Type type, const Rml::String& message) override;


    void GenerateSystemCursors();

    void SetMouseCursor(const Rml::String& cursor_name) override;


    bool SuppressCursor = false;

    private: std::unordered_map<Rml::String, SDL_Cursor*> cursor_map;

};  



} // namespace SF
