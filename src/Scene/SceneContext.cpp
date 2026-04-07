#include "SceneContext.h"

#include "UploadContext.h"
#include "GeometryManager.h"
#include "TextureManager.h"  
#include "Log.h"

#include "ModelInstanceComponent.h"
#include "TransformComponent.h"  
#include "Timer.h"

namespace Scene
{
    void InitContext(SceneContext& sceneCtx, Renderer::UploadContext& upCtx) {

        sceneCtx.Assets.OnLoad = [&upCtx](std::shared_ptr<PendingAsset> pending) {
            AssetCommand cmd = AssetCommands::Load{ pending };
            upCtx.AssetTasks.push(cmd);
        }; 

        sceneCtx.Assets.OnFree = [&upCtx](std::shared_ptr<PendingAsset> pending) {
            AssetCommand cmd = AssetCommands::Free{ pending };
            upCtx.AssetTasks.push(cmd);
        };

    }  










//    void BuildSceneObjects(SceneContext& scene, SceneData& sceneData)
//    {   
//        auto frustum = BuildFrustum(sceneData.ProjectionMatrix * sceneData.ViewMatrix);
//
//        // FOR EACH ENTITY WITH A MODEL INSTANCE COMPONENT
//        auto entityView = scene.Entities.view<ModelInstanceComponent, TransformComponent>();
//        for (auto entityID : entityView)
//        {
//            auto& model = entityView.get<ModelInstanceComponent>(entityID);
//            if (!model.Asset) continue;
//            const Asset& asset = *model.Asset;
//            // FOR EACH NODE OF THE ASSET
//            for (uint32_t i = 0; i < asset.HierarchySpan.Count; i++)
//            {
//                const HierarchyNode& node = scene.AssetHierarchy.Get(asset.HierarchySpan.Start + i);
//                if (node.PrimitiveSpan.Count == 0) continue;
//                const glm::mat4& instanceTransform = scene.InstanceTransforms[model.TransformSpan.Start + i]; 
//                
//                // FOR EACH 'MESH' PRIMITIVE OF THE NODE
//                for (uint32_t p = 0; p < node.PrimitiveSpan.Count; p++)
//                {
//                    const Primitive& prim = scene.AssetPrimitives.Get(node.PrimitiveSpan.Start + p);
//
//                    if (prim.GeometryID == INVALID_ID) continue;
//
//                    // Frustum culling per primitive
//                    if (prim.BoundingSphereID != INVALID_ID)
//                    {
//                        const BoundingSphere& sphere = scene.AssetBoundingSpheres.Get(prim.BoundingSphereID);
//
//                        float maxScaleSq = glm::max(
//                            glm::dot(glm::vec3(instanceTransform[0]), glm::vec3(instanceTransform[0])),
//                            glm::max(
//                                glm::dot(glm::vec3(instanceTransform[1]), glm::vec3(instanceTransform[1])),
//                                glm::dot(glm::vec3(instanceTransform[2]), glm::vec3(instanceTransform[2]))
//                            )
//                        );
//
//                        glm::vec3 worldCenter = glm::vec3(instanceTransform * glm::vec4(glm::vec3(sphere), 1.0f));
//                        float     radiusSq    = sphere.w * sphere.w * maxScaleSq;
//
//                        if (!SphereInFrustum(frustum, worldCenter, radiusSq))
//                            continue;
//                    }
//
//                    uint32_t localIndex    = prim.MaterialID - asset.MaterialSpan.Start;
//                    uint32_t instanceIndex = model.MaterialSpan.Start + localIndex;
//
//                    SceneObject obj;
//                    obj.GeometryID         = prim.GeometryID;
//                    obj.MaterialByteOffset = scene.InstanceMaterials[instanceIndex].ByteSpan.Start;
//                    obj.TransformID        = model.TransformSpan.Start + i;
//                    obj.SkinID             = node.SkinIndex != INVALID_ID
//                                            ? asset.SkinSpan.Start + node.SkinIndex
//                                            : INVALID_ID;
//
//                    MaterialType matType = GetMaterialType(scene.InstanceMaterials[instanceIndex].Data);
//                    obj.Pipeline         = (uint32_t)FindPipeline(prim.VertexID, matType);
//
//                    sceneData.Batches.Add(obj);
//                }
//            }
//        }
//    } 



void BuildSceneObjects(SceneContext& scene, SceneData& sceneData)
{   
    //uint64_t tBuildStart = Timer::GetGlobalTicksNS();


    auto& batches = sceneData.Batches; 

    scene.MainPassBuilder.SetPass(batches.MainPass);
    scene.MainPassBuilder.Clear();
    scene.ShadowPassBuilder.SetPass(batches.ShadowPass);
    scene.ShadowPassBuilder.Clear();
    scene.DepthPassBuilder.SetPass(batches.DepthPrePass);
    scene.DepthPassBuilder.Clear(); 

   
    auto mainPass = &scene.MainPassBuilder;


    auto mainFrustum = BuildFrustum(sceneData.ProjectionMatrix * sceneData.ViewMatrix);
    // auto lightFrustum = BuildFrustum(lightProjection * lightView);

    auto entityView = scene.Entities.view<ModelInstanceComponent, TransformComponent>();
    for (auto entityID : entityView)
    {
        auto& model = entityView.get<ModelInstanceComponent>(entityID);
        if (!model.Asset) continue;
        const Asset& asset = *model.Asset;

        for (uint32_t i = 0; i < asset.HierarchySpan.Count; i++)
        {
            const HierarchyNode& node = scene.AssetHierarchy.Get(asset.HierarchySpan.Start + i);
            if (node.PrimitiveSpan.Count == 0) continue;
            const glm::mat4& instanceTransform = scene.InstanceTransforms[model.TransformSpan.Start + i];

            for (uint32_t p = 0; p < node.PrimitiveSpan.Count; p++)
            {
                const Primitive& prim = scene.AssetPrimitives.Get(node.PrimitiveSpan.Start + p);
                if (prim.GeometryID == INVALID_ID) continue;

                bool inMainFrustum   = true;
                bool inShadowFrustum = false;

                if (prim.BoundingSphereID != INVALID_ID)
                {
                    const BoundingSphere& sphere = scene.AssetBoundingSpheres.Get(prim.BoundingSphereID);

                    float maxScaleSq = glm::max(
                        glm::dot(glm::vec3(instanceTransform[0]), glm::vec3(instanceTransform[0])),
                        glm::max(
                            glm::dot(glm::vec3(instanceTransform[1]), glm::vec3(instanceTransform[1])),
                            glm::dot(glm::vec3(instanceTransform[2]), glm::vec3(instanceTransform[2]))));

                    glm::vec3 worldCenter = glm::vec3(instanceTransform * glm::vec4(glm::vec3(sphere), 1.0f));
                    float     radiusSq    = sphere.w * sphere.w * maxScaleSq;

                    inMainFrustum   = SphereInFrustum(mainFrustum, worldCenter, radiusSq);
                    // inShadowFrustum = SphereInFrustum(lightFrustum, worldCenter, radiusSq);
                }

                if (!inMainFrustum && !inShadowFrustum) continue;

                uint32_t localIndex    = prim.MaterialID - asset.MaterialSpan.Start;
                uint32_t instanceIndex = model.MaterialSpan.Start + localIndex;
                uint32_t pipelineID    = (uint32_t)FindPipeline(prim.VertexID, GetMaterialType(scene.InstanceMaterials[instanceIndex].Data));

                SceneObject obj;
                obj.VertexType         = (uint32_t)prim.VertexID;
                obj.GeometryID         = prim.GeometryID;
                obj.MaterialByteOffset = scene.InstanceMaterials[instanceIndex].ByteSpan.Start;
                obj.TransformID        = model.TransformSpan.Start + i;
                obj.SkinID             = node.SkinIndex != INVALID_ID ? asset.SkinSpan.Start + node.SkinIndex : INVALID_ID;
                obj.Flags              = (uint32_t)ObjectFlags::CastShadows | (uint32_t)ObjectFlags::ReceiveShadows;
                if (inMainFrustum)   obj.Flags |= (uint32_t)ObjectFlags::InMainFrustum;
                if (inShadowFrustum) obj.Flags |= (uint32_t)ObjectFlags::InShadowFrustum;

                uint32_t denseP = mainPass->GetOrAddPipeline(pipelineID);
                uint32_t denseG = mainPass->GetOrAddGeo(obj.GeometryID, denseP);
                mainPass->Add(denseP, denseG, obj);
            }
        }
    }
    //LOG("BuildSceneObjects Build: {:.3f}ms", (Timer::GetGlobalTicksNS() - tBuildStart) / 1000000.0);

    //uint64_t tFlattenStart = Timer::GetGlobalTicksNS();
    for (uint32_t p = 0; p < mainPass->Temp.size(); p++)
    {
        for (uint32_t g = 0; g < mainPass->Temp[p].size(); g++)
        {
            for (auto& obj :mainPass->Temp[p][g])
            {
                uint32_t idx = (uint32_t)batches.Objects.size();
                batches.Objects.push_back(obj);



                //  Main pass + Depth pre pass
                if (obj.Flags & (uint32_t)ObjectFlags::InMainFrustum)
                {
                    batches.MainPass.Instances[p][g].push_back(idx);

                    // uint32_t depthPipeline = ShadowPipelineFor(obj.VertexType); // same logic — vertex type only
                    // uint32_t depthP        = depthBuilder.GetOrAddPipeline(depthPipeline);
                    // uint32_t depthG        = depthBuilder.GetOrAddGeo(obj.GeometryID, depthP);
                    // batches.DepthPrePass.Instances[depthP][depthG].push_back(idx);
                }

                // Shadow pass
                // if ((obj.Flags & (uint32_t)ObjectFlags::InShadowFrustum) &&
                //     (obj.Flags & (uint32_t)ObjectFlags::CastShadows))
                // {
                //     uint32_t shadowPipeline = ShadowPipelineFor(obj.VertexType);
                //     uint32_t shadowP        = shadowBuilder.GetOrAddPipeline(shadowPipeline);
                //     uint32_t shadowG        = shadowBuilder.GetOrAddGeo(obj.GeometryID, shadowP);
                //     batches.ShadowPass.Instances[shadowP][shadowG].push_back(idx);
                // }
            }
        }
    }  

    //LOG("BuildSceneObjects Flatten: {:.3f}ms", (Timer::GetGlobalTicksNS() - tFlattenStart) / 1000000.0);
}










