#include "SF/Managers/PrimitiveManager.h"
#include "SF/Asset/AssetTypes.h"
#include "SF/Core/Log.h"

namespace SF {

void PrimitiveCommands::ProcessCommands(PrimitiveManager& manager)
{
    PrimitivePacket packet;
    while (manager.GetNextCommandPacket(packet))
    {
        for (auto& cmd : packet.Commands)
        {
            if (std::holds_alternative<PrimitiveCommands::Ready>(cmd))
            {
                auto& task = std::get<PrimitiveCommands::Ready>(cmd);
                auto& span = task.Pending->Info.PrimitiveSpan;
                //LOG("Primitives ready, span [{}, {}], {} primitives", span.Start, span.Count, task.Pending->Resources.Primitives.size());
                for (uint32_t i = 0; i < span.Count; i++)
                    manager.Get(span.Start + i) = std::move(task.Pending->Resources.Primitives[i]);
                task.Pending->DecrementPending();
            }
            else if (std::holds_alternative<PrimitiveCommands::Destroy>(cmd))
            {
                auto& task = std::get<PrimitiveCommands::Destroy>(cmd);
                manager.AddRecycle(task.Pending->Info.PrimitiveSpan);
                task.Pending->DecrementPending();
            }
        }
    }
    manager.CommitRecycles();
}

} // namespace SF
