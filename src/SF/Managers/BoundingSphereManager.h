#pragma once
#include <variant>
#include <memory>
#include "SF/Core/PooledResourceManager.h"
#include "SF/Geometry/GeometryTypes.h"

namespace SF {

struct PendingAsset;

namespace BoundingSphereCommands
{   
    struct Ready
    {
        std::shared_ptr<PendingAsset> Pending;
    };
    struct Destroy
    {
        std::shared_ptr<PendingAsset> Pending;
    };
}

using BoundingSphereCommand = std::variant<
    BoundingSphereCommands::Ready, 
    BoundingSphereCommands::Destroy
>;  

using BoundingSphereManager = PooledResourceManager<BoundingSphereCommand, BoundingSphere, 4096, 1024>;
using BoundingSpherePacket  = BoundingSphereManager::CommandPacket;


namespace BoundingSphereCommands
{  
    void ProcessCommands(BoundingSphereManager& manager);
}

} // namespace SF
