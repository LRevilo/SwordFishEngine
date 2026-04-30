// Entity.cpp
#include "SF/Scene/Entity.h"

#include "SF/Scene/Scene.h"
#include "SF/Scene/Components/ModelInstanceComponent.h"
#include "SF/Scene/Components/TransformComponent.h"    
#include "SF/Scene/Components/PhysicsComponent.h"

namespace SF {



const TRSNode* Entity::GetTransform() const
{
    auto* tc = Scene->Entities.try_get<TransformComponent>(ID);
    if (!tc) return nullptr;
    return &Scene->EntityTransforms[tc->TransformID];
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
    TRSNode& trs = Scene->EntityTransforms[tc.TransformID];
    Maths::Vec3 skew; Maths::Vec4 perspective;
    Maths::Decompose(transform, trs.Translation, trs.Rotation, trs.Scale, skew, perspective);
    Scene->Entities.patch<TransformComponent>(ID); 

    if (auto* physics = Scene->Entities.try_get<PhysicsRigidBodyComponent>(ID))
    {
        physics->UserMovedTransform = true;
    }
    
}

void Entity::SetTransform(const TRSNode& trs)
{
    if (!Has<TransformComponent>()) return;
    auto& tc = Get<TransformComponent>();
    Scene->EntityTransforms[tc.TransformID] = trs;
    Scene->Entities.patch<TransformComponent>(ID);   

    if (auto* physics = Scene->Entities.try_get<PhysicsRigidBodyComponent>(ID))
    {
        physics->UserMovedTransform = true;
    }
}

void Entity::SetPosition(const Maths::Vec3& position)
{
    if (!Has<TransformComponent>()) return;
    auto& tc = Get<TransformComponent>();
    Scene->EntityTransforms[tc.TransformID].Translation = position;
    Scene->Entities.patch<TransformComponent>(ID); 

    if (auto* physics = Scene->Entities.try_get<PhysicsRigidBodyComponent>(ID))
    {
        physics->UserMovedTransform = true;
    }
}

void Entity::SetRotation(const Maths::Quat& rotation)
{
    if (!Has<TransformComponent>()) return;
    auto& tc = Get<TransformComponent>();
    Scene->EntityTransforms[tc.TransformID].Rotation = rotation;
    Scene->Entities.patch<TransformComponent>(ID);  

    if (auto* physics = Scene->Entities.try_get<PhysicsRigidBodyComponent>(ID))
    {
        physics->UserMovedTransform = true;
    }
}

void Entity::SetScale(const Maths::Vec3& scale)
{
    if (!Has<TransformComponent>()) return;
    auto& tc = Get<TransformComponent>();
    Scene->EntityTransforms[tc.TransformID].Scale = scale;
    Scene->Entities.patch<TransformComponent>(ID); 

    if (auto* physics = Scene->Entities.try_get<PhysicsRigidBodyComponent>(ID))
    {
        physics->UserMovedTransform = true;
    }
}

void Entity::MovePosition(const Maths::Vec3& movement)
{
    if (!Has<TransformComponent>()) return;
    auto& tc = Get<TransformComponent>();
    Scene->EntityTransforms[tc.TransformID].Translation += movement;
    Scene->Entities.patch<TransformComponent>(ID); 

    if (auto* physics = Scene->Entities.try_get<PhysicsRigidBodyComponent>(ID))
    {
        physics->UserMovedTransform = true;
    }
}


void Entity::SetPhysicsResult(const Maths::Vec3& position, const Maths::Quat& rotation)
{
    if (!Has<TransformComponent>()) return;
    auto& tc = Get<TransformComponent>();
    Scene->EntityTransforms[tc.TransformID].Translation = position;
    Scene->EntityTransforms[tc.TransformID].Rotation    = rotation;
    Scene->Entities.patch<TransformComponent>(ID);    


    // if (auto* model = TryGet<ModelInstanceComponent>())
    // {
    //     if (!model->Asset) return;
    //     const Asset& asset = *model->Asset;
    //     for (uint32_t i = 0; i < asset.HierarchySpan.Count; i++)
    //     {
    //         const HierarchyNode& node = Scene->AssetHierarchy.Get(asset.HierarchySpan.Start + i);
    //         Scene::MarkTransformDirty(*Scene, model->TransformSpan.Start + i, tc.TransformID, node.SkinJointIndex);
    //     }
    // }
}

} // namespace SF
