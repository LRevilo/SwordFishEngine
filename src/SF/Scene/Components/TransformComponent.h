#pragma once
#include <cstdint>
struct Entity;
struct TRSNode;

struct TransformComponent
{
    uint32_t TransformID { UINT32_MAX };
    static TransformComponent* OnAdd(Entity& entity);

};