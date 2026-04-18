#include "Application.h" 
#include "Platform.h"


#include <fstream>
#include <sstream>
#include <thread>
#include <glm/gtc/matrix_transform.hpp>

#include "Timer.h"
#include "Log.h"
#include "UI.h"
#include "RenderUtils.h" 

#include "GltfLoader.h" 


#include "Entity.h"
#include "ComponentRegistry.h"
#include "Animation.h"

#include "Camera.h"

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
    Log::SetThreadName("Init");
    Initialise();

    std::thread AppThread     (&Application::AppLoop,     this);
    std::thread RenderThread  (&Application::RenderLoop,  this);
    std::thread UIRenderThread(&Application::UIRenderLoop,this);
    std::thread PresentThread (&Application::PresentLoop, this);
    std::thread UploadThread  (&Application::UploadLoop, this);
    EventLoop();



    Log::SetThreadName("Shutdown");
    if (AppThread.joinable())       AppThread.join();
    if (RenderThread.joinable())    RenderThread.join();
    if (UIRenderThread.joinable())  UIRenderThread.join();
    if (PresentThread.joinable())   PresentThread.join();
    if (UploadThread.joinable())   UploadThread.join();
    Shutdown();

}

// ---------------------------------------------------------------------------
// Initialise
// ---------------------------------------------------------------------------