    void MarkTransformDirty(SceneContext& scene, uint32_t id)
    {   
        // look up transform id, reset frame context bit to 0, 
        // indicating that this id has not yet cycled through all frame context slots   
        // if the id is not found, then add it to the list of dirty transforms, while
        // also setting the frame context bit to 0
        auto it = scene.DirtyInstanceTransformLookup.find(id);
        if (it != scene.DirtyInstanceTransformLookup.end())
            scene.DirtyInstanceTransforms[it->second].FrameContextBit = 0;
        else
        {
            uint32_t index = scene.DirtyInstanceTransforms.size();
            scene.DirtyInstanceTransforms.push_back({ id, 0 });
            scene.DirtyInstanceTransformLookup[id] = index;
        }
    }

    void FlushDirtyTransforms(SceneContext& scene, SceneData& sceneData)
    {
        // Harvest frame context bits from returning slot
        // The returning 'slot' from render thread has been stamped with
        // which frame context index was last rendered using it (LastFrameContextBit).
        // Take all the dirty transforms in this slot, and |= the LastFrameContextBit to it.
        // When a dirty transform's FrameContextBit is full, it means that the render thread has filled
        // all its gpu buffers with the new info, so we can stop sending it this transform. 
        for (auto& dirty : sceneData.DirtyTransforms)
        {
            auto it = scene.DirtyInstanceTransformLookup.find(dirty.InstanceID);
            if (it != scene.DirtyInstanceTransformLookup.end())
                scene.DirtyInstanceTransforms[it->second].FrameContextBit |= sceneData.LastFrameContextBit;
        }


        // Removal pass
      
        for (int i = (int)scene.DirtyInstanceTransforms.size() - 1; i >= 0; i--){ 
            // Removing dirty transforms whos  frame context bit is full 
            // Swap to the back, then pop, to avoid shifting everything around
            // TODO: un hardcode the 3 bit for 3 slots incase we want to use a different number of slots
            if (scene.DirtyInstanceTransforms[i].FrameContextBit == 0b111)  {
                uint32_t id        = scene.DirtyInstanceTransforms[i].InstanceID;
                uint32_t lastIndex = scene.DirtyInstanceTransforms.size() - 1;
                if (i != lastIndex)
                {
                    std::swap(scene.DirtyInstanceTransforms[i], scene.DirtyInstanceTransforms[lastIndex]);
                    scene.DirtyInstanceTransformLookup[scene.DirtyInstanceTransforms[i].InstanceID] = i;
                }
                scene.DirtyInstanceTransforms.pop_back();
                scene.DirtyInstanceTransformLookup.erase(id);
            }
        }
  

        // Write fresh dirty list into slot
        sceneData.DirtyTransforms.clear();
        for (auto& info : scene.DirtyInstanceTransforms)
            sceneData.DirtyTransforms.push_back({ info.InstanceID, scene.InstanceTransforms[info.InstanceID] });
        LOG("DirtyTransforms: {}", scene.DirtyInstanceTransforms.size());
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
        LOG("DirtyMaterials: {}", scene.DirtyInstanceMaterials.size());
    }








