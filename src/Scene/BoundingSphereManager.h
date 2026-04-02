#pragma once
#include <variant>
#include <vector>
#include <memory>
#include "PooledResourceManager.h"
//#include "AssetCommands.h"
#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtx/quaternion.hpp>
#include "GeometryTypes.h"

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