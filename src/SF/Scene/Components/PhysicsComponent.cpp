#include "SF/Scene/Components/PhysicsComponent.h" 
#include "SF/Contexts/PhysicsContext.h"
#include "SF/Contexts/SceneContext.h"
#include "SF/Physics/Physics.h"
#include "SF/Core/PoolSpan.h"
#include "SF/Scene/Components/TransformComponent.h"

namespace SF {


PhysicsRigidBodyComponent* PhysicsRigidBodyComponent::on_add(
    entt::registry& registry, 
    entt::entity id,
    PhysicsShape shape, 
    PhysicsMotionType motionType, 
    float mass, 
    float restitution)
{
    auto& component              = registry.emplace<PhysicsRigidBodyComponent>(id, shape, motionType, mass, restitution);
    component.BodyID             = GetPhysics().Bodies.AcquireSpan(1).Start;
    component.ValidAtSceneSyncID = GetScene().SceneSyncID;

    Entity entity = {id , &registry};

    auto* tc = entity.TryGet<TransformComponent>();
    if (!tc) tc = entity.Add<TransformComponent>();

    PhysicsBody body{};
    body.MotionType  = component.MotionType;
    body.Mass        = component.Mass;
    body.Restitution = component.Restitution;
    body.Position    = GetScene().EntityTransforms[tc->TransformID].Translation;
    body.Rotation    = GetScene().EntityTransforms[tc->TransformID].Rotation;

    GetPhysics().Bodies.AddCommand(PhysicsBodyCommands::Spawn{ {component.BodyID,1}, { body }, { component.Shape } });
    return &component;
}



//PhysicsComponent* AttachSkinned(Entity& entity, PhysicsContext& physicsCtx, AssetHandle handle)
//{
//  // TODO: actually figure out how to do this;
//}



// PhysicsComponent* PhysicsComponent::OnAdd(Entity& entity, PhysicsContext& physicsCtx, AssetHandle handle)
// {
//     if (handle.IsReady()) return AttachSkinned(entity, physicsCtx, handle);
//     //TODO: don't forget to fix up the pending component list if the physics context does get moved/destroyed/recreated
//     PhysicsContext* physicsPtr = &physicsCtx;
//     entity.Scene->PendingComponents.push_back({
//         [handle]()                     mutable -> bool { return !handle.IsValid() || handle.IsReady(); },
//         [entity, physicsPtr, handle]() mutable         { AttachSkinned(entity, *physicsPtr, handle); }
//     });
// 
//     return nullptr;
// }





} // namespace SF
