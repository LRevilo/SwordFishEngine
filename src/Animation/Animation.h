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
        std::vector<uint32_t>& cursors
        );



    void UpdateAnimations(SceneContext& scene, float deltaTime);
}