#include "Scene.h"
#include "SceneContext.h" 

#include "ComponentRegistry.h"
#include "Log.h"

#include "Timer.h"    
#include "RenderFlags.h"

namespace Scene {


    
void BuildSceneObjects(SceneContext& scene, SceneData& sceneData)
{
    auto& batches = sceneData.Batches;
    batches.Clear();

    sceneData.DebugAABBs.clear();
    if (!scene.DebugDrawAABBs && !scene.DebugDrawGrid) {sceneData.DebugAABBs.resize(0);} 

    auto mainFrustum = BuildFrustum(sceneData.ProjectionMatrix * sceneData.ViewMatrix);

    auto entityView = scene.Entities.view<ModelInstanceComponent, TransformComponent>();
    for (auto entityID : entityView)
    {   


        auto& model = entityView.get<ModelInstanceComponent>(entityID);  

        auto& entityTransformID = entityView.get<TransformComponent>(entityID).TransformID;
        Maths::Mat4 entityMat = scene.EntityTransforms[entityTransformID].ToMatrix();


        if (!model.Asset) continue;
        const Asset& asset = *model.Asset;

        EntityFlagsComponent* entityFlags = scene.Entities.try_get<EntityFlagsComponent>(entityID);
        bool highlighted = (entityFlags && entityFlags->IsSelected);


        AABBComponent* aabb = scene.Entities.try_get<AABBComponent>(entityID);
        if (aabb) aabb->Reset();

        bool anyVisible = false;
        for (uint32_t i = 0; i < asset.HierarchySpan.Count; i++)
        {
            const HierarchyNode& node = scene.AssetHierarchy.Get(asset.HierarchySpan.Start + i);
            //LOG("Node {} Name='{}' SkinIndex={} PrimitiveCount={}", i, node.Name, node.SkinIndex, node.PrimitiveSpan.Count);
            //LOG("SkinSpan: Start={} Count={}", asset.SkinSpan.Start, asset.SkinSpan.Count);
            if (node.PrimitiveSpan.Count == 0) continue;
            const Maths::Mat4& instanceTransform = entityMat*scene.InstanceTransforms[model.TransformSpan.Start + i];

            for (uint32_t p = 0; p < node.PrimitiveSpan.Count; p++)
            {
                const Primitive& prim = scene.AssetPrimitives.Get(node.PrimitiveSpan.Start + p);
                if (prim.GeometryID == INVALID_ID) continue;

                bool inMainFrustum   = true;
                bool inShadowFrustum = false;
                if (prim.BoundingSphereID != INVALID_ID)
                {
                    const BoundingSphere& sphere = scene.AssetBoundingSpheres.Get(prim.BoundingSphereID);

                    float maxScaleSq = Maths::Max(
                        Maths::Dot(Maths::Vec3(instanceTransform[0]), Maths::Vec3(instanceTransform[0])),
                        Maths::Max(
                            Maths::Dot(Maths::Vec3(instanceTransform[1]), Maths::Vec3(instanceTransform[1])),
                            Maths::Dot(Maths::Vec3(instanceTransform[2]), Maths::Vec3(instanceTransform[2]))));

                    Maths::Vec3 worldCenter = Maths::Vec3(instanceTransform * Maths::Vec4(Maths::Vec3(sphere), 1.0f));
                    float     radiusSq    = sphere.w * sphere.w * maxScaleSq;

                    if (aabb) { 
                        aabb->Expand(worldCenter, sqrt(radiusSq)); 
                    }


                    inMainFrustum = SphereInFrustum(mainFrustum, worldCenter, radiusSq);
                }
                if (inMainFrustum || inShadowFrustum) anyVisible = true;
                if (!inMainFrustum && !inShadowFrustum) continue;
                
                uint32_t localIndex       = prim.MaterialID - asset.MaterialSpan.Start;
                uint32_t instanceIndex    = model.MaterialSpan.Start + localIndex;
                auto&    materialInstance = scene.InstanceMaterials[instanceIndex];
                
                SceneObject obj;
                obj.VertexType         = (uint8_t)prim.VertexType;
                obj.MaterialType       = materialInstance.Data.MaterialType;
                obj.PipelineFlags      = materialInstance.Data.Flags;

                RenderFlags::SetHighlighted(obj.RenderFlags, highlighted);
                obj.RenderFlags        |= RenderFlags::CAST_SHADOWS | RenderFlags::RECEIVE_SHADOWS;  

                if (inMainFrustum)   obj.RenderFlags |= RenderFlags::MAIN_FRUSTUM;
                if (inShadowFrustum) obj.RenderFlags |= RenderFlags::SHADOW_FRUSTUM;  
                
                obj.GeometryID         = prim.GeometryID;
                obj.MaterialByteOffset = materialInstance.ByteSpan.Start;
                obj.TransformID        = model.TransformSpan.Start + i;
                obj.SkinID             = node.SkinIndex != INVALID_ID ? asset.SkinSpan.Start + node.SkinIndex : INVALID_ID;
                
                batches.Objects.push_back(obj);
            }
        }
    
        // after all primitives have expanded the aabb
        if (scene.DebugDrawAABBs && aabb && anyVisible) {
            AABBPushConstant pc;
            pc.min   = aabb->Min;
            pc._pad0 = 0.0f;
            pc.max   = aabb->Max;
            pc.color = AABBDebug::PackColor(0, 255, 0);
            sceneData.DebugAABBs.push_back(pc);
        }
    }



    if (scene.DebugDrawGrid)
    {
        Maths::IVec2 gridMin = scene.Grid.WorldOrigin - Maths::IVec2(scene.Grid.Size / 2);
        Maths::IVec2 gridMax = scene.Grid.WorldOrigin + Maths::IVec2(scene.Grid.Size / 2 - 1);
    
        for (int y = gridMin.y; y <= gridMax.y; y++)
        for (int x = gridMin.x; x <= gridMax.x; x++)
        {
            auto* cell = scene.Grid.GetCell({x, y});
            // if (!cell || cell->empty()) continue;
    
            AABBPushConstant pc;
            pc.min   = Maths::Vec3(x * scene.Grid.CellSize,       y * scene.Grid.CellSize,       -5.0f);
            pc._pad0 = 0.0f;
            pc.max   = Maths::Vec3((x + 1) * scene.Grid.CellSize, (y + 1) * scene.Grid.CellSize,  5.0f);
            pc.color = AABBDebug::PackColor(0, 0, 255);
    
            sceneData.DebugAABBs.push_back(pc);
        }
    }
    //std::sort(batches.Objects.begin(), batches.Objects.end(),
    //    [](const SceneObject& a, const SceneObject& b)
    //    {
    //        uint32_t pA = a.PipelineID();
    //        uint32_t pB = b.PipelineID();
    //        if (pA != pB) return pA < pB;
    //        return a.GeometryID < b.GeometryID;
    //    });
        
}






