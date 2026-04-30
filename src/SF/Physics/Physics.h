#pragma once
#include "SF/Contexts/PhysicsContext.h"
#include "SF/Scene/Components/PhysicsComponent.h"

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