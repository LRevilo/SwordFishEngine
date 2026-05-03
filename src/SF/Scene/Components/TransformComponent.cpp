#include "SF/Scene/Components/TransformComponent.h"
#include "SF/Scene/Entity.h"
#include "SF/Contexts/SceneContext.h"
#include "SF/Core/Log.h"
#include "SF/Managers/TRSManager.h"

namespace SF {

TransformComponent* TransformComponent::OnAdd(Entity& entity)
{
    uint32_t id = GetScene().EntityTransforms.Allocate();
    GetScene().EntityTransforms[id] = TRSNode();
    return &GetScene().Entities.emplace<TransformComponent>(entity.ID, id);
}



} // namespace SF
