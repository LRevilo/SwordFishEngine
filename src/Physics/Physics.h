#pragma once
#include "PhysicsContext.h"
#include "PhysicsComponent.h"

struct Entity;
struct AssetHandle; 
namespace Renderer {DeviceContext;}

namespace Physics
{    

    // App side interface
    void Begin(PhysicsContext& ctx, Renderer::DeviceContext& deviceCtx);
    void Update(PhysicsContext& ctx, Renderer::DeviceContext& deviceCtx, double dt);
    void End(PhysicsContext& ctx, Renderer::DeviceContext& deviceCtx);
}