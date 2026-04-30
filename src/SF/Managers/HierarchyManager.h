#pragma once
#include <variant>
#include <memory>
#include <string>
#include "SF/Core/PooledResourceManager.h"
#include "SF/Core/PoolSpan.h"
#include "SF/Geometry/GeometryTypes.h"

namespace SF {

struct PendingAsset;
struct Primitive;

struct HierarchyNode
{
    uint32_t                Index          { INVALID_ID };
    uint32_t                ParentIndex    { INVALID_ID };
    PoolSpan<HierarchyNode> Children       {};
    uint32_t                SkinIndex      { INVALID_ID };
    PoolSpan<Primitive>     PrimitiveSpan  {};
    std::string             Name           {};
    uint32_t                SkinJointIndex { INVALID_ID };
    bool                    IsBone         { false };
};

namespace HierarchyCommands
{
    struct Ready   { std::shared_ptr<PendingAsset> Pending; };
    struct Destroy { std::shared_ptr<PendingAsset> Pending; };
}

using HierarchyCommand = std::variant<HierarchyCommands::Ready, HierarchyCommands::Destroy>;
using HierarchyManager = PooledResourceManager<HierarchyCommand, HierarchyNode, 1'000'000, 1024>;
using HierarchyPacket  = HierarchyManager::CommandPacket;

namespace HierarchyCommands
{
    void ProcessCommands(HierarchyManager& manager);
}

} // namespace SF
