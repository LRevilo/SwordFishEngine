#pragma once
#include "SF/Physics/PhysicsTypes.h"
#include "SF/Contexts/PhysicsContext.h"
#include "SF/Core/PoolSpan.h"
#include "SF/Asset/AssetManager.h"
#include <vector>  

#include "SF/Scene/Entity.h"   

namespace SF {

struct PhysicsRigidBodyComponent {
    PhysicsShape      Shape              {};
    PhysicsMotionType MotionType         { PhysicsMotionType::Dynamic };
    float             Mass               { 1.0f };
    float             Restitution        { 0.5f };
    uint32_t          BodyID             { INVALID_ID };
    uint64_t          ValidAtSceneSyncID { 0 };
    bool              UserMovedTransform  = false;

    // Single body 
    static PhysicsRigidBodyComponent* on_add(
        entt::registry& registry, 
        entt::entity id,
        PhysicsContext& physicsCtx, 
        PhysicsShape shape, 
        PhysicsMotionType motionType, 
        float mass, 
        float restitution);
};

} // namespace SF
