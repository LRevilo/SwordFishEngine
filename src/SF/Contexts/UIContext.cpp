#include "SF/Contexts/UIContext.h"


#include "SF/Contexts/DeviceContext.h"
#include "SF/UI/Elements/ElementRegistry.h"
#include "SF/UI/UIListeners.h"

namespace SF {



namespace UI { 

void InitContext(UIContext& ctx, Renderer::UIRenderContext& renderCtx, Renderer::DeviceContext& dev, int width, int height) {
    ctx.RenderInterface = new RmlRenderInterface(ctx,renderCtx);
    ctx.SystemInterface = new RmlSystemInterface();
    ctx.FileInterface   = new RmlFileInterface();


    Rml::SetRenderInterface(ctx.RenderInterface);
    Rml::SetSystemInterface(ctx.SystemInterface);
    Rml::SetFileInterface(ctx.FileInterface);

    if (!Rml::Initialise()) { LOG_ERROR("RmlUi Initialise failed."); return; }

    Element::RegisterAllElements();
    Rml::Factory::RegisterEventListenerInstancer(&UI::GlobalInstancer);
    UI::Listeners::SetDocumentManager(&ctx.Documents);

    Rml::LoadFontFace("Engine/ui/fonts/segoeui.ttf");
    Rml::LoadFontFace("Engine/ui/fonts/segoeuii.ttf");
    Rml::LoadFontFace("Engine/ui/fonts/segoeuib.ttf");
    Rml::LoadFontFace("Engine/ui/fonts/segoeuil.ttf");
    Rml::LoadFontFace("Engine/ui/fonts/segoeuisl.ttf");
    Rml::LoadFontFace("Engine/ui/fonts/segoeuiz.ttf");

    ctx.RmlContext = Rml::CreateContext("main", Rml::Vector2i(width, height));
    if (!ctx.RmlContext) { LOG_ERROR("RmlUi could not create main context!"); return; }

    ctx.SystemInterface->GenerateSystemCursors();       

    
    //ctx.RmlContext->LoadDocument("Engine/ui/test_overlay.rml")->Show(); 


    //UI::DocumentManager::Init(ctx);
    //ctx.Reloader.Start("Engine/ui/");  

    // register overlay (not a window, just a plain document)
    ctx.Documents.RegisterFromFile(ctx.RmlContext, "Engine/ui/test_overlay.rml");

    // load a test window
    UIWindowData windowData;
    windowData.title = "Test Window";
    windowData.x     = 0;
    windowData.y     = 380;
    windowData.w     = 600;
    windowData.h     = 400;
    windowData.z     = 1;
    //ctx.Documents.CreateWindowDocument(ctx.RmlContext, "Engine/ui/test_window.rml", windowData);




    // start hot reload 
    ctx.Documents.StartHotReload("Engine/ui/");
} 



void Shutdown(UIContext& ctx,Renderer::UIRenderContext& renderCtx, Renderer::DeviceContext& dev) {
    if (ctx.RmlContext) {
        Rml::Shutdown();
        ctx.RmlContext = nullptr;
    }

    if (ctx.RenderInterface) {
        delete ctx.RenderInterface;
        ctx.RenderInterface = nullptr;
    }
    if (ctx.SystemInterface) {
        delete ctx.SystemInterface;
        ctx.SystemInterface = nullptr;
    }
    if (ctx.FileInterface) {
        delete ctx.FileInterface;
        ctx.FileInterface = nullptr;
    }
}


}

} // namespace SF
