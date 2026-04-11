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

struct Primitive
{   
    uint8_t   VertexType       { 0 };
    uint8_t   MaterialType     { 0 };
    uint8_t   PipelineFlags    { 0 };
    uint8_t   RenderFlags      { 0 }; 

    uint32_t                GeometryID          { INVALID_ID };
    uint32_t                MaterialID          { INVALID_ID };
    uint32_t                BoundingSphereID    { INVALID_ID }; 
 
};

namespace PrimitiveCommands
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

using PrimitiveCommand = std::variant<PrimitiveCommands::Ready, PrimitiveCommands::Destroy>;
using PrimitiveManager = PooledResourceManager<PrimitiveCommand, Primitive, 1'000'000, 1024>;

using PrimitivePacket = PrimitiveManager::CommandPacket;