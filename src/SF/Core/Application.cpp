#include "SF/Core/Application.h" 
#include "SF/Core/Platform.h"
#include "SF/Core/EntryPoint.h"  
#include "SF/API/APIInternal.h"

#include <fstream>
#include <sstream>
#include <thread>


#include "SF/Core/Timer.h"
#include "SF/Core/Log.h"
#include "SF/UI/UI.h"
#include "SF/Renderer/RenderUtils.h" 

#include "SF/Asset/GltfLoader.h" 


#include "SF/Scene/Entity.h"
#include "SF/Scene/Components/ComponentRegistry.h"

#include "SF/Scene/Scene.h" 
#include "SF/Physics/Physics.h" 



namespace SF {

Application::Application(AppInfo info): Info(info) {} 


// ---------------------------------------------------------------------------
// Resize event watcher — called from SDL event pump on the event thread
// ---------------------------------------------------------------------------

bool ResizeEventWatcher(void* UserData, SDL_Event* e) {
    Application* App = static_cast<Application*>(UserData);
    if (e->type == SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED) {
        int pixelW = e->window.data1;
        int pixelH = e->window.data2;
        if (pixelW > 0 && pixelH > 0) { 
            App->RequestResize(pixelW, pixelH);
        } 

    }
    return true;
}

void Application::RequestResize(int width, int height) {
    if (width <= 0 || height <= 0) return;
    WindowWidth.store(width,   std::memory_order_release);
    WindowHeight.store(height, std::memory_order_release);
    bNeedsResize.store(true,   std::memory_order_release);

    PresentCtx.TargetWidth.store(width, std::memory_order_release);
    PresentCtx.TargetHeight.store(height, std::memory_order_release);
    PresentCtx.bNeedsResize.store(true, std::memory_order_release);

    RenderCtx.TargetWidth.store(width, std::memory_order_release);
    RenderCtx.TargetHeight.store(height, std::memory_order_release);
    RenderCtx.bNeedsResize.store(true, std::memory_order_release);

    UIRenderCtx.TargetWidth.store(width, std::memory_order_release);
    UIRenderCtx.TargetHeight.store(height, std::memory_order_release);
    UIRenderCtx.bNeedsResize.store(true, std::memory_order_release);
}



// ---------------------------------------------------------------------------
// Run
// ---------------------------------------------------------------------------

void Application::Run() {
    Log::Init();
    Log::SetThreadName("Init");
    Initialise();

    std::thread AppThread     (&Application::AppLoop,     this);
    std::thread PhysicsThread (&Application::PhysicsLoop, this);
    std::thread RenderThread  (&Application::RenderLoop,  this);
    std::thread UIRenderThread(&Application::UIRenderLoop,this);
    std::thread PresentThread (&Application::PresentLoop, this);
    std::thread UploadThread  (&Application::UploadLoop, this);
    EventLoop();



    Log::SetThreadName("Shutdown");
    if (AppThread.joinable())       AppThread.join(); 
    if (PhysicsThread.joinable())   PhysicsThread.join();
    if (RenderThread.joinable())    RenderThread.join();
    if (UIRenderThread.joinable())  UIRenderThread.join();
    if (PresentThread.joinable())   PresentThread.join();
    if (UploadThread.joinable())    UploadThread.join();
    Shutdown();

}

// ---------------------------------------------------------------------------
// Initialise
// ---------------------------------------------------------------------------

void Application::Initialise() {


    InitDLLPath(Info.AppDir);


    CreateWindow();   



    int w, h;
    SDL_GetWindowSizeInPixels(Window, &w, &h);
    WindowWidth  = w;
    WindowHeight = h;

    const SDL_DisplayMode* mode = SDL_GetDesktopDisplayMode(SDL_GetPrimaryDisplay());
    MonitorWidth = mode->w;
    MonitorHeight = mode->h;  

    RequestResize(w,h);


    // --- Init renderer contexts ---
    Renderer::Device::InitContext(DeviceCtx, Window);
    Renderer::Present::InitContext(PresentCtx, DeviceCtx);
    Renderer::Render::InitContext(RenderCtx, DeviceCtx, PresentCtx.CurrentSwapchain.ImageFormat);

    // --- UIRender ---
    Renderer::UI::InitContext(UIRenderCtx, DeviceCtx, PresentCtx.CurrentSwapchain.ImageFormat);

    // --- Upload ---
    Renderer::Upload::InitContext(UploadCtx, DeviceCtx);

    // --- Scene ---
    Scene::InitContext(SceneCtx, UploadCtx);

    // --- UI ---
    UI::InitContext(UICtx, UIRenderCtx, DeviceCtx, w, h);

    Physics::InitContext(PhysicsCtx,DeviceCtx);

    // entity inits
    InitEntityScene(SceneCtx);
    InitEntityPhysics(PhysicsCtx);

    PerformanceViewer::InitModel(UICtx, UICtx.PVModel);
    EntityViewer::InitModel(UICtx, UICtx.EVModel, &SceneCtx);
 
    SDL_RaiseWindow(Window);
    SDL_AddEventWatch(ResizeEventWatcher, this);     

    



    // --- Pre-reserve scene slots ---
    for (int i = 0; i < 3; i++) {
        SceneExchange.Slots[i].SyncID           = (3 - i);
        SceneExchange.Slots[i].DeltaTime        = 0.0f;
        SceneExchange.Slots[i].TotalTime        = 0.0;
        SceneExchange.Slots[i].ViewMatrix       = Maths::Mat4(1.0f);
        SceneExchange.Slots[i].ProjectionMatrix = Maths::Mat4(1.0f);
    }

    // --- Pre-reserve UI slots ---
    for (int i = 0; i < 3; i++) {
        UIExchange.Slots[i].SyncID = (3 - i);
        UIExchange.Slots[i].UIElements.reserve(1000);
    }

    // --- Init scene and ui frame slots (render → present exchange) ---
    Renderer::ImmediateSubmit(RenderCtx.Immediate, DeviceCtx, [&]() {
        for (int i = 0; i < 3; i++) {
            VkDescriptorSetAllocateInfo allocInfo{ VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO };
            allocInfo.descriptorPool     = PresentCtx.Pool;
            allocInfo.descriptorSetCount = 1;
            allocInfo.pSetLayouts        = &PresentCtx.WarpDescriptorLayout;

            VK_CHECK(vkAllocateDescriptorSets(DeviceCtx.Device, &allocInfo, &SceneFrameExchange.Slots[i].WarpDescriptorSet));
            VK_CHECK(vkAllocateDescriptorSets(DeviceCtx.Device, &allocInfo, &UIFrameExchange.Slots[i].WarpDescriptorSet));

            VkExtent3D ImageSize = {
                (uint32_t)w,
                (uint32_t)h,
                1
            };

            uint32_t usageFlags = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT |
                                  VK_IMAGE_USAGE_SAMPLED_BIT           |
                                  VK_IMAGE_USAGE_TRANSFER_SRC_BIT      |
                                  VK_IMAGE_USAGE_TRANSFER_DST_BIT;

            SceneFrameExchange.Slots[i].Frame = Renderer::AllocateImage(DeviceCtx, ImageSize, VK_FORMAT_B8G8R8A8_UNORM, usageFlags);
            UIFrameExchange.Slots[i].Frame    = Renderer::AllocateImage(DeviceCtx, ImageSize, VK_FORMAT_B8G8R8A8_UNORM, usageFlags);

            Renderer::TransitionImageLayout(RenderCtx.Immediate.CommandBuffer, SceneFrameExchange.Slots[i].Frame.Image,
                VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
            Renderer::TransitionImageLayout(RenderCtx.Immediate.CommandBuffer, UIFrameExchange.Slots[i].Frame.Image,
                VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);

            SceneFrameExchange.Slots[i].WarpMatrix = Maths::Mat4(1.0f);

            VkDescriptorImageInfo sceneInfo{};
            sceneInfo.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
            sceneInfo.imageView   = SceneFrameExchange.Slots[i].Frame.ImageView;
            sceneInfo.sampler     = PresentCtx.Sampler;

            VkWriteDescriptorSet sceneWrite{ VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET };
            sceneWrite.dstSet          = SceneFrameExchange.Slots[i].WarpDescriptorSet;
            sceneWrite.dstBinding      = 0;
            sceneWrite.descriptorCount = 1;
            sceneWrite.descriptorType  = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
            sceneWrite.pImageInfo      = &sceneInfo;

            VkDescriptorImageInfo uiInfo{};
            uiInfo.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
            uiInfo.imageView   = UIFrameExchange.Slots[i].Frame.ImageView;
            uiInfo.sampler     = PresentCtx.Sampler;

            VkWriteDescriptorSet uiWrite{ VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET };
            uiWrite.dstSet          = UIFrameExchange.Slots[i].WarpDescriptorSet;
            uiWrite.dstBinding      = 0;
            uiWrite.descriptorCount = 1;
            uiWrite.descriptorType  = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
            uiWrite.pImageInfo      = &uiInfo;

            VkWriteDescriptorSet writes[] = { sceneWrite, uiWrite };
            vkUpdateDescriptorSets(DeviceCtx.Device, 2, writes, 0, nullptr);

            VkSemaphoreTypeCreateInfo timelineType{ VK_STRUCTURE_TYPE_SEMAPHORE_TYPE_CREATE_INFO };
            timelineType.semaphoreType = VK_SEMAPHORE_TYPE_TIMELINE;
            timelineType.initialValue  = 0;
            VkSemaphoreCreateInfo semInfo{ VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO };
            semInfo.pNext = &timelineType;
            vkCreateSemaphore(DeviceCtx.Device, &semInfo, nullptr, &SceneFrameExchange.Slots[i].PresentDoneTimeline);
            vkCreateSemaphore(DeviceCtx.Device, &semInfo, nullptr, &UIFrameExchange.Slots[i].PresentDoneTimeline);
            SceneFrameExchange.Slots[i].PresentDoneSyncID = 0;
            UIFrameExchange.Slots[i].PresentDoneSyncID    = 0;
        }
    });




    //MeshLoader::Inspect("Engine/assets/examples/DamagedHelmet/glTF-Binary/DamagedHelmet.glb");
    //MeshLoader::Load("Engine/assets/examples/DamagedHelmet/glTF-Binary/DamagedHelmet.glb");  

    SF::Internal::InitAPI(SceneCtx, PhysicsCtx, UploadCtx);

    // start all thread loops with bool when init is done 

    bIsRunning = true;
    LOG("Application Initialised");
} 

// ---------------------------------------------------------------------------
// Shutdown
// ---------------------------------------------------------------------------
void Application::Shutdown() {
    Log::SetSynchronous();

    vkDeviceWaitIdle(DeviceCtx.Device);
    SDL_RemoveEventWatch(ResizeEventWatcher, this);


    UI::Shutdown(UICtx,UIRenderCtx, DeviceCtx);

    // Free pending uploads for all render slots    
    for (int i = 0; i < Renderer::FRAME_CONTEXT_COUNT; i++) {
        for (auto& upload : RenderCtx.FrameContexts[i].PendingUploads) {
            vmaDestroyBuffer(DeviceCtx.Allocator, upload.Buffer, upload.Allocation);
        }
        RenderCtx.FrameContexts[i].PendingUploads.clear();
    }
         
    for (auto& upload : UIRenderCtx.FrameContext.PendingUploads) {
        vmaDestroyBuffer(DeviceCtx.Allocator, upload.Buffer, upload.Allocation);    
    }
    UIRenderCtx.FrameContext.PendingUploads.clear();

    // Free rendered frame images and present done timeline semaphores
    for (auto& slot : SceneFrameExchange.Slots) {
        Renderer::DeallocateImage(DeviceCtx, slot.Frame);
        if (slot.PresentDoneTimeline != VK_NULL_HANDLE) {
            vkDestroySemaphore(DeviceCtx.Device, slot.PresentDoneTimeline, nullptr);
            slot.PresentDoneTimeline = VK_NULL_HANDLE;
        }
    }
    for (auto& slot : UIFrameExchange.Slots) {
        Renderer::DeallocateImage(DeviceCtx, slot.Frame);
        if (slot.PresentDoneTimeline != VK_NULL_HANDLE) {
            vkDestroySemaphore(DeviceCtx.Device, slot.PresentDoneTimeline, nullptr);
            slot.PresentDoneTimeline = VK_NULL_HANDLE;
        }
    }


    Physics::DestroyContext(PhysicsCtx, DeviceCtx);
    Scene::DestroyContext(SceneCtx);

    Renderer::UI::DestroyContext(UIRenderCtx, DeviceCtx);
    Renderer::Upload::DestroyContext(UploadCtx, DeviceCtx);
    Renderer::Render::DestroyContext(RenderCtx, DeviceCtx); 
    Renderer::Present::DestroyContext(PresentCtx, DeviceCtx);
    Renderer::Device::DestroyContext(DeviceCtx);

    if (Window != nullptr) {
        SDL_DestroyWindow(Window);
        Window = nullptr;
    }
    SDL_Quit();

    LOG("Application Shutdown");
    Log::Shutdown();
}

// ---------------------------------------------------------------------------
// EventLoop
// ---------------------------------------------------------------------------

void Application::EventLoop() {
    Log::SetThreadName("Event",false);
    Timer EventTimer;
    EventTimer.Start();
    SDL_Event e;

    while (bIsRunning) {
        EventTimer.Tick();
        while (SDL_PollEvent(&e)) {
            Input::RecordEvents(SharedInput, e);
            if (e.type == SDL_EVENT_QUIT)              bIsRunning = false;
            if (e.type == SDL_EVENT_WINDOW_MINIMIZED)  bWindowMinimized = true;
            if (e.type == SDL_EVENT_WINDOW_RESTORED)   bWindowMinimized = false;
        }
        EventTimer.SleepUntil(EventInterval);
    }
}

// ---------------------------------------------------------------------------
// AppLoop
// ---------------------------------------------------------------------------

void Application::AppLoop() {
    Log::SetThreadName("App", false);
    Timer AppTimer;
    AppTimer.Start();

    SceneData* ActiveSceneData = SceneExchange.GetProducer();
    UIData*    ActiveUIData    = UIExchange.GetProducer();

    uint64_t CurrentPacketID = 3;      

    // Callback
    SF::OnInit(); 
    // After user Init, wait until all assets are done loading before starting main loop
    bool bDoneLoading = false;
    while (!bDoneLoading) {
        SF::Scene::ProcessAssetCommands(SceneCtx);
        if (SceneCtx.Assets.PendingAssetCount() == 0) {bDoneLoading = true; }
    }

    // After user PostInit, wait until all componets are set up before starting main loop 
    bDoneLoading = false;
    SF::OnPostInit();
    while (!bDoneLoading) {
        SF::Scene::UpdatePendingComponents(SceneCtx);
        if (SceneCtx.PendingComponents.size() == 0 ) { bDoneLoading = true;}
    } 

    while (bIsRunning) {
        AppTimer.Tick();
        auto t0 = Timer::GetGlobalTicksNS();

        Input::UpdateLocalState(LocalInput, SharedInput);

        if (Input::WasKeyPressed(LocalInput, SDL_SCANCODE_F1)) {
            SceneCtx.bFreeCam = !SceneCtx.bFreeCam;
            if (SceneCtx.bFreeCam) {
                UICtx.SystemInterface->SuppressCursor = true;
                UI::ReleaseAllInput(UICtx);
                ReleaseMouseButtons(Window);
                SDL_SetWindowRelativeMouseMode(Window, true);
                SDL_HideCursor();
            } else {
                UICtx.SystemInterface->SuppressCursor = false;
                SDL_SetWindowRelativeMouseMode(Window, false);
                SDL_ShowCursor();
            }
        }


        if (Input::WasKeyPressed(LocalInput, SDL_SCANCODE_F2)) SceneCtx.DebugDrawAABBs = !SceneCtx.DebugDrawAABBs;
        if (Input::WasKeyPressed(LocalInput, SDL_SCANCODE_F3)) SceneCtx.DebugDrawGrid  = !SceneCtx.DebugDrawGrid;

        static bool bShowPerf = true;
        if (Input::WasKeyPressed(LocalInput, SDL_SCANCODE_F4)) {
            bShowPerf  = !bShowPerf;
            if (auto doc = UICtx.PVModel.DocHandle.Get()) {
                if (bShowPerf) {doc->Show();} 
                else {doc->Hide();}
            }
        }
        static bool bShowEntityViewer = true;
        if (Input::WasKeyPressed(LocalInput, SDL_SCANCODE_F5)) {
            bShowEntityViewer  = !bShowEntityViewer;
            if (auto doc = UICtx.EVModel.DocHandle.Get()) {
                if (bShowEntityViewer) {doc->Show();} 
                else {doc->Hide();}
            }
        }

        UICtx.bProcessInputs = !SceneCtx.bFreeCam;

        CurrentPacketID++;
        ActiveSceneData->SyncID = CurrentPacketID;
        ActiveUIData->SyncID    = CurrentPacketID;

        int w = WindowWidth;
        int h = WindowHeight;
        UI::Begin(UICtx, UIRenderCtx, ActiveUIData, w, h);         

        
        Scene::Begin (SceneCtx, *ActiveSceneData, PhysicsCtx, AppTimer.DeltaTime, AppTimer.CurrentTimeSeconds);


        
        Scene::Update(SceneCtx, *ActiveSceneData, PhysicsCtx, UploadCtx, AppTimer.DeltaTime);

        // Callback
        SF::OnUpdate(AppTimer.DeltaTime);


        EntityViewer::RefreshInspector(UICtx.EVModel); 
        EntityViewer::RefreshEntityList(UICtx.EVModel);
        EntityViewer::UpdateVirtualScroll(UICtx.EVModel);


        static float perfAccum = 0.0;
        perfAccum += AppTimer.DeltaTime;
        if (perfAccum >= 1.0) {
            perfAccum = 0.0;
            PerformanceViewer::Update(UICtx.PVModel);
        }


        // Update mouse state again after scene update to get 
        // the most recent inputs (incase scene update takes a long time)
        Input::UpdateLocalMouseState(LocalInput, SharedInput);
        UI::Update(UICtx, ActiveUIData, LocalInput);
        Scene::PostUIUpdate(SceneCtx, *ActiveSceneData, PhysicsCtx ,LocalInput, WindowWidth, WindowHeight);     

        // Callback 
        SF::OnPostUIUpdate(AppTimer.DeltaTime);

        UI::End(UICtx, UIRenderCtx, ActiveUIData);
        Scene::End(SceneCtx, *ActiveSceneData, PhysicsCtx);

        ActiveSceneData->LastFrameContextBit = 0;

        SceneExchange.Publish();
        ActiveSceneData = SceneExchange.GetProducer();

        UIExchange.Publish();
        ActiveUIData = UIExchange.GetProducer();

        auto t1 = Timer::GetGlobalTicksNS();

        PerformanceViewer::Get()->AppFrameMs.Store((t1-t0)/1e6);

        AppTimer.SleepUntil(AppInterval);
    }
    // Callback
    SF::OnShutdown();
}


// ---------------------------------------------------------------------------
// PhysicsLoop
// ---------------------------------------------------------------------------

void Application::PhysicsLoop() {
    Log::SetThreadName("Physics",false);
    Timer PhysicsTimer;
    PhysicsTimer.Start();


    while (bIsRunning) {
        PhysicsTimer.Tick();


        Physics::Begin (PhysicsCtx, DeviceCtx);
        Physics::Update(PhysicsCtx, DeviceCtx, PhysicsTimer.DeltaTime);
        Physics::End   (PhysicsCtx, DeviceCtx);


        PhysicsTimer.SleepUntil(PhysicsInterval);
    }
}

// ---------------------------------------------------------------------------
// UIRenderLoop
// ---------------------------------------------------------------------------

void Application::UIRenderLoop() { 
    Log::SetThreadName("UIRender", false);
    Timer UIRenderTimer;
    UIRenderTimer.Start();

    UIData*                      ActiveUIData       = UIExchange.GetConsumer();
    Renderer::FrameContext*      ActiveFrameContext  = &UIRenderCtx.FrameContext;
    Renderer::RenderedFrameData* UIFrameProducer    = UIFrameExchange.GetProducer();

    uint64_t CurrentUIFramePacketID = 0;

    while (bIsRunning) { 
        UIRenderTimer.Tick();
        uint64_t tFrameStart = Timer::GetGlobalTicksNS(); 



        uint64_t tFenceStart = Timer::GetGlobalTicksNS();
        vkWaitForFences(DeviceCtx.Device, 1, &ActiveFrameContext->Fence, VK_TRUE, UINT64_MAX); 
        if (UIExchange.Consume()) { 
            Renderer::UI::FlushDeferredRenderCommands(UIRenderCtx, DeviceCtx, ActiveFrameContext, ActiveUIData->SyncID);
            Renderer::UI::CommitRecycles(UIRenderCtx); 
            ActiveUIData = UIExchange.GetConsumer();
        } 
        uint64_t tFenceEnd = Timer::GetGlobalTicksNS();
        //

        // Wait for present thread and this thread to finish before resizing or rendering
        std::vector<VkSemaphore> waitSems   = { UIRenderCtx.TimelineSemaphore,       UIFrameProducer->PresentDoneTimeline };
        std::vector<uint64_t>    waitValues = { UIFrameProducer->FrameSyncID,   UIFrameProducer->PresentDoneSyncID   }; 
        VkSemaphoreWaitInfo waitInfo{ VK_STRUCTURE_TYPE_SEMAPHORE_WAIT_INFO };
        waitInfo.semaphoreCount = (uint32_t)waitSems.size();
        waitInfo.pSemaphores    = waitSems.data();
        waitInfo.pValues        = waitValues.data();
        vkWaitSemaphores(DeviceCtx.Device, &waitInfo, UINT64_MAX);  


        uint64_t tResizeStart = Timer::GetGlobalTicksNS();
        Renderer::UI::ResizeRenderedFrame(UIRenderCtx, PresentCtx, DeviceCtx, UIFrameProducer);
        uint64_t tResizeEnd = Timer::GetGlobalTicksNS(); 


        CurrentUIFramePacketID++;
        UIFrameProducer->FrameSyncID = CurrentUIFramePacketID;


        uint64_t tBeginStart = Timer::GetGlobalTicksNS();
        Renderer::UI::Begin(UIRenderCtx, DeviceCtx, ActiveUIData, ActiveFrameContext, UIFrameProducer);
        uint64_t tBeginEnd = Timer::GetGlobalTicksNS();

        uint64_t tRenderStart = Timer::GetGlobalTicksNS();
        Renderer::UI::Render(UIRenderCtx, ActiveUIData, ActiveFrameContext, UIFrameProducer);
        uint64_t tRenderEnd = Timer::GetGlobalTicksNS();

        uint64_t tEndStart = Timer::GetGlobalTicksNS();
        Renderer::UI::End(UIRenderCtx, ActiveFrameContext, UIFrameProducer); 
        uint64_t tEndEnd = Timer::GetGlobalTicksNS();

        uint64_t tSubmitStart = Timer::GetGlobalTicksNS();
        Renderer::UI::Submit(UIRenderCtx, ActiveFrameContext, UIFrameProducer);
        uint64_t tSubmitEnd = Timer::GetGlobalTicksNS();

        UIFrameExchange.Publish();
        UIFrameProducer = UIFrameExchange.GetProducer();

        uint64_t tFrameEnd = Timer::GetGlobalTicksNS();

        // LOG("Fence: {:.2f}ms | Resize: {:.2f}ms | Begin: {:.2f}ms | Render: {:.2f}ms | End: {:.2f}ms | Submit: {:.2f}ms | Total: {:.2f}ms",
        //     (tFenceEnd   - tFenceStart)  / 1e6f,
        //     (tResizeEnd  - tResizeStart) / 1e6f,
        //     (tBeginEnd   - tBeginStart)  / 1e6f,
        //     (tRenderEnd  - tRenderStart) / 1e6f,
        //     (tEndEnd     - tEndStart)    / 1e6f,
        //     (tSubmitEnd  - tSubmitStart) / 1e6f,
        //     (tFrameEnd   - tFrameStart)  / 1e6f);
        // 
        PerformanceViewer::Get()->UIRenderFrameMs.Store((tFrameEnd - tFrameStart) / 1e6f);
        UIRenderTimer.SleepUntil(UIRenderInterval);
    }
}

// ---------------------------------------------------------------------------
// RenderLoop
// ---------------------------------------------------------------------------     

void Application::RenderLoop()
{
    Log::SetThreadName("Render", false);
    Timer RenderTimer;
    RenderTimer.Start(); 

    uint8_t  FrameContextIndex    = 0;
    uint64_t CurrentFramePacketID = 0;

    SceneData*                   ActiveScene        = SceneExchange.GetConsumer();
    Renderer::FrameContext*      ActiveFrameContext  = &RenderCtx.FrameContexts[FrameContextIndex];
    Renderer::RenderedFrameData* SceneFrameProducer = SceneFrameExchange.GetProducer();

    PresentCtx.bNeedsResize = true;

    while (bIsRunning)
    {   
        RenderTimer.Tick();
        uint64_t tFrameStart = Timer::GetGlobalTicksNS();      

        RenderCtx.Timer.ReadBack(DeviceCtx.Device, FrameContextIndex);

        float mainPassMs = RenderCtx.Timer.Ms((uint32_t)GpuTimerSlot::MainPass);
        float prePassMs = RenderCtx.Timer.Ms((uint32_t)GpuTimerSlot::DepthPrePass);
        PerformanceViewer::Get()->RenderMainPassMs.Store(mainPassMs);          

          

        // --- Advance frame context ---
        FrameContextIndex  = (FrameContextIndex + 1) % Renderer::FRAME_CONTEXT_COUNT;
        ActiveFrameContext = &RenderCtx.FrameContexts[FrameContextIndex];
        //ActiveDepthImage   = &RenderCtx.DepthImages[FrameContextIndex];
  
        // Wait on this frame context's fence before reusing it

        uint64_t tFenceStart = Timer::GetGlobalTicksNS();
        vkWaitForFences(DeviceCtx.Device, 1, &ActiveFrameContext->Fence, VK_TRUE, UINT64_MAX);
        PerformanceViewer::Get()->RenderFenceWaitMs.Store((Timer::GetGlobalTicksNS() - tFenceStart) / 1e6f);


        // --- Get latest scene data if available ---
        if (SceneExchange.Consume()) {
            ActiveScene = SceneExchange.GetConsumer(); 
        }


        // --- Process app thread commands --- 
        
        uint64_t tCommandsStart = Timer::GetGlobalTicksNS();
        Renderer::Render::ProcessGeometryCommands(RenderCtx, UploadCtx, DeviceCtx);
        Renderer::Render::ProcessTextureCommands(RenderCtx, DeviceCtx);
        Renderer::Render::ProcessSkinCommands(RenderCtx, UploadCtx, DeviceCtx);
        PerformanceViewer::Get()->RenderCommandsMs.Store((Timer::GetGlobalTicksNS() - tCommandsStart) / 1e6f);

        // Was in 'resize', now here, Wait for present thread to have finished before rendering to the image or resizing
        // Prevents flickering and render thread from clearing the image before present thread is done.
        std::vector<VkSemaphore> waitSems   = { RenderCtx.TimelineSemaphore,       SceneFrameProducer->PresentDoneTimeline };
        std::vector<uint64_t>    waitValues = { SceneFrameProducer->FrameSyncID,   SceneFrameProducer->PresentDoneSyncID   };
            VkSemaphoreWaitInfo waitInfo{ VK_STRUCTURE_TYPE_SEMAPHORE_WAIT_INFO };
            waitInfo.semaphoreCount = (uint32_t)waitSems.size();
            waitInfo.pSemaphores    = waitSems.data();
            waitInfo.pValues        = waitValues.data();
        vkWaitSemaphores(DeviceCtx.Device, &waitInfo, UINT64_MAX); 

            
        Renderer::Render::ResizeRenderedFrame(RenderCtx, PresentCtx, DeviceCtx, SceneFrameProducer);

        CurrentFramePacketID++;
        SceneFrameProducer->FrameSyncID = CurrentFramePacketID;  

        // --- Record and submit ---     

       
        uint64_t tBeginStart = Timer::GetGlobalTicksNS();
        Renderer::Render::Begin(RenderCtx, DeviceCtx, ActiveScene, ActiveFrameContext, SceneFrameProducer, FrameContextIndex); 
        PerformanceViewer::Get()->RenderBeginMs.Store((Timer::GetGlobalTicksNS() - tBeginStart) / 1e6f);

        
        
        uint64_t tBatchesStart = Timer::GetGlobalTicksNS();
        Renderer::Render::RenderSceneBatches(RenderCtx, DeviceCtx, ActiveScene, ActiveFrameContext, SceneFrameProducer, FrameContextIndex);
        PerformanceViewer::Get()->RenderBatchesMs.Store((Timer::GetGlobalTicksNS() - tBatchesStart) / 1e6f);

       

        Renderer::Render::End    (RenderCtx, ActiveFrameContext, SceneFrameProducer);    


        uint64_t tSubmitStart = Timer::GetGlobalTicksNS();
        Renderer::Render::Submit(RenderCtx, ActiveFrameContext, SceneFrameProducer);
        PerformanceViewer::Get()->RenderSubmitMs.Store((Timer::GetGlobalTicksNS() - tSubmitStart) / 1e6f);
        //LOG("Signaling FrameSyncID: {}", SceneFrameProducer->FrameSyncID);


        // --- Advance rendered frame ---    
        
        SceneFrameExchange.Publish();
        SceneFrameProducer = SceneFrameExchange.GetProducer();


        PerformanceViewer::Get()->RenderFrameMs.Store((Timer::GetGlobalTicksNS() - tFrameStart) / 1e6f);
        RenderTimer.SleepUntil(RenderInterval);
    }
}



// ---------------------------------------------------------------------------
// PresentLoop
// ---------------------------------------------------------------------------

void Application::PresentLoop() {
    Log::SetThreadName("Present", false);

    uint64_t PresentFrameID = 0;

    Renderer::RenderedFrameData* ActiveSceneFrame = SceneFrameExchange.GetConsumer();
    Renderer::RenderedFrameData* ActiveUIFrame    = UIFrameExchange.GetConsumer();


    // Track which PresentSubmitContext we're using this frame.
    // Rotates every frame mod FRAME_CONTEXT_COUNT, same pattern as the render thread.
    uint8_t SubmitContextIndex = 0;

    Timer PresentTimer;
    PresentTimer.Start();

    while (bIsRunning) {
        PresentTimer.Tick();
        uint64_t tFrameStart = Timer::GetGlobalTicksNS();



        auto& sc = PresentCtx.SubmitContexts[SubmitContextIndex];

        // Wait on CompositeFinishedFence — gates reuse of this slot's command buffer.
        // In a healthy pipeline this is near-zero because FRAME_CONTEXT_COUNT frames
        // have passed since this slot was last used.
        uint64_t t0 = Timer::GetGlobalTicksNS();
        vkWaitForFences(DeviceCtx.Device, 1, &sc.CompositeFinishedFence, VK_TRUE, UINT64_MAX);
        uint64_t t1 = Timer::GetGlobalTicksNS();
        //LOG("CompositeFinished wait: {:.2f}ms", (t1 - t0) / 1e6f);


        // windows/vulkan bugs after many fast resizes in a row
        // without sleeping? why? persists after app restart????
        // Also, under heavy gpu load, resizing can cause crash if not using fifo??   
        // Fixed by creating a 1.2x sized swapchain, in FIFO mode when resizing, 
        // and only actually resizing the swapchain when the window exceeds that bigger 1.2x size.
        // then after half a second of not resizing, return back to immediate mode and resize to real window size
        // TODO: Use a 'IsResizing' bool instead of 'UsingFifo', and customise the swapchain multiplier size?
        Renderer::Present::DestroyPendingSwapchain(PresentCtx, DeviceCtx);
        if (PresentCtx.bNeedsResize.exchange(false, std::memory_order_acq_rel)) {
            uint32_t w = PresentCtx.TargetWidth.load(std::memory_order_acquire);
            uint32_t h = PresentCtx.TargetHeight.load(std::memory_order_acquire);
            PresentCtx.CurrentSwapchain.UsingFifo        = true;
            if (w > PresentCtx.CurrentSwapchain.Extent.width || 
                h > PresentCtx.CurrentSwapchain.Extent.height) {
                //PresentCtx.CurrentSwapchain.UsingFifo        = true;
                PresentCtx.CurrentSwapchain.StableFrameCount = 0;
                Renderer::Present::RecreateSwapchain(PresentCtx, DeviceCtx);
            }
        } else {
            if (PresentCtx.CurrentSwapchain.UsingFifo) {
                PresentCtx.CurrentSwapchain.StableFrameCount++;                
                if (PresentCtx.CurrentSwapchain.StableFrameCount >= PresentFPS/2) {
                    PresentCtx.CurrentSwapchain.UsingFifo        = false;
                    PresentCtx.CurrentSwapchain.StableFrameCount = 0;
                    Renderer::Present::RecreateSwapchain(PresentCtx, DeviceCtx);
                }
            }
        }





        // ImageAvailableSemaphore is per-submit-context — one per frame in flight.
        // Each outstanding acquire needs its own semaphore since they can overlap.
        // The acquire signals it, the submit waits on it GPU-side.
        uint32_t swapchainIndex;
        VkResult acquireResult = Renderer::Present::AcquireNextFrame(
            PresentCtx, DeviceCtx, &swapchainIndex, sc.ImageAvailableSemaphore
        );

        if (acquireResult == VK_ERROR_OUT_OF_DATE_KHR) {
            LOG("OUT OF DATE");
            continue;
        }  

        
        if (SceneFrameExchange.Consume()) {
            ActiveSceneFrame = SceneFrameExchange.GetConsumer();
        }  

        
        if (UIFrameExchange.Consume()) {
            ActiveUIFrame = UIFrameExchange.GetConsumer();
        }
        // swapSync is keyed by swapchainIndex — the image the presentation engine returned.
        // CompositeFinishedSemaphore lives here because it's passed to vkQueuePresentKHR,
        // and the presentation engine holds it until it's done displaying that specific image.
        // ImageReleasedFence also lives here for the same reason — it's the image that's
        // held by the presentation engine, not the command buffer.
        auto& swapSync = PresentCtx.SwapchainSyncObjects[swapchainIndex];

        // Wait on ImageReleasedFence before rendering into this swapchain image.
        // This guarantees the presentation engine has finished displaying it
        // and both the image and CompositeFinishedSemaphore are safe to reuse.  
        //
 
        vkWaitForFences(DeviceCtx.Device, 1, &swapSync.ImageReleasedFence, VK_TRUE, UINT64_MAX);
        vkResetFences  (DeviceCtx.Device, 1, &swapSync.ImageReleasedFence);

        // Reset the composite fence so it can be re-signaled by Submit below.
        vkResetFences(DeviceCtx.Device, 1, &sc.CompositeFinishedFence); 





        // GPU-side wait semaphores — none of these block the CPU.
        // They are expressed in the submit call and the GPU waits on them before executing.
        // - sc.ImageAvailableSemaphore:     swapchain image is ready to render into
        // - RenderCtx.TimelineSemaphore:    render thread has finished writing this scene frame
        // - UIRenderCtx.TimelineSemaphore:  UI render thread has finished writing this UI frame
        // - PresentCtx.PresentTimeline:     previous present submit has completed — enforces GPU ordering
        std::vector<VkSemaphore> waitSemaphores = { 
            sc.ImageAvailableSemaphore,   
            RenderCtx.TimelineSemaphore,    
            UIRenderCtx.TimelineSemaphore,   
            PresentCtx.PresentTimeline 
        };  

        std::vector<uint64_t> waitValues   = {
             0,                            
             ActiveSceneFrame->FrameSyncID,   
             ActiveUIFrame->FrameSyncID,      
             PresentFrameID             
        };

        // Increment after setting wait value — wait on N, signal N+1
        PresentFrameID++;


        // Command buffer recording — UNCHANGED
        vkResetCommandBuffer(sc.CommandBuffer, 0);
        VkCommandBufferBeginInfo beginInfo{ VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO };
        beginInfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
        vkBeginCommandBuffer(sc.CommandBuffer, &beginInfo);

        Renderer::Present::BeginWarpPass(PresentCtx, sc.CommandBuffer, swapchainIndex);

        Renderer::WarpPushConstant pc{};
        pc.WarpMatrix = ActiveSceneFrame->WarpMatrix;
        pc.UVScale = {
            (float)PresentCtx.CurrentSwapchain.Extent.width  / (float)ActiveSceneFrame->Frame.Extent.width,
            (float)PresentCtx.CurrentSwapchain.Extent.height / (float)ActiveSceneFrame->Frame.Extent.height
        };
        Renderer::Present::DrawWarpQuad(PresentCtx, sc.CommandBuffer, ActiveSceneFrame->WarpDescriptorSet, pc);

        Renderer::WarpPushConstant ui_pc{};
        ui_pc.WarpMatrix = ActiveUIFrame->WarpMatrix;
        ui_pc.UVScale = {
            (float)PresentCtx.CurrentSwapchain.Extent.width  / (float)ActiveUIFrame->Frame.Extent.width,
            (float)PresentCtx.CurrentSwapchain.Extent.height / (float)ActiveUIFrame->Frame.Extent.height
        };
        Renderer::Present::DrawWarpQuad(PresentCtx, sc.CommandBuffer, ActiveUIFrame->WarpDescriptorSet, ui_pc);

        Renderer::Present::EndWarpPass(PresentCtx, sc.CommandBuffer, swapchainIndex);
        VK_CHECK(vkEndCommandBuffer(sc.CommandBuffer));

        // Submit signals swapSync.CompositeFinishedSemaphore (binary, passed to vkQueuePresentKHR)
        // and sc.CompositeFinishedFence (CPU-visible, gates reuse of this submit context slot).
        // The GPU-side waits on the render/UI timeline semaphores happen inside this submit. 

        // Increment PresentDoneSyncID for each slot we're compositing this frame.
        // The render/UI threads wait on these values before resizing their images.
        ActiveSceneFrame->PresentDoneSyncID++;
        ActiveUIFrame->PresentDoneSyncID++;

        std::vector<VkSemaphore> signalTimelineSems   = {
             ActiveSceneFrame->PresentDoneTimeline, 
             ActiveUIFrame->PresentDoneTimeline, 
             PresentCtx.PresentTimeline 
             };
        std::vector<uint64_t>    signalTimelineValues = { 
            ActiveSceneFrame->PresentDoneSyncID,   
            ActiveUIFrame->PresentDoneSyncID,   
            PresentFrameID             
            };



        Renderer::Present::Submit(
            PresentCtx, DeviceCtx,
            sc.CommandBuffer,
            waitSemaphores, 
            waitValues,
            swapSync.CompositeFinishedSemaphore,                   // keyed by swapchain image — presentation engine holds this
            sc.CompositeFinishedFence,                             // keyed by submit context — gates CB reuse 
            signalTimelineSems,
            signalTimelineValues                                   // signal the incremented value
        );

        // PresentFrame signals swapSync.ImageReleasedFence via VkSwapchainPresentFenceInfoEXT.
        // This fence lives on the swapchain image slot because it's the swapchain IMAGE the
        // presentation engine holds — not the command buffer. We wait on it next time we
        // acquire this same swapchain image index.
        Renderer::Present::PresentFrame(
            PresentCtx, DeviceCtx,
            swapchainIndex,
            swapSync.CompositeFinishedSemaphore,  // present waits for composite to finish
            swapSync.ImageReleasedFence            // signals when presentation engine releases the image
            );


        
        // Advance the submit context index at the BOTTOM of the loop, before any waits.
        // This means we're now working on the NEXT slot, not the one we just submitted.
        // The slot we're about to use may still have GPU work in flight from FRAME_CONTEXT_COUNT
        // frames ago — the fence wait in the next iteration ensures that work is done before we reuse it.
        SubmitContextIndex = (SubmitContextIndex + 1) % Renderer::FRAME_CONTEXT_COUNT; 


        PerformanceViewer::Get()->PresentFrameMs.Store((Timer::GetGlobalTicksNS() - tFrameStart) / 1e6f);
        PresentTimer.SleepUntil(PresentInterval);
    }
}


void Application::UploadLoop()
{
    Log::SetThreadName("Upload", false); 
    Timer UploadTimer;
    UploadTimer.Start();

    while (bIsRunning) {
        UploadTimer.Tick();

        bool hasWork = Renderer::Upload::ProcessAssetTasks(UploadCtx, DeviceCtx, RenderCtx, SceneCtx);

        if (!hasWork){ UploadTimer.SleepUntil(UploadInterval);}
    }
}



// ---------------------------------------------------------------------------
// CreateWindow
// ---------------------------------------------------------------------------

void Application::CreateWindow() {
    bool result = SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS);
    ASSERT(result, "Failed to initialise SDL3!");   


    Window = SDL_CreateWindow("Vulkan Engine", 800, 600,
        SDL_WINDOW_VULKAN | SDL_WINDOW_RESIZABLE);
    ASSERT(Window, "Failed to create SDL3 window!");   
}

} // namespace SF
