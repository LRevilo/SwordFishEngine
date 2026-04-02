#include "ModelInstanceComponent.h" 
#include "MaterialTypes.h"
#include "Entity.h"   
#include "Log.h"

static ModelInstanceComponent* Attach(Entity& entity, AssetHandle handle)
{
    const Asset& asset = *handle;
    auto& instance     = entity.Scene->Entities.emplace<ModelInstanceComponent>(entity.ID);

    instance.Asset         = handle;
    instance.TransformSpan = entity.Scene->InstanceTransforms.AllocateSpan(asset.HierarchySpan.Count);
    instance.MaterialSpan  = entity.Scene->InstanceMaterials.AllocateSpan(asset.MaterialSpan.Count);
    //LOG("MaterialSpan allocated: Start={} Count={}", instance.MaterialSpan.Start, instance.MaterialSpan.Count);
    // Fill transforms and materials
    for (uint32_t i = 0; i < asset.HierarchySpan.Count; i++)
    {
        const HierarchyNode& node = entity.Scene->AssetHierarchy.Get(asset.HierarchySpan.Start + i);
        const TRSNode&       trs  = entity.Scene->AssetTransforms.Get(asset.TRSSpan.Start + i);

        entity.Scene->InstanceTransforms[instance.TransformSpan.Start + i] = trs.ToMatrix();
        Scene::MarkTransformDirty(*entity.Scene, instance.TransformSpan.Start + i);
        
        if (node.MaterialID != INVALID_ID)
        {
            uint32_t localMaterialIndex = node.MaterialID - asset.MaterialSpan.Start;
            uint32_t instanceIndex      = instance.MaterialSpan.Start + localMaterialIndex;
        
            // get the asset material data
            const MaterialData& assetMat = entity.Scene->AssetMaterials.Get(node.MaterialID);
        
            // allocate byte span in GPU buffer based on material type size
            uint32_t size = std::visit([](auto& mat){ return (uint32_t)sizeof(mat); }, assetMat);
            PoolSpan<uint32_t> byteSpan = entity.Scene->MaterialInstanceAllocator.Allocate(size);

            //LOG("Node {} materialID={} localMaterialIndex={} instanceIndex={} byteSpan={}", 
            //i, node.MaterialID, localMaterialIndex, instanceIndex, byteSpan.Start);
            // store both the data and the byte span
            MaterialInstance& matInstance = entity.Scene->InstanceMaterials[instanceIndex];
            matInstance.Data     = assetMat;
            matInstance.ByteSpan = byteSpan;
            //LOG("Stored ByteSpan: instanceIndex={} ByteSpan.Start={}", instanceIndex, entity.Scene->InstanceMaterials[instanceIndex].ByteSpan.Start);
            Scene::MarkMaterialDirty(*entity.Scene, instanceIndex);
        } 
    }


    return &instance;
}

ModelInstanceComponent* ModelInstanceComponent::OnAdd(Entity& entity, AssetHandle handle)
{  
    //LOG("ModelInstanceComponent::OnAdd - IsReady: {}", handle.IsReady());   

    if (handle.IsReady()) { return Attach(entity, handle); }

    //LOG("Asset not ready, adding to pending list");
    entity.Scene->PendingComponents.push_back({
        [handle]() mutable -> bool  { return !handle.IsValid() || handle.IsReady(); },
        [entity, handle]() mutable  { Attach(entity, handle); }
    });

    return nullptr;
}