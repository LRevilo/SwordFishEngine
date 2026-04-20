#include "PhysicsBodyManager.h"
#include "Log.h"

uint64_t PhysicsBodyCommands::ProcessCommands(PhysicsBodyManager& manager)
{   
    uint64_t highestSyncID = 0;
    PhysicsBodyPacket packet;
    while (manager.GetNextCommandPacket(packet))
    {   
        highestSyncID = std::max(highestSyncID, packet.SyncID);
        for (auto& cmd : packet.Commands)
        {
            if (auto* c = std::get_if<PhysicsBodyCommands::Spawn>(&cmd))
            {
                for (uint32_t i = 0; i < c->Span.Count; i++)
                    manager.Get(c->Span.Start + i) = c->Data[i];
            }
            else if (auto* c = std::get_if<PhysicsBodyCommands::Destroy>(&cmd))
            {
                manager.AddRecycle(c->Span);
            }
            else if (auto* c = std::get_if<PhysicsBodyCommands::ApplyImpulse>(&cmd))
            {
                PhysicsBody& body = manager.Get(c->BodyID);
                body.Velocity += c->Impulse / body.Mass;
            }
            else if (auto* c = std::get_if<PhysicsBodyCommands::SetVelocity>(&cmd))
            {
                manager.Get(c->BodyID).Velocity = c->Velocity;
            }
            else if (auto* c = std::get_if<PhysicsBodyCommands::SetTransform>(&cmd))
            {
                PhysicsBody& body = manager.Get(c->BodyID);
                body.Position = c->Position;
                body.Rotation = c->Rotation;
            }
        }
    }
    manager.CommitRecycles();
    return highestSyncID;
}