#include "SF/Scene/Components/TransformComponent.h"
#include "SF/Scene/Entity.h"
#include "SF/Contexts/SceneContext.h"
#include "SF/Core/Log.h"
#include "SF/Managers/TRSManager.h"

namespace SF {

TransformComponent* TransformComponent::on_add(entt::registry& registry, entt::entity id)
{
    uint32_t transform_id = GetScene().EntityTransforms.Allocate();
    GetScene().EntityTransforms[transform_id] = TRSNode();
    return &registry.emplace<TransformComponent>(id, transform_id);
}



} // namespace SF
