#pragma once
#include <variant>
#include <memory>
#include "SF/Core/PooledResourceManager.h"
#include "SF/Maths/TRS.h"

namespace SF {

struct PendingAsset;



namespace TRSCommands
{
    struct Ready   { std::shared_ptr<PendingAsset> Pending; };
    struct Destroy { std::shared_ptr<PendingAsset> Pending; };
}

using TRSCommand = std::variant<TRSCommands::Ready, TRSCommands::Destroy>;
using TRSManager = PooledResourceManager<TRSCommand, TRS, 1'000'000, 1024>;
using TRSPacket  = TRSManager::CommandPacket;

namespace TRSCommands
{
    void ProcessCommands(TRSManager& manager);
}

} // namespace SF
