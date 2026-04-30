#pragma once
#include <variant>
#include "SF/Core/PooledResourceManager.h"
#include "SF/Physics/PhysicsTypes.h"
#include "SF/Physics/PhysicsConstants.h"  

namespace SF {

struct PhysicsContext;




namespace PhysicsBodyCommands
{
    struct Spawn         { PoolSpan<PhysicsProxy> Span; std::vector<PhysicsBody> Bodies; std::vector<PhysicsShape> Shapes; };
    struct Destroy       { PoolSpan<PhysicsProxy> Span; };    

    struct SetGridOrigin { Maths::Vec3 GridOrigin; };

    struct ApplyImpulse  { PoolSpan<PhysicsProxy> Span; Maths::Vec3 Impulse; };
    struct SetVelocity   { PoolSpan<PhysicsProxy> Span; Maths::Vec3 Velocity; };
    struct SetTransform  { PoolSpan<PhysicsProxy> Span; Maths::Vec3 Position; Maths::Quat Rotation; };
}

using PhysicsBodyCommand = std::variant <
    PhysicsBodyCommands::Spawn,
    PhysicsBodyCommands::Destroy,
    PhysicsBodyCommands::SetGridOrigin,
    PhysicsBodyCommands::ApplyImpulse,
    PhysicsBodyCommands::SetVelocity,
    PhysicsBodyCommands::SetTransform
>;



using PhysicsBodyManager = PooledResourceManager<PhysicsBodyCommand, PhysicsProxy, MAX_PHYSICS_BODIES, 1024>;
using PhysicsBodyPacket  = PhysicsBodyManager::CommandPacket;


namespace PhysicsBodyCommands
{   
    // returns the largest command 'sync id'
    uint64_t ProcessCommands(PhysicsContext& ctx);
}

} // namespace SF
