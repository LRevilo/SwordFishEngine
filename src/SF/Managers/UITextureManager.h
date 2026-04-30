#pragma once
#include "SF/Core/ResourceManager.h"  

namespace SF {

namespace UITextureCommands
{
    struct Create
    {
        size_t         Index;
        uint32_t       Width;
        uint32_t       Height;
        unsigned char* pRawData;
    };
    struct Destroy
    {
        size_t Index;
    };
    struct RegisterGPU
    {
        size_t      Index;
        uint32_t    Width;
        uint32_t    Height;
        VkImageView ImageView;
        VkSampler   Sampler;
    };
    struct Update
    {
        size_t      Index;
        VkImageView ImageView;
        VkSampler   Sampler;
    };
}

using UITextureCommand = std::variant<
    UITextureCommands::Create,
    UITextureCommands::Destroy,
    UITextureCommands::RegisterGPU,
    UITextureCommands::Update
>;

struct UITextureResource {
    Renderer::AllocatedImage GPUImage;
    VkDescriptorSet          DescriptorSet { VK_NULL_HANDLE };
    uint32_t                 BindlessIndex { 0 }; // slot in bindless array
    bool                     OwnedByEngine { false };
};

using UITextureManager = ResourceManager<UITextureCommand, UITextureResource, 1024>;
using UITexturePacket  = UITextureManager::CommandPacket;

} // namespace SF
