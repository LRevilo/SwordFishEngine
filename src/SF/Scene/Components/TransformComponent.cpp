#include "SF/Scene/Components/TransformComponent.h"
#include "SF/Scene/Entity.h"
#include "SF/Core/Log.h"
#include "SF/Managers/TRSManager.h"

namespace SF {

TransformComponent* TransformComponent::OnAdd(Entity& entity)
{

    uint32_t id = entity.Scene->EntityTransforms.Allocate();
    entity.Scene->EntityTransforms[id] = TRSNode();
    return &entity.Scene->Entities.emplace<TransformComponent>(entity.ID, id);
}



} // namespace SF
