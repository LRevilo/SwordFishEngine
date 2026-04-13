#pragma once
#include <variant>
#include <vector>
#include <memory>
#include "PooledResourceManager.h"
//#include "AssetCommands.h"
#include "Maths.h"
#include <glm/gtc/quaternion.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtx/quaternion.hpp>

struct PendingAsset;

struct TRSNode
{
    Maths::Vec3 Translation {};
    Maths::Quat Rotation    {};
    Maths::Vec3 Scale       { 1.f, 1.f, 1.f };

    Maths::Mat4 ToMatrix() const
    {
        return Maths::Translate(Translation)
             * Maths::Rotate(Rotation)
             * Maths::Scale(Scale);
    }
};

namespace TRSCommands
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

using TRSCommand = std::variant<TRSCommands::Ready, TRSCommands::Destroy>;
using TRSManager = PooledResourceManager<TRSCommand, TRSNode, 1'000'000, 1024>;
using TRSPacket  = TRSManager::CommandPacket;