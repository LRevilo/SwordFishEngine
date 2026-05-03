#include "SF/Scene/Components/ModelInstanceComponent.h"
#include "SF/Scene/Components/TransformComponent.h" 
#include "SF/Scene/Scene.h"
#include "SF/Material/MaterialTypes.h"
#include "SF/Core/Log.h"
#include "SF/Scene/Entity.h" 
#include "SF/Contexts/SceneContext.h"

namespace SF {

static ModelInstanceComponent* Attach(entt::registry& registry, entt::entity id, AssetHandle handle)
{   

    const Asset& asset = *handle;
    auto& instance     = registry.emplace<ModelInstanceComponent>(id);
    instance.Asset     = handle;

    // One transform per hierarchy node
    instance.TransformSpan = GetScene().InstanceTransforms.AllocateSpan(asset.HierarchySpan.Count);

    // One material instance per unique material in the asset
    // Multiple primitives may reference the same material — they share one instance
    instance.MaterialSpan  = GetScene().InstanceMaterials.AllocateSpan(asset.MaterialSpan.Count);

    // Track which materials have already been initialized
    // Prevents double-allocating byte spans when multiple primitives share a material
    std::vector<bool> materialInitialized(asset.MaterialSpan.Count, false);

    for (uint32_t i = 0; i < asset.HierarchySpan.Count; i++)
    {
        const HierarchyNode& node = GetScene().AssetHierarchy.Get(asset.HierarchySpan.Start + i);
        const TRSNode&       trs  = GetScene().AssetTransforms.Get(asset.TRSSpan.Start + i);

        // Initialize transform from asset's default TRS
        //entity.Scene->InstanceTransforms[instance.TransformSpan.Start + i] = trs.ToMatrix();
        //Scene::MarkTransformDirty(*entity.Scene, instance.TransformSpan.Start + i);

        // Iterate this node's primitives — each may have a different material
        for (uint32_t p = 0; p < node.PrimitiveSpan.Count; p++)
        {
            const Primitive& prim = GetScene().AssetPrimitives.Get(node.PrimitiveSpan.Start + p);
            if (prim.MaterialID == INVALID_ID) continue;

            // Convert absolute material ID to local index within this asset's material span
            uint32_t localMaterialIndex = prim.MaterialID - asset.MaterialSpan.Start;
            uint32_t instanceIndex      = instance.MaterialSpan.Start + localMaterialIndex;

            // Skip if this material has already been initialized
            // Multiple primitives can share the same material
            if (materialInitialized[localMaterialIndex]) continue;
            materialInitialized[localMaterialIndex] = true;

            // Get the asset's material data
            const Material& assetMat = GetScene().AssetMaterials.Get(prim.MaterialID);

            //   // Allocate byte span in GPU material buffer based on material type size
            //   uint32_t size = std::visit([](auto& mat){ return (uint32_t)sizeof(mat); }, assetMat);  

            uint32_t size = 0;
            assetMat.Visit([&size](auto& mat) { size = (uint32_t)sizeof(mat); });
            
            uint32_t byteOffset = GetScene().MaterialInstanceAllocator.Allocate(size).Start;
            
            MaterialInstance& matInstance = GetScene().InstanceMaterials[instanceIndex];
            matInstance.Header.TypeID     = assetMat.MaterialType;
            matInstance.Header.Flags      = assetMat.Flags;
            matInstance.Header.Size       = (uint16_t)size;
            matInstance.ByteOffset        = byteOffset;
            
            // Copy raw bytes into CPU material buffer
            assetMat.Visit([&](auto& mat) {
            memcpy(GetScene().InstanceMaterialBytes.data() + byteOffset, &mat, size);
            });
            Scene::MarkMaterialInstanceDirty(GetScene(), instanceIndex);
        }
    }  

    // Second pass — cascade transforms
    uint32_t entityTransformID = INVALID_ID;
    if (auto* tc = registry.try_get<TransformComponent>(id))
        entityTransformID = tc->TransformID;

    for (uint32_t i = 0; i < asset.HierarchySpan.Count; i++)
    {
        const HierarchyNode& node = GetScene().AssetHierarchy.Get(asset.HierarchySpan.Start + i);
        const TRSNode&       trs  = GetScene().AssetTransforms.Get(asset.TRSSpan.Start + i);
        uint32_t             slot = instance.TransformSpan.Start + i;

        if (node.ParentIndex == INVALID_ID)
            GetScene().InstanceTransforms[slot] = trs.ToMatrix();
        else
        {
            uint32_t parentLocal = node.ParentIndex - asset.HierarchySpan.Start;
            uint32_t parentSlot  = instance.TransformSpan.Start + parentLocal;
            GetScene().InstanceTransforms[slot] = GetScene().InstanceTransforms[parentSlot] * trs.ToMatrix();
        }

        //Scene::MarkTransformDirty(*entity.Scene, slot, entityTransformID, node.SkinJointIndex);
    } 
    if (auto* tc = registry.try_get<TransformComponent>(id))
        registry.patch<TransformComponent>(id);
        
    //LOG("Root InstanceTransform scale: {}", Maths::Length(Maths::Vec3(entity.Scene->InstanceTransforms[instance.TransformSpan.Start][0])));
    return &instance;
}

ModelInstanceComponent* ModelInstanceComponent::on_add(entt::registry& registry, entt::entity id, AssetHandle handle)
{  

    if (handle.IsReady()) { return Attach(registry, id, handle); }  
    entt::registry* reg = &registry;
    GetScene().PendingComponents.push_back({
        [handle]() mutable -> bool  { return !handle.IsValid() || handle.IsReady(); },
        [reg, id, handle]() mutable  { Attach(*reg, id, handle); }
    });
    return nullptr;
}

} // namespace SF
