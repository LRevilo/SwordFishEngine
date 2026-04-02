#pragma once
#include "PoolSpan.h"
#include "AssetTypes.h"  // for AssetHandle, MaterialData
#include <glm/glm.hpp>   


struct Entity;
struct MaterialInstance;

struct ModelInstanceComponent
{
    PoolSpan<glm::mat4>        TransformSpan;  // one per hierarchy node
    PoolSpan<MaterialInstance> MaterialSpan;   // one per material
    AssetHandle                Asset;         

    static ModelInstanceComponent* OnAdd(Entity& entity, AssetHandle handle);  

};