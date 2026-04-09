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

struct PendingAsset;

struct TRSNode
{
    glm::vec3 Translation {};
    glm::quat Rotation    {};
    glm::vec3 Scale       { 1.f, 1.f, 1.f };

    glm::mat4 ToMatrix() const
    {
        return glm::translate(glm::mat4(1.0f), Translation)
             * glm::mat4_cast(Rotation)
             * glm::scale(glm::mat4(1.0f), Scale);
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