#pragma once
#include <vector>
#include <variant>
#include "SF/Renderer/RendererTypes.h" 
#include "SF/Core/ResourceManager.h"

namespace SF {

namespace UIGeometryCommands
{
    struct Create
    {
        size_t Index;
        std::vector<Renderer::UIVertex> Vertices;
        std::vector<int> Indices;
    };
    struct Destroy
    {
        size_t Index;
    };
}

using UIGeometryCommand = std::variant<
    UIGeometryCommands::Create,
    UIGeometryCommands::Destroy
>;

struct UIGeometryResource {
    Renderer::AllocatedBuffer VertexBuffer;
    Renderer::AllocatedBuffer IndexBuffer;
    uint32_t                  IndexCount = 0;
    uint64_t                  VertexBufferAddress; 
};

using UIGeometryManager = ResourceManager<UIGeometryCommand, UIGeometryResource, 1024>;
using UIGeometryPacket  = UIGeometryManager::CommandPacket;

} // namespace SF
