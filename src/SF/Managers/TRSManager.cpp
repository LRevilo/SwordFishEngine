#include "SF/Managers/TRSManager.h"
#include "SF/Asset/AssetTypes.h"
#include "SF/Core/Log.h"

namespace SF {

void TRSCommands::ProcessCommands(TRSManager& manager)
{
    TRSPacket packet;
    while (manager.GetNextCommandPacket(packet))
    {
        for (auto& cmd : packet.Commands)
        {
            if (std::holds_alternative<TRSCommands::Ready>(cmd))
            {
                auto& task = std::get<TRSCommands::Ready>(cmd);
                auto& span = task.Pending->Info.TRSSpan;
                //LOG("TRS ready, span [{}, {}], {} nodes", span.Start, span.Count, task.Pending->Resources.TRSNodes.size());
                for (uint32_t i = 0; i < span.Count; i++)
                    manager.Get(span.Start + i) = std::move(task.Pending->Resources.TRSNodes[i]);
                task.Pending->DecrementPending();
            }
            else if (std::holds_alternative<TRSCommands::Destroy>(cmd))
            {
                auto& task = std::get<TRSCommands::Destroy>(cmd);
                manager.AddRecycle(task.Pending->Info.TRSSpan);
                task.Pending->DecrementPending();
            }
        }
    }
    manager.CommitRecycles();
}

} // namespace SF
