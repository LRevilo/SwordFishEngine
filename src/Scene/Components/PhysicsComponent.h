#pragma once
#include "PhysicsTypes.h"
#include "PhysicsContext.h"
#include "PoolSpan.h"
#include "AssetManager.h"
#include <vector>     

struct Entity;  // forward declare



struct PhysicsComponent {
    PhysicsComponentType              Type     { PhysicsComponentType::Rigid };
    PoolSpan<PhysicsBody>             BodySpan {};
    std::vector<PhysicsComponentData> Bodies;
    uint64_t                          ValidAfterSceneSyncID  { 0 };
    PhysicsContext*                   PhysicsCtx             { nullptr };


    // Single body attach
    static PhysicsComponent* OnAdd(Entity& entity, PhysicsContext& physicsCtx, PhysicsComponentData data);

    // Skinned attach — one capsule per bone, defers if asset not ready
    static PhysicsComponent* OnAdd(Entity& entity, PhysicsContext& physicsCtx, AssetHandle handle);
};