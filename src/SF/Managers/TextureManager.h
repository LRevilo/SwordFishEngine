#pragma once
#include <variant>
#include <filesystem>
#include <memory>
#include "SF/Renderer/RendererTypes.h"
#include "SF/Core/PooledResourceManager.h"

namespace SF {
//#include "AssetCommands.h"


struct PendingAsset;

// ---------------------------------------------------------------------------
// Resource 
// ---------------------------------------------------------------------------

struct TextureResource
{
    Renderer::AllocatedImage  GPUImage;
    VkDescriptorSet           DescriptorSet = VK_NULL_HANDLE;
    bool                      Ready         = false;
};


// ---------------------------------------------------------------------------
// Commands  (App Thread → Render Thread → Upload Thread)
// ---------------------------------------------------------------------------
namespace TextureCommands {
    struct Ready
    {  
        std::shared_ptr<PendingAsset> Pending;
    };


    struct Destroy
    {
        std::shared_ptr<PendingAsset> Pending;
    };
} 

using TextureCommand = std::variant<
    TextureCommands::Ready,
    TextureCommands::Destroy
>;

// ---------------------------------------------------------------------------
// Manager
// ---------------------------------------------------------------------------

using TextureManager = PooledResourceManager<TextureCommand, TextureResource, 1024, 1024>;
using TexturePacket   = TextureManager::CommandPacket;


} // namespace SF
