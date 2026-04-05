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


#include <filesystem>

 
namespace Renderer { 
    struct RenderContext;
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

struct SceneObject {
    uint32_t Pipeline; 
    uint32_t Flags;   
    uint32_t GeometryID;   // index into GeometryManager
    uint32_t MaterialByteOffset;   // offset into InstanceMaterials on gpu buffer  
    uint32_t TransformID;  // index into InstanceTransforms GPU buffer
    uint32_t SkinID;       // index into SkinManager, INVALID_ID if not skinned
};

struct SceneBatches
{
    std::vector<std::vector<std::vector<SceneObject>>> Data;
    // [pipelineID][geometryID] = instances

    void Add(const SceneObject& obj)
    {
        if (obj.Pipeline >= Data.size())
            Data.resize(obj.Pipeline + 1);
        if (obj.GeometryID >= Data[obj.Pipeline].size())
            Data[obj.Pipeline].resize(obj.GeometryID + 1);
        Data[obj.Pipeline][obj.GeometryID].push_back(obj);
    }

    void Clear()
    {
        for (auto& pipeline : Data)
            for (auto& geo : pipeline)
                geo.clear();
    }

    uint32_t PipelineCount() const { return static_cast<uint32_t>(Data.size()); }
    uint32_t GeometryCount(uint32_t pipelineID) const { return static_cast<uint32_t>(Data[pipelineID].size()); }

    std::vector<SceneObject>& Get(uint32_t pipelineID, uint32_t geometryID)
    {
        return Data[pipelineID][geometryID];
    }

    const std::vector<SceneObject>& Get(uint32_t pipelineID, uint32_t geometryID) const
    {
        return Data[pipelineID][geometryID];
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
    PoolAllocator                     MaterialInstanceAllocator  { 64 * 1024 * 1024 };
    std::vector<DeferredMaterialFree> DeferredMaterialFrees;

    std::vector<DirtyTransformInfo>                 DirtyInstanceTransforms;
    std::unordered_map<uint32_t, uint32_t>     DirtyInstanceTransformLookup; 

    std::vector<DirtyMaterialInfo>                 DirtyInstanceMaterials;
    std::unordered_map<uint32_t, uint32_t>     DirtyInstanceMaterialLookup; 

    std::vector<PendingComponent> PendingComponents;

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


