#include "SF/API/World.h"
#include "SF/API/APIInternal.h"
#include "SF/Scene/Entity.h" 
#include "SF/Asset/AssetHandle.h"

namespace SF::World {

Entity CreateEntity()
{
    auto id = Internal::Scene->Entities.create();
    return Entity{ id, &Internal::Scene->Entities };
}

void DestroyEntity(Entity& entity)
{
    Internal::Scene->Entities.destroy(entity.ID);
    entity.ID = entt::null;
}


void SetSkybox(AssetHandle& skybox) {
    Internal::Scene->SkyboxAssetHandle = skybox;
}

} // namespace SF::World

