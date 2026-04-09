#pragma once
#include <vector>
#include <cstdint>
#include <glm/glm.hpp>
#include <volk.h>
#include <RmlUi/Core/Vertex.h> 

#include "RendererTypes.h"
#include "PoolArray.h"
#include "AssetManager.h" 
#include "MaterialManager.h"
#include "TRSManager.h"
#include "SkinJointManager.h"
#include "PendingComponent.h"  
#include "PrimitiveManager.h"
#include "PoolAllocator.h"
#include <entt.hpp>       
#include "CachedMap.h"
#include "SceneObject.h"

#include <filesystem>

#include "RenderContext.h"
 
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
    glm::mat4                   Transform;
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
    uint32_t     InstanceByteOffset; // where to write in GPU buffer
    MaterialData Data;       // variant (can get byte size from this)
};


struct DirtyTransformInfo
{
    uint32_t InstanceID;
    uint8_t  FrameContextBit { 0 };
};   

struct DirtyTransform
{
    uint32_t  InstanceID;
    glm::mat4 Transform;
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





struct PipelineSpan {
    uint32_t Start;
    uint32_t Count;
    uint32_t PipelineID; // sparse pipeline ID for render thread
};

struct SceneBatches
{
    std::vector<SceneObject>  Objects; // flat, sorted by pipeline
    std::vector<PipelineSpan> Spans;   // one per unique pipeline

    void Clear()
    {
        Objects.clear();
        Spans.clear();
    }
};




struct SceneData {           
    uint8_t        LastFrameContextBit   = 0;
    uint64_t       SyncID      = 0;
    float          DeltaTime   = 0.0f;
    double         TotalTime   = 0.0;
    glm::mat4      ViewMatrix;
    glm::mat4      ProjectionMatrix;
    glm::vec3      CameraPos;    


    SceneBatches Batches;

    std::vector<DirtyTransform> DirtyTransforms;
    std::vector<DirtyMaterial>  DirtyMaterials;

}; 

struct SceneContext {   
    AssetManager          Assets;
    HierarchyManager      AssetHierarchy;
    PrimitiveManager      AssetPrimitives;
    TRSManager            AssetTransforms;
    SkinJointManager      AssetSkinJoints;
    MaterialManager       AssetMaterials; 
    BoundingSphereManager AssetBoundingSpheres; 

    entt::registry              Entities;  
    PoolArray<TRSNode>          EntityTransforms     { 1'000'000 };
    PoolArray<glm::mat4>        InstanceTransforms   { 1'000'000 };  

    PoolArray<MaterialInstance>       InstanceMaterials    { 1'000'000 };
    PoolAllocator                     MaterialInstanceAllocator  { Renderer::BindlessResource::MAX_MATERIAL_BUFFER_MB * 1024 * 1024 };
    std::vector<DeferredMaterialFree> DeferredMaterialFrees;

    std::vector<DirtyTransformInfo>                 DirtyInstanceTransforms;
    std::unordered_map<uint32_t, uint32_t>     DirtyInstanceTransformLookup; 

    std::vector<DirtyMaterialInfo>                 DirtyInstanceMaterials;
    std::unordered_map<uint32_t, uint32_t>     DirtyInstanceMaterialLookup; 

    std::vector<PendingComponent> PendingComponents; 


    // Persistent pipeline index map — never cleared
    CachedMap<uint32_t, uint32_t, 16, UINT32_MAX> PipelineIndexMap;

    // Pipeline buckets — cleared each frame, sized to match PipelineIndexMap
    std::vector<std::vector<SceneObject>> PipelineBuckets;
    std::vector<uint32_t>                 PipelineBucketIDs; // [denseP] -> sparse pipelineID, never cleared
};



namespace Scene
{
       void InitContext(SceneContext& sceneCtx, Renderer::UploadContext& upCtx); 


       void BuildSceneObjects(SceneContext& scene, SceneData& sceneData);

       void ProcessAssetCommands(SceneContext& sceneCtx);
       void MarkTransformDirty(SceneContext& scene, uint32_t id); 
       void FlushDirtyTransforms(SceneContext& scene, SceneData& sceneData); 

       void MarkMaterialDirty(SceneContext& scene, uint32_t id); 
       void FlushDirtyMaterials(SceneContext& scene, SceneData& sceneData);     

       void UpdatePendingComponents(SceneContext& sceneCtx);
} 


