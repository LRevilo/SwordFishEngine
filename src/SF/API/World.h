
#pragma once
#include "SF/Scene/Entity.h"
#include "SF/Scene/Components/ComponentRegistry.h"

namespace SF::World {
    Entity CreateEntity();
    void   DestroyEntity(Entity& entity);
}