
#pragma once
#include "SF/Scene/Entity.h"
#include "SF/Scene/Components/ComponentRegistry.h"

namespace SF {
    struct AssetHandle;
}

namespace SF::World {


    Entity CreateEntity();
    void   DestroyEntity(Entity& entity);  


    void   SetSkybox(AssetHandle& skybox);
}