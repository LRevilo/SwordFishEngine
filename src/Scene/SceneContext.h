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

struct SceneObject {
    uint32_t VertexType; 
    uint32_t Flags;   
    uint32_t GeometryID;   // index into GeometryManager
    uint32_t MaterialByteOffset;   // offset into InstanceMaterials on gpu buffer  
    uint32_t TransformID;  // index into InstanceTransforms GPU buffer
    uint32_t SkinID;       // index into SkinManager, INVALID_ID if not skinned
};


struct RenderPassBatch
{   
    struct PipelineCommands {
        uint32_t Start;
        uint32_t Count;
    };

     std::vector<PipelineCommands> Commands; // [densePipeline]

    // [densePipeline][denseGeo] -> instance indices into Objects[]
    std::vector<std::vector<std::vector<uint32_t>>> Instances;

    std::vector<uint32_t>              PipelineIDs;
    std::vector<std::vector<uint32_t>> GeoIDs;

    uint32_t PipelineCount() const { return (uint32_t)Instances.size(); }
    uint32_t GeoCount(uint32_t denseP) const { return (uint32_t)Instances[denseP].size(); }

    std::vector<uint32_t>& Get(uint32_t denseP, uint32_t denseG) { return Instances[denseP][denseG]; }
    const std::vector<uint32_t>& Get(uint32_t denseP, uint32_t denseG) const { return Instances[denseP][denseG]; }

    uint32_t GetPipelineID(uint32_t denseP) const { return PipelineIDs[denseP]; }
    uint32_t GetGeoID(uint32_t denseP, uint32_t denseG) const { return GeoIDs[denseP][denseG]; }

    void Clear()
    {
        for (auto& p : Instances) for (auto& g : p) g.clear();
        Instances.clear();
        PipelineIDs.clear();
        GeoIDs.clear();
        Commands.clear();
    }
};


struct SceneBatches {  

    std::vector<SceneObject> Objects;
    RenderPassBatch          MainPass;
    RenderPassBatch          ShadowPass;
    RenderPassBatch          DepthPrePass; 

    void Clear() {
        Objects.clear();
        MainPass.Clear();
        ShadowPass.Clear();
        DepthPrePass.Clear();
    }
};   


struct PassBuilder
{
    RenderPassBatch* Pass = nullptr;
    std::unordered_map<uint32_t, uint32_t> PipelineMap;
    std::vector<std::unordered_map<uint32_t, uint32_t>> GeoMaps;
    std::vector<std::vector<std::vector<SceneObject>>> Temp; // [denseP][denseG]

    PassBuilder(RenderPassBatch& pass) : Pass(&pass) {}
    PassBuilder() = default;

    void SetPass(RenderPassBatch& pass)
    {
        Pass = &pass;
    }

    void Clear()
    {
        Pass->Clear();
        PipelineMap.clear();
        for (auto& geoMap : GeoMaps) geoMap.clear();
        GeoMaps.clear();
        for (auto& p : Temp) for (auto& g : p) g.clear();
        Temp.clear();
    }


    uint32_t GetOrAddPipeline(uint32_t sparseID)
    {
        auto it = PipelineMap.find(sparseID);
        if (it != PipelineMap.end()) return it->second;
        uint32_t dense = (uint32_t)Pass->PipelineCount();
        PipelineMap[sparseID] = dense;
        Pass->Instances.emplace_back();
        Pass->PipelineIDs.push_back(sparseID);
        Pass->GeoIDs.emplace_back();
        GeoMaps.emplace_back();
        Temp.emplace_back();
        return dense;
    }

    uint32_t GetOrAddGeo(uint32_t sparseGeoID, uint32_t denseP)
    {
        auto& map = GeoMaps[denseP];
        auto it = map.find(sparseGeoID);
        if (it != map.end()) return it->second;
        uint32_t dense = (uint32_t)Pass->GeoCount(denseP);
        map[sparseGeoID] = dense;
        Pass->Instances[denseP].emplace_back();
        Pass->GeoIDs[denseP].push_back(sparseGeoID);
        Temp[denseP].emplace_back();
        return dense;
    }

    void Add(uint32_t denseP, uint32_t denseG, const SceneObject& obj)
    {
        Temp[denseP][denseG].push_back(obj);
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


    PassBuilder MainPassBuilder;
    PassBuilder ShadowPassBuilder;
    PassBuilder DepthPassBuilder;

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


