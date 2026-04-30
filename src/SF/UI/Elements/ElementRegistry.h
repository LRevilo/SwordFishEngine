#pragma once
#include <RmlUi/Core.h>
#include <vector>
#include <functional>


#include "LiveTextureElement.h"
#include "SliderElement.h"

namespace SF {    
    
#define RegisterElement(ClassName, RmlName) \
    inline bool ClassName##_registered = \
        (UI::Element::GetElementRegistrations().push_back([]() { \
            Rml::Factory::RegisterElementInstancer(RmlName, \
                new Rml::ElementInstancerGeneric<ClassName>()); \
        }), true);

namespace UI { namespace Element {
    inline std::vector<std::function<void()>>& GetElementRegistrations()
    {
        static std::vector<std::function<void()>> registrations;
        return registrations;
    }
    inline void RegisterAllElements()
    {
        for (auto& reg : GetElementRegistrations())
            reg();
    }
}}

RegisterElement(LiveTextureElement, "live-texture")   
RegisterElement(SliderElement, "slider")

} // namespace SF