#include "SF/Scene/Components/ModelInstanceComponent.h"
#include "SF/Scene/Components/TransformComponent.h" 
#include "SF/Scene/Scene.h"
#include "SF/Material/MaterialTypes.h"
#include "SF/Scene/Entity.h"   
#include "SF/Core/Log.h"

namespace SF {

static ModelInstanceComponent* Attach(Entity& entity, AssetHandle handle)
{
    const Asset& asset = *handle;
    auto& instance     = entity.Scene->Entities.emplace<ModelInstanceComponent>(entity.ID);
    instance.Asset     = handle;

    // One transform per hierarchy node
    instance.TransformSpan = entity.Scene->InstanceTransforms.AllocateSpan(asset.HierarchySpan.Count);

    // One material instance per unique material in the asset
    // Multiple primitives may reference the same material — they share one instance
    instance.MaterialSpan  = entity.Scene->InstanceMaterials.AllocateSpan(asset.MaterialSpan.Count);

    // Track which materials have already been initialized
    // Prevents double-allocating byte spans when multiple primitives share a material
    std::vector<bool> materialInitialized(asset.MaterialSpan.Count, false);

    for (uint32_t i = 0; i < asset.HierarchySpan.Count; i++)
    {
        const HierarchyNode& node = entity.Scene->AssetHierarchy.Get(asset.HierarchySpan.Start + i);
        const TRSNode&       trs  = entity.Scene->AssetTransforms.Get(asset.TRSSpan.Start + i);

        // Initialize transform from asset's default TRS
        //entity.Scene->InstanceTransforms[instance.TransformSpan.Start + i] = trs.ToMatrix();
        //Scene::MarkTransformDirty(*entity.Scene, instance.TransformSpan.Start + i);

        // Iterate this node's primitives — each may have a different material
        for (uint32_t p = 0; p < node.PrimitiveSpan.Count; p++)
        {
            const Primitive& prim = entity.Scene->AssetPrimitives.Get(node.PrimitiveSpan.Start + p);
            if (prim.MaterialID == INVALID_ID) continue;

            // Convert absolute material ID to local index within this asset's material span
            uint32_t localMaterialIndex = prim.MaterialID - asset.MaterialSpan.Start;
            uint32_t instanceIndex      = instance.MaterialSpan.Start + localMaterialIndex;

            // Skip if this material has already been initialized
            // Multiple primitives can share the same material
            if (materialInitialized[localMaterialIndex]) continue;
            materialInitialized[localMaterialIndex] = true;

            // Get the asset's material data
            const Material& assetMat = entity.Scene->AssetMaterials.Get(prim.MaterialID);

            //   // Allocate byte span in GPU material buffer based on material type size
            //   uint32_t size = std::visit([](auto& mat){ return (uint32_t)sizeof(mat); }, assetMat);  

            uint32_t size = 0;
            assetMat.Visit([&size](auto& mat) { size = (uint32_t)sizeof(mat); });
            
            uint32_t byteOffset = entity.Scene->MaterialInstanceAllocator.Allocate(size).Start;
            
            MaterialInstance& matInstance = entity.Scene->InstanceMaterials[instanceIndex];
            matInstance.Header.TypeID     = assetMat.MaterialType;
            matInstance.Header.Flags      = assetMat.Flags;
            matInstance.Header.Size       = (uint16_t)size;
            matInstance.ByteOffset        = byteOffset;
            
            // Copy raw bytes into CPU material buffer
            assetMat.Visit([&](auto& mat) {
            memcpy(entity.Scene->InstanceMaterialBytes.data() + byteOffset, &mat, size);
            });
            Scene::MarkMaterialInstanceDirty(*entity.Scene, instanceIndex);
        }
    }  

    // Second pass — cascade transforms
    uint32_t entityTransformID = INVALID_ID;
    if (auto* tc = entity.Scene->Entities.try_get<TransformComponent>(entity.ID))
        entityTransformID = tc->TransformID;

    for (uint32_t i = 0; i < asset.HierarchySpan.Count; i++)
    {
        const HierarchyNode& node = entity.Scene->AssetHierarchy.Get(asset.HierarchySpan.Start + i);
        const TRSNode&       trs  = entity.Scene->AssetTransforms.Get(asset.TRSSpan.Start + i);
        uint32_t             slot = instance.TransformSpan.Start + i;

        if (node.ParentIndex == INVALID_ID)
            entity.Scene->InstanceTransforms[slot] = trs.ToMatrix();
        else
        {
            uint32_t parentLocal = node.ParentIndex - asset.HierarchySpan.Start;
            uint32_t parentSlot  = instance.TransformSpan.Start + parentLocal;
            entity.Scene->InstanceTransforms[slot] = entity.Scene->InstanceTransforms[parentSlot] * trs.ToMatrix();
        }

        //Scene::MarkTransformDirty(*entity.Scene, slot, entityTransformID, node.SkinJointIndex);
    } 
    if (auto* tc = entity.Scene->Entities.try_get<TransformComponent>(entity.ID))
        entity.Scene->Entities.patch<TransformComponent>(entity.ID);
        
    //LOG("Root InstanceTransform scale: {}", Maths::Length(Maths::Vec3(entity.Scene->InstanceTransforms[instance.TransformSpan.Start][0])));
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

} // namespace SF
