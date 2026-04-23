#include "PhysicsBodyManager.h"     
#include "PhysicsContext.h" 
#include "Physics.h"
#include "Log.h"

uint64_t PhysicsBodyCommands::ProcessCommands(PhysicsContext& ctx)
{   
    uint64_t highestSyncID = 0;
    PhysicsBodyPacket packet;
    auto& manager = ctx.Bodies;

    PhysicsBody*  bodies = reinterpret_cast<PhysicsBody*>(ctx.GpuBuffers.BodyBufferRead->pMappedData);
    PhysicsShape* shapes = reinterpret_cast<PhysicsShape*>(ctx.GpuBuffers.ShapeBuffer.pMappedData);

    while (manager.GetNextCommandPacket(packet))
    {   
        highestSyncID = std::max(highestSyncID, packet.SyncID);
        for (auto& cmd : packet.Commands)
        {
            if (auto* c = std::get_if<PhysicsBodyCommands::Spawn>(&cmd))
            {
                for (uint32_t i = 0; i < c->Span.Count; i++) {
                    uint32_t bodyID = c->Span.Start + i;
                    bodies[bodyID]  = c->Bodies[i];
                    shapes[bodyID]  = c->Shapes[i];
                        LOG("Spawned body {} motionType={} shapeType={} pos={},{},{}", 
                        bodyID, 
                        (uint32_t)bodies[bodyID].MotionType,
                        (uint32_t)shapes[bodyID].Type,
                        bodies[bodyID].Position.x,
                        bodies[bodyID].Position.y,
                        bodies[bodyID].Position.z);
                } 
            }
            else if (auto* c = std::get_if<PhysicsBodyCommands::Destroy>(&cmd))
            {   
                manager.AddRecycle(c->Span);
            }
            else if (auto* c = std::get_if<PhysicsBodyCommands::ApplyImpulse>(&cmd))
            {   
                for (uint32_t i = 0; i < c->Span.Count; i++) {
                    PhysicsBody& body  = bodies[c->Span.Start + i];
                    body.Velocity     += c->Impulse / body.Mass;
                }
            }
            else if (auto* c = std::get_if<PhysicsBodyCommands::SetVelocity>(&cmd))
            {   
                for (uint32_t i = 0; i < c->Span.Count; i++) {
                    PhysicsBody& body = bodies[c->Span.Start + i];
                    body.Velocity     = c->Velocity;
                }
            }
            else if (auto* c = std::get_if<PhysicsBodyCommands::SetTransform>(&cmd))
            {   
                for (uint32_t i = 0; i < c->Span.Count; i++) {
                    PhysicsBody& body = bodies[c->Span.Start + i];
                    body.Position     = c->Position;
                    body.Rotation     = c->Rotation;
                }
            }
        }
    }
    manager.CommitRecycles();
    return highestSyncID;
}