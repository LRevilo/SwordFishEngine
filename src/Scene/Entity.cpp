// Entity.cpp
#include "Entity.h"

#include "ModelInstanceComponent.h"
#include "TransformComponent.h" 



void Entity::SetTransform(const Maths::Mat4& transform)
{
    if (!Has<TransformComponent>()) return;
    auto& tc = Get<TransformComponent>();
    TRSNode& trs = Scene->EntityTransforms[tc.TransformID];
    Maths::Vec3 skew; Maths::Vec4 perspective;
    Maths::Decompose(transform, trs.Translation, trs.Rotation, trs.Scale, skew, perspective);
    Scene->Entities.patch<TransformComponent>(ID);
    
}

void Entity::SetTransform(const TRSNode& trs)
{
    if (!Has<TransformComponent>()) return;
    auto& tc = Get<TransformComponent>();
    Scene->EntityTransforms[tc.TransformID] = trs;
    Scene->Entities.patch<TransformComponent>(ID);
}

void Entity::SetPosition(const Maths::Vec3& position)
{
    if (!Has<TransformComponent>()) return;
    auto& tc = Get<TransformComponent>();
    Scene->EntityTransforms[tc.TransformID].Translation = position;
    Scene->Entities.patch<TransformComponent>(ID);
}

void Entity::SetRotation(const Maths::Quat& rotation)
{
    if (!Has<TransformComponent>()) return;
    auto& tc = Get<TransformComponent>();
    Scene->EntityTransforms[tc.TransformID].Rotation = rotation;
    Scene->Entities.patch<TransformComponent>(ID);
}

void Entity::SetScale(const Maths::Vec3& scale)
{
    if (!Has<TransformComponent>()) return;
    auto& tc = Get<TransformComponent>();
    Scene->EntityTransforms[tc.TransformID].Scale = scale;
    Scene->Entities.patch<TransformComponent>(ID);
}

void Entity::MovePosition(const Maths::Vec3& movement)
{
    if (!Has<TransformComponent>()) return;
    auto& tc = Get<TransformComponent>();
    Scene->EntityTransforms[tc.TransformID].Translation += movement;
    Scene->Entities.patch<TransformComponent>(ID);
}