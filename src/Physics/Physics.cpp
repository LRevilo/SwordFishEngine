#include "Physics.h"
#include "PhysicsComponent.h"
#include "TransformComponent.h"
#include "HierarchyManager.h"
#include "Entity.h"
#include "AssetManager.h"
#include "Log.h"

namespace Physics
{
void CollideSphereVsPlane(PhysicsContext& ctx, uint32_t sphereID, uint32_t planeID)
{
    PhysicsBody& sphere = ctx.Bodies.Get(sphereID);
    PhysicsBody& plane  = ctx.Bodies.Get(planeID);

    Maths::Vec3 planeNormal = Maths::Rotate(plane.Rotation, Maths::Vec3(0.0f, 0.0f, 1.0f));
    float dist = Maths::Dot(planeNormal, sphere.Position - plane.Position);

    if (dist >= sphere.Sphere.Radius) return;

    float penetration = sphere.Sphere.Radius - dist;

    auto& snap = ctx.Exchange.GetProducer()->Bodies[sphereID];

    // position correction
    snap.Position += planeNormal * penetration;

    // velocity correction
    float vDotN = Maths::Dot(sphere.Velocity, planeNormal);
    if (vDotN < 0.0f)
        snap.Velocity -= planeNormal * (1.0f + sphere.Restitution) * vDotN;

    // angular impulse
    Maths::Vec3 contactPoint = sphere.Position - planeNormal * dist;
    Maths::Vec3 rA = contactPoint - sphere.Position;
    float inertia = 0.4f * sphere.Mass * sphere.Sphere.Radius * sphere.Sphere.Radius;
    Maths::Vec3 impulseVec = planeNormal * -(1.0f + sphere.Restitution) * vDotN * sphere.Mass;
    snap.AngularVelocity += Maths::Cross(rA, impulseVec) / inertia;
}

void CollideSphereVsSphere(PhysicsContext& ctx, uint32_t aID, uint32_t bID)
{
    PhysicsBody& bodyA = ctx.Bodies.Get(aID);
    PhysicsBody& bodyB = ctx.Bodies.Get(bID);

    Maths::Vec3 delta = bodyA.Position - bodyB.Position;
    float dist = Maths::Length(delta);
    float minDist = bodyA.Sphere.Radius + bodyB.Sphere.Radius;

    if (dist >= minDist) return;
    if (dist < 0.0001f) return;

    Maths::Vec3 normal = delta / dist;
    float penetration = minDist - dist;

    float totalMass    = bodyA.Mass + bodyB.Mass;
    float ratioA       = bodyB.Mass / totalMass;
    float ratioB       = bodyA.Mass / totalMass;
    float restitution  = Maths::Min(bodyA.Restitution, bodyB.Restitution);

    Maths::Vec3 relVel       = bodyA.Velocity - bodyB.Velocity;
    float       velAlongNormal = Maths::Dot(relVel, normal);

    float impulse = 0.0f;
    if (velAlongNormal < 0.0f)
        impulse = -(1.0f + restitution) * velAlongNormal / (1.0f/bodyA.Mass + 1.0f/bodyB.Mass);

    Maths::Vec3 impulseVec = normal * impulse;

    float inertiaA = 0.4f * bodyA.Mass * bodyA.Sphere.Radius * bodyA.Sphere.Radius;
    float inertiaB = 0.4f * bodyB.Mass * bodyB.Sphere.Radius * bodyB.Sphere.Radius;

    Maths::Vec3 rA = normal  * bodyA.Sphere.Radius;
    Maths::Vec3 rB = -normal * bodyB.Sphere.Radius;

    auto& snapA = ctx.Exchange.GetProducer()->Bodies[aID];
    auto& snapB = ctx.Exchange.GetProducer()->Bodies[bID];

    snapA.Position        += normal * penetration * ratioA;
    snapB.Position        -= normal * penetration * ratioB;

    snapA.Velocity        += impulseVec / bodyA.Mass;
    snapB.Velocity        -= impulseVec / bodyB.Mass;

    snapA.AngularVelocity += Maths::Cross(rA, impulseVec) / inertiaA;
    snapB.AngularVelocity -= Maths::Cross(rB, impulseVec) / inertiaB;
}

void InsertBodyInGrid(PhysicsContext& ctx, uint32_t bodyID)
{    
    PhysicsBody& body = ctx.Bodies.Get(bodyID);
    float radius = body.ShapeType == PhysicsShapeType::Sphere ? body.Sphere.Radius : 0.5f;
    Maths::Vec3 min = body.Position - Maths::Vec3(radius);
    Maths::Vec3 max = body.Position + Maths::Vec3(radius);

    auto& entry   = ctx.GridEntries[body.BodyID];
    entry.CellMin = ctx.Grid.WorldToCell(min);
    entry.CellMax = ctx.Grid.WorldToCell(max);

    if (ctx.Grid.IsInGridCellBounds(entry.CellMin, entry.CellMax))
    {
        entry.InGrid = true;
        ctx.Grid.AddToCells(body.BodyID, entry.CellMin, entry.CellMax);
    }
} 

void RemoveBodyFromGrid(PhysicsContext& ctx, uint32_t bodyID)
{
    auto& entry = ctx.GridEntries[bodyID];
    if (entry.InGrid)
        ctx.Grid.RemoveFromCells(bodyID, entry.CellMin, entry.CellMax);
    entry.InGrid  = false;
    entry.IsValid = false;
}



void UpdateBodyInGrid(PhysicsContext& ctx, uint32_t bodyID)
{   
    PhysicsBody& body = ctx.Bodies.Get(bodyID);
    float radius = body.ShapeType == PhysicsShapeType::Sphere ? body.Sphere.Radius : 0.5f;
    Maths::Vec3 min = body.Position - Maths::Vec3(radius);
    Maths::Vec3 max = body.Position + Maths::Vec3(radius);

    Maths::IVec3 newCellMin = ctx.Grid.WorldToCell(min);
    Maths::IVec3 newCellMax = ctx.Grid.WorldToCell(max);

    auto& entry = ctx.GridEntries[body.BodyID];
    if (newCellMin == entry.CellMin && newCellMax == entry.CellMax) return;

    ctx.Grid.RemoveFromCells(body.BodyID, entry.CellMin, entry.CellMax);
    entry.CellMin = newCellMin;
    entry.CellMax = newCellMax;
    ctx.Grid.AddToCells(body.BodyID, entry.CellMin, entry.CellMax);
}


void OnGridShift(PhysicsContext& ctx, Maths::IVec3 newOrigin)
{
    ctx.Grid.SetOrigin(newOrigin);
    
    Maths::IVec3 gridMin = ctx.Grid.GetGridCellMin();
    Maths::IVec3 gridMax = ctx.Grid.GetGridCellMax();

    for (uint32_t i = 0; i < MAX_PHYSICS_BODIES; i++)
    {
        auto& entry = ctx.GridEntries[i];
        if (!entry.InGrid) continue;

        if (entry.CellMin.x < gridMin.x || entry.CellMax.x > gridMax.x ||
            entry.CellMin.y < gridMin.y || entry.CellMax.y > gridMax.y ||
            entry.CellMin.z < gridMin.z || entry.CellMax.z > gridMax.z)
        {
            entry.InGrid = false;
        }
    }
} 


void WriteSnapshot(PhysicsContext& ctx)
{
    auto& snapshot = *ctx.Exchange.GetProducer();
    
    for (uint32_t i = 0; i < ctx.Bodies.Size(); i++)
    {
        PhysicsBody& body = ctx.Bodies.Get(i);
        if (body.BodyID == INVALID_ID) continue;
        if (body.MotionType == PhysicsMotionType::Static) continue;

        auto& snap = snapshot.Bodies[i];

        // After updating physics, snapshot contains 'deltas'
        // Add the deltas to the main  PhysicsBodies in the manager,
        // the copy that final result back to the snapshot to send
        // to the scene
        body.Position        += snap.Position;
        body.Velocity        += snap.Velocity;
        body.AngularVelocity += snap.AngularVelocity;

        snap.Position        = body.Position;
        snap.Rotation        = body.Rotation;
        snap.Velocity        = body.Velocity;
        snap.AngularVelocity = body.AngularVelocity;
    }

    snapshot.PhysicsStepID = ctx.PhysicsStepID;
    snapshot.SceneSyncID   = ctx.SceneSyncID;
}

void Physics::Step(PhysicsContext& ctx, double dt)
{
    const Maths::Vec3 Gravity = { 0.0f, 0.0f, -9.81f };
    float fdt = (float)dt;

    // Pass 1 — integrate and update grid
    for (uint32_t i = 0; i < ctx.Bodies.Size(); i++)
    {
        PhysicsBody& body = ctx.Bodies.Get(i);
        if (body.BodyID == INVALID_ID) continue;
        if (body.MotionType != PhysicsMotionType::Dynamic) continue;
        body.Velocity += Gravity * fdt;
        body.Position += body.Velocity * fdt;
        UpdateBodyInGrid(ctx, i);
    }

    // Pass 2 — broad phase, collect typed pairs
    std::vector<std::pair<uint32_t, uint32_t>> SpherePlanePairs;
    std::vector<std::pair<uint32_t, uint32_t>> SphereSpherePairs;

    for (uint32_t i = 0; i < ctx.Bodies.Size(); i++)
    {
        PhysicsBody& body = ctx.Bodies.Get(i);
        if (body.BodyID == INVALID_ID) continue;
        //if (body.MotionType != PhysicsMotionType::Dynamic) continue;
        auto& entry = ctx.GridEntries[i];
        if (!entry.InGrid) continue;

        for (uint32_t otherID : ctx.Grid.QueryViewCells(entry.CellMin, entry.CellMax))
        {
            if (otherID <= i) continue;
            PhysicsBody& other = ctx.Bodies.Get(otherID);
            if (other.BodyID == INVALID_ID) continue;

            PhysicsShapeType typeA = body.ShapeType;
            PhysicsShapeType typeB = other.ShapeType;

            if (typeA == PhysicsShapeType::Sphere && typeB == PhysicsShapeType::Sphere)
                SphereSpherePairs.push_back({i, otherID});
            else if (typeA == PhysicsShapeType::Sphere && typeB == PhysicsShapeType::Plane)
                SpherePlanePairs.push_back({i, otherID});
            else if (typeA == PhysicsShapeType::Plane && typeB == PhysicsShapeType::Sphere)
                SpherePlanePairs.push_back({otherID, i});
        }
    }

    // Pass 3 — narrow phase, branchless per list
    for (auto& [a, b] : SpherePlanePairs)
        CollideSphereVsPlane(ctx, a,b);

    for (auto& [a, b] : SphereSpherePairs)
        CollideSphereVsSphere(ctx, a, b);
}




void Begin(PhysicsContext& ctx)
{   
    ctx.PhysicsStepID++;
    uint64_t sceneSyncID = PhysicsBodyCommands::ProcessCommands(ctx);
    ctx.SceneSyncID = std::max(ctx.SceneSyncID, sceneSyncID);  


        // zero out snapshot deltas for this step
    auto& snapshot = *ctx.Exchange.GetProducer();
    for (uint32_t i = 0; i < ctx.Bodies.Size(); i++)
    {
        auto& snap           = snapshot.Bodies[i];
        snap.Position        = {};
        snap.Velocity        = {};
        snap.AngularVelocity = {};
    }
}

void Update(PhysicsContext& ctx, double dt)
{
    //LOG("Physics::Update - Step");
    Step(ctx, dt);
    //LOG("Physics::Update - done");
}

void End(PhysicsContext& ctx)
{
    //LOG("Physics::End - WriteSnapshot");
    WriteSnapshot(ctx);
    //LOG("Physics::End - Publish");
    ctx.Exchange.Publish();

    //LOG("Physics::End - done");
}

} // namespace Physics