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


// GPU SIDE
struct SkinResource
{
    uint32_t                  SkinOffset     { 0 };
    uint32_t                  JointCount     { 0 };
    bool                      Ready          { false };
};


// ---------------------------------------------------------------------------
// Commands  (App Thread → Render Thread → Upload Thread)
// ---------------------------------------------------------------------------

namespace SkinCommands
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

using SkinCommand = std::variant<
    SkinCommands::Ready,  
    SkinCommands::Destroy
>;



// ---------------------------------------------------------------------------
// Manager
// ---------------------------------------------------------------------------
                                                                       // max storage, max commands
using SkinManager = PooledResourceManager<SkinCommand, SkinResource, 4096, 1024>; 
using SkinPacket  = SkinManager::CommandPacket;


} // namespace SF
