#pragma once
#include <variant>
#include <memory>
#include "PooledResourceManager.h"
#include "MaterialTypes.h"

struct PendingAsset;

namespace MaterialCommands
{
    struct Ready   { std::shared_ptr<PendingAsset> Pending; };
    struct Destroy { std::shared_ptr<PendingAsset> Pending; };
}

using MaterialCommand = std::variant<MaterialCommands::Ready, MaterialCommands::Destroy>;
using MaterialManager = PooledResourceManager<MaterialCommand, MaterialData, 4096, 1024>;
using MaterialPacket  = MaterialManager::CommandPacket;

namespace MaterialCommands
{
    void ProcessCommands(MaterialManager& manager);
}