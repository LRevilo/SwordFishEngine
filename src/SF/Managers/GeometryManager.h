#pragma once
#include <variant>
#include <filesystem>
#include <memory>
#include "SF/Geometry/GeometryTypes.h"
#include "SF/Renderer/RendererTypes.h"
#include "SF/Core/PooledResourceManager.h" 

namespace SF {
//#include "AssetCommands.h"

struct PendingAsset;
// ---------------------------------------------------------------------------
// Resource
// ---------------------------------------------------------------------------
struct GeometryResource
{
    uint32_t       VertexByteOffset = 0;
    uint32_t       VertexStride     = 0;
    uint32_t       VertexCount      = 0;
    uint32_t       IndexByteOffset  = 0;
    uint32_t       IndexCount       = 0;
    bool           Ready            = false;
};


// ---------------------------------------------------------------------------
// Commands  (App Thread → Render Thread → Upload Thread)
// ---------------------------------------------------------------------------

namespace GeometryCommands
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

using GeometryCommand = std::variant<
    GeometryCommands::Ready,  
    GeometryCommands::Destroy
>;



// ---------------------------------------------------------------------------
// Manager
// ---------------------------------------------------------------------------
                                                                       // max storage, max commands
using GeometryManager = PooledResourceManager<GeometryCommand, GeometryResource, 4096, 1024>; 
using GeometryPacket  = GeometryManager::CommandPacket;


} // namespace SF
