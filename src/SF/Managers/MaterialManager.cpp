#include "SF/Managers/MaterialManager.h"
#include "SF/Asset/AssetTypes.h"
#include "SF/Core/Log.h"

namespace SF {

void MaterialCommands::ProcessCommands(MaterialManager& manager)
{
    MaterialPacket packet;
    while (manager.GetNextCommandPacket(packet))
    {
        for (auto& cmd : packet.Commands)
        {
            if (std::holds_alternative<MaterialCommands::Ready>(cmd))
            {
                auto& task = std::get<MaterialCommands::Ready>(cmd);
                auto& span = task.Pending->Info.MaterialSpan;
                //LOG("Materials ready, span [{}, {}], {} materials", span.Start, span.Count, task.Pending->Resources.Materials.size());
                for (uint32_t i = 0; i < span.Count; i++)
                    manager.Get(span.Start + i) = std::move(task.Pending->Resources.Materials[i]);
                task.Pending->DecrementPending();
            }
            else if (std::holds_alternative<MaterialCommands::Destroy>(cmd))
            {
                auto& task = std::get<MaterialCommands::Destroy>(cmd);
                manager.AddRecycle(task.Pending->Info.MaterialSpan);
                task.Pending->DecrementPending();
            }
        }
    }
    manager.CommitRecycles();
}

} // namespace SF
