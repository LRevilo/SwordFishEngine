#pragma once
#include "PoolSpan.h"
#include "AssetTypes.h"  // for AssetHandle, MaterialData
#include <glm/glm.hpp>   


struct Entity;
struct MaterialInstance;

struct ModelInstanceComponent
{   
    // One transform per hierarchy node in the asset
    // Access: InstanceTransforms[TransformSpan.Start + i] where i < TransformSpan.Count
    PoolSpan<glm::mat4>        TransformSpan; 


    // One material instance per unique material in the asset
    // Access: InstanceMaterials[MaterialSpan.Start + i] where i < MaterialSpan.Count
    PoolSpan<MaterialInstance> MaterialSpan; 


    // Handle to the asset this instance was created from
    // Used to look up hierarchy, primitives, materials, skins etc
    AssetHandle                Asset;         

    static ModelInstanceComponent* OnAdd(Entity& entity, AssetHandle handle);  

};