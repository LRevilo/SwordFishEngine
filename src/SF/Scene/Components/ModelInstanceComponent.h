#pragma once
#include "SF/Core/PoolSpan.h"
#include "SF/Asset/AssetTypes.h"  // for AssetHandle, Material
#include "SF/Maths/Maths.h"   

#include "SF/Scene/Entity.h"

namespace SF {


struct MaterialInstance;

struct ModelInstanceComponent
{   
    // One transform per hierarchy node in the asset
    // Access: InstanceTransforms[TransformSpan.Start + i] where i < TransformSpan.Count
    PoolSpan<Maths::Mat4>        TransformSpan; 


    // One material instance per unique material in the asset
    // Access: InstanceMaterials[MaterialSpan.Start + i] where i < MaterialSpan.Count
    PoolSpan<MaterialInstance> MaterialSpan; 


    // Handle to the asset this instance was created from
    // Used to look up hierarchy, primitives, materials, skins etc
    AssetHandle                Asset;         

    static ModelInstanceComponent* on_add(entt::registry& registry, entt::entity id, AssetHandle handle); 

};

} // namespace SF