    void ProcessHierarchyCommands(SceneContext& sceneCtx)
    {
        HierarchyPacket packet;
        while (sceneCtx.AssetHierarchy.GetNextCommandPacket(packet))
        {
            for (auto& cmd : packet.Commands)
            {   
                if (std::holds_alternative<HierarchyCommands::Ready>(cmd))
                {
                    auto& task = std::get<HierarchyCommands::Ready>(cmd);  

                    
                    LOG("Hierarchy ready, span [{}, {}], {} nodes", 
                    task.Pending->Info.HierarchySpan.Start,
                    task.Pending->Info.HierarchySpan.Count,
                    task.Pending->Resources.HierarchyNodes.size()); 


                    auto& span = task.Pending->Info.HierarchySpan;
                    for (uint32_t i = 0; i < span.Count; i++)
                        sceneCtx.AssetHierarchy.Get(span.Start + i) = std::move(task.Pending->Resources.HierarchyNodes[i]);
                    task.Pending->DecrementPending();
                }
                else if (std::holds_alternative<HierarchyCommands::Destroy>(cmd))
                {
                    auto& task = std::get<HierarchyCommands::Destroy>(cmd);
                    sceneCtx.AssetHierarchy.AddRecycle(task.Pending->Info.HierarchySpan);
                    task.Pending->DecrementPending();
                }
            }
        }
        sceneCtx.AssetHierarchy.CommitRecycles();
    }
    void ProcessPrimitiveCommands(SceneContext& sceneCtx)
    {
        PrimitivePacket packet;
        while (sceneCtx.AssetPrimitives.GetNextCommandPacket(packet))
        {
            for (auto& cmd : packet.Commands)
            {
                if (std::holds_alternative<PrimitiveCommands::Ready>(cmd))
                {
                    auto& task = std::get<PrimitiveCommands::Ready>(cmd);
                    auto& span = task.Pending->Info.PrimitiveSpan;
                    LOG("Primitives ready, span [{}, {}], {} primitives", span.Start, span.Count, task.Pending->Resources.Primitives.size());
                    for (uint32_t i = 0; i < span.Count; i++)
                        sceneCtx.AssetPrimitives.Get(span.Start + i) = std::move(task.Pending->Resources.Primitives[i]);
                    task.Pending->DecrementPending();
                }
                else if (std::holds_alternative<PrimitiveCommands::Destroy>(cmd))
                {
                    auto& task = std::get<PrimitiveCommands::Destroy>(cmd);
                    sceneCtx.AssetPrimitives.AddRecycle(task.Pending->Info.PrimitiveSpan);
                    task.Pending->DecrementPending();
                }
            }
        }
        sceneCtx.AssetPrimitives.CommitRecycles();
    }
    void ProcessTRSCommands(SceneContext& sceneCtx)
    {
        TRSPacket packet;
        while (sceneCtx.AssetTransforms.GetNextCommandPacket(packet))
        {
            for (auto& cmd : packet.Commands)
            {
                if (std::holds_alternative<TRSCommands::Ready>(cmd))
                {
                    auto& task = std::get<TRSCommands::Ready>(cmd);
                    auto& span = task.Pending->Info.TRSSpan; 
                    LOG("TRS ready, span [{}, {}], {} nodes", span.Start, span.Count, task.Pending->Resources.TRSNodes.size());

                    for (uint32_t i = 0; i < span.Count; i++)
                        sceneCtx.AssetTransforms.Get(span.Start + i) = std::move(task.Pending->Resources.TRSNodes[i]);
                    task.Pending->DecrementPending();
                }
                else if (std::holds_alternative<TRSCommands::Destroy>(cmd))
                {
                    auto& task = std::get<TRSCommands::Destroy>(cmd);
                    sceneCtx.AssetTransforms.AddRecycle(task.Pending->Info.TRSSpan);
                    task.Pending->DecrementPending();
                }
            }
        }
        sceneCtx.AssetTransforms.CommitRecycles();
    }

