#include "SF/UI/UIListeners.h"    
#include "SF/UI/UI.h"

#include "SF/UI/DocumentManager.h" 
//#include "FolderBrowser.h"
#include <iostream>

#include <print> // Required for std::println

namespace SF {

static DocumentManager* Documents = nullptr;
namespace UI::Listeners {
    void SetDocumentManager(DocumentManager* docs) { Documents = docs; }
}

namespace UI {   



    Rml::EventListener* SystemEventListenerInstancer::InstanceEventListener(const std::string& value, Rml::Element* /*element*/) {
        return UI::GetListener(value);
    }


    void ShutdownListener::ProcessEvent(Rml::Event& event) {
        std::cout << "Shutdown event received." << std::endl;
        // Logic to close the application or clean up resources
    }

    void KeyDownListener::ProcessEvent(Rml::Event& event) {
        Rml::Input::KeyIdentifier key_id = (Rml::Input::KeyIdentifier)event.GetParameter<int>("key_identifier", 0);
        if (key_id == Rml::Input::KI_ESCAPE) {
            std::cout << "Escape key pressed." << std::endl;
        }
    } 


 void WindowDragListener::ProcessEvent(Rml::Event& event) {
        Rml::Element* target = event.GetTargetElement();
        if (!target) return;

        Rml::ElementDocument* doc = target->GetOwnerDocument();
        UIWindowData* data = Documents->GetWindowData(doc);
        if (!data) return; 

        int mouse_x = event.GetParameter<int>("mouse_x", 0);
        int mouse_y = event.GetParameter<int>("mouse_y", 0);

        if (event.GetId() == Rml::EventId::Dragstart) {
            data->drag_offset_x = mouse_x - data->x;
            data->drag_offset_y = mouse_y - data->y;
        }
        else if (event.GetId() == Rml::EventId::Drag) {
            data->x = mouse_x - data->drag_offset_x;
            data->y = mouse_y - data->drag_offset_y;


            // clamp to avoid window leaving visible area
            Rml::Context* context = event.GetTargetElement()->GetContext();
            Rml::Vector2i screen = context->GetDimensions();
            int header_height = 27; // approximate header height
            int min_visible   = 20; // minimum pixels visible on left/right
             // clamp vertical -- header must stay within screen height
            data->y = std::max(0, std::min(data->y, screen.y - header_height));
            // clamp horizontal -- at least min_visible pixels must remain on screen
            data->x = std::max(min_visible - data->w, std::min(data->x, screen.x - min_visible));


            doc->SetProperty("left", Rml::String(std::to_string(data->x) + "px"));
            doc->SetProperty("top", Rml::String(std::to_string(data->y) + "px"));
        }
    }

    void WindowResizeListener::ProcessEvent(Rml::Event& event) {
        Rml::Element* target = event.GetTargetElement();
        if (!target) return;
        Rml::ElementDocument* doc = target->GetOwnerDocument();
        UIWindowData* data = Documents->GetWindowData(doc);
        if (!data) return;

        std::string mode     = target->GetAttribute<std::string>("resizer", "");
        Rml::Element* client = doc->GetElementById("client_area"); 
        int min_window_w = (int)target->GetParentNode()->GetComputedValues().min_width().value; 
        int min_window_h = (int)target->GetParentNode()->GetComputedValues().min_height().value;  
        int min_client_w = client ? (int)client->GetComputedValues().min_width().value  : 0;
        int min_client_h = client ? (int)client->GetComputedValues().min_height().value : 0;
        int min_w = std::max(min_window_w, min_client_w);
        int min_h = std::max(min_window_h, min_client_h);

        int mouse_x = event.GetParameter<int>("mouse_x", 0);
        int mouse_y = event.GetParameter<int>("mouse_y", 0);

        if (event.GetId() == Rml::EventId::Dragstart) {
            if      (mode.find('w') != std::string::npos) data->drag_offset_x = mouse_x - data->x;
            else if (mode.find('e') != std::string::npos) data->drag_offset_x = mouse_x - (data->x + data->w);
            if      (mode.find('n') != std::string::npos) data->drag_offset_y = mouse_y - data->y;
            else if (mode.find('s') != std::string::npos) data->drag_offset_y = mouse_y - (data->y + data->h);
        }
        else if (event.GetId() == Rml::EventId::Drag) {
            if (mode.find('w') != std::string::npos) {
                int right_edge = data->x + data->w;
                data->w = std::max(min_w, right_edge - (mouse_x - data->drag_offset_x));
                data->x = right_edge - data->w;
            }
            else if (mode.find('e') != std::string::npos) {
                data->w = std::max(min_w, (mouse_x - data->drag_offset_x) - data->x);
            }
            if (mode.find('n') != std::string::npos) {
                int bottom_edge = data->y + data->h;
                data->h = std::max(min_h, bottom_edge - (mouse_y - data->drag_offset_y));
                data->y = bottom_edge - data->h;
            }
            else if (mode.find('s') != std::string::npos) {
                data->h = std::max(min_h, (mouse_y - data->drag_offset_y) - data->y);
            }
            doc->SetProperty("left",   Rml::String(std::to_string(data->x) + "px"));
            doc->SetProperty("top",    Rml::String(std::to_string(data->y) + "px"));
            doc->SetProperty("width",  Rml::String(std::to_string(data->w) + "px"));
            doc->SetProperty("height", Rml::String(std::to_string(data->h) + "px"));
        }
    }


    void WindowFocusListener::ProcessEvent(Rml::Event& event) {
        if (event.GetId() != Rml::EventId::Mousedown) return;
        Rml::Element* target = event.GetTargetElement();
        if (!target) return;
        Rml::ElementDocument* doc = target->GetOwnerDocument();
        UIWindowData* data = Documents->GetWindowData(doc);
        if (!data) return;
        Documents->IncrementZIndex(doc, data);
    }


}

} // namespace SF
