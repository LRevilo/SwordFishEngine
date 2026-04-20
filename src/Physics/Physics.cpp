#include "Physics.h"
#include "PhysicsComponent.h"
#include "TransformComponent.h"
#include "HierarchyManager.h"
#include "Entity.h"
#include "AssetManager.h"
#include "Log.h"

namespace Physics
{



void WriteSnapshot(PhysicsContext& ctx)
{
    //LOG("WriteSnapshot - start, Bodies.Size()={}", ctx.Bodies.Size());
    auto& snapshot = *ctx.Exchange.GetProducer();
    //LOG("WriteSnapshot - got producer snapshot, Bodies size={}", snapshot.Bodies.size());
    
    for (uint32_t i = 0; i < ctx.Bodies.Size(); i++)
    {
        PhysicsBody& body = ctx.Bodies.Get(i);
        if (body.BodyID == INVALID_ID) continue;
        if (body.MotionType == PhysicsMotionType::Static) continue;
        //LOG("WriteSnapshot - writing body {}", body.BodyID);
        auto& snap           = snapshot.Bodies[i];
        snap.Position        = body.Position;
        snap.Rotation        = body.Rotation;
        snap.Velocity        = body.Velocity;
        snap.AngularVelocity = body.AngularVelocity;
    }
    snapshot.PhysicsStepID = ctx.PhysicsStepID;
    snapshot.SceneSyncID   = ctx.SceneSyncID;
    //LOG("WriteSnapshot - done");
}



void Step(PhysicsContext& ctx, double dt)
{
    const Maths::Vec3 Gravity = { 0.0f, 0.0f, -9.81f };
    float fdt = (float)dt;

    for (uint32_t i = 0; i < ctx.Bodies.Size(); i++)
    {
        PhysicsBody& body = ctx.Bodies.Get(i);
        if (body.BodyID == INVALID_ID) continue;
        if (body.MotionType != PhysicsMotionType::Dynamic) continue;

        // Apply gravity
        body.Velocity += Gravity * fdt;

        // Integrate position
        body.Position += body.Velocity * fdt;

        // Sphere/plane collision
        for (uint32_t j = 0; j < ctx.Bodies.Size(); j++)
        {
            PhysicsBody& other = ctx.Bodies.Get(j);
            if (other.BodyID == INVALID_ID) continue;
            if (other.ShapeType != PhysicsShapeType::Plane) continue;

            // Distance from sphere center to plane
            Maths::Vec3 planeNormal = Maths::Rotate(other.Rotation, Maths::Vec3(0.0f, 0.0f, 1.0f));
            float dist = Maths::Dot(planeNormal, body.Position - other.Position);

            if (dist < body.Sphere.Radius)
            {
                // Push sphere out of plane
                body.Position += planeNormal * (body.Sphere.Radius - dist);

                // Reflect velocity
                float vDotN = Maths::Dot(body.Velocity, planeNormal);
                if (vDotN < 0.0f)
                    body.Velocity -= planeNormal * (1.0f + body.Restitution) * vDotN;
            }
        }
    }
}

void Physics::Begin(PhysicsContext& ctx)
{   
    ctx.PhysicsStepID++;
    uint64_t sceneSyncID = PhysicsBodyCommands::ProcessCommands(ctx.Bodies);
    ctx.SceneSyncID = std::max(ctx.SceneSyncID, sceneSyncID);
}

void Physics::Update(PhysicsContext& ctx, double dt)
{
    //LOG("Physics::Update - Step");
    Step(ctx, dt);
    //LOG("Physics::Update - done");
}

void Physics::End(PhysicsContext& ctx)
{
    //LOG("Physics::End - WriteSnapshot");
    WriteSnapshot(ctx);
    //LOG("Physics::End - Publish");
    ctx.Exchange.Publish();

    //LOG("Physics::End - done");
}

} // namespace Physics