    void ProcessBoundingSphereCommands(SceneContext& sceneCtx)
    {
        BoundingSpherePacket packet;
        while (sceneCtx.AssetBoundingSpheres.GetNextCommandPacket(packet))
        {   
            for (auto& cmd : packet.Commands)
            {
                if (std::holds_alternative<BoundingSphereCommands::Ready>(cmd))
                {
                    auto& task = std::get<BoundingSphereCommands::Ready>(cmd);
                    auto& span = task.Pending->Info.BoundingSphereSpan; 
                    LOG("Bounding spheres ready, span [{}, {}], {} nodes", span.Start, span.Count, task.Pending->Resources.BoundingSpheres.size());

                    for (uint32_t i = 0; i < span.Count; i++)
                        sceneCtx.AssetBoundingSpheres.Get(span.Start + i) = std::move(task.Pending->Resources.BoundingSpheres[i]);
                    task.Pending->DecrementPending();
                }
                else if (std::holds_alternative<BoundingSphereCommands::Destroy>(cmd))
                {
                    auto& task = std::get<BoundingSphereCommands::Destroy>(cmd);
                    sceneCtx.AssetBoundingSpheres.AddRecycle(task.Pending->Info.BoundingSphereSpan);
                    task.Pending->DecrementPending();
                }
            }
        }
        sceneCtx.AssetBoundingSpheres.CommitRecycles();
    }
    void ProcessMaterialCommands(SceneContext& sceneCtx)
    {
        MaterialPacket packet;
        while (sceneCtx.AssetMaterials.GetNextCommandPacket(packet))
        {
            for (auto& cmd : packet.Commands)
            {
                if (std::holds_alternative<MaterialCommands::Ready>(cmd))
                {
                    auto& task = std::get<MaterialCommands::Ready>(cmd);
                    auto& span = task.Pending->Info.MaterialSpan; 
                    LOG("Materials ready, span [{}, {}], {} materials", span.Start, span.Count, task.Pending->Resources.Materials.size());
                    for (uint32_t i = 0; i < span.Count; i++)
                        sceneCtx.AssetMaterials.Get(span.Start + i) = std::move(task.Pending->Resources.Materials[i]);
                    task.Pending->DecrementPending();
                }
                else if (std::holds_alternative<MaterialCommands::Destroy>(cmd))
                {
                    auto& task = std::get<MaterialCommands::Destroy>(cmd);
                    sceneCtx.AssetMaterials.AddRecycle(task.Pending->Info.MaterialSpan);
                    task.Pending->DecrementPending();
                }
            }
        }
        sceneCtx.AssetMaterials.CommitRecycles();
    }