    void MarkTransformDirty(SceneContext& scene, uint32_t id, uint32_t entityTransformID, uint32_t skinJointIndex)
    {   
        // look up transform id, reset frame context bit to 0, 
        // indicating that this id has not yet cycled through all frame context slots   
        // if the id is not found, then add it to the list of dirty transforms, while
        // also setting the frame context bit to 0
        auto it = scene.DirtyInstanceTransformLookup.find(id);
        if (it != scene.DirtyInstanceTransformLookup.end()) {
            scene.DirtyInstanceTransforms[it->second].FrameContextBit = 0;
            scene.DirtyInstanceTransforms[it->second].SkinJointIndex  = skinJointIndex; 
        }
        else
        {
            uint32_t index = scene.DirtyInstanceTransforms.size();
            scene.DirtyInstanceTransforms.push_back({ id, entityTransformID, skinJointIndex, 0 });
            scene.DirtyInstanceTransformLookup[id] = index;
        }
    }

    void FlushDirtyTransforms(SceneContext& sceneCtx, SceneData& sceneData)
    {   

        for (auto entityID : entt::basic_view{sceneCtx.DirtyEntityTransforms, sceneCtx.Entities.storage<ModelInstanceComponent>()})
        {
            auto& model = sceneCtx.Entities.get<ModelInstanceComponent>(entityID);
            auto& tc    = sceneCtx.Entities.get<TransformComponent>(entityID);
            if (!model.Asset) continue;
            const Asset& asset = *model.Asset;
            for (uint32_t i = 0; i < asset.HierarchySpan.Count; i++)
            {
                const HierarchyNode& node = sceneCtx.AssetHierarchy.Get(asset.HierarchySpan.Start + i);
                Scene::MarkTransformDirty(sceneCtx, model.TransformSpan.Start + i, tc.TransformID, node.SkinJointIndex);
            }
        }
        sceneCtx.DirtyEntityTransforms.clear();


        // Harvest frame context bits from returning slot
        // The returning 'slot' from render thread has been stamped with
        // which frame context index was last rendered using it (LastFrameContextBit).
        // Take all the dirty transforms in this slot, and |= the LastFrameContextBit to it.
        // When a dirty transform's FrameContextBit is full, it means that the render thread has filled
        // all its gpu buffers with the new info, so we can stop sending it this transform. 
        for (auto& dirty : sceneData.DirtyTransforms)
        {
            auto it = sceneCtx.DirtyInstanceTransformLookup.find(dirty.InstanceID);
            if (it != sceneCtx.DirtyInstanceTransformLookup.end()) {
                sceneCtx.DirtyInstanceTransforms[it->second].FrameContextBit |= sceneData.LastFrameContextBit;
            }
        }


        // Removal pass
      
        for (int i = (int)sceneCtx.DirtyInstanceTransforms.size() - 1; i >= 0; i--){ 
            // Removing dirty transforms whos  frame context bit is full 
            // Swap to the back, then pop, to avoid shifting everything around
            // TODO: un hardcode the 3 bit for 3 slots incase we want to use a different number of slots
            if (sceneCtx.DirtyInstanceTransforms[i].FrameContextBit == 0b111)  {
                uint32_t id        = sceneCtx.DirtyInstanceTransforms[i].InstanceID;
                uint32_t lastIndex = sceneCtx.DirtyInstanceTransforms.size() - 1;
                if (i != lastIndex)
                {
                    std::swap(sceneCtx.DirtyInstanceTransforms[i], sceneCtx.DirtyInstanceTransforms[lastIndex]);
                    sceneCtx.DirtyInstanceTransformLookup[sceneCtx.DirtyInstanceTransforms[i].InstanceID] = i;
                }
                sceneCtx.DirtyInstanceTransforms.pop_back();
                sceneCtx.DirtyInstanceTransformLookup.erase(id);
            }
        }
  

        // Write fresh dirty list into slot
        sceneData.DirtyTransforms.clear();

        for (auto& info : sceneCtx.DirtyInstanceTransforms)
        {
            Maths::Mat4 transform = sceneCtx.InstanceTransforms[info.InstanceID];

            // if this transform belongs to an entity with a transform, multiply it to convert to world space.
            if (info.EntityTransformID != INVALID_ID)
            {
                const TRSNode& entityTRS = sceneCtx.EntityTransforms[info.EntityTransformID];
                transform = entityTRS.ToMatrix() * transform;
            }
             // if this transform has a corresponding SkinJointIndex (ie, an inverse bind matrix for skinnin)
            // then mutliply by that before sending to render thread
            if (info.SkinJointIndex != INVALID_ID)
            {
                const SkinJoint& sj = sceneCtx.AssetSkinJoints.Get(info.SkinJointIndex);
                transform = transform * sj.InverseBindMatrix;
            }
            sceneData.DirtyTransforms.push_back({ info.InstanceID, transform });
        }
        //LOG("DirtyTransforms: {}", scene.DirtyInstanceTransforms.size()); 
    }

