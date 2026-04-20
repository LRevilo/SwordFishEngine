#pragma once
#include "Maths.h"
#include "PhysicsTypes.h"
#include "PhysicsBodyManager.h" 
#include "ThreadedExchange.h"
#include <vector>



// ---------------------------------------------------------------------------
// Snapshot — written by physics thread, read by app thread
// ---------------------------------------------------------------------------

struct PhysicsBodySnapshot {
    Maths::Vec3 Position;
    float       _pad0;          // for future use
    Maths::Quat Rotation;
    Maths::Vec3 Velocity;
    float       _pad1;          // for future use
    Maths::Vec3 AngularVelocity;
    float       _pad2;          // for future use
};

struct PhysicsSnapshot {
    std::vector<PhysicsBodySnapshot> Bodies;
    uint64_t                         SceneSyncID;
    uint64_t                         PhysicsStepID;
    double                           StepInterval;
};

namespace PhysicsCommands
{
    struct ApplyImpulse  { uint32_t BodyID; Maths::Vec3 Impulse; };
    struct SetVelocity   { uint32_t BodyID; Maths::Vec3 Velocity; };
    struct SetTransform  { uint32_t BodyID; Maths::Vec3 Position; Maths::Quat Rotation; };
}

using PhysicsRuntimeCommand  = std::variant <
    PhysicsCommands::ApplyImpulse,
    PhysicsCommands::SetVelocity,
    PhysicsCommands::SetTransform
>;

struct PhysicsCommandPacket {
    uint64_t                           SceneSyncID;
    std::vector<PhysicsRuntimeCommand> Commands;
};

struct PhysicsContext {
    PhysicsBodyManager                     Bodies;
    ThreadedSlotExchange<PhysicsSnapshot>  Exchange; 

    PhysicsCommandPacket                   PendingRuntimeCommands;
    RingBuffer<PhysicsCommandPacket, 4096> RuntimeCommands;

    // Last scene sync id rececived from commands
    uint64_t                               SceneSyncID   = 0;
    // Internal physics step id
    uint64_t                               PhysicsStepID = 0;
};



namespace Physics
{
    void InitContext   (PhysicsContext& ctx);
    void DestroyContext(PhysicsContext& ctx);
}