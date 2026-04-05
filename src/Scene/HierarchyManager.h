#pragma once
#include <variant>
#include <vector>
#include <memory>
#include <string>
#include "PooledResourceManager.h"
#include "PoolSpan.h"
//#include "AssetCommands.h"
#include <glm/glm.hpp>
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
    //uint32_t                InverseBindMatrix   { INVALID_ID };
    PoolSpan<Primitive>     PrimitiveSpan       {};    
    
    // replaced by 'Primitive Span'
    //uint32_t                GeometryID          { INVALID_ID };
    //uint32_t                MaterialID          { INVALID_ID };
    //uint32_t                BoundingSphereID    { INVALID_ID }; 
    //VertexType              VertexID            { VertexType::Simple };
    std::string             Name                {};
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