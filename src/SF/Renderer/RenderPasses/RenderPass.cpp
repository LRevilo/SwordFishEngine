
#include "SF/Renderer/RenderPasses/RenderPass.h"
#include "SF/Contexts/RenderContext.h"
#include "SF/Contexts/DeviceContext.h"

#include "SF/Managers/GeometryManager.h"
#include <volk.h>

namespace SF {

void RenderPass::RecordDrawCalls(Renderer::RenderContext& ctx, Renderer::DeviceContext& dev,
                                  Renderer::FrameContext* frame, uint32_t frameContextIndex,
                                  uint32_t& commandOffset)
{
    uint32_t*                     instanceIDs = (uint32_t*)InstanceIDBuffer->pMappedData;
    VkDrawIndexedIndirectCommand* indirect    = (VkDrawIndexedIndirectCommand*)IndirectBuffer->pMappedData;
    uint32_t instanceIDOffset = 0;

    for (uint32_t p = 0; p < PipelineHandles.size(); p++)
    {
        if (Instances[p].empty()) continue;

        // Bind pipeline first, before any draw calls for this group
        if (PipelineHandles[p].Handle == 0) continue;
        vkCmdBindPipeline(frame->CommandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, (VkPipeline)PipelineHandles[p].Handle);

        uint32_t pipelineCommandStart = commandOffset;

        for (uint32_t g = 0; g < GeoIDs[p].size(); g++)
        {
            auto& instances = Instances[p][g];
            if (instances.empty()) continue;

            uint32_t          sparseGeoID = GeoIDs[p][g];
            GeometryResource& geo         = ctx.Geometry.Get(sparseGeoID);
            if (!geo.Ready) continue;

            uint32_t batchStart = instanceIDOffset;
            for (uint32_t ssboIdx : instances)
                instanceIDs[instanceIDOffset++] = ssboIdx;

            indirect[commandOffset].indexCount    = geo.IndexCount;
            indirect[commandOffset].instanceCount = instanceIDOffset - batchStart;
            indirect[commandOffset].firstIndex    = geo.IndexByteOffset / sizeof(uint32_t);
            indirect[commandOffset].vertexOffset  = 0;
            indirect[commandOffset].firstInstance = batchStart;
            commandOffset++;
        }

        vkCmdDrawIndexedIndirect(frame->CommandBuffer,
            IndirectBuffer->Buffer,
            pipelineCommandStart * sizeof(VkDrawIndexedIndirectCommand),
            commandOffset - pipelineCommandStart,
            sizeof(VkDrawIndexedIndirectCommand));
    }
}

void RenderPass::Destroy(Renderer::DeviceContext& dev)
{
    for (auto& pipeline : PipelineHandles)
        if (pipeline.Handle != 0)
            vkDestroyPipeline(dev.Device, (VkPipeline)pipeline.Handle, nullptr);
    PipelineHandles.clear();
}

} // namespace SF
