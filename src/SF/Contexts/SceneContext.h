#pragma once
#include <vector>
#include <cstdint>
#include "SF/Maths/Maths.h"
#include <volk.h>
#include <RmlUi/Core/Vertex.h> 

#include "SF/Renderer/RendererTypes.h"
#include "SF/Core/PoolArray.h"
#include "SF/Asset/AssetManager.h" 
#include "SF/Managers/MaterialManager.h"
#include "SF/Managers/TRSManager.h"
#include "SF/Managers/SkinJointManager.h"
#include "SF/Scene/Components/PendingComponent.h"  
#include "SF/Managers/PrimitiveManager.h"
#include "SF/Core/PoolAllocator.h"
#include <entt.hpp>       
#include "SF/Core/CachedMap.h"
#include "SF/Scene/SceneObject.h"

#include <filesystem>

#include "SF/Contexts/RenderContext.h"

#include "SF/Core/SpatialGrid.h"

#include "SF/Renderer/Debug/AABBPushConstant.h"

#include "SF/Scene/Camera.h"    

#include "SF/Core/DirtyBitset.h"   

#include "SF/Core/ThreadPool.h"

namespace SF {


using ReactiveStorage = entt::reactive_mixin<entt::storage<void>>;


namespace Renderer { 
    //struct RenderContext;
    struct UploadContext;
    struct MeshPushConstant; 
    
    }  // forward declaration 



// ---------------------------------------------------------------------------
// Scene.h
// ---------------------------------------------------------------------------
// Contract between the App thread (producer) and Render thread (consumer).
// Contains only data — no logic, no Vulkan resource ownership.
// ---------------------------------------------------------------------------



// ---------------------------------------------------------------------------
// SceneContext
// ---------------------------------------------------------------------------
// Owns all CPU-side scene data. Lives on the app thread.
// ---------------------------------------------------------------------------




struct UIElement {
    Rml::CompiledGeometryHandle Geometry;
    Rml::TextureHandle          Texture;
    Maths::Mat4                 Transform;
    bool                        ScissorEnabled;
    VkRect2D                    ScissorRect;
};

struct UIData {
    uint64_t               SyncID       = 0;
    std::vector<UIElement> UIElements; 
   
};


struct DirtyMaterialInfo
{   
    uint32_t InstanceID;
    uint32_t InstanceByteOffset; 
    uint8_t  FrameContextBit { 0 };
};

struct DirtyMaterial
{
    uint32_t InstanceByteOffset; // where to write in GPU buffer
    Material Data;       // variant (can get byte size from this)
};


 


struct DeferredMaterialFree
{
    PoolSpan<uint32_t> ByteSpan;
    uint8_t            FrameContextBit = 0;
};

enum class ObjectFlags : uint32_t
{
    CastShadows      = 1 << 0,
    ReceiveShadows   = 1 << 1,
    InMainFrustum    = 1 << 2,
    InShadowFrustum  = 1 << 3,
};




struct SceneBatches
{
    std::vector<SceneObject>  Objects; 
    void Clear()
    {
        Objects.clear();
    }
};




struct SceneData {           
    uint8_t        LastFrameContextBit   = 0;
    uint64_t       SyncID      = 0;
    float          DeltaTime   = 0.0f;
    double         TotalTime   = 0.0;
    Maths::Mat4      ViewMatrix;
    Maths::Mat4      ProjectionMatrix;
    Maths::Vec3      CameraPos;    


    SceneBatches Batches;

    std::vector<uint32_t>      DirtyInstanceTransformIDs; 
    std::vector<Maths::Mat4x3> DirtyInstanceTransforms; 


    std::vector<uint32_t>           DirtyInstanceMaterialIDs;
    std::vector<PoolSpan<uint32_t>> DirtyInstanceMaterialSpans;
    std::vector<MaterialBytes>      DirtyInstanceMaterialBytes;


    std::vector<DirtyMaterial>  DirtyMaterials;   



    std::vector<AABBPushConstant>    DebugAABBs;

}; 

struct SceneContext { 

    ThreadPool WorkerThreadPool;
    
      
    AssetManager          Assets;
    HierarchyManager      AssetHierarchy;
    PrimitiveManager      AssetPrimitives;
    TRSManager            AssetTransforms;
    SkinJointManager      AssetSkinJoints;
    MaterialManager       AssetMaterials; 
    BoundingSphereManager AssetBoundingSpheres; 


    entt::registry              Entities;
    std::vector<uint32_t>       EntityScratchBuffer; // reusable scratch buffer for entity ID collection
    std::vector<uint32_t>       SpanScratchBuffer; // reusable scratch buffer for spans, etc

    ReactiveStorage             DirtyEntityTransforms; // entt reactive storage, using entt 'patch' system to mark a transform as dirty 
    PoolArray<TRSNode>          EntityTransforms     { 1'000'000 };



    // Instance Transforms
    PoolArray<Maths::Mat4>      InstanceTransforms   { 1'000'000 }; 

    // Bitset of dirty instance transforms, mirrors instance transform order 
    DirtyBitset                 InstanceTransformDirtyBitset { 1'000'000 };

    // Dense list of dirty tranform ids per frame, generated from dirty bitset
    std::vector<uint32_t>       InstanceTransformDirtyList; 

    // List of how many 'frame contexts' each transform has 'seen'.
    // When a 'transform' has been copied all the 'frames in flight' buffers 
    // on the gpu, then it is safe to mark as 'clean' again. 
    // Order mirrors instance transforms
    std::vector<uint8_t>        InstanceTransformFrameContextBits;



    // Bitset of dirty instance materials, mirrors instance material order 
    DirtyBitset                 InstanceMaterialDirtyBitset { 1'000'000 };

    // Dense list of dirty material ids per frame, generated from dirty bitset
    std::vector<uint32_t>       InstanceMaterialDirtyList; 

    // List of how many 'frame contexts' each material has 'seen'.
    // When a 'material' has been copied all the 'frames in flight' buffers 
    // on the gpu, then it is safe to mark as 'clean' again. 
    // Order mirrors instance transforms
    std::vector<uint8_t>        InstanceMaterialFrameContextBits;


    PoolArray<MaterialInstance>                 InstanceMaterials    { 1'000'000 };
    PoolAllocator                               MaterialInstanceAllocator  { BindlessResource::MAX_MATERIAL_BUFFER_MB * 1024 * 1024 }; 
    
    std::vector<DeferredMaterialFree>           DeferredMaterialFrees;




    // old ------------------------
    std::vector<DirtyMaterialInfo>              DirtyInstanceMaterials;
    std::unordered_map<uint32_t, uint32_t>      DirtyInstanceMaterialLookup; 
    // -----------------------------

    
    std::vector<PendingComponent> PendingComponents;  
    uint64_t SceneSyncID = 0;
    bool bFreeCam = false; 
    Camera   SceneCamera;
    SpatialGrid<entt::entity, 16> Grid;      
    
    bool DebugDrawGrid  = false;
    bool DebugDrawAABBs = false;
};



namespace Scene
{
       void InitContext(SceneContext& sceneCtx, Renderer::UploadContext& upCtx); 
       void DestroyContext(SceneContext& sceneCtx); 

} 




} // namespace SF
