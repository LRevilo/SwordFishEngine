#pragma once
#include <string>
#include <vector>
#include "SF/Maths/Maths.h"  
#include "SF/Core/Common.h"

namespace SF {

enum class AnimationTargetProperty : uint8_t
{
    Translation,
    Rotation,
    Scale
};

enum class AnimationInterpolation : uint8_t
{
    Linear,
    Step,
    CubicSpline
};

//struct NodeAnimationChannels
//{
//    uint32_t TranslationChannel { INVALID_ID };
//    uint32_t RotationChannel    { INVALID_ID };
//    uint32_t ScaleChannel       { INVALID_ID };
//};


struct AnimationChannel
{
    uint32_t                 NodeLocalIndex  { UINT32_MAX };  // relative to HierarchySpan.Start
    AnimationTargetProperty  Property        { AnimationTargetProperty::Translation };
    AnimationInterpolation   Interpolation   { AnimationInterpolation::Linear };
    std::vector<float>       Times;           // keyframe times in seconds
    std::vector<Maths::Vec4> Values;          // Vec3 for Translation/Scale (xyz), Vec4 for Rotation (xyzw)
};

struct AnimationClip
{
    std::string                   Name;
    float                         Duration  { 0.0f };  // max keyframe time
    std::vector<AnimationChannel> Channels;  


    //std::vector<std::vector<uint32_t>> NodeChannels_; // indexed by local node index
    //
    //std::vector<NodeAnimationChannels> NodeChannels;
};

} // namespace SF
