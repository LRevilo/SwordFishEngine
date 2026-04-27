#pragma once
#include "PhysicsTypes.h"
#include "PhysicsContext.h"
#include "PoolSpan.h"
#include "AssetManager.h"
#include <vector>     

struct Entity;  // forward declare



struct PhysicsRigidBodyComponent {
    PhysicsShape      Shape              {};
    PhysicsMotionType MotionType         { PhysicsMotionType::Dynamic };
    float             Mass               { 1.0f };
    float             Restitution        { 0.5f };
    uint32_t          BodyID             { INVALID_ID };
    uint64_t          ValidAtSceneSyncID { 0 };
    bool              UserMovedTransform  = false;

    // Single body 
    static PhysicsRigidBodyComponent* OnAdd(Entity& entity, PhysicsContext& physicsCtx, PhysicsShape shape, PhysicsMotionType motionType, float mass, float restitution);
};