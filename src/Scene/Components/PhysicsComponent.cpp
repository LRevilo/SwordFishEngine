#include "PhysicsComponent.h"
#include "Physics.h"
#include "Entity.h"
#include "TransformComponent.h"


PhysicsComponent* AttachRigid(Entity& entity, PhysicsContext& physicsCtx, PhysicsComponentData data)
{
    auto* tc = entity.TryGet<TransformComponent>();
    if (!tc) tc = entity.Add<TransformComponent>();

    auto& component                 = entity.Scene->Entities.emplace<PhysicsComponent>(entity.ID);
    component.Type                  = PhysicsComponentType::Rigid;
    component.Bodies                = { data };
    component.BodySpan              = physicsCtx.Bodies.AcquireSpan(1);
    component.ValidAfterSceneSyncID = entity.Scene->SceneSyncID;
    component.PhysicsCtx            = &physicsCtx;   
    
    PhysicsBody body{};
    body.BodyID      = component.BodySpan.Start;
    body.MotionType  = data.MotionType;
    body.ShapeType   = data.ShapeType;
    body.Mass        = data.Mass;
    body.Restitution = data.Restitution;
    body.Position    = entity.Scene->EntityTransforms[tc->TransformID].Translation;

    if (data.ShapeType == PhysicsShapeType::Sphere)
        body.Sphere = data.Sphere;
    else if (data.ShapeType == PhysicsShapeType::Plane)
        body.Plane = data.Plane;

    physicsCtx.Bodies.AddCommand(PhysicsBodyCommands::Spawn{ component.BodySpan, { body } });
    return &component;
}

PhysicsComponent* AttachSkinned(Entity& entity, PhysicsContext& physicsCtx, AssetHandle handle)
{
    const Asset& asset  = *handle;
    auto& component     = entity.Scene->Entities.emplace<PhysicsComponent>(entity.ID);
    component.Type      = PhysicsComponentType::Skinned;
    component.ValidAfterSceneSyncID = entity.Scene->SceneSyncID;
    component.PhysicsCtx            = &physicsCtx; 

    auto* tc = entity.TryGet<TransformComponent>();
    if (!tc) tc = entity.Add<TransformComponent>();
    Maths::Mat4 entityMat = entity.Scene->EntityTransforms[tc->TransformID].ToMatrix();

    std::vector<PhysicsBody> bodies;

    for (uint32_t i = 0; i < asset.HierarchySpan.Count; i++)
    {
        const HierarchyNode& node = entity.Scene->AssetHierarchy.Get(asset.HierarchySpan.Start + i);
        if (!node.IsBone) continue;

        PhysicsComponentData data{};
        data.MotionType  = PhysicsMotionType::Kinematic;
        data.ShapeType   = PhysicsShapeType::Sphere;
        data.Mass        = 1.0f;
        data.Restitution = 0.5f;
        data.Sphere      = { 0.1f };
        component.Bodies.push_back(data);

        const TRSNode& trs = entity.Scene->AssetTransforms.Get(asset.TRSSpan.Start + i);
        Maths::Mat4 worldMat = entityMat * trs.ToMatrix();

        PhysicsBody body{};
        body.BodyID      = component.BodySpan.Start + (uint32_t)bodies.size();
        body.MotionType  = data.MotionType;
        body.ShapeType   = data.ShapeType;
        body.Mass        = data.Mass;
        body.Restitution = data.Restitution;
        body.Position    = Maths::Vec3(worldMat[3]);
        body.Sphere      = { 0.1f };
        bodies.push_back(body);
    }

    component.BodySpan = physicsCtx.Bodies.AcquireSpan(bodies.size());

    // fix up body IDs now that we have the span
    for (uint32_t i = 0; i < bodies.size(); i++)
        bodies[i].BodyID = component.BodySpan.Start + i;

    physicsCtx.Bodies.AddCommand(PhysicsBodyCommands::Spawn{ component.BodySpan, std::move(bodies) });
    return &component;
}


PhysicsComponent* PhysicsComponent::OnAdd(Entity& entity, PhysicsContext& physicsCtx, PhysicsComponentData data)
{
    return AttachRigid(entity, physicsCtx, data);
}

PhysicsComponent* PhysicsComponent::OnAdd(Entity& entity, PhysicsContext& physicsCtx, AssetHandle handle)
{
    if (handle.IsReady()) return AttachSkinned(entity, physicsCtx, handle);
    //TODO: don't forget to fix up the pending component list if the physics context does get moved/destroyed/recreated
    PhysicsContext* physicsPtr = &physicsCtx;
    entity.Scene->PendingComponents.push_back({
        [handle]()                     mutable -> bool { return !handle.IsValid() || handle.IsReady(); },
        [entity, physicsPtr, handle]() mutable         { AttachSkinned(entity, *physicsPtr, handle); }
    });

    return nullptr;
}



