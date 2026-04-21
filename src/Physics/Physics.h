#pragma once
#include "PhysicsContext.h"
#include "PhysicsComponent.h"

struct Entity;
struct AssetHandle;

namespace Physics
{    
    // spatial grid operations
    void InsertBodyInGrid(PhysicsContext& ctx,   uint32_t bodyID);
    void RemoveBodyFromGrid(PhysicsContext& ctx, uint32_t bodyID);
    void UpdateBodyInGrid(PhysicsContext& ctx,   uint32_t bodyID);
    void OnGridShift(PhysicsContext& ctx, Maths::IVec3 newOrigin); 

    
    void Step           (PhysicsContext& ctx, double dt);
    void WriteSnapshot  (PhysicsContext& ctx);  




    // App side interface
    void Begin(PhysicsContext& ctx);
    void Update(PhysicsContext& ctx, double dt);
    void End(PhysicsContext& ctx);
}