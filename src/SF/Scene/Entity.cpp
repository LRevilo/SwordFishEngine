#include "SF/Scene/Entity.h"
#include "SF/Scene/Scene.h"
#include "SF/Contexts/SceneContext.h"
#include "SF/Scene/Components/ModelInstanceComponent.h"
#include "SF/Scene/Components/TransformComponent.h"    
#include "SF/Scene/Components/PhysicsComponent.h"


namespace SF {

static SceneContext* GScene = nullptr;

entt::registry& GetRegistry() { return GScene->Entities; }

#ifdef ENGINE_BUILD 
void InitEntityScene(SceneContext& scene) { GScene = &scene; }
SceneContext& GetScene() { return *GScene; }
#endif

const TRSNode* Entity::GetTransform() const
{
    auto* tc = GetRegistry().try_get<TransformComponent>(ID);
    if (!tc) return nullptr;
    return &GetScene().EntityTransforms[tc->TransformID];
}

const Maths::Vec3* Entity::GetPosition() const
{
    auto* t = GetTransform();
    if (!t) return nullptr;
    return &t->Translation;
}

const Maths::Quat* Entity::GetRotation() const
{
    auto* t = GetTransform();
    if (!t) return nullptr;
    return &t->Rotation;
}

const Maths::Vec3* Entity::GetScale() const
{
    auto* t = GetTransform();
    if (!t) return nullptr;
    return &t->Scale;
}

void Entity::SetTransform(const Maths::Mat4& transform)
{
    if (!Has<TransformComponent>()) return;
    auto& tc = Get<TransformComponent>();
    TRSNode& trs = GetScene().EntityTransforms[tc.TransformID];
    Maths::Vec3 skew; Maths::Vec4 perspective;
    Maths::Decompose(transform, trs.Translation, trs.Rotation, trs.Scale, skew, perspective);
    GetRegistry().patch<TransformComponent>(ID);
    if (auto* physics = GetRegistry().try_get<PhysicsRigidBodyComponent>(ID))
        physics->UserMovedTransform = true;
}

void Entity::SetTransform(const TRSNode& trs)
{
    if (!Has<TransformComponent>()) return;
    auto& tc = Get<TransformComponent>();
    GetScene().EntityTransforms[tc.TransformID] = trs;
    GetRegistry().patch<TransformComponent>(ID);
    if (auto* physics = GetRegistry().try_get<PhysicsRigidBodyComponent>(ID))
        physics->UserMovedTransform = true;
}

void Entity::SetPosition(const Maths::Vec3& position)
{
    if (!Has<TransformComponent>()) return;
    auto& tc = Get<TransformComponent>();
    GetScene().EntityTransforms[tc.TransformID].Translation = position;
    GetRegistry().patch<TransformComponent>(ID);
    if (auto* physics = GetRegistry().try_get<PhysicsRigidBodyComponent>(ID))
        physics->UserMovedTransform = true;
}

void Entity::SetRotation(const Maths::Quat& rotation)
{
    if (!Has<TransformComponent>()) return;
    auto& tc = Get<TransformComponent>();
    GetScene().EntityTransforms[tc.TransformID].Rotation = rotation;
    GetRegistry().patch<TransformComponent>(ID);
    if (auto* physics = GetRegistry().try_get<PhysicsRigidBodyComponent>(ID))
        physics->UserMovedTransform = true;
}

void Entity::SetScale(const Maths::Vec3& scale)
{
    if (!Has<TransformComponent>()) return;
    auto& tc = Get<TransformComponent>();
    GetScene().EntityTransforms[tc.TransformID].Scale = scale;
    GetRegistry().patch<TransformComponent>(ID);
    if (auto* physics = GetRegistry().try_get<PhysicsRigidBodyComponent>(ID))
        physics->UserMovedTransform = true;
}

void Entity::MovePosition(const Maths::Vec3& movement)
{
    if (!Has<TransformComponent>()) return;
    auto& tc = Get<TransformComponent>();
    GetScene().EntityTransforms[tc.TransformID].Translation += movement;
    GetRegistry().patch<TransformComponent>(ID);
    if (auto* physics = GetRegistry().try_get<PhysicsRigidBodyComponent>(ID))
        physics->UserMovedTransform = true;
}

void Entity::SetPhysicsResult(const Maths::Vec3& position, const Maths::Quat& rotation)
{
    if (!Has<TransformComponent>()) return;
    auto& tc = Get<TransformComponent>();
    GetScene().EntityTransforms[tc.TransformID].Translation = position;
    GetScene().EntityTransforms[tc.TransformID].Rotation    = rotation;
    GetRegistry().patch<TransformComponent>(ID);
}

} // namespace SF