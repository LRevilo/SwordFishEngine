#pragma once
#include <variant>
#include <memory>
#include "SF/Core/PooledResourceManager.h"
#include "SF/Maths/Maths.h"

namespace SF {

struct PendingAsset;

struct SkinJoint {
    Maths::Mat4x3 InverseBindMatrix  { Maths::Mat4x3(1.0f) };
    uint32_t    SkinIndex          { UINT32_MAX };
    uint32_t    LocalIndex         { UINT32_MAX };
};

namespace SkinJointCommands
{
    struct Ready   { std::shared_ptr<PendingAsset> Pending; };
    struct Destroy { std::shared_ptr<PendingAsset> Pending; };
}

using SkinJointCommand = std::variant<SkinJointCommands::Ready, SkinJointCommands::Destroy>;
using SkinJointManager = PooledResourceManager<SkinJointCommand, SkinJoint, 1'000'000, 1024>;
using SkinJointPacket  = SkinJointManager::CommandPacket;

namespace SkinJointCommands
{
    void ProcessCommands(SkinJointManager& manager);
}

} // namespace SF
