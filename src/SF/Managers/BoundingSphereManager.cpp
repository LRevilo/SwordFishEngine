#include "SF/Managers/BoundingSphereManager.h" 
#include "SF/Asset/AssetTypes.h"
#include "SF/Core/Log.h"  

namespace SF {


void BoundingSphereCommands::ProcessCommands(BoundingSphereManager& manager)
{
    BoundingSpherePacket packet;
    while (manager.GetNextCommandPacket(packet))
    {   
        for (auto& cmd : packet.Commands)
        {
            if (std::holds_alternative<BoundingSphereCommands::Ready>(cmd))
            {
                auto& task = std::get<BoundingSphereCommands::Ready>(cmd);
                auto& span = task.Pending->Info.BoundingSphereSpan; 
                //LOG("Bounding spheres ready, span [{}, {}], {} nodes", span.Start, span.Count, task.Pending->Resources.BoundingSpheres.size());

                for (uint32_t i = 0; i < span.Count; i++)
                    manager.Get(span.Start + i) = std::move(task.Pending->Resources.BoundingSpheres[i]);
                task.Pending->DecrementPending();
            }
            else if (std::holds_alternative<BoundingSphereCommands::Destroy>(cmd))
            {
                auto& task = std::get<BoundingSphereCommands::Destroy>(cmd);
                manager.AddRecycle(task.Pending->Info.BoundingSphereSpan);
                task.Pending->DecrementPending();
            }
        }
    }
    manager.CommitRecycles();
}

} // namespace SF
