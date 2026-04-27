#include "Scene.h"
#include "SceneContext.h"
#include "UploadContext.h" 
#include "PhysicsContext.h"
#include "Physics.h"

#include "Input.h"

#include "Entity.h"
#include "ComponentRegistry.h"
#include "Log.h"

#include "Timer.h"    
#include "RenderFlags.h" 
#include "Animation.h"

#include "Camera.h"
#include "PerformanceViewerModel.h"

namespace Scene {


    
void BuildSceneObjects(SceneContext& scene, SceneData& sceneData)
{  
    auto t0 = Timer::GetGlobalTicksNS();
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
        
        if (asset.HierarchySpan.Count == 0) continue; 
        Maths::Mat4 rootMat = entityMat * scene.InstanceTransforms[model.TransformSpan.Start + 0];

        for (uint32_t i = 0; i < asset.HierarchySpan.Count; i++)
        {
            const HierarchyNode& node = scene.AssetHierarchy.Get(asset.HierarchySpan.Start + i);
            //LOG("Node {} Name='{}' SkinIndex={} PrimitiveCount={}", i, node.Name, node.SkinIndex, node.PrimitiveSpan.Count);
            //LOG("SkinSpan: Start={} Count={}", asset.SkinSpan.Start, asset.SkinSpan.Count);
            if (node.PrimitiveSpan.Count == 0) continue;
            const Maths::Mat4 instanceTransform = (i == 0) 
                    ? entityMat * scene.InstanceTransforms[model.TransformSpan.Start + i]
                    : rootMat * scene.InstanceTransforms[model.TransformSpan.Start + i];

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

                    if (aabb) {  aabb->Expand(worldCenter, sqrt(radiusSq)); }
                    inMainFrustum = SphereInFrustum(mainFrustum, worldCenter, radiusSq);
                }
                if (inMainFrustum || inShadowFrustum) {
                    anyVisible = true;
                    if (entityFlags) entityFlags->IsVisible = true;
                }
                else { 
                    if (entityFlags) entityFlags->IsVisible = false;
                    continue;
                }
                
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


    auto t1 = Timer::GetGlobalTicksNS();  
    PerformanceViewer::Get()->SceneBuildMs.Store((t1-t0)/1e6);
    //std::sort(batches.Objects.begin(), batches.Objects.end(),
    //    [](const SceneObject& a, const SceneObject& b)
    //    {
    //        uint32_t pA = a.PipelineID();
    //        uint32_t pB = b.PipelineID();
    //        if (pA != pB) return pA < pB;
    //        return a.GeometryID < b.GeometryID;
    //    });
        
}





    void MarkInstanceTransformDirty(SceneContext& scene, uint32_t id)
    {
        scene.InstanceTransformDirtyBitset.MarkBit(id);
        scene.InstanceTransformFrameContextBits[id] = 0;
    }

    void MarkInstanceTransformDirtyRange(SceneContext& scene, uint32_t start, uint32_t count)
    {
        scene.InstanceTransformDirtyBitset.MarkBitRange(start, count);
        memset(&scene.InstanceTransformFrameContextBits[start], 0, count);
    } 

