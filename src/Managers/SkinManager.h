#pragma once
#include <variant>
#include <filesystem>
#include <memory>
#include "GeometryTypes.h"
#include "RendererTypes.h"
#include "PooledResourceManager.h" 
//#include "AssetCommands.h"

struct PendingAsset;
// ---------------------------------------------------------------------------
// Resource
// ---------------------------------------------------------------------------
struct SkinResource
{
    Renderer::AllocatedBuffer Buffer;
    VkDeviceAddress           Address    { 0 };
    uint32_t                  JointCount { 0 };
    bool                      Ready      { false };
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
