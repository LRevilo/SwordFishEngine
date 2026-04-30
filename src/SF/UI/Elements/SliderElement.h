#pragma once
#include <RmlUi/Core.h>

namespace SF {

class SliderElement : public Rml::Element {
public:
    SliderElement(const Rml::String& tag) : Rml::Element(tag) {}

protected:
    void OnAttributeChange(const Rml::ElementAttributes& changed_attributes) override {
        Rml::Element::OnAttributeChange(changed_attributes);
        BuildDOM();
    }  
    void OnChildAdd(Rml::Element* child) override {
    Rml::Element::OnChildAdd(child);
    if (child == this)
        BuildDOM();
    }
private:
    void BuildDOM() {   
        Rml::Log::Message(Rml::Log::LT_INFO, "SliderElement::BuildDOM called");        

        Rml::String label = GetAttribute<Rml::String>("label", "Value"); 

        Rml::Log::Message(Rml::Log::LT_INFO, "Label: %s", label.c_str());

        Rml::String min   = GetAttribute<Rml::String>("min",   "0");
        Rml::String max   = GetAttribute<Rml::String>("max",   "100");
        Rml::String value = GetAttribute<Rml::String>("value", "50");
        Rml::String step  = GetAttribute<Rml::String>("step",  "1");

        SetInnerRML(
            "<div class='slider-row'>"
                "<label class='slider-label'>" + label + "</label>"
                "<div class='slider-wrap'>"
                    "<input type='range' min='" + min + "' max='" + max + "' value='" + value + "' step='" + step + "'/>"
                    "<label class='slider-value'>" + value + "</label>"
                "</div>"
            "</div>"
        );  

        Rml::Log::Message(Rml::Log::LT_INFO, "SetInnerRML done, children: %d", GetNumChildren());
    }
};

} // namespace SF