    void FlushDirtyInstanceTransforms(SceneContext& sceneCtx, SceneData& sceneData, PhysicsContext& physicsCtx)
    {   
        auto t0 = Timer::GetGlobalTicksNS();

        //LOG("FlushDirtyInstanceTransforms: entity loop start"); 
        uint32_t totalTransforms = 0;
        sceneCtx.EntityScratchBuffer.clear();
        sceneCtx.SpanScratchBuffer.clear();
        
        auto view = entt::basic_view{sceneCtx.DirtyEntityTransforms, sceneCtx.Entities.storage<ModelInstanceComponent>()};         
        for (auto entityID : view)
        {
            auto& modelInstance  = sceneCtx.Entities.get<ModelInstanceComponent>(entityID);
            auto& tc    = sceneCtx.Entities.get<TransformComponent>(entityID);
            if (!modelInstance.Asset) continue;     
            const Asset& asset = *modelInstance.Asset; 
            const TRSNode& trs = sceneCtx.EntityTransforms[tc.TransformID];   
            if (auto* physics = sceneCtx.Entities.try_get<PhysicsRigidBodyComponent>(entityID))  {   
                if (physics->UserMovedTransform) {       
                    physics->ValidAtSceneSyncID = sceneCtx.SceneSyncID;
                    physicsCtx.Bodies.AddCommand(
                        PhysicsBodyCommands::SetTransform{
                        {physics->BodyID, 1}, 
                        trs.Translation, 
                        trs.Rotation
                    });
                }
                physics->UserMovedTransform = false;
            } 
            // Collect entities for later multithreadin
            sceneCtx.EntityScratchBuffer.push_back((uint32_t)entityID);
            // output offset for this entity, ie, where in the 'dirty transform' 
            sceneCtx.SpanScratchBuffer.push_back(totalTransforms); 
            totalTransforms += modelInstance.TransformSpan.Count;

            // Set frame context bits to 0, ie, this transform has been freshly dirtied, so no frame contexts on the render thread 
            // have seen the new data.  
            memset(&sceneCtx.InstanceTransformFrameContextBits[modelInstance.TransformSpan.Start], 0, modelInstance.TransformSpan.Count);
            // Since we already pushed the updated transforms to the exchange, we can remove their 'dirty' state from the bitset
            sceneCtx.InstanceTransformDirtyBitset.ClearBitRange(modelInstance.TransformSpan.Start, modelInstance.TransformSpan.Count);
        } 


        auto t1 = Timer::GetGlobalTicksNS();  
        //sceneData.DirtyTransforms.clear();
        if (totalTransforms > sceneData.DirtyInstanceTransforms.size()) {
            // sceneData.DirtyTransforms.resize(totalTransforms);
            sceneData.DirtyInstanceTransforms.resize(totalTransforms);
            sceneData.DirtyInstanceTransformIDs.resize(totalTransforms);
        }
        //sceneData.DirtyTransforms.resize(totalTransforms); 

       //   // Set up for multithreading
        uint32_t entityCount = (uint32_t)sceneCtx.EntityScratchBuffer.size();
        uint32_t threadCount = sceneCtx.WorkerThreadPool.ThreadCount();
        uint32_t chunkSize   = (entityCount + threadCount - 1) / threadCount;

        struct SharedFlushContext
        {
            const uint32_t* Entities;
            const uint32_t* OutputOffsets;
            SceneContext*   SceneCtx;
            Maths::Mat4x3*  OutputTransforms;
            uint32_t*       OutputIDs;
        };

        struct FlushTransformJob
        {
            SharedFlushContext* Shared;
            uint32_t            Begin;
            uint32_t            End;
        };

        auto FlushTask = [](FlushTransformJob job)
        {
            SceneContext& sceneCtx = *job.Shared->SceneCtx;
            for (uint32_t e = job.Begin; e < job.End; e++)
            {
                entt::entity entityID  = (entt::entity)job.Shared->Entities[e];
                uint32_t     outputIdx = job.Shared->OutputOffsets[e];
                auto& modelInstance    = sceneCtx.Entities.get<ModelInstanceComponent>(entityID);
                auto& tc               = sceneCtx.Entities.get<TransformComponent>(entityID);
                if (!modelInstance.Asset) continue;
                const Asset&   asset     = *modelInstance.Asset;
                const TRSNode& trs       = sceneCtx.EntityTransforms[tc.TransformID];
                Maths::Mat4    entityMat = trs.ToMatrix();
                for (uint32_t i = 0; i < modelInstance.TransformSpan.Count; i++)
                {
                    uint32_t    id        = modelInstance.TransformSpan.Start + i;
                    Maths::Mat4 transform = entityMat * sceneCtx.InstanceTransforms[id];
                    uint32_t    skinIdx   = asset.PerNodeSkinJointIndex[i];
                    if (skinIdx != INVALID_ID)
                    {
                        const SkinJoint& sj = sceneCtx.AssetSkinJoints.Get(skinIdx);
                        transform           = transform * sj.InverseBindMatrix.ToMat4();
                    }
                    job.Shared->OutputTransforms[outputIdx + i] = Maths::Mat4x3::FromMat4(transform);
                    job.Shared->OutputIDs[outputIdx + i]        = id;
                }
            }
        };

        SharedFlushContext shared;
        shared.Entities         = sceneCtx.EntityScratchBuffer.data();
        shared.OutputOffsets    = sceneCtx.SpanScratchBuffer.data();
        shared.SceneCtx         = &sceneCtx;
        shared.OutputTransforms = sceneData.DirtyInstanceTransforms.data();
        shared.OutputIDs        = sceneData.DirtyInstanceTransformIDs.data();

        for (uint32_t t = 0; t < threadCount; t++)
        {
            uint32_t begin = t * chunkSize;
            uint32_t end   = Maths::Min(begin + chunkSize, entityCount);
            if (begin >= entityCount) break;

            FlushTransformJob job;
            job.Shared = &shared;
            job.Begin  = begin;
            job.End    = end;

            sceneCtx.WorkerThreadPool.Submit(t, [job, FlushTask]() { FlushTask(job); });
        }
        sceneCtx.WorkerThreadPool.WaitAll();

        // single threaded version
        // for (auto entityID : view)
        // {
        //     auto& modelInstance  = sceneCtx.Entities.get<ModelInstanceComponent>(entityID);
        //     auto& tc    = sceneCtx.Entities.get<TransformComponent>(entityID);
        //     if (!modelInstance.Asset) continue; 
        //     const Asset& asset = *modelInstance.Asset; 
        //     const TRSNode& trs = sceneCtx.EntityTransforms[tc.TransformID];   
        //     Maths::Mat4 entityMat = trs.ToMatrix();
        //     for (uint32_t i = 0; i < modelInstance.TransformSpan.Count; i++)
        //     {
        //         uint32_t id = modelInstance.TransformSpan.Start + i;
        //         Maths::Mat4 transform = entityMat * sceneCtx.InstanceTransforms[id];
        // 
        //         uint32_t skinJointIdx = asset.PerNodeSkinJointIndex[i];
        //         if (skinJointIdx != INVALID_ID)
        //         {
        //             const SkinJoint& sj = sceneCtx.AssetSkinJoints.Get(skinJointIdx);
        //             transform = transform * sj.InverseBindMatrix;
        //         }
        // 
        //         sceneData.DirtyTransforms.push_back({ id, transform });
        //     }
        // 
        // } 

        //LOG("FlushDirtyInstanceTransforms: entity loop done, DirtyTransforms.size={}", sceneData.DirtyTransforms.size());


        // clear the reactive entt storage
        sceneCtx.DirtyEntityTransforms.clear(); 


        // Collect all dirty ids from bitset into dense list
        sceneCtx.InstanceTransformDirtyList.clear();

        // anything that the previous loop modified and already pushed to the exchange, has been marked clean
        // so it will be excluded
        sceneCtx.InstanceTransformDirtyBitset.CollectAll(sceneCtx.InstanceTransformDirtyList);   

        //LOG("FlushDirtyInstanceTransforms: CollectAll done, DirtyList.size={}", sceneCtx.InstanceTransformDirtyList.size());
        // Write remaining dirty transforms into the slot
        // This will be transforms that have been marked dirty, but didn't go through the 
        // dirty entity transform system, ie, things without 'entity' transforms, or
        // things that belong to a different system, and have been marked dirty.
        for (uint32_t id : sceneCtx.InstanceTransformDirtyList)  {
            sceneData.DirtyInstanceTransforms.push_back(Maths::Mat4x3::FromMat4(sceneCtx.InstanceTransforms[id]));
            sceneData.DirtyInstanceTransformIDs.push_back(id);
        } 
        auto t2 = Timer::GetGlobalTicksNS();  
        
        PerformanceViewer::Get()->SceneEntityTransformMs.Store((t1-t0)/1e6);
        PerformanceViewer::Get()->SceneFlushTransformMs.Store((t2-t1 )/1e6); 
        //LOG("FlushDirtyInstanceTransforms: done, DirtyTransforms.size={}", sceneData.DirtyTransforms.size()); 
        //LOG("TotalTransforms: {}",totalTransforms);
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

    void ApplyPhysics(SceneContext& sceneCtx, PhysicsContext& physicsCtx)
    {
        if (!physicsCtx.Exchange.Consume()) {
            //LOG("ApplyPhysics - no snapshot");
            return;
        }
        auto t0 = Timer::GetGlobalTicksNS();
        //LOG("ApplyPhysics - consuming snapshot");
        auto& snapshot = *physicsCtx.Exchange.GetConsumer();
        
        auto view = sceneCtx.Entities.view<PhysicsRigidBodyComponent, TransformComponent>();
        for (auto entityID : view)
        {
            auto& physics = view.get<PhysicsRigidBodyComponent>(entityID);
            if (snapshot.SceneSyncID < physics.ValidAtSceneSyncID) continue;
            if (physics.MotionType == PhysicsMotionType::Static) continue;

            Entity entity = { entityID, &sceneCtx };

            auto& snap = snapshot.Bodies[physics.BodyID];
            //LOG("ApplyPhysics - body {} pos: {}, {}, {}", physics.BodySpan.Start + i, snap.Position.x, snap.Position.y, snap.Position.z);
            entity.SetPhysicsResult(snap.Position, snap.Rotation); 
            physics.UserMovedTransform = false;
        } 

        auto t1 = Timer::GetGlobalTicksNS();  
        PerformanceViewer::Get()->ApplyPhysicsMs.Store((t1-t0)/1e6);
    }




    void Begin(SceneContext& sceneCtx, SceneData& sceneData, PhysicsContext& physicsCtx, float deltaTime, double totalTime)
    {   
        auto t0 = Timer::GetGlobalTicksNS();
        sceneData.Batches.Clear();
        sceneCtx.SceneSyncID = sceneData.SyncID;
        sceneData.DeltaTime = deltaTime;
        sceneData.TotalTime = totalTime; 
        ProcessAssetCommands(sceneCtx);
        UpdatePendingComponents(sceneCtx);

        // Put recycled 'spans' back into the available list 
        physicsCtx.Bodies.PopRecycles();


        // Harvest frame context bits from returning slot
        // and clear from bitset if fully retired
        for (auto& dirtyID : sceneData.DirtyInstanceTransformIDs)
        {
            sceneCtx.InstanceTransformFrameContextBits[dirtyID] |= sceneData.LastFrameContextBit;
            if (sceneCtx.InstanceTransformFrameContextBits[dirtyID] == 0b111)
                {   
                    //sceneCtx.InstanceTransformFrameContextBits[dirtyID] = 0;
                    sceneCtx.InstanceTransformDirtyBitset.ClearBit(dirtyID);
                }
        }
        //LOG("FlushDirtyInstanceTransforms: harvest done");
        // Clear the slot ready for new data once frame context bits are updated
        sceneData.DirtyInstanceTransformIDs.clear(); 
        sceneData.DirtyInstanceTransforms.clear(); 

        auto t1 = Timer::GetGlobalTicksNS();  
        PerformanceViewer::Get()->SceneBeginMs.Store((t1-t0)/1e6);
    }

    void Update(SceneContext& sceneCtx, SceneData& sceneData, PhysicsContext& physicsCtx, Renderer::UploadContext& uploadCtx, float deltaTime)
    {
        auto t0 = Timer::GetGlobalTicksNS();
        ApplyPhysics(sceneCtx, physicsCtx);

  
        // --- Test entities ---
        static AssetHandle modelHandle  = sceneCtx.Assets.Load("damaged_helmet", "assets/examples/DamagedHelmet/glTF-Binary/DamagedHelmet.glb");
        static AssetHandle modelHandle2 = sceneCtx.Assets.Load("model2",         "assets/examples/Avocado/glTF-Binary/Avocado.glb");
        static AssetHandle modelHandle3 = sceneCtx.Assets.Load("model3",         "assets/examples/MosquitoInAmber/glTF-Binary/MosquitoInAmber.glb");
        static AssetHandle modelHandle4 = sceneCtx.Assets.Load("model4",         "assets/examples/SciFiHelmet/glTF/SciFiHelmet.gltf");
        static AssetHandle foxAsset     {};
        static Entity      FoxEntity    {};
        static Entity      SponzaEntity {};
        static Entity      FloorEntity  {};
        static bool initialized = false;
        if (!initialized) {
            initialized = true;

            std::shared_ptr<PendingAsset> fox_pending;
            TRSNode fox_node;
            fox_node.Scale    = { 0.05f, 0.05f, 0.05f };
            fox_node.Rotation = Maths::QuatFromEuler(Maths::Vec3(Maths::Radians(90.0f), 0.0f, 0.0f));
            foxAsset = sceneCtx.Assets.Load("Fox", "assets/examples/Fox/glTF/Fox.gltf", &fox_pending);
            uploadCtx.AssetTasks.push(AssetCommands::Load{ fox_pending, fox_node, std::nullopt });

            for (int i = 0; i < 30000; i ++) {
                FoxEntity = { sceneCtx.Entities.create(), &sceneCtx };
                FoxEntity.Add<NameComponent>("FoxSkinEntity");
                FoxEntity.Add<TransformComponent>();
                FoxEntity.SetPosition({1.654f + 16.25f*sinf(64654*i),1.335f+ 16.25f*sinf(864654*i+1684.111f),15.f + 5.f*sinf(654*i+122.6546f)});
                FoxEntity.Add<ModelInstanceComponent>(foxAsset);
                FoxEntity.Add<AABBComponent>();  
                FoxEntity.Add<EntityFlagsComponent>();
                auto fox_anim = FoxEntity.Add<AnimationComponent>();
                fox_anim->ClipIndex = 0;
                fox_anim->Playing   = true;  

                // Dynamic sphere on the fox entity
                PhysicsShape shape{};
                shape.Type = PhysicsShapeType::Sphere;
                shape.Sphere.Radius = 2.f;

                FoxEntity.Add<PhysicsRigidBodyComponent>(physicsCtx, 
                    shape, 
                    PhysicsMotionType::Dynamic,
                    1.0f, //abs(1.f+2.25f*sinf(64654*i)),
                    0.85f
                );


            }
             

            // Static floor plane 
            PhysicsShape plane_shape{};
            plane_shape.Type = PhysicsShapeType::Plane;

            // // flat
            // FloorEntity = { sceneCtx.Entities.create(), &sceneCtx };
            // FloorEntity.Add<TransformComponent>();
            // FloorEntity.SetPosition({0,0,-10});
            // FloorEntity.SetRotation(Maths::QuatFromEuler({0.f,0.0f,0.f}));
            // FloorEntity.Add<PhysicsRigidBodyComponent>(physicsCtx,
            //     plane_shape,
            //     PhysicsMotionType::Static,
            //     1.0f,
            //     1.0f
            // );  


            FloorEntity = { sceneCtx.Entities.create(), &sceneCtx };
            FloorEntity.Add<TransformComponent>();
            FloorEntity.SetPosition({0,0,-10});
            FloorEntity.SetRotation(Maths::QuatFromEuler({0.f,0.05f,0.f}));
            FloorEntity.Add<PhysicsRigidBodyComponent>(physicsCtx,
                plane_shape,
                PhysicsMotionType::Static,
                1.0f,
                1.0f
            );  
            
            FloorEntity = { sceneCtx.Entities.create(), &sceneCtx };
            FloorEntity.Add<TransformComponent>();
            FloorEntity.SetPosition({0,0,-10});
            FloorEntity.SetRotation(Maths::QuatFromEuler({0.f,-0.05f,0.f}));
            FloorEntity.Add<PhysicsRigidBodyComponent>(physicsCtx,
                plane_shape,
                PhysicsMotionType::Static,
                1.0f,
                1.0f
            );
             
             FloorEntity = { sceneCtx.Entities.create(), &sceneCtx };
             FloorEntity.Add<TransformComponent>();
             FloorEntity.SetPosition({0,0,-10});
             FloorEntity.SetRotation(Maths::QuatFromEuler({-0.05f,0.f,0.f}));
             FloorEntity.Add<PhysicsRigidBodyComponent>(physicsCtx,
                 plane_shape,
                 PhysicsMotionType::Static,
                 1.0f,
                 1.0f
             );
             
             
             FloorEntity = { sceneCtx.Entities.create(), &sceneCtx };
             FloorEntity.Add<TransformComponent>();
             FloorEntity.SetPosition({0,0,-10});
             FloorEntity.SetRotation(Maths::QuatFromEuler({0.05f,0.f,0.f}));
             FloorEntity.Add<PhysicsRigidBodyComponent>(physicsCtx,
                 plane_shape,
                 PhysicsMotionType::Static,
                 1.0f,
                 1.0f
             );


        } 

        //FoxEntity.MovePosition({ sinf(currentTime) / 10.f, 0.f, 0.f });  
        
        static bool has_run = false;
        if (!has_run && modelHandle.IsReady() && modelHandle2.IsReady() && modelHandle3.IsReady() && modelHandle4.IsReady()) {
            int N = 0;
            for (int z = 0; z < N; z++)
            for (int y = 0; y < N; y++)
            for (int x = 0; x < N; x++) {
                Entity e = { sceneCtx.Entities.create(), &sceneCtx };
                int id = z*N*N + y*N + x;
                e.Add<NameComponent>("En" + std::to_string(id));
                e.Add<TransformComponent>();
                e.Add<AABBComponent>();
                e.Add<ModelInstanceComponent>(modelHandle2);
                float s_r = std::max(0.2f, (float)std::cos(7777.32685*id + 27.f)) * 12.f;
                float r_r = std::sin(3777.65488*id);
                float x_r = std::sin(3.68887777*id);
                float y_r = std::cos(4.1333333333*id + 4*N);
                float z_r = std::sin(5.13487133*id + x + y + z*z + 3*N);
                e.SetPosition({ 10.f*x_r, 10.f*y_r, -25.f - 25.f*z_r*z_r });
                e.SetRotation(Maths::QuatFromEuler(Maths::Vec3(r_r, r_r*y_r, z_r + x_r)));
                e.SetScale({ s_r, s_r, s_r });
            }
            has_run = true;
        }

        double currentTime = Timer::GetGlobalTicksNS() / 1000000000.0;
        
        Animation::UpdateAnimations(sceneCtx, deltaTime);

        auto view        = sceneCtx.Entities.view<TransformComponent>();
        auto entities    = std::vector<entt::entity>(view.begin(), view.end());
        uint32_t count       = static_cast<uint32_t>(entities.size());
        uint32_t threadCount = std::thread::hardware_concurrency();
        uint32_t chunkSize   = (count + threadCount - 1) / threadCount;

        std::vector<std::thread> threads;
        threads.reserve(threadCount);
        // for (uint32_t t = 0; t < threadCount; t++) {
        //     uint32_t start = t * chunkSize;
        //     uint32_t end   = Maths::Min(start + chunkSize, count);
        //     if (start >= end) break;
        //     threads.emplace_back([&, start, end]() {
        //         for (uint32_t i = start; i < end; i++) {
        //             auto e = entities[i];
        //             if (e == SponzaEntity.ID || e == FoxEntity.ID) continue;
        //             uint32_t id = (uint32_t)e;
        //             float speed = (float)(id * 2654435761u) / (float)UINT32_MAX;
        //             float x     = (float)(id * 2246822519u) / (float)UINT32_MAX;
        //             float y     = (float)(id * 2654435761u) / (float)UINT32_MAX;
        //             float z     = (float)(id * 805459861u)  / (float)UINT32_MAX;
        //             float angle = currentTime * speed;
        //             Entity entity = { e, &sceneCtx };
        //             // Maths::Vec3 pos = { x + 30*y*cosf(0.3f*z*currentTime), y + 30*z*sinf(0.5f*z*currentTime), -30.f + z + 30.f*(x*y)*(cosf(0.2f*x*currentTime) + sinf(0.15f*y*currentTime)) };
        //             // entity.SetPosition(2.f * pos);
        //             // entity.SetRotation(Maths::QuatFromAxisAngle(Maths::Normalise(Maths::Vec3(x, y, z)), angle));
        //         }
        //     });
        // }
        for (auto& t : threads) t.join();   

        auto t1 = Timer::GetGlobalTicksNS();  
        PerformanceViewer::Get()->SceneUpdateMs.Store((t1-t0)/1e6);
    }

    void PostUIUpdate(SceneContext& sceneCtx, SceneData& sceneData, const Input::LocalState& input, int width, int height)
    {
        if (sceneCtx.bFreeCam) {
            auto [dx, dy] = Input::GetMouseDelta(input);
            sceneCtx.SceneCamera.Yaw   -= dx * sceneCtx.SceneCamera.Sensitivity;
            sceneCtx.SceneCamera.Pitch -= dy * sceneCtx.SceneCamera.Sensitivity;
            sceneCtx.SceneCamera.Pitch  = Maths::Clamp(sceneCtx.SceneCamera.Pitch, -(float)Maths::HalfPi + 0.01f, (float)Maths::HalfPi - 0.01f);
        }

        Maths::Vec3 forward;
        forward.x = cos(sceneCtx.SceneCamera.Pitch) * cos(sceneCtx.SceneCamera.Yaw);
        forward.y = cos(sceneCtx.SceneCamera.Pitch) * sin(sceneCtx.SceneCamera.Yaw);
        forward.z = sin(sceneCtx.SceneCamera.Pitch);
                                                                                                     
        if (sceneCtx.bFreeCam) {
            float multiplier = Input::IsKeyDown(input, SDL_SCANCODE_LSHIFT) ? 10.f : 2.f;
            Maths::Vec3 right = Maths::Normalise(Maths::Cross(forward, Maths::Vec3(0.0f, 0.0f, 1.0f)));
            float speed = sceneCtx.SceneCamera.Speed * sceneData.DeltaTime * multiplier;
            if (Input::IsKeyDown(input, SDL_SCANCODE_W)) sceneCtx.SceneCamera.Position += forward * speed;
            if (Input::IsKeyDown(input, SDL_SCANCODE_S)) sceneCtx.SceneCamera.Position -= forward * speed;
            if (Input::IsKeyDown(input, SDL_SCANCODE_D)) sceneCtx.SceneCamera.Position += right   * speed;
            if (Input::IsKeyDown(input, SDL_SCANCODE_A)) sceneCtx.SceneCamera.Position -= right   * speed;
        }

        Maths::IVec2 cameraCell = Maths::IVec2(Maths::Floor(Maths::Vec2(sceneCtx.SceneCamera.Position.x, sceneCtx.SceneCamera.Position.y) * sceneCtx.Grid.InvCellSize));
        sceneCtx.Grid.SetOrigin(cameraCell);

        sceneData.ViewMatrix       = Maths::LookAt(sceneCtx.SceneCamera.Position, sceneCtx.SceneCamera.Position + forward, Maths::Vec3(0.0f, 0.0f, 1.0f));
        sceneData.ProjectionMatrix = Maths::Perspective(Maths::Radians(60.0f), (float)width / (float)height, 0.1f, 200.0f);
        sceneData.CameraPos        = sceneCtx.SceneCamera.Position;
    }

    void End(SceneContext& sceneCtx, SceneData& sceneData, PhysicsContext& physicsCtx)
    {   
        auto t0 = Timer::GetGlobalTicksNS();
        BuildSceneObjects   (sceneCtx, sceneData); 

        //FlushDirtyTransforms(sceneCtx, sceneData, physicsCtx); 
        FlushDirtyInstanceTransforms(sceneCtx, sceneData, physicsCtx); 
        FlushDirtyMaterials (sceneCtx, sceneData); 

        auto sceneSyncID = sceneData.SyncID;
        // Push all the accumulated physics commands to the physics thread 
        physicsCtx.Bodies.CommitCommands(sceneSyncID);  

        auto t1 = Timer::GetGlobalTicksNS();
        PerformanceViewer::Get()->SceneEndMs.Store((t1-t0)/1e6);

    }












}