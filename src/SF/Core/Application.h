#pragma once
#include <atomic>
#include "SF/Maths/Maths.h"

#include "SF/Contexts/DeviceContext.h"
#include "SF/Contexts/RenderContext.h"
#include "SF/Contexts/UIRenderContext.h"
#include "SF/Contexts/PresentContext.h" 
#include "SF/Contexts/UploadContext.h"
#include "SF/Contexts/PhysicsContext.h"
#include "SF/UI/UI.h"
#include "SF/Input/Input.h"
#include "SF/Contexts/SceneContext.h"  
#include "SF/Contexts/UIContext.h"
#include "SF/Renderer/RendererTypes.h"
#include "SF/Core/ThreadedExchange.h"

struct SDL_Window;

namespace SF {




static bool ResizeEventWatcher(void* UserData, SDL_Event* e);

struct AppInfo
{
    const char* WindowTitle = "VulkanEngine";
    const char* AppDir      = nullptr;  // "GamePrototype", "VulkanEngine", etc.
    int         Argc        = 0;
    char**      Argv        = nullptr;
};

class Application {
public: 

    Application(AppInfo info = {});      
    ~Application() = default;
    Application(const Application&) = delete;
    Application& operator=(const Application&) = delete;

    void Run();
    void RequestResize(int width, int height);

    AppInfo Info;

    // --- Window state (written from event thread, read everywhere) ---
    std::atomic<int>  WindowWidth    { 800 };
    std::atomic<int>  WindowHeight   { 600 }; 
    std::atomic<bool> bNeedsResize   { false };
    std::atomic<bool> bWindowMinimized { false };
    std::atomic<bool> bIsRunning     { false };

    std::atomic<int>  MonitorWidth    { 1920 };
    std::atomic<int>  MonitorHeight   { 1080 };

    SDL_Window* Window = nullptr;   


    // --- Renderer contexts (owned by Application, shared read-only after init) ---
    Renderer::DeviceContext   DeviceCtx;
    Renderer::RenderContext   RenderCtx;
    Renderer::UIRenderContext UIRenderCtx;
    Renderer::PresentContext  PresentCtx;
    Renderer::UploadContext   UploadCtx;

    SceneContext              SceneCtx; 
    UIContext                 UICtx; 
    PhysicsContext            PhysicsCtx;     

private:
    void Initialise();

    void EventLoop();
    void AppLoop();

    void PhysicsLoop();

    void UIRenderLoop();
    void RenderLoop(); 

    void PresentLoop();  

    void UploadLoop();

    void Shutdown();
    void CreateWindow();

    // --- Loop timing ---
    const double EventFPS      = 1000.0;
    const double EventInterval = 1.0 / EventFPS;  

    const double AppFPS        = 240.0;
    const double AppInterval   = 1.0 / AppFPS;  

    const double RenderFPS     = 240.0;
    const double RenderInterval= 1.0 / RenderFPS;   

    const double UIRenderFPS     = 240.0;
    const double UIRenderInterval= 1.0 / UIRenderFPS;   

    const double PresentFPS    = 240.0;
    const double PresentInterval = 1.0 / PresentFPS;

    const double UploadFPS    = 480.0;
    const double UploadInterval = 1.0 / UploadFPS;

    const double PhysicsFPS    = 60.0;
    const double PhysicsInterval = 1.0 / PhysicsFPS;

    ThreadedSlotExchange<SceneData>                   SceneExchange;
    ThreadedSlotExchange<Renderer::RenderedFrameData> SceneFrameExchange;   

    ThreadedSlotExchange<UIData>                      UIExchange;
    ThreadedSlotExchange<Renderer::RenderedFrameData> UIFrameExchange;

 
    // --- Input ---
    Input::State      SharedInput;
    Input::LocalState LocalInput;

};

} // namespace SF
