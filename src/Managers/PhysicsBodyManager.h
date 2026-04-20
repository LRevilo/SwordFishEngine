#pragma once
#include <variant>
#include "PooledResourceManager.h"
#include "PhysicsTypes.h"

namespace PhysicsBodyCommands
{
    struct Spawn   { PoolSpan<PhysicsBody> Span; std::vector<PhysicsBody> Data; };
    struct Destroy { PoolSpan<PhysicsBody> Span; };
    struct ApplyImpulse  { uint32_t BodyID; Maths::Vec3 Impulse; };
    struct SetVelocity   { uint32_t BodyID; Maths::Vec3 Velocity; };
    struct SetTransform  { uint32_t BodyID; Maths::Vec3 Position; Maths::Quat Rotation; };
}

using PhysicsBodyCommand = std::variant <
    PhysicsBodyCommands::Spawn,
    PhysicsBodyCommands::Destroy,
    PhysicsBodyCommands::ApplyImpulse,
    PhysicsBodyCommands::SetVelocity,
    PhysicsBodyCommands::SetTransform
>;

using PhysicsBodyManager = PooledResourceManager<PhysicsBodyCommand, PhysicsBody, 500'000, 1024>;
using PhysicsBodyPacket  = PhysicsBodyManager::CommandPacket;

namespace PhysicsBodyCommands
{   
    // returns the largest command 'sync id'
    uint64_t ProcessCommands(PhysicsBodyManager& manager);
}