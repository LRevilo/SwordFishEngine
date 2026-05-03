#pragma once
#include <cstdint>
#include "SF/Scene/Entity.h"

namespace SF {

struct TRSNode;

struct TransformComponent
{
    uint32_t TransformID { UINT32_MAX };
    static TransformComponent* on_add(entt::registry& registry, entt::entity entity);

};

} // namespace SF
