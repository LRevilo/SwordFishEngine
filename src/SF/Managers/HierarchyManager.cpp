#include "SF/Managers/HierarchyManager.h"
#include "SF/Asset/AssetTypes.h"
#include "SF/Core/Log.h"

namespace SF {

void HierarchyCommands::ProcessCommands(HierarchyManager& manager)
{
    HierarchyPacket packet;
    while (manager.GetNextCommandPacket(packet))
    {
        for (auto& cmd : packet.Commands)
        {   
            if (std::holds_alternative<HierarchyCommands::Ready>(cmd))
            {
                auto& task = std::get<HierarchyCommands::Ready>(cmd);  

               // LOG("Hierarchy ready, span [{}, {}], {} nodes", 
               // task.Pending->Info.HierarchySpan.Start,
               // task.Pending->Info.HierarchySpan.Count,
               // task.Pending->Resources.HierarchyNodes.size()); 

                auto& span = task.Pending->Info.HierarchySpan;
                for (uint32_t i = 0; i < span.Count; i++)
                    manager.Get(span.Start + i) = std::move(task.Pending->Resources.HierarchyNodes[i]);
                task.Pending->DecrementPending();
            }
            else if (std::holds_alternative<HierarchyCommands::Destroy>(cmd))
            {
                auto& task = std::get<HierarchyCommands::Destroy>(cmd);
                manager.AddRecycle(task.Pending->Info.HierarchySpan);
                task.Pending->DecrementPending();
            }
        }
    }
    manager.CommitRecycles();
}

} // namespace SF
