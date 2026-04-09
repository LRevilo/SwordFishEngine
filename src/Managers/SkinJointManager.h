#pragma once
#include <variant>
#include <vector>
#include <memory>
#include "PooledResourceManager.h"
#include <glm/glm.hpp>
   

struct PendingAsset;   

struct SkinJoint {
    uint32_t  SkinIndex         { UINT32_MAX };
    uint32_t  LocalIndex        { UINT32_MAX };
    glm::mat4 InverseBindMatrix { glm::mat4(1.0f) };
};

namespace SkinJointCommands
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

using SkinJointCommand = std::variant<SkinJointCommands::Ready, SkinJointCommands::Destroy>;
using SkinJointManager = PooledResourceManager<SkinJointCommand, SkinJoint, 1'000'000, 1024>;
using SkinJointPacket  = SkinJointManager::CommandPacket;