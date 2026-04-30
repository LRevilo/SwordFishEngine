#pragma once
#include <variant>
#include <memory>
#include "SF/Core/PooledResourceManager.h"
#include "SF/Material/MaterialTypes.h"

namespace SF {

struct PendingAsset;

namespace MaterialCommands
{
    struct Ready   { std::shared_ptr<PendingAsset> Pending; };
    struct Destroy { std::shared_ptr<PendingAsset> Pending; };
}

using MaterialCommand = std::variant<MaterialCommands::Ready, MaterialCommands::Destroy>;
using MaterialManager = PooledResourceManager<MaterialCommand, Material, 4096, 1024>;
using MaterialPacket  = MaterialManager::CommandPacket;

namespace MaterialCommands
{
    void ProcessCommands(MaterialManager& manager);
}

} // namespace SF
