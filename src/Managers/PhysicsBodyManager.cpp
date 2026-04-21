#include "PhysicsBodyManager.h"     
#include "PhysicsContext.h" 
#include "Physics.h"
#include "Log.h"

uint64_t PhysicsBodyCommands::ProcessCommands(PhysicsContext& ctx)
{   
    uint64_t highestSyncID = 0;
    PhysicsBodyPacket packet;
    auto& manager = ctx.Bodies;
    while (manager.GetNextCommandPacket(packet))
    {   
        highestSyncID = std::max(highestSyncID, packet.SyncID);
        for (auto& cmd : packet.Commands)
        {
            if (auto* c = std::get_if<PhysicsBodyCommands::Spawn>(&cmd))
            {
                for (uint32_t i = 0; i < c->Span.Count; i++) {
                    uint32_t bodyID = c->Span.Start + i;
                    manager.Get(bodyID) = c->Data[i];  
                    auto& entry  = ctx.GridEntries[bodyID];
                    entry.IsValid = true;
                    entry.InGrid  = false;

                    Physics::InsertBodyInGrid(ctx, bodyID);
                }
            }
            else if (auto* c = std::get_if<PhysicsBodyCommands::Destroy>(&cmd))
            {   
                for (uint32_t i = 0; i < c->Span.Count; i++)
                {
                    uint32_t bodyID = c->Span.Start + i;
                    Physics::RemoveBodyFromGrid(ctx, bodyID);
                }
                manager.AddRecycle(c->Span);
            }
            else if (auto* c = std::get_if<PhysicsBodyCommands::SetOrigin>(&cmd))
            {
                Maths::IVec3 newOrigin = ctx.Grid.WorldToCell(c->Origin);
                Physics::OnGridShift(ctx, newOrigin);
            }
            else if (auto* c = std::get_if<PhysicsBodyCommands::ApplyImpulse>(&cmd))
            {   
                for (uint32_t i = 0; i < c->Span.Count; i++) {
                    PhysicsBody& body = manager.Get(c->Span.Start + i);
                    body.Velocity += c->Impulse / body.Mass;
                }
            }
            else if (auto* c = std::get_if<PhysicsBodyCommands::SetVelocity>(&cmd))
            {   
                for (uint32_t i = 0; i < c->Span.Count; i++) {
                    PhysicsBody& body = manager.Get(c->Span.Start + i);
                    body.Velocity = c->Velocity;
                }
            }
            else if (auto* c = std::get_if<PhysicsBodyCommands::SetTransform>(&cmd))
            {   
                for (uint32_t i = 0; i < c->Span.Count; i++) {
                    PhysicsBody& body = manager.Get(c->Span.Start + i);
                    body.Position = c->Position;
                    body.Rotation = c->Rotation;
                }
            }
        }
    }
    manager.CommitRecycles();
    return highestSyncID;
}