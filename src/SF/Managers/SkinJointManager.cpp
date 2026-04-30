#include "SF/Managers/SkinJointManager.h"
#include "SF/Asset/AssetTypes.h"
#include "SF/Core/Log.h"

namespace SF {

void SkinJointCommands::ProcessCommands(SkinJointManager& manager)
{
    SkinJointPacket packet;
    while (manager.GetNextCommandPacket(packet))
    {
        for (auto& cmd : packet.Commands)
        {
            if (std::holds_alternative<SkinJointCommands::Ready>(cmd))
            {
                auto& task = std::get<SkinJointCommands::Ready>(cmd);
                auto& span = task.Pending->Info.SkinJointSpan;
                //LOG("SkinJoints ready, span [{}, {}], {} joints", span.Start, span.Count, task.Pending->Resources.SkinJoints.size());
                for (uint32_t i = 0; i < span.Count; i++) {
                    manager.Get(span.Start + i) = std::move(task.Pending->Resources.SkinJoints[i]);
                }
                task.Pending->DecrementPending();
            }
            else if (std::holds_alternative<SkinJointCommands::Destroy>(cmd))
            {
                auto& task = std::get<SkinJointCommands::Destroy>(cmd);
                manager.AddRecycle(task.Pending->Info.SkinJointSpan);
                task.Pending->DecrementPending();
            }
        }
    }
    manager.CommitRecycles();
}

} // namespace SF
