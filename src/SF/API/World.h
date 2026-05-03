
#pragma once
#include "SF/Scene/Entity.h"

namespace SF::World {
    Entity CreateEntity();
    void   DestroyEntity(Entity& entity);
}