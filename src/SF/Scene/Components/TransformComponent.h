#pragma once
#include <cstdint>

namespace SF {
struct Entity;
struct TRSNode;

struct TransformComponent
{
    uint32_t TransformID { UINT32_MAX };
    static TransformComponent* OnAdd(Entity& entity);

};

} // namespace SF
