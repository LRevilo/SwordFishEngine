// Entity.cpp
#include "Entity.h"

#include "ModelInstanceComponent.h"
#include "TransformComponent.h" 
#include <glm/gtx/matrix_decompose.hpp>


static void CascadeTransform(Entity& entity, const TRSNode& entityTRS)
{
    if (!entity.Has<ModelInstanceComponent>()) return;
    auto&        model = entity.Get<ModelInstanceComponent>();
    const Asset& asset = *model.Asset;
    if (!model.Asset) return;

    glm::mat4 entityMat = entityTRS.ToMatrix();

    for (uint32_t i = 0; i < asset.HierarchySpan.Count; i++)
    {
        const TRSNode& nodeTRS = entity.Scene->AssetTransforms.Get(asset.TRSSpan.Start + i);
        uint32_t       slot    = model.TransformSpan.Start + i;
        entity.Scene->InstanceTransforms[slot] = entityMat * nodeTRS.ToMatrix();
        Scene::MarkTransformDirty(*entity.Scene, slot);
    }
}

void Entity::SetTransform(const glm::mat4& transform)
{
    if (!Has<TransformComponent>()) return;
    auto&    tc  = Get<TransformComponent>();
    TRSNode& trs = Scene->EntityTransforms[tc.TransformID];
    glm::vec3 skew; glm::vec4 perspective;
    glm::decompose(transform, trs.Scale, trs.Rotation, trs.Translation, skew, perspective);
    CascadeTransform(*this, trs);
} 

void Entity::SetTransform(const TRSNode& trs)
{
    if (!Has<TransformComponent>()) return;
    auto& tc = Get<TransformComponent>();
    Scene->EntityTransforms[tc.TransformID] = trs;
    CascadeTransform(*this, trs);
}

void Entity::SetPosition(const glm::vec3& position)
{
    if (!Has<TransformComponent>()) return;
    auto&    tc  = Get<TransformComponent>();
    TRSNode& trs = Scene->EntityTransforms[tc.TransformID];
    trs.Translation = position;
    CascadeTransform(*this, trs);
}

void Entity::SetRotation(const glm::quat& rotation)
{
    if (!Has<TransformComponent>()) return;
    auto&    tc  = Get<TransformComponent>();
    TRSNode& trs = Scene->EntityTransforms[tc.TransformID];
    trs.Rotation = rotation;
    CascadeTransform(*this, trs);
}

void Entity::SetScale(const glm::vec3& scale)
{
    if (!Has<TransformComponent>()) return;
    auto&    tc  = Get<TransformComponent>();
    TRSNode& trs = Scene->EntityTransforms[tc.TransformID];
    trs.Scale = scale;
    CascadeTransform(*this, trs);
} 

void Entity::MovePosition(const glm::vec3& movement) {
    if (!Has<TransformComponent>()) return;
    auto&    tc  = Get<TransformComponent>();
    TRSNode& trs = Scene->EntityTransforms[tc.TransformID];
    trs.Translation += movement;
    CascadeTransform(*this, trs);   
}