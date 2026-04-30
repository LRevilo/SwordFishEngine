#pragma once
#include "SF/Animation/AnimationTypes.h"
#include "SF/Contexts/SceneContext.h"

namespace SF {

struct ModelInstanceComponent;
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

} // namespace SF
