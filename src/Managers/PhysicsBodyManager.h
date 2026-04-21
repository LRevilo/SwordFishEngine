#pragma once
#include <variant>
#include "PooledResourceManager.h"
#include "PhysicsTypes.h"
struct PhysicsContext;

namespace PhysicsBodyCommands
{
    struct Spawn         { PoolSpan<PhysicsBody> Span; std::vector<PhysicsBody> Data; };
    struct Destroy       { PoolSpan<PhysicsBody> Span; };
    struct SetOrigin     { Maths::Vec3 Origin; };
    struct ApplyImpulse  { PoolSpan<PhysicsBody> Span; Maths::Vec3 Impulse; };
    struct SetVelocity   { PoolSpan<PhysicsBody> Span; Maths::Vec3 Velocity; };
    struct SetTransform  { PoolSpan<PhysicsBody> Span; Maths::Vec3 Position; Maths::Quat Rotation; };
}

using PhysicsBodyCommand = std::variant <
    PhysicsBodyCommands::Spawn,
    PhysicsBodyCommands::Destroy,
    PhysicsBodyCommands::SetOrigin,
    PhysicsBodyCommands::ApplyImpulse,
    PhysicsBodyCommands::SetVelocity,
    PhysicsBodyCommands::SetTransform
>;

static constexpr uint32_t MAX_PHYSICS_BODIES = 500'000;

using PhysicsBodyManager = PooledResourceManager<PhysicsBodyCommand, PhysicsBody, MAX_PHYSICS_BODIES, 1024>;
using PhysicsBodyPacket  = PhysicsBodyManager::CommandPacket;


namespace PhysicsBodyCommands
{   
    // returns the largest command 'sync id'
    uint64_t ProcessCommands(PhysicsContext& ctx);
}