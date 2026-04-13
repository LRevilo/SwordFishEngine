#pragma once
#include <variant>
#include <vector>
#include <memory>
#include <string>
#include "PooledResourceManager.h"
#include "PoolSpan.h"
//#include "AssetCommands.h"
#include "Maths.h"
#include <glm/gtc/quaternion.hpp>
#include "GeometryTypes.h"


struct PendingAsset;
struct Primitive;  // forward declare


struct HierarchyNode
{
    uint32_t                Index               { INVALID_ID };
    uint32_t                ParentIndex         { INVALID_ID };
    PoolSpan<HierarchyNode> Children            {};
    uint32_t                SkinIndex           { INVALID_ID };
    PoolSpan<Primitive>     PrimitiveSpan       {};    
    
    std::string             Name                {};
    uint32_t                SkinJointIndex      { INVALID_ID }; // absolute index into AssetSkinJoints, INVALID_ID if not a bone
    bool                    IsBone              { false };
};

namespace HierarchyCommands
{
    struct Ready
    {
        std::shared_ptr<PendingAsset>  Pending;
    };
    struct Destroy
    {
        std::shared_ptr<PendingAsset> Pending;
    };
}

using HierarchyCommand = std::variant<HierarchyCommands::Ready, HierarchyCommands::Destroy>;
using HierarchyManager = PooledResourceManager<HierarchyCommand, HierarchyNode, 1'000'000, 1024>;

using HierarchyPacket = HierarchyManager::CommandPacket;