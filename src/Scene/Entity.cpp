// Entity.cpp
#include "Entity.h"

#include "ModelInstanceComponent.h"
#include "TransformComponent.h" 



static void CascadeTransform(Entity& entity, const TRSNode& entityTRS)
{
    if (!entity.Has<ModelInstanceComponent>()) return;
    auto&        model = entity.Get<ModelInstanceComponent>();
    const Asset& asset = *model.Asset;
    if (!model.Asset) return;

    Maths::Mat4 entityMat = entityTRS.ToMatrix();

    for (uint32_t i = 0; i < asset.HierarchySpan.Count; i++)
    {    
        const HierarchyNode& node = entity.Scene->AssetHierarchy.Get(asset.HierarchySpan.Start + i);
        uint32_t skinJointIndex   = node.SkinJointIndex;    

        const TRSNode& nodeTRS    = entity.Scene->AssetTransforms.Get(asset.TRSSpan.Start + i);
        uint32_t slot             = model.TransformSpan.Start + i;   

        entity.Scene->InstanceTransforms[slot] = entityMat * nodeTRS.ToMatrix();  

        Scene::MarkTransformDirty(*entity.Scene, slot, skinJointIndex);
    }
}

void Entity::SetTransform(const Maths::Mat4& transform)
{
    if (!Has<TransformComponent>()) return;
    auto&    tc  = Get<TransformComponent>();
    TRSNode& trs = Scene->EntityTransforms[tc.TransformID];
    Maths::Vec3 skew; Maths::Vec4 perspective;
    Maths::Decompose(transform, trs.Translation, trs.Rotation, trs.Scale, skew, perspective);
    CascadeTransform(*this, trs);
} 

void Entity::SetTransform(const TRSNode& trs)
{
    if (!Has<TransformComponent>()) return;
    auto& tc = Get<TransformComponent>();
    Scene->EntityTransforms[tc.TransformID] = trs;
    CascadeTransform(*this, trs);
}

void Entity::SetPosition(const Maths::Vec3& position)
{
    if (!Has<TransformComponent>()) return;
    auto&    tc  = Get<TransformComponent>();
    TRSNode& trs = Scene->EntityTransforms[tc.TransformID];
    trs.Translation = position;
    CascadeTransform(*this, trs);
}

void Entity::SetRotation(const Maths::Quat& rotation)
{
    if (!Has<TransformComponent>()) return;
    auto&    tc  = Get<TransformComponent>();
    TRSNode& trs = Scene->EntityTransforms[tc.TransformID];
    trs.Rotation = rotation;
    CascadeTransform(*this, trs);
}

void Entity::SetScale(const Maths::Vec3& scale)
{
    if (!Has<TransformComponent>()) return;
    auto&    tc  = Get<TransformComponent>();
    TRSNode& trs = Scene->EntityTransforms[tc.TransformID];
    trs.Scale = scale;
    CascadeTransform(*this, trs);
} 

void Entity::MovePosition(const Maths::Vec3& movement) {
    if (!Has<TransformComponent>()) return;
    auto&    tc  = Get<TransformComponent>();
    TRSNode& trs = Scene->EntityTransforms[tc.TransformID];
    trs.Translation += movement;
    CascadeTransform(*this, trs);   
}