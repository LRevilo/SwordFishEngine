#include "SF/Contexts/SceneContext.h"
#include "SF/Contexts/UploadContext.h"
#include "SF/Scene/Components/ComponentRegistry.h" 
#include "SF/Core/Log.h"

#include "SF/Scene/Entity.h"

namespace SF {
  

namespace Scene
{
    void InitContext(SceneContext& sceneCtx, Renderer::UploadContext& upCtx) {
        sceneCtx.Grid.Init(8.0f);

        sceneCtx.Assets.OnLoad = [&upCtx](std::shared_ptr<PendingAsset> pending) {
            AssetCommand cmd = AssetCommands::Load{ pending };
            upCtx.AssetTasks.push(cmd);
        }; 

        sceneCtx.Assets.OnFree = [&upCtx](std::shared_ptr<PendingAsset> pending) {
            AssetCommand cmd = AssetCommands::Free{ pending };
            upCtx.AssetTasks.push(cmd);
        };


        sceneCtx.DirtyEntityTransforms.bind(sceneCtx.Entities);  // connect to registry
        sceneCtx.DirtyEntityTransforms.on_update<TransformComponent>();  // watch for patch/replace calls  

        uint32_t transformsCapacity = sceneCtx.InstanceTransforms.GetCapacity();
        sceneCtx.InstanceTransformFrameContextBits.assign(transformsCapacity, 0b111);


        uint32_t materialsCapacity = sceneCtx.InstanceMaterials.GetCapacity();
        sceneCtx.InstanceMaterialFrameContextBits.assign(materialsCapacity, 0b111);
        sceneCtx.InstanceMaterialBytes.resize(BindlessResource::MAX_MATERIAL_BUFFER_MB * 1024 * 1024);

        uint32_t threadCount = std::max(1u, std::thread::hardware_concurrency() - 4);
        sceneCtx.WorkerThreadPool.Init(threadCount);

        // Sets global scene context for entity functions
        InitEntityScene(sceneCtx);

        LOG("ThreadPool Size: {}", threadCount);

    }   

    
    void DestroyContext(SceneContext& sceneCtx) {
        sceneCtx.Entities.on_update<TransformComponent>().disconnect(&sceneCtx.DirtyEntityTransforms); 
        sceneCtx.WorkerThreadPool.Destroy();
    }

 
}


} // namespace SF