void Application::Initialise() {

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

    PerformanceViewer::InitModel(UICtx, UICtx.PVModel);  
    EntityViewer::InitModel(UICtx, UICtx.EVModel, &SceneCtx);
 
    SDL_RaiseWindow(Window);
    SDL_AddEventWatch(ResizeEventWatcher, this);     

    



    // --- Pre-reserve scene slots ---
    for (int i = 0; i < SCENE_SLOT_COUNT; i++) {
        SceneSlots[i].SyncID          = (SCENE_SLOT_COUNT - i);
        SceneSlots[i].DeltaTime       = 0.0f;
        SceneSlots[i].TotalTime       = 0.0;
        SceneSlots[i].ViewMatrix      = Maths::Mat4(1.0f);
        SceneSlots[i].ProjectionMatrix= Maths::Mat4(1.0f);
    }
        // --- Pre-reserve UI slots ---
    for (int i = 0; i < UI_SLOT_COUNT; i++) {
        UISlots[i].SyncID          = (UI_SLOT_COUNT - i);
        UISlots[i].UIElements.reserve(1000);
    }

    // --- Init scene and ui frame slots (render → present exchange) ---
    Renderer::ImmediateSubmit(RenderCtx.Immediate, DeviceCtx, [&]() {
        for (int i = 0; i < 3; i++) {
            VkDescriptorSetAllocateInfo allocInfo{ VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO };
            allocInfo.descriptorPool     = PresentCtx.Pool;
            allocInfo.descriptorSetCount = 1;
            allocInfo.pSetLayouts        = &PresentCtx.WarpDescriptorLayout;

            VK_CHECK(vkAllocateDescriptorSets(DeviceCtx.Device, &allocInfo, &SceneFrameSlots[i].WarpDescriptorSet));
            VK_CHECK(vkAllocateDescriptorSets(DeviceCtx.Device, &allocInfo, &UIFrameSlots[i].WarpDescriptorSet));

            VkExtent3D ImageSize = {
                PresentCtx.CurrentSwapchain.Extent.width,
                PresentCtx.CurrentSwapchain.Extent.height,
                1
            };
                
            VkExtent3D UIImageSize = {
                PresentCtx.CurrentSwapchain.Extent.width,
                PresentCtx.CurrentSwapchain.Extent.height,
                1
            };


            uint32_t usageFlags = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT |
                                  VK_IMAGE_USAGE_SAMPLED_BIT           |
                                  VK_IMAGE_USAGE_TRANSFER_SRC_BIT      |
                                  VK_IMAGE_USAGE_TRANSFER_DST_BIT;

            SceneFrameSlots[i].Frame   = Renderer::AllocateImage(DeviceCtx, ImageSize, VK_FORMAT_B8G8R8A8_UNORM, usageFlags);
            UIFrameSlots[i].Frame = Renderer::AllocateImage(DeviceCtx, UIImageSize, VK_FORMAT_B8G8R8A8_UNORM, usageFlags);

            Renderer::TransitionImageLayout(RenderCtx.Immediate.CommandBuffer, SceneFrameSlots[i].Frame.Image,
                VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
            Renderer::TransitionImageLayout(RenderCtx.Immediate.CommandBuffer, UIFrameSlots[i].Frame.Image,
                VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);

            SceneFrameSlots[i].WarpMatrix = Maths::Mat4(1.0f);

            VkDescriptorImageInfo sceneInfo{};
            sceneInfo.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
            sceneInfo.imageView   = SceneFrameSlots[i].Frame.ImageView;
            sceneInfo.sampler     = PresentCtx.Sampler;

            VkWriteDescriptorSet sceneWrite{ VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET };
            sceneWrite.dstSet          = SceneFrameSlots[i].WarpDescriptorSet;
            sceneWrite.dstBinding      = 0;
            sceneWrite.descriptorCount = 1;
            sceneWrite.descriptorType  = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
            sceneWrite.pImageInfo      = &sceneInfo;

            VkDescriptorImageInfo uiInfo{};
            uiInfo.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
            uiInfo.imageView   = UIFrameSlots[i].Frame.ImageView;
            uiInfo.sampler     = PresentCtx.Sampler;

            VkWriteDescriptorSet uiWrite{ VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET };
            uiWrite.dstSet          = UIFrameSlots[i].WarpDescriptorSet;
            uiWrite.dstBinding      = 0;
            uiWrite.descriptorCount = 1;
            uiWrite.descriptorType  = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
            uiWrite.pImageInfo      = &uiInfo;

            VkWriteDescriptorSet writes[] = { sceneWrite, uiWrite };
            vkUpdateDescriptorSets(DeviceCtx.Device, 2, writes, 0, nullptr);

            // Create PresentDoneTimeline semaphore for each slot.
            // The present thread signals this after compositing this slot.
            // The render/UI threads wait on this before resizing/destroying the image.
            // Initial value is 0 — render thread waits for PresentDoneSyncID which starts at 0,
            // meaning the first resize must wait for at least one present to complete.
            VkSemaphoreTypeCreateInfo timelineType{ VK_STRUCTURE_TYPE_SEMAPHORE_TYPE_CREATE_INFO };
            timelineType.semaphoreType = VK_SEMAPHORE_TYPE_TIMELINE;
            timelineType.initialValue  = 0;
            VkSemaphoreCreateInfo semInfo{ VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO };
            semInfo.pNext = &timelineType;
            vkCreateSemaphore(DeviceCtx.Device, &semInfo, nullptr, &SceneFrameSlots[i].PresentDoneTimeline);
            vkCreateSemaphore(DeviceCtx.Device, &semInfo, nullptr, &UIFrameSlots[i].PresentDoneTimeline);
            SceneFrameSlots[i].PresentDoneSyncID = 0;
            UIFrameSlots[i].PresentDoneSyncID    = 0;
        }
    });




    //MeshLoader::Inspect("assets/examples/DamagedHelmet/glTF-Binary/DamagedHelmet.glb");
    //MeshLoader::Load("assets/examples/DamagedHelmet/glTF-Binary/DamagedHelmet.glb");  


    // start all thread loops with bool when init is done
    bIsRunning = true;
    LOG("Application Initialised");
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

    uint8_t    SceneIndex          = 0;
    SceneData* ActiveSceneData     = &SceneSlots[SceneIndex]; 
                                 
    uint8_t    UIIndex             = 0;
    UIData*    ActiveUIData        = &UISlots[SceneIndex];
                                 
    uint64_t   CurrentPacketID     = std::max(SCENE_SLOT_COUNT, UI_SLOT_COUNT);

    Camera sceneCamera; 


    while (bIsRunning) {
        AppTimer.Tick();
        uint64_t tFrameStart = Timer::GetGlobalTicksNS();



        Input::UpdateLocalState(LocalInput, SharedInput); 


        if (Input::WasKeyPressed(LocalInput, SDL_SCANCODE_F1)) {
            bFreeCam = !bFreeCam; 

            if (bFreeCam) {
                UICtx.SystemInterface->SuppressCursor = true; 
                UI::ReleaseAllInput(UICtx);
                ReleaseMouseButtons(Window); // windows fix for hiding cursor while holding mouse button
                SDL_SetWindowRelativeMouseMode(Window, true);
                SDL_HideCursor();
            } else {
                UICtx.SystemInterface->SuppressCursor = false;
                SDL_SetWindowRelativeMouseMode(Window, false);
                SDL_ShowCursor();
            }
        }  

        if (Input::WasKeyPressed(LocalInput, SDL_SCANCODE_F2)) {
            SceneCtx.DebugDrawAABBs = !SceneCtx.DebugDrawAABBs;
        } 
        
        if (Input::WasKeyPressed(LocalInput, SDL_SCANCODE_F3)) {
            SceneCtx.DebugDrawGrid = !SceneCtx.DebugDrawGrid;
        }

        UICtx.bProcessInputs = !bFreeCam;

        auto tAssetComponentStart = Timer::GetGlobalTicksNS();

        Scene::ProcessAssetCommands(SceneCtx);
        Scene::UpdatePendingComponents(SceneCtx);

        auto tAssetComponentsEnd = Timer::GetGlobalTicksNS();


        ActiveSceneData->Batches.Clear();
        ActiveUIData->UIElements.clear();

        CurrentPacketID++;
        ActiveSceneData->SyncID         = CurrentPacketID;
        ActiveUIData->SyncID            = CurrentPacketID;

        int w = WindowWidth;
        int h = WindowHeight;
        UI::Begin(UICtx, UIRenderCtx, ActiveUIData, w, h);   


  

        uint64_t tUpdateSceneStart = Timer::GetGlobalTicksNS();  


    
        static AssetHandle SponzaModel {};
        static AssetHandle modelHandle  = SceneCtx.Assets.Load("damaged_helmet", "assets/examples/DamagedHelmet/glTF-Binary/DamagedHelmet.glb");
        static AssetHandle modelHandle2 = SceneCtx.Assets.Load("model2", "assets/examples/Avocado/glTF-Binary/Avocado.glb");
        static AssetHandle modelHandle3 = SceneCtx.Assets.Load("model3", "assets/examples/MosquitoInAmber/glTF-Binary/MosquitoInAmber.glb");
        //modelHandle4 = SceneCtx.Assets.Load("model4", "assets/examples/Lantern/glTF-Binary/Lantern.glb");
        static AssetHandle modelHandle4 = SceneCtx.Assets.Load("model4", "assets/examples/SciFiHelmet/glTF/SciFiHelmet.gltf"); 
        //modelHandle4 = SceneCtx.Assets.Load("model4", "assets/examples/Lantern/glTF-Binary/Lantern.glb");              
        static AssetHandle simpleSkin  = SceneCtx.Assets.Load("simpleSkin", "assets/examples/RiggedFigure/glTF/RiggedFigure.gltf"); 
        static AssetHandle foxAsset  {};

              

        static Entity testEntity   {};
        static Entity testEntity2  {};
        static Entity testEntity3  {};
        static Entity testEntity4  {};
        static Entity SponzaEntity {};
        static Entity SimpleSkinEntity {};

        static Entity FoxEntity {};
        static bool initialized = false;
        if (!initialized)
        {
            initialized = true;

            std::shared_ptr<PendingAsset> pending;
            SponzaModel = SceneCtx.Assets.Load("SponzaModel", "assets/examples/Sponza/glTF/Sponza.gltf", &pending);
            UploadCtx.AssetTasks.push(AssetCommands::Load{ 
                pending,
                std::nullopt, 
                Maths::Mat3(Maths::Rotate(Maths::Mat4(1.0f), Maths::Radians(90.0f), Maths::Vec3(1,0,0))) 
            }); 
            

            TRSNode fox_node;
            fox_node.Scale = { 0.05f, 0.05f, 0.05f };
            fox_node.Rotation = Maths::QuatFromEuler(Maths::Vec3(Maths::Radians(90.0f), 0.0f, 0.0f));
            std::shared_ptr<PendingAsset> fox_pending;
            foxAsset  = SceneCtx.Assets.Load("Fox", "assets/examples/Fox/glTF/Fox.gltf",&fox_pending); 
            UploadCtx.AssetTasks.push(AssetCommands::Load{ 
                fox_pending, 
                fox_node, 
                std::nullopt
            }); 

            // SponzaEntity = { SceneCtx.Entities.create(), &SceneCtx };
            // SponzaEntity.Add<NameComponent>("SponzaEntity");
            // SponzaEntity.Add<TransformComponent>();
            // SponzaEntity.Add<ModelInstanceComponent>(SponzaModel);  

            FoxEntity  = { SceneCtx.Entities.create(), &SceneCtx };
            FoxEntity.Add<NameComponent>("FoxSkinEntity");
            FoxEntity.Add<TransformComponent>();
            FoxEntity.Add<ModelInstanceComponent>(foxAsset);
            FoxEntity.Add<AABBComponent>();  

            // testEntity  = { SceneCtx.Entities.create(), &SceneCtx };
            // testEntity2 = { SceneCtx.Entities.create(), &SceneCtx };
            // testEntity3 = { SceneCtx.Entities.create(), &SceneCtx };
            // testEntity4 = { SceneCtx.Entities.create(), &SceneCtx };
            // 
            // 
            // 
            // testEntity.Add<NameComponent>("Helmet");
            // testEntity.Add<TransformComponent>();
            // testEntity.Add<ModelInstanceComponent>(modelHandle);
            // 
            // testEntity2.Add<NameComponent>("Avocado");
            // testEntity2.Add<TransformComponent>();
            // testEntity2.Add<ModelInstanceComponent>(modelHandle2);
            // 
            // testEntity3.Add<NameComponent>("MosquitoInAmber");
            // testEntity3.Add<TransformComponent>();
            // testEntity3.Add<ModelInstanceComponent>(modelHandle3); 
            // 
            // testEntity4.Add<NameComponent>("Lantern");
            // testEntity4.Add<TransformComponent>();
            // testEntity4.Add<ModelInstanceComponent>(modelHandle4);  


            //EntityViewer::RefreshEntityList    (EVModel);
            //EntityViewer::RefreshComponentList (EVModel);
            //EntityViewer::RefreshInspector     (EVModel);
        }
        
        float x = std::sin(2.f * AppTimer.CurrentTimeSeconds);
        float y = std::cos(2.5f * AppTimer.CurrentTimeSeconds);
        //testEntity.SetRotation(Maths::QuatFromEuler(Maths::Vec3(3.f*x, 0, 0)));
        //testEntity.SetPosition({ 3.f*x,  3.0f, -5.0f });
        //
        //testEntity2.SetRotation(Maths::QuatFromEuler(Maths::Vec3(0, 3.f*y, 0)));
        //testEntity2.SetPosition({ 1.f, 0.0f, 1.0f });
        //testEntity2.SetScale({ 6.f, 6.0f, 6.0f });
        //
        //testEntity3.SetRotation(Maths::QuatFromEuler(Maths::Vec3(0, 0, 3.f*x)));
        //testEntity3.SetPosition({ 0.0f, 1.f*y, 0.0f });
        //
        //testEntity4.SetRotation(Maths::QuatFromEuler(Maths::Vec3(0.f, 3.f*y, 0)));
        //testEntity4.SetPosition({ -32.0f, 0.f, -64.0f });

         

        static bool has_run = false;
        if (!has_run && modelHandle.IsReady() && modelHandle2.IsReady() && modelHandle3.IsReady() && modelHandle4.IsReady()) {
            int N = 3;
            for (int z = 0; z < N; z++) {
                for (int y = 0; y < N; y++){
                    for (int x = 0; x < N; x++){
                        Entity BulkEntity  = { SceneCtx.Entities.create(), &SceneCtx };
                        int id = z*N*N+y*N+x;
                        BulkEntity.Add<NameComponent>("En" + std::to_string(id));

                        BulkEntity.Add<TransformComponent>();
                        BulkEntity.Add<AABBComponent>();   
                        auto rand = 1;//(id%4);         
                        auto rand_model = (rand==0)?modelHandle:(rand==1)?modelHandle2:(rand==2)?modelHandle3:modelHandle4;

                        float s_r = std::max(0.2f, (float)std::cos(7777.32685*id +27.f ));
                       

                        switch (rand) {
                            case 0: { 
                                rand_model = modelHandle; 
                                 s_r *= 1.f;
                                break;
                                }
                            case 1: {
                                rand_model = modelHandle2; 
                                 s_r *= 12.f;
                                break;
                                }
                            case 2: { 
                                rand_model = modelHandle3;  
                                s_r *= 1.f;
                                break;
                                }
                            default: {
                                rand_model = modelHandle4; 
                                s_r *= 1.f;

                            }
                        }

                        BulkEntity.Add<ModelInstanceComponent>(rand_model);     


                        float r_r = std::sin(3777.65488*id);
                        float x_r = std::sin(3.68887777*id);
                        float y_r = std::cos(4.1333333333*id+ 4*N );
                        float z_r = std::sin(5.13487133*id + x + y + z*z + 3*N );
                        BulkEntity.SetPosition({10.f*x_r,  10.f*y_r, -25.f -25.f*z_r*z_r });
                        BulkEntity.SetRotation(Maths::QuatFromEuler(Maths::Vec3(r_r, r_r*y_r, z_r+ x_r)));
                        BulkEntity.SetScale({ s_r, s_r, s_r });
                    }
                }
            }
            has_run = true; 
            
            EntityViewer::RefreshEntityList    (UICtx.EVModel);
            EntityViewer::RefreshComponentList (UICtx.EVModel);
            EntityViewer::RefreshInspector     (UICtx.EVModel);
            EntityViewer::UpdateVirtualScroll  (UICtx.EVModel);
        }


        auto currentTime = Timer::GetGlobalTicksNS()/1000000000.0;  
        // Update scene --------------------------------------------------
        
        {   

            //if (FoxEntity.Has<ModelInstanceComponent>())
            //{
            //    auto& model = FoxEntity.Get<ModelInstanceComponent>();
            //    const Asset& asset = *model.Asset;
            //
            //    if (!asset.Animations.empty())
            //    {
            //        float time = (float)fmod(Timer::GetGlobalTicksNS() / 1e9, asset.Animations[0].Duration);
            //        Animation::SampleAnimation(asset.Animations[0], time, model, SceneCtx);
            //    }
            //}
            // static bool loaded = false;
            // if (SimpleSkinEntity.Has<ModelInstanceComponent>()) { 
            // 
            //     auto skin_model = SimpleSkinEntity.Get<ModelInstanceComponent>();   
            // 
            //     if (!skin_model.Asset) continue;
            //     auto asset = *skin_model.Asset;
            //     //if (!loaded ) {SimpleSkinEntity.SetPosition({0,0,1}); loaded = true;}    
            //     
            //     //LOG("HierarchySpan: Start={} Count={}", asset.HierarchySpan.Start, asset.HierarchySpan.Count);
            //     //LOG("TransformSpan: Start={} Count={}", skin_model.TransformSpan.Start, skin_model.TransformSpan.Count);
            //     //LOG("SkinJointSpan: Start={} Count={}", asset.SkinJointSpan.Start, asset.SkinJointSpan.Count);
            //     //LOG("TRSSpan: Start={} Count={}", asset.TRSSpan.Start, asset.TRSSpan.Count);
            // 
            //     //for (uint32_t i = 0; i < asset.HierarchySpan.Count; i++)
            //     //{
            //     //    const HierarchyNode& node = SceneCtx.AssetHierarchy.Get(asset.HierarchySpan.Start + i);
            //     //    LOG("Node {}: Name='{}' SkinJointIndex={} ParentIndex={} Children.Start={} Children.Count={}",
            //     //        i, node.Name,
            //     //        node.SkinJointIndex == INVALID_ID ? -1 : (int)node.SkinJointIndex,
            //     //        node.ParentIndex == INVALID_ID ? -1 : (int)node.ParentIndex,
            //     //        node.Children.Start, node.Children.Count);
            //     //}   
            // 
            //     // temp function to cascade transforms;
            //     std::function<void(uint32_t)> cascade = [&](uint32_t absIdx)
            //     {
            //         HierarchyNode& node = SceneCtx.AssetHierarchy.Get(absIdx);
            // 
            // 
            //         uint32_t localIdx = absIdx - asset.HierarchySpan.Start;
            //         uint32_t slot = skin_model.TransformSpan.Start + localIdx;
            // 
            //         if (node.ParentIndex != INVALID_ID)
            //         {
            //             uint32_t parentLocal = node.ParentIndex - asset.HierarchySpan.Start;
            //             uint32_t parentSlot  = skin_model.TransformSpan.Start + parentLocal;
            //             const TRSNode& trs   = SceneCtx.AssetTransforms.Get(asset.TRSSpan.Start + localIdx);
            //             SceneCtx.InstanceTransforms[slot] = SceneCtx.InstanceTransforms[parentSlot] * trs.ToMatrix();
            //         }
            // 
            //         Scene::MarkTransformDirty(SceneCtx, slot, node.SkinJointIndex);
            // 
            //         for (uint32_t c = 0; c < node.Children.Count; c++)
            //             cascade(node.Children.Start + c);
            //     };
            // 
            // 
            // 
            // 
            //     auto time_seconds = Timer::GetGlobalTicksNS()/1000000000.0;
            //     for (uint32_t i = 0; i < asset.HierarchySpan.Count; i++)  
            //     {
            //         const HierarchyNode& node = SceneCtx.AssetHierarchy.Get(asset.HierarchySpan.Start + i); 
            //         //LOG("Checking node {} SkinJointIndex={}", i, node.SkinJointIndex);
            //        
            //         if (node.SkinJointIndex == INVALID_ID) continue;
            //         if (node.Name != "arm_joint_L_1") continue; // only animate this bone
            //         //LOG("Found bone at node {}", i);
            //         // override this bone's transform
            //         uint32_t slot = skin_model.TransformSpan.Start + i;
            //         TRSNode trs = SceneCtx.AssetTransforms.Get(asset.TRSSpan.Start + i);
            //         trs.Rotation = Maths::QuatFromEuler(Maths::Vec3(time_seconds));
            // 
            //         // write the new world matrix using the parent's current world matrix
            //         if (node.ParentIndex != INVALID_ID)
            //         {
            //             uint32_t parentSlot = skin_model.TransformSpan.Start + (node.ParentIndex - asset.HierarchySpan.Start);
            //             SceneCtx.InstanceTransforms[slot] = SceneCtx.InstanceTransforms[parentSlot] * trs.ToMatrix();
            //         }
            //         else
            //             SceneCtx.InstanceTransforms[slot] = trs.ToMatrix();
            // 
            //         Scene::MarkTransformDirty(SceneCtx, slot, node.SkinJointIndex);
            // 
            //         // cascade down to children
            //         for (uint32_t c = 0; c < node.Children.Count; c++)
            //             cascade(node.Children.Start + c);
            // 
            //         break;
            //     } 
            // }
 
 

            auto view = SceneCtx.Entities.view<TransformComponent>();
            auto entities    = std::vector<entt::entity>(view.begin(), view.end());
            uint32_t count       = static_cast<uint32_t>(entities.size());
            uint32_t threadCount = std::thread::hardware_concurrency();
            uint32_t chunkSize   = (count + threadCount - 1) / threadCount;

            // naive thread implementaion (no thread pool) 
            // 125k avocados 15ms -> ~2.5 ms
            std::vector<std::thread> threads;
            threads.reserve(threadCount);

            for (uint32_t t = 0; t < threadCount; t++)
            {
                uint32_t start = t * chunkSize;
                uint32_t end   = Maths::Min(start + chunkSize, count);
                if (start >= end) break;

                threads.emplace_back([&, start, end]()
                {
                    for (uint32_t i = start; i < end; i++)
                    {
                        auto     e   = entities[i];
                        if (e == SponzaEntity.ID || e == SimpleSkinEntity.ID) continue;
                        uint32_t id  = (uint32_t)e;

                        float speed = (float)(id * 2654435761u) / (float)UINT32_MAX;
                        float x     = (float)(id * 2246822519u) / (float)UINT32_MAX;
                        float y     = (float)(id * 2654435761u) / (float)UINT32_MAX;
                        float z     = (float)(id * 805459861u)  / (float)UINT32_MAX;

                        float     angle    = currentTime * speed;
                        Maths::Vec3 axis     = Maths::Normalise(Maths::Vec3(x, y, z));
                        Maths::Quat rotation = Maths::QuatFromAxisAngle(axis, angle);

                        Entity entity = { e, &SceneCtx };    

                        // Maths::Vec3 pos = {x+30*y*cosf(0.3f*z*currentTime), y+30*z*sinf(0.5f*z*currentTime), -30.f + z + 30.f*(x*y)*(cosf(0.2f*x*currentTime)+ sinf(0.15f*y*currentTime))};
                        // entity.SetPosition(2.f*pos);
                        // entity.SetRotation(rotation);
                    }
                });
            }

            for (auto& t : threads) t.join();
        }
        // end update scene ---------------------------------------------------------

        UICtx.PVModel.UpdateSceneMs.Store((Timer::GetGlobalTicksNS() - tUpdateSceneStart) / 1e6f);
    
        //auto t = Timer::GetGlobalTicksNS();    



        //LOG("UpdateVirtualScroll {}ms", (Timer::GetGlobalTicksNS() - t)/1000000.0);
        if (bFreeCam)
        {   
            Input::UpdateLocalMouseState(LocalInput, SharedInput);
            auto [dx, dy] = Input::GetMouseDelta(LocalInput);
            //LOG("dx{}, dy{}", dx, dy); 

    
            sceneCamera.Yaw   -= dx * sceneCamera.Sensitivity;
            sceneCamera.Pitch -= dy * sceneCamera.Sensitivity;
            sceneCamera.Pitch  = Maths::Clamp(sceneCamera.Pitch, -glm::half_pi<float>() + 0.01f, glm::half_pi<float>() - 0.01f);
        }
        
        // always compute forward from current yaw/pitch
        Maths::Vec3 forward;
        forward.x = cos(sceneCamera.Pitch) * cos(sceneCamera.Yaw);
        forward.y = cos(sceneCamera.Pitch) * sin(sceneCamera.Yaw);
        forward.z = sin(sceneCamera.Pitch);
        
        if (bFreeCam)
        {    
            float multiplier = Input::IsKeyDown(LocalInput, SDL_SCANCODE_LSHIFT) ? 10.f : 2.f;

            Maths::Vec3 right = Maths::Normalise(Maths::Cross(forward, Maths::Vec3(0.0f, 0.0f, 1.0f)));
            float     speed = sceneCamera.Speed * (float)AppTimer.DeltaTime*multiplier;
        
            if (Input::IsKeyDown(LocalInput, SDL_SCANCODE_W)) sceneCamera.Position += forward * speed;
            if (Input::IsKeyDown(LocalInput, SDL_SCANCODE_S)) sceneCamera.Position -= forward * speed;
            if (Input::IsKeyDown(LocalInput, SDL_SCANCODE_D)) sceneCamera.Position += right   * speed;
            if (Input::IsKeyDown(LocalInput, SDL_SCANCODE_A)) sceneCamera.Position -= right   * speed;
        } 

        Maths::IVec2 cameraCell = Maths::IVec2(Maths::Floor(Maths::Vec2(sceneCamera.Position.x, sceneCamera.Position.y) * SceneCtx.Grid.InvCellSize));
        SceneCtx.Grid.SetOrigin(cameraCell);



        ActiveSceneData->ViewMatrix = Maths::LookAt(
            sceneCamera.Position,
            sceneCamera.Position + forward,
            Maths::Vec3(0.0f, 0.0f, 1.0f));

        ActiveSceneData->ProjectionMatrix = Maths::Perspective(
            Maths::Radians(60.0f),
            (float)WindowWidth / (float)WindowHeight,
            0.1f, 100.0f);

        ActiveSceneData->CameraPos = sceneCamera.Position; 
    

        static double lastPerfUpdate = 0.0;
        double now = SDL_GetTicks() / 1000.0;
        if (now - lastPerfUpdate >= 0.2) {
            //PerformanceViewer::Update(UICtx.PVModel);
            lastPerfUpdate = now;  

        }
        //PerformanceViewer::Update(UICtx.PVModel); 
        EntityViewer::RefreshInspector(UICtx.EVModel);



        // Update mouse pos again before UI update 
        Input::UpdateLocalMouseState(LocalInput, SharedInput);  
        //EntityViewer::UpdateVirtualScroll(UICtx.EVModel);  
        UI::Update(UICtx, ActiveUIData, LocalInput); 





        UI::End(UICtx, UIRenderCtx, ActiveUIData);


        auto tUpdateSceneEnd = Timer::GetGlobalTicksNS(); 



        // end scene  -------------------------------
        auto tBuildSceneStart = Timer::GetGlobalTicksNS();
        Scene::BuildSceneObjects(SceneCtx, *ActiveSceneData);
        UICtx.PVModel.BuildSceneObjectsMs.Store((Timer::GetGlobalTicksNS() - tBuildSceneStart) / 1e6f); 
        auto tBuildSceneEnd = Timer::GetGlobalTicksNS(); 


        uint64_t tFlushTransformsStart = Timer::GetGlobalTicksNS();
        Scene::FlushDirtyTransforms(SceneCtx, *ActiveSceneData);  
        UICtx.PVModel.FlushTransformsMs.Store((Timer::GetGlobalTicksNS() - tFlushTransformsStart) / 1e6f);  
        uint64_t tFlushTransformsEnd = Timer::GetGlobalTicksNS();

        uint64_t tFlushMaterialsStart = Timer::GetGlobalTicksNS();
        Scene::FlushDirtyMaterials(SceneCtx, *ActiveSceneData);  
        uint64_t tFlushMaterialsEnd = Timer::GetGlobalTicksNS();

        ActiveSceneData->LastFrameContextBit = 0;
        // -------------------------------

        SceneIndexExchange.Swap(SceneIndex, true);
        ActiveSceneData = &SceneSlots[SceneIndex];

        UIIndexExchange.Swap(UIIndex, true);
        ActiveUIData = &UISlots[UIIndex];

        UICtx.PVModel.AppFrameMs.Store((Timer::GetGlobalTicksNS() - tFrameStart) / 1e6f);
        //PerformanceViewer::Update(PVModel);

       // LOG("Frame: {:.2f}ms | AssetComponents: {:.2f}ms | UpdateScene: {:.2f}ms | BuildScene: {:.2f}ms | FlushTransforms: {:.2f}ms | FlushMaterials: {:.2f}ms",
       //     (Timer::GetGlobalTicksNS() - tFrameStart)              / 1e6,
       //     (tAssetComponentsEnd - tAssetComponentStart)            / 1e6,
       //     (tUpdateSceneEnd - tUpdateSceneStart)                   / 1e6,
       //     (tBuildSceneEnd - tBuildSceneStart)                     / 1e6,
       //     (tFlushTransformsEnd - tFlushTransformsStart)           / 1e6,
       //     (tFlushMaterialsEnd - tFlushMaterialsStart)             / 1e6
       // );
        AppTimer.SleepUntil(AppInterval);
    }
}


// ---------------------------------------------------------------------------
// UIRenderLoop
// ---------------------------------------------------------------------------

void Application::UIRenderLoop() { 
    Log::SetThreadName("UIRender", false);
    Timer UIRenderTimer;
    UIRenderTimer.Start();

    uint8_t    UIIndex          = 2;
    UIData*    ActiveUIData     = &UISlots[UIIndex];     
    Renderer::FrameContext*   ActiveFrameContext   = &UIRenderCtx.FrameContext;


    uint8_t    UIFrameIndex          = 0;
    Renderer::RenderedFrameData* UIFrameProducer      = &UIFrameSlots[UIFrameIndex];  

    uint64_t CurrentUIFramePacketID = 0;

    while (bIsRunning) { 
        UIRenderTimer.Tick();
        uint64_t tFrameStart = Timer::GetGlobalTicksNS(); 



        uint64_t tFenceStart = Timer::GetGlobalTicksNS();
        if (UIIndexExchange.HasNew()) {
            vkWaitForFences(DeviceCtx.Device, 1, &ActiveFrameContext->Fence, VK_TRUE, UINT64_MAX);  
            Renderer::UI::FlushDeferredRenderCommands(UIRenderCtx, DeviceCtx, ActiveFrameContext, ActiveUIData->SyncID);
            Renderer::UI::CommitRecycles(UIRenderCtx); 
            UIIndexExchange.Swap(UIIndex, false);
            ActiveUIData = &UISlots[UIIndex];
        } 
        else { 
            vkWaitForFences(DeviceCtx.Device, 1, &ActiveFrameContext->Fence, VK_TRUE, UINT64_MAX);
            //LOG("Rerendering UI");
        }
        uint64_t tFenceEnd = Timer::GetGlobalTicksNS();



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

        UIFrameIndexExchange.Swap(UIFrameIndex, true);
        UIFrameProducer = &UIFrameSlots[UIFrameIndex];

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
        UICtx.PVModel.UIRenderFrameMs.Store((tFrameEnd - tFrameStart) / 1e6f);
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

    // Single scene slot — swapped from exchange when new data arrives
    uint8_t    SceneIndex    = 2;  // start on a consumer slot
    SceneData* ActiveScene   = &SceneSlots[SceneIndex];

    // Frame context rotates every frame independently
    uint8_t                      FrameContextIndex         = 0;
    Renderer::FrameContext*      ActiveFrameContext  = &RenderCtx.FrameContexts[FrameContextIndex];
    //Renderer::AllocatedImage*    ActiveDepthImage    = &RenderCtx.DepthImages[FrameContextIndex];

    // Rendered frame producer
    uint8_t                      SceneFrameIndex    = 0;
    Renderer::RenderedFrameData* SceneFrameProducer = &SceneFrameSlots[SceneFrameIndex];

    uint64_t CurrentFramePacketID = 0;

    while (bIsRunning)
    {   
        RenderTimer.Tick();
        uint64_t tFrameStart = Timer::GetGlobalTicksNS();      

        RenderCtx.Timer.ReadBack(DeviceCtx.Device, FrameContextIndex);

        float mainPassMs = RenderCtx.Timer.Ms((uint32_t)GpuTimerSlot::MainPass);
        float prePassMs = RenderCtx.Timer.Ms((uint32_t)GpuTimerSlot::DepthPrePass);
        UICtx.PVModel.RenderMainPassMs.Store(mainPassMs);          

          

        // --- Advance frame context ---
        FrameContextIndex  = (FrameContextIndex + 1) % Renderer::FRAME_CONTEXT_COUNT;
        ActiveFrameContext = &RenderCtx.FrameContexts[FrameContextIndex];
        //ActiveDepthImage   = &RenderCtx.DepthImages[FrameContextIndex];
  
        // Wait on this frame context's fence before reusing it

        uint64_t tFenceStart = Timer::GetGlobalTicksNS();
        vkWaitForFences(DeviceCtx.Device, 1, &ActiveFrameContext->Fence, VK_TRUE, UINT64_MAX);
        UICtx.PVModel.RenderFenceWaitMs.Store((Timer::GetGlobalTicksNS() - tFenceStart) / 1e6f);


        // --- Get latest scene data if available ---
        if (SceneIndexExchange.HasNew()) {   
            SceneIndexExchange.Swap(SceneIndex, false);
            ActiveScene = &SceneSlots[SceneIndex];
 
        }

        // --- Process app thread commands --- 
        
        uint64_t tCommandsStart = Timer::GetGlobalTicksNS();
        Renderer::Render::ProcessGeometryCommands(RenderCtx, UploadCtx, DeviceCtx);
        Renderer::Render::ProcessTextureCommands(RenderCtx, DeviceCtx);
        Renderer::Render::ProcessSkinCommands(RenderCtx, UploadCtx, DeviceCtx);
        UICtx.PVModel.RenderCommandsMs.Store((Timer::GetGlobalTicksNS() - tCommandsStart) / 1e6f);

   

        Renderer::Render::ResizeRenderedFrame(RenderCtx, PresentCtx, DeviceCtx, SceneFrameProducer);

        CurrentFramePacketID++;
        SceneFrameProducer->FrameSyncID = CurrentFramePacketID;  

        // --- Record and submit ---     

       
        uint64_t tBeginStart = Timer::GetGlobalTicksNS();
        Renderer::Render::Begin(RenderCtx, DeviceCtx, ActiveScene, ActiveFrameContext, SceneFrameProducer, FrameContextIndex); 
        UICtx.PVModel.RenderBeginMs.Store((Timer::GetGlobalTicksNS() - tBeginStart) / 1e6f);

        
        
        uint64_t tBatchesStart = Timer::GetGlobalTicksNS();
        Renderer::Render::RenderSceneBatches(RenderCtx, DeviceCtx, ActiveScene, ActiveFrameContext, SceneFrameProducer, FrameContextIndex);
        UICtx.PVModel.RenderBatchesMs.Store((Timer::GetGlobalTicksNS() - tBatchesStart) / 1e6f);

       

        Renderer::Render::End    (RenderCtx, ActiveFrameContext, SceneFrameProducer);    


        uint64_t tSubmitStart = Timer::GetGlobalTicksNS();
        Renderer::Render::Submit(RenderCtx, ActiveFrameContext, SceneFrameProducer);
        UICtx.PVModel.RenderSubmitMs.Store((Timer::GetGlobalTicksNS() - tSubmitStart) / 1e6f);
        //LOG("Signaling FrameSyncID: {}", SceneFrameProducer->FrameSyncID);


        // --- Advance rendered frame ---    
        
        SceneFrameIndexExchange.Swap(SceneFrameIndex, true);
        SceneFrameProducer = &SceneFrameSlots[SceneFrameIndex];


        UICtx.PVModel.RenderFrameMs.Store((Timer::GetGlobalTicksNS() - tFrameStart) / 1e6f);
        RenderTimer.SleepUntil(RenderInterval);
    }
}



// ---------------------------------------------------------------------------
// PresentLoop
// ---------------------------------------------------------------------------

void Application::PresentLoop() {
    Log::SetThreadName("Present", false);

    uint64_t PresentFrameID = 0;

    uint8_t SceneFrameIndex = 2;
    uint8_t UIFrameIndex    = 2;
    Renderer::RenderedFrameData* ActiveSceneFrame = &SceneFrameSlots[SceneFrameIndex];
    Renderer::RenderedFrameData* ActiveUIFrame    = &UIFrameSlots[UIFrameIndex];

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

        
         if (SceneFrameIndexExchange.HasNew()) {
            SceneFrameIndexExchange.Swap(SceneFrameIndex, false);
            ActiveSceneFrame = &SceneFrameSlots[SceneFrameIndex];
        } 
           
          
        if (UIFrameIndexExchange.HasNew()) {
            UIFrameIndexExchange.Swap(UIFrameIndex, false);
            ActiveUIFrame = &UIFrameSlots[UIFrameIndex];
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


        UICtx.PVModel.PresentFrameMs.Store((Timer::GetGlobalTicksNS() - tFrameStart) / 1e6f);
        PresentTimer.SleepUntil(PresentInterval);
    }
}

// ---------------------------------------------------------------------------
// Shutdown
// ---------------------------------------------------------------------------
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

void Application::Shutdown() {
    Log::SetSynchronous();

    vkDeviceWaitIdle(DeviceCtx.Device);
    SDL_RemoveEventWatch(ResizeEventWatcher, this);


    UI::Shutdown(UICtx,UIRenderCtx, DeviceCtx);

    // Free pending uploads for all render slots    
    for (int i = 0; i < SCENE_SLOT_COUNT; i++) {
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
    for (auto& slot : SceneFrameSlots) {
        Renderer::DeallocateImage(DeviceCtx, slot.Frame);
        if (slot.PresentDoneTimeline != VK_NULL_HANDLE) {
            vkDestroySemaphore(DeviceCtx.Device, slot.PresentDoneTimeline, nullptr);
            slot.PresentDoneTimeline = VK_NULL_HANDLE;
        }
    }
    for (auto& slot : UIFrameSlots) {
        Renderer::DeallocateImage(DeviceCtx, slot.Frame);
        if (slot.PresentDoneTimeline != VK_NULL_HANDLE) {
            vkDestroySemaphore(DeviceCtx.Device, slot.PresentDoneTimeline, nullptr);
            slot.PresentDoneTimeline = VK_NULL_HANDLE;
        }
    }




    Renderer::Upload::DestroyContext(UploadCtx, DeviceCtx);
    Renderer::UI::DestroyContext(UIRenderCtx, DeviceCtx);
    Renderer::Render::DestroyContext(RenderCtx, DeviceCtx); 
    Renderer::Present::DestroyContext(PresentCtx, DeviceCtx);
    Renderer::Device::DestroyContext(DeviceCtx);

    if (Window != nullptr) {
        SDL_DestroyWindow(Window);
        Window = nullptr;
    }
    SDL_Quit();

    LOG("Application Shutdown");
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