    void ProcessSkinJointCommands(SceneContext& sceneCtx)
    {
        SkinJointPacket packet;
        while (sceneCtx.AssetSkinJoints.GetNextCommandPacket(packet))
        {
            for (auto& cmd : packet.Commands)
            {
                if (std::holds_alternative<SkinJointCommands::Ready>(cmd))
                {
                    auto& task = std::get<SkinJointCommands::Ready>(cmd);
                    auto& span = task.Pending->Info.SkinJointSpan;
                    LOG("SkinJoints ready, span [{}, {}], {} joints", span.Start, span.Count, task.Pending->Resources.SkinJoints.size());
                    for (uint32_t i = 0; i < span.Count; i++)
                        sceneCtx.AssetSkinJoints.Get(span.Start + i) = std::move(task.Pending->Resources.SkinJoints[i]);
                    task.Pending->DecrementPending();
                }
                else if (std::holds_alternative<SkinJointCommands::Destroy>(cmd))
                {
                    auto& task = std::get<SkinJointCommands::Destroy>(cmd);
                    sceneCtx.AssetSkinJoints.AddRecycle(task.Pending->Info.SkinJointSpan);
                    task.Pending->DecrementPending();
                }
            }
        }
        sceneCtx.AssetSkinJoints.CommitRecycles();
    }

    void ProcessAssetCommands(SceneContext& sceneCtx)
    {
        ProcessHierarchyCommands(sceneCtx);
        ProcessPrimitiveCommands(sceneCtx);
        ProcessTRSCommands(sceneCtx); 
        ProcessBoundingSphereCommands(sceneCtx);
        ProcessMaterialCommands(sceneCtx);
        ProcessSkinJointCommands(sceneCtx);


        // Finalize any assets whose pending loads have all completed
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
