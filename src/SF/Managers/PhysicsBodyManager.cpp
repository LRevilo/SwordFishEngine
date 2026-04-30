#include "SF/Managers/PhysicsBodyManager.h"     
#include "SF/Contexts/PhysicsContext.h" 
#include "SF/Physics/Physics.h"
#include "SF/Core/Log.h"

namespace SF {

uint64_t PhysicsBodyCommands::ProcessCommands(PhysicsContext& ctx)
{   
    uint64_t highestSyncID = 0;
    PhysicsBodyPacket packet;
    auto& manager = ctx.Bodies;

    PhysicsBody* bodies = ctx.GetMappedData<PhysicsBody>(PhysicsBufferID::BodyStageUpload);
    PhysicsShape* shapes = ctx.GetMappedData<PhysicsShape>(PhysicsBufferID::Shape);

    while (manager.GetNextCommandPacket(packet))
    {   
        highestSyncID = std::max(highestSyncID, packet.SyncID);
        for (auto& cmd : packet.Commands)
        {
            if (auto* c = std::get_if<PhysicsBodyCommands::Spawn>(&cmd))
            {
                for (uint32_t i = 0; i < c->Span.Count; i++) {
                    uint32_t bodyID = c->Span.Start + i;
                    ctx.DirtyBodies[bodyID] = 1;
                    bodies[bodyID]  = c->Bodies[i];
                    shapes[bodyID]  = c->Shapes[i];
                        // LOG("Spawned body {} motionType={} shapeType={} pos={},{},{}", 
                        // bodyID, 
                        // (uint32_t)bodies[bodyID].MotionType,
                        // (uint32_t)shapes[bodyID].Type,
                        // bodies[bodyID].Position.x,
                        // bodies[bodyID].Position.y,
                        // bodies[bodyID].Position.z);
                } 
            }
            else if (auto* c = std::get_if<PhysicsBodyCommands::Destroy>(&cmd))
            {   
                manager.AddRecycle(c->Span);
            }
            else if (auto* c = std::get_if<PhysicsBodyCommands::SetGridOrigin>(&cmd))
            {
                ctx.GridOrigin = c->GridOrigin;
            }
            else if (auto* c = std::get_if<PhysicsBodyCommands::ApplyImpulse>(&cmd))
            {   
                for (uint32_t i = 0; i < c->Span.Count; i++) {
                    uint32_t bodyID = c->Span.Start + i;
                    ctx.DirtyBodies[bodyID] = 1;
                    PhysicsBody& body  = bodies[bodyID];
                    body.Velocity     += c->Impulse / body.Mass;
                }
            }
            else if (auto* c = std::get_if<PhysicsBodyCommands::SetVelocity>(&cmd))
            {   
                for (uint32_t i = 0; i < c->Span.Count; i++) {
                    uint32_t bodyID = c->Span.Start + i;
                    ctx.DirtyBodies[bodyID] = 1;
                    PhysicsBody& body = bodies[bodyID];
                    body.Velocity     = c->Velocity;
                }
            }
            else if (auto* c = std::get_if<PhysicsBodyCommands::SetTransform>(&cmd))
            {   
                for (uint32_t i = 0; i < c->Span.Count; i++) {
                    uint32_t bodyID = c->Span.Start + i;
                    ctx.DirtyBodies[bodyID] = 1;
                    PhysicsBody& body = bodies[bodyID];
                    body.Position     = c->Position;
                    body.Rotation     = c->Rotation;
                }
            }
        }
    }
    manager.CommitRecycles();
    return highestSyncID;
}

} // namespace SF
