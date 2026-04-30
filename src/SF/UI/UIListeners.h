#pragma once
#include <RmlUi/Core.h>

namespace SF {
// This macro performs the concatenation once the counter has been expanded to a digit
#define REG_CONCATENATE(Instance, Suffix, UniqueID) Instance ## _ ## Suffix ## _ ## UniqueID
// This macro forces the expansion of __COUNTER__ by passing it as an argument
// Added the inline Global_ declaration as the first line of the macro as requested
#define RegisterListener(ClassName, RmlName) \
    inline ClassName Global_ ## ClassName; \
    inline bool REG_CONCATENATE(Global_ ## ClassName, reg, __COUNTER__) = (UI::GetListener(RmlName) = &Global_ ## ClassName, true);            


class DocumentManager;

namespace UI {        

    namespace Listeners {
        void SetDocumentManager(DocumentManager* docs);
    }

    // Forward declaration of the instancer
    inline Rml::EventListener*& GetListener(const std::string& name) {
        static std::unordered_map<std::string, Rml::EventListener*> registry;
        return registry[name];
    }
    class SystemEventListenerInstancer : public Rml::EventListenerInstancer {
    public: Rml::EventListener* InstanceEventListener(const std::string& value, Rml::Element* element) override;
    };
    inline SystemEventListenerInstancer GlobalInstancer;


    class ShutdownListener : public Rml::EventListener   {
    public: void ProcessEvent(Rml::Event& event) override; 
    public: void OnDetach(Rml::Element* element) override {}
    }; 
    RegisterListener(ShutdownListener, "close");

    class KeyDownListener : public Rml::EventListener  {
    public: void ProcessEvent(Rml::Event& event) override;
    public: void OnDetach(Rml::Element* element) override {} 
    }; 
    RegisterListener(KeyDownListener, "key_down");


    class WindowDragListener : public Rml::EventListener {
    public: void ProcessEvent(Rml::Event& event) override;
    public: void OnDetach(Rml::Element* element) override {}
    };
    RegisterListener(WindowDragListener, "drag_window");
        

    class WindowResizeListener : public Rml::EventListener {
    public:
        void ProcessEvent(Rml::Event& event) override;
        void OnDetach(Rml::Element* element) override {}
    };
    RegisterListener(WindowResizeListener, "resize_window");


    class WindowFocusListener : public Rml::EventListener {
    public:
        void ProcessEvent(Rml::Event& event) override;
        void OnDetach(Rml::Element* element) override {}
    };
    RegisterListener(WindowFocusListener, "focus_window");

}

} // namespace SF
