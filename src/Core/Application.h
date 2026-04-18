#pragma once
#include <atomic>
#include "Maths.h"

#include "DeviceContext.h"
#include "RenderContext.h"
#include "UIRenderContext.h"
#include "PresentContext.h" 
#include "UploadContext.h"
#include "UI.h"
#include "Input.h"
#include "SceneContext.h"  
#include "UIContext.h"
#include "RendererTypes.h"
#include "ThreadedExchange.h"



struct SDL_Window;
static bool ResizeEventWatcher(void* UserData, SDL_Event* e);


class Application {
public: 

    Application() = default;
    ~Application() = default;
    Application(const Application&) = delete;
    Application& operator=(const Application&) = delete;

    void Run();
    void RequestResize(int width, int height);

    // --- Window state (written from event thread, read everywhere) ---
    std::atomic<int>  WindowWidth    { 800 };
    std::atomic<int>  WindowHeight   { 600 }; 
    std::atomic<bool> bNeedsResize   { false };
    std::atomic<bool> bWindowMinimized { false };
    std::atomic<bool> bIsRunning     { false };

    std::atomic<int>  MonitorWidth    { 1920 };
    std::atomic<int>  MonitorHeight   { 1080 };

    SDL_Window* Window = nullptr;   
    
    bool bFreeCam = false;

    // --- Renderer contexts (owned by Application, shared read-only after init) ---
    Renderer::DeviceContext  DeviceCtx;
    Renderer::RenderContext  RenderCtx;
    Renderer::UIRenderContext UIRenderCtx;
    Renderer::PresentContext PresentCtx;
    Renderer::UploadContext UploadCtx;

    SceneContext SceneCtx; 
    UIContext    UICtx;      

private:
    void Initialise();
    void EventLoop();
    void AppLoop(); 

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

    // // --- Scene exchange (App thread -> Render thread) ---
    // static constexpr size_t SCENE_SLOT_COUNT          = 3;
    // SceneData SceneSlots[SCENE_SLOT_COUNT];
    // ThreadedIndexExchange<uint8_t> SceneIndexExchange{1}; // app=0, exchange=1, render=2
    // 
    // // --- Rendered frame exchange  (Render thread -> Present Thread)
    // static constexpr size_t SCENE_FRAME_SLOT_COUNT = 3;
    // Renderer::RenderedFrameData SceneFrameSlots[SCENE_FRAME_SLOT_COUNT];    
    // ThreadedIndexExchange<uint8_t> SceneFrameIndexExchange{1}; // render=0, exchange=1, present=2
    // 
    // 
    // // --- UI exchange (App thread -> UIRender thread) ---
    // static constexpr size_t UI_SLOT_COUNT = 3;
    // UIData UISlots[UI_SLOT_COUNT];
    // ThreadedIndexExchange<uint8_t> UIIndexExchange{1}; // app=0, exchange=1, uirender=2
    // 
    // // --- Rendered frame exchange (UIRender thread -> Present thread)
    // static constexpr size_t UI_FRAME_SLOT_COUNT = 3;
    // Renderer::RenderedFrameData UIFrameSlots[UI_FRAME_SLOT_COUNT];   
    // ThreadedIndexExchange<uint8_t> UIFrameIndexExchange{1}; // uirender=0, exchange=1, present=2

    ThreadedSlotExchange<SceneData>                   SceneExchange;
    ThreadedSlotExchange<Renderer::RenderedFrameData> SceneFrameExchange;
    ThreadedSlotExchange<UIData>                      UIExchange;
    ThreadedSlotExchange<Renderer::RenderedFrameData> UIFrameExchange;

    // --- Input ---
    Input::State      SharedInput;
    Input::LocalState LocalInput;

};