    void MarkMaterialDirty(SceneContext& scene, uint32_t id)
    {   
        // similar to the transforms, but materials can have varying size
        // so the id is first resolved to the byte offset through the
        // InstanceMaterials to find the 'allocated' byte offset    
        // The allocated size can be got from the variant
        uint32_t byteOffset = scene.InstanceMaterials[id].ByteSpan.Start;

        auto it = scene.DirtyInstanceMaterialLookup.find(byteOffset);
        if (it != scene.DirtyInstanceMaterialLookup.end())
            scene.DirtyInstanceMaterials[it->second].FrameContextBit = 0;
        else
        {
            uint32_t index = static_cast<uint32_t>(scene.DirtyInstanceMaterials.size());
            scene.DirtyInstanceMaterials.push_back({ id, byteOffset, 0 });
            scene.DirtyInstanceMaterialLookup[byteOffset] = index;
        }
    }
    
    void FlushDirtyMaterials(SceneContext& scene, SceneData& sceneData)
    {
        // Harvest frame context bits from returning slot
        for (auto& dirty : sceneData.DirtyMaterials)
        {
            auto it = scene.DirtyInstanceMaterialLookup.find(dirty.InstanceByteOffset);
            if (it != scene.DirtyInstanceMaterialLookup.end())
                scene.DirtyInstanceMaterials[it->second].FrameContextBit |= sceneData.LastFrameContextBit;
        }
    
        // Removal pass

        for (int i = (int)scene.DirtyInstanceMaterials.size() - 1; i >= 0; i--)
        {
            if (scene.DirtyInstanceMaterials[i].FrameContextBit == 0b111)
            {
                uint32_t byteOffset        = scene.DirtyInstanceMaterials[i].InstanceByteOffset;
                uint32_t lastIndex = static_cast<uint32_t>(scene.DirtyInstanceMaterials.size() - 1);
                if (static_cast<uint32_t>(i) != lastIndex)
                {
                    std::swap(scene.DirtyInstanceMaterials[i], scene.DirtyInstanceMaterials[lastIndex]);
                    scene.DirtyInstanceMaterialLookup[scene.DirtyInstanceMaterials[i].InstanceByteOffset] = i;
                }
                scene.DirtyInstanceMaterials.pop_back();
                scene.DirtyInstanceMaterialLookup.erase(byteOffset);
            }
        }
       
    
        // Tick deferred frees and release spans that have cycled through all frame contexts      
        // 
        for (auto& deferred : scene.DeferredMaterialFrees)
            deferred.FrameContextBit |= sceneData.LastFrameContextBit;
    
        for (int i = (int)scene.DeferredMaterialFrees.size() - 1; i >= 0; i--)
        {
            if (scene.DeferredMaterialFrees[i].FrameContextBit == 0b111)
            {
                scene.MaterialInstanceAllocator.Free(scene.DeferredMaterialFrees[i].ByteSpan);
                scene.DeferredMaterialFrees.erase(scene.DeferredMaterialFrees.begin() + i);
            }
        }
    
        // Write fresh dirty list into slot — now uses ByteOffset instead of ID
        sceneData.DirtyMaterials.clear();
        for (auto& info : scene.DirtyInstanceMaterials)
        {
            auto& instance = scene.InstanceMaterials[info.InstanceID];
            sceneData.DirtyMaterials.push_back({ instance.ByteSpan.Start, instance.Data });
        }
        //LOG("DirtyMaterials: {}", scene.DirtyInstanceMaterials.size());
    }

    void ProcessAssetCommands(SceneContext& sceneCtx)
    {
        HierarchyCommands::ProcessCommands    (sceneCtx.AssetHierarchy);
        PrimitiveCommands::ProcessCommands    (sceneCtx.AssetPrimitives);
        TRSCommands::ProcessCommands          (sceneCtx.AssetTransforms);
        BoundingSphereCommands::ProcessCommands(sceneCtx.AssetBoundingSpheres);
        MaterialCommands::ProcessCommands     (sceneCtx.AssetMaterials);
        SkinJointCommands::ProcessCommands    (sceneCtx.AssetSkinJoints);
        sceneCtx.Assets.Tick();
    } 


    void UpdatePendingComponents(SceneContext& sceneCtx)
    {
        for (auto it = sceneCtx.PendingComponents.begin(); it != sceneCtx.PendingComponents.end(); )
        {
            if (it->AddComponentCondition())
            {
                it->AddComponentFunction();
                //LOG("Component condition met, removing from pending list");
                it = sceneCtx.PendingComponents.erase(it);
            }
            else
            {
                ++it;
            }
        }
    }
}