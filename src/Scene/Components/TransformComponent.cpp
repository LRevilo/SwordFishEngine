#include "TransformComponent.h"
#include "Entity.h"
#include "Log.h"
#include "TRSManager.h"

TransformComponent* TransformComponent::OnAdd(Entity& entity)
{

    uint32_t id = entity.Scene->EntityTransforms.Allocate();
    entity.Scene->EntityTransforms[id] = TRSNode();
    return &entity.Scene->Entities.emplace<TransformComponent>(entity.ID, id);
}

