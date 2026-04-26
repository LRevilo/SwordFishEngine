#pragma once
#include <RmlUi/Core.h>
#include <atomic>

#include "Input.h"
#include "SceneContext.h"  
#include "DocumentManager.h"

#include "RmlSystemInterface.h"
#include "RmlFileInterface.h"
#include "RmlRenderInterface.h"


#include "PerformanceViewerModel.h"
#include "EntityViewerModel.h"   

namespace Renderer {
    struct DeviceContext;
    struct UIRenderContext;
}



struct UIContext {
    bool bProcessInputs = true;

    std::atomic<int>  Width        = 0;
    std::atomic<int>  Height       = 0;
    std::atomic<bool> bNeedsResize = false;


    PerformanceViewerModel PVModel;
    EntityViewerModel      EVModel;



    DocumentManager      Documents;
    RmlSystemInterface*  SystemInterface  = nullptr;
    RmlFileInterface*    FileInterface    = nullptr; 
    RmlRenderInterface*  RenderInterface  = nullptr;
    Rml::Context*        RmlContext       = nullptr;  

    // --- App thread state for RmlRenderInterface ---
    UIData*   ActiveUIData                       = nullptr;
    bool      ScissorEnabled                     = false;
    VkRect2D  ScissorRect                        = {};
    Maths::Mat4 Transform                        = Maths::Mat4(1.0f);  

};  

namespace UI {
    void InitContext(UIContext& ctx, Renderer::UIRenderContext& renderCtx, Renderer::DeviceContext& dev, int width, int height); 
    void Shutdown(UIContext& ctx,Renderer::UIRenderContext& renderCtx, Renderer::DeviceContext& dev);
}