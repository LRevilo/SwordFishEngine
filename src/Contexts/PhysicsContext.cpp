#include "PhysicsContext.h" 
#include "DeviceContext.h"

namespace Physics
{
    void InitContext(PhysicsContext& ctx, Renderer::DeviceContext& deviceCtx)
    {   
        ctx.Queue = deviceCtx.PhysicsQueue;

        for (int i = 0; i < 3; i++)
         ctx.Exchange.Slots[i].Bodies.resize(ctx.Bodies.GetCapacity()); 


        ctx.GridEntries.resize(ctx.Bodies.GetCapacity());

    }

    void DestroyContext(PhysicsContext& ctx, Renderer::DeviceContext& deviceCtx)
    {
    }
}