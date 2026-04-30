// RenderPass.h
#pragma once
#include <cstdint>
#include <vector>
#include "SF/Core/CachedMap.h"   
#include "SF/Renderer/RendererTypes.h"
#include "SF/Renderer/PipelineCommon.h"

namespace SF {

namespace Renderer {
    struct RenderContext;
    struct DeviceContext;
}


class RenderPass
{
public:
    virtual ~RenderPass() = default;    

    virtual void Init(Renderer::RenderContext& ctx, Renderer::DeviceContext& dev, uint32_t frameCount) {}
    virtual void Destroy(Renderer::DeviceContext& dev); 

    
    // --- Pipeline management ---
    // Each derived pass implements this to build its own pipeline variant
    virtual PipelineInfo BuildPipeline(Renderer::RenderContext& ctx,
                                       Renderer::DeviceContext& dev,
                                       uint32_t pipelineID) = 0;

    // --- Instance data management ---
    void Clear()
    {
        for (auto& p : Instances)
            for (auto& g : p)
                g.clear();
    }

    uint32_t GetOrAddPipeline(Renderer::RenderContext& ctx,
                              Renderer::DeviceContext& dev,
                              uint32_t sparseID)
    {
        if (auto* found = PipelineCache.Find(sparseID)) return *found;

        uint32_t dense = (uint32_t)PipelineHandles.size();
        PipelineCache.Set(sparseID, dense);
        PipelineHandles.push_back(BuildPipeline(ctx, dev, sparseID)); // compile immediately
        GeoIDs.emplace_back();
        GeoCache.emplace_back();
        Instances.emplace_back();
        return dense;
    }

    uint32_t GetOrAddGeo(uint32_t sparseGeoID, uint32_t denseP)
    {
        if (auto* found = GeoCache[denseP].Find(sparseGeoID)) return *found;
        uint32_t dense = (uint32_t)GeoIDs[denseP].size();
        GeoCache[denseP].Set(sparseGeoID, dense);
        GeoIDs[denseP].push_back(sparseGeoID);
        Instances[denseP].emplace_back();
        return dense;
    }

    void AddInstance(Renderer::RenderContext& ctx, Renderer::DeviceContext& dev,
                     uint32_t pipelineKey, uint32_t geoID, uint32_t ssboOffset)
    {
        uint32_t denseP = GetOrAddPipeline(ctx, dev, pipelineKey);
        uint32_t denseG = GetOrAddGeo(geoID, denseP);
        Instances[denseP][denseG].push_back(ssboOffset);
    }

    // --- Resize and Record — derived passes implement these ---
    virtual void Resize(Renderer::RenderContext& ctx,
                        Renderer::DeviceContext& dev,
                        uint32_t frameContextIndex,
                        uint32_t width, uint32_t height) {}

    virtual void Record(Renderer::RenderContext& ctx,
                        Renderer::DeviceContext& dev,
                        Renderer::FrameContext* frame,
                        uint32_t frameContextIndex,
                        uint32_t& commandOffset) = 0;   

                        
    void RecordDrawCalls(Renderer::RenderContext& ctx,
                        Renderer::DeviceContext& dev,
                        Renderer::FrameContext* frame,
                        uint32_t frameContextIndex,
                        uint32_t& commandOffset);

    // --- GPU buffers — set each frame in Begin ---
    Renderer::AllocatedBuffer* InstanceIDBuffer = nullptr;
    Renderer::AllocatedBuffer* IndirectBuffer   = nullptr;

protected:
    std::vector<PipelineInfo>                                  PipelineHandles; // [dense] -> PipelineInfo
    CachedMap<uint32_t, uint32_t, 16, UINT32_MAX>              PipelineCache;   // sparse -> dense   

    
    std::vector<std::vector<std::vector<uint32_t>>>            Instances;
    std::vector<std::vector<uint32_t>>                         GeoIDs;
    std::vector<CachedMap<uint32_t, uint32_t, 16, UINT32_MAX>> GeoCache;
};

} // namespace SF
