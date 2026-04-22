#include "PhysicsContext.h" 
#include "DeviceContext.h"
#include "RenderUtils.h"

namespace Physics
{
    void InitContext(PhysicsContext& ctx, Renderer::DeviceContext& deviceCtx)
    {   
        ctx.Queue = deviceCtx.PhysicsQueue;

        for (int i = 0; i < 3; i++) {
            ctx.Exchange.Slots[i].Bodies.resize(MAX_PHYSICS_BODIES); 
        }

        ctx.GridEntries.resize(MAX_PHYSICS_BODIES);
        ctx.Shapes.resize(MAX_PHYSICS_BODIES);

    auto& buf = ctx.GpuBuffers;

    // CPU -> GPU uploads, host visible
    buf.GridEntryBuffer = Renderer::AllocateBuffer(
        deviceCtx,
        sizeof(PhysicsGridEntry) * MAX_PHYSICS_BODIES,
        VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
        VMA_MEMORY_USAGE_CPU_TO_GPU);

    buf.BodyBuffer = Renderer::AllocateBuffer(
        deviceCtx,
        sizeof(PhysicsBody) * MAX_PHYSICS_BODIES,
        VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
        VMA_MEMORY_USAGE_CPU_TO_GPU);

    // GPU only — no CPU access needed
    buf.CellCountBuffer = Renderer::AllocateBuffer(
        deviceCtx,
        sizeof(uint32_t) * GRID_TOTAL_CELLS,
        VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT,
        VMA_MEMORY_USAGE_GPU_ONLY);

    buf.CellStartBuffer = Renderer::AllocateBuffer(
        deviceCtx,
        sizeof(uint32_t) * GRID_TOTAL_CELLS,
        VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT,
        VMA_MEMORY_USAGE_GPU_ONLY);

    buf.CellBodiesBuffer = Renderer::AllocateBuffer(
        deviceCtx,
        sizeof(uint32_t) * MAX_CELL_BODY_ENTRIES,
        VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
        VMA_MEMORY_USAGE_GPU_ONLY);

    // GPU writes, CPU reads back snapshot
    buf.SnapshotBuffer = Renderer::AllocateBuffer(
        deviceCtx,
        sizeof(PhysicsBodySnapshot) * MAX_PHYSICS_BODIES,
        VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
        VMA_MEMORY_USAGE_GPU_TO_CPU);

    }

    void DestroyContext(PhysicsContext& ctx, Renderer::DeviceContext& deviceCtx)
    {

        auto& buf = ctx.GpuBuffers;
        Renderer::DeallocateBuffer(deviceCtx, buf.GridEntryBuffer);
        Renderer::DeallocateBuffer(deviceCtx, buf.BodyBuffer);
        Renderer::DeallocateBuffer(deviceCtx, buf.CellCountBuffer);
        Renderer::DeallocateBuffer(deviceCtx, buf.CellStartBuffer);
        Renderer::DeallocateBuffer(deviceCtx, buf.CellBodiesBuffer);
        Renderer::DeallocateBuffer(deviceCtx, buf.SnapshotBuffer);


    }
}