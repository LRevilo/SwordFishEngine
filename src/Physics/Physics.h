#pragma once
#include "PhysicsContext.h"
#include "PhysicsComponent.h"

struct Entity;
struct AssetHandle;

namespace Physics
{


    void Step           (PhysicsContext& ctx, double dt);
    void WriteSnapshot  (PhysicsContext& ctx);  




    // App side interface
    void Begin(PhysicsContext& ctx);
    void Update(PhysicsContext& ctx, double dt);
    void End(PhysicsContext& ctx);
}