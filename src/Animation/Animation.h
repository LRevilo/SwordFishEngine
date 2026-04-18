#pragma once
#include "AnimationTypes.h"
#include "ModelInstanceComponent.h"
#include "SceneContext.h"

namespace Animation
{
    void SampleAnimation(
        const AnimationClip& clip,
        float time,
        ModelInstanceComponent& instance,
        SceneContext& scene);



    void UpdateAnimations(SceneContext& scene, float deltaTime);
}