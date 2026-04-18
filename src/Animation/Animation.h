#pragma once
#include "AnimationTypes.h"
#include "ModelInstanceComponent.h"
#include "SceneContext.h"

namespace Animation
{
    void SampleAnimation(
        SceneContext& scene,
        const AnimationClip& clip,
        float time,
        ModelInstanceComponent& instance,
        uint32_t entityTransformID = INVALID_ID);



    void UpdateAnimations(SceneContext& scene, float deltaTime);
}