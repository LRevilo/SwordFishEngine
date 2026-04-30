#pragma once
#include <RmlUi/Core.h>
#include <atomic>

#include "SF/Input/Input.h"
#include "SF/Contexts/SceneContext.h"  
#include "SF/UI/DocumentManager.h"

#include "SF/UI/RmlSystemInterface.h"
#include "SF/UI/RmlFileInterface.h"
#include "SF/UI/RmlRenderInterface.h"


#include "SF/UI/PerformanceViewer/PerformanceViewerModel.h"
#include "SF/UI/EntityViewer/EntityViewerModel.h"   

namespace SF {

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

} // namespace SF
