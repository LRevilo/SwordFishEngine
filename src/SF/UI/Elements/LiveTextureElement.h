#pragma once 
#include <RmlUi/Core.h> 

#include "SF/UI/UI.h"

namespace SF {

class LiveTextureElement : public Rml::Element
{
public:
    LiveTextureElement(const Rml::String& tag) : Rml::Element(tag) {}


    void OnRender() override
    {
        // Get our dimensions from the element's box
        Rml::Vector2f size = GetBox().GetSize();
        if (size.x <= 0 || size.y <= 0) return;

        // Build a simple quad and render it with our texture handle
        // RmlUi will call RenderGeometry which looks up our descriptor set
        Rml::Element::OnRender();
    }

private:
    Rml::String             m_Name;
    size_t                  m_TextureIndex { 0 };
    Rml::TextureHandle      m_Handle       { 0 };
    Renderer::UIRenderContext*    Ctx            { nullptr }; // needs to be set somehow
}; 




} // namespace SF
