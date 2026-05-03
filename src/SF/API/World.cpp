#include "SF/API/World.h"
#include "SF/Contexts/SceneContext.h"
#include "SF/Scene/Entity.h"

namespace SF::World {

Entity CreateEntity()
{
    //Entity e;
    //e.ID = GetRegistry().create();
    //return e;
}

void DestroyEntity(Entity& entity)
{
    //GetRegistry().destroy(entity.ID);
    //entity.ID = entt::null;
}

} // namespace SF::World

