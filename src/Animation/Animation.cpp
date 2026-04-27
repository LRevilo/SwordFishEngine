#include "Animation.h"
#include "HierarchyManager.h"
#include "TRSManager.h"
#include "SceneContext.h"
#include "Scene.h"
#include "Maths.h"
#include "Log.h" 
#include "Timer.h"
#include "PerformanceViewerModel.h"
#include "AnimationComponent.h"
#include "TransformComponent.h" 
#include "EntityFlagsComponent.h"

namespace Animation
{

void SampleAnimation(
    SceneContext& scene,
    const AnimationClip& clip,
    float time,
    ModelInstanceComponent& instance,
    std::vector<uint32_t>& cursors,
    uint32_t entityTransformID)
{
    const Asset& asset = *instance.Asset;

    static std::vector<TRSNode> sampledTRS;
    static std::vector<bool>    animated;

    if (sampledTRS.size() < asset.HierarchySpan.Count)
    {
        sampledTRS.resize(asset.HierarchySpan.Count);
        //animated.resize(asset.HierarchySpan.Count);
    }

    // Initialize with asset default TRS
    for (uint32_t i = 0; i < asset.HierarchySpan.Count; i++)
    {
        sampledTRS[i] = scene.AssetTransforms.Get(asset.TRSSpan.Start + i);
        //animated[i]   = false;
    }

    // Sample each channel
    for (uint32_t channelIdx = 0; channelIdx < clip.Channels.size(); channelIdx++)
    {   
        const AnimationChannel& channel = clip.Channels[channelIdx];
        if (channel.Times.empty()) continue;

        float t = Maths::Clamp(time, channel.Times.front(), channel.Times.back());

        // uint32_t nextIdx = 0;
        // for (uint32_t i = 0; i < channel.Times.size(); i++)
        // {
        //     if (channel.Times[i] > t) { nextIdx = i; break; }
        //     nextIdx = i;
        // }
        // uint32_t prevIdx = nextIdx > 0 ? nextIdx - 1 : 0;
        // 
        // float alpha = 0.0f;
        // if (nextIdx != prevIdx) {
        //     alpha = (t - channel.Times[prevIdx]) / (channel.Times[nextIdx] - channel.Times[prevIdx]);
        // }
        
        // advance cursor
        uint32_t& cursor = cursors[channelIdx];
        while (cursor + 1 < channel.Times.size() - 1 && channel.Times[cursor + 1] <= t)
            cursor++;

        uint32_t prevIdx = cursor;
        uint32_t nextIdx = cursor + 1;

        float alpha = 0.0f;
        if (nextIdx != prevIdx)
            alpha = (t - channel.Times[prevIdx]) / (channel.Times[nextIdx] - channel.Times[prevIdx]);

        TRSNode& trs = sampledTRS[channel.NodeLocalIndex];

        //animated[channel.NodeLocalIndex] = true;

        switch (channel.Property)
        {
            case AnimationTargetProperty::Translation:
            {
                trs.Translation = Maths::Lerp(Maths::Vec3(channel.Values[prevIdx]), Maths::Vec3(channel.Values[nextIdx]), alpha);
                break;
            }
            case AnimationTargetProperty::Rotation:
            {
                Maths::Quat prev = Maths::Quat( channel.Values[prevIdx].x, channel.Values[prevIdx].y, channel.Values[prevIdx].z, channel.Values[prevIdx].w );
                Maths::Quat next = Maths::Quat( channel.Values[nextIdx].x, channel.Values[nextIdx].y, channel.Values[nextIdx].z, channel.Values[nextIdx].w );
                trs.Rotation     = Maths::Slerp_Fast(prev, next, alpha);
                break;
            }
            case AnimationTargetProperty::Scale:
            {
                trs.Scale = Maths::Lerp(Maths::Vec3(channel.Values[prevIdx]), Maths::Vec3(channel.Values[nextIdx]), alpha);
                break;
            }
        }
    }

    // second pass to mark nodes/transforms as dirty
    for (uint32_t i = 0; i < asset.HierarchySpan.Count; i++)
    {
        const HierarchyNode& node = scene.AssetHierarchy.Get(asset.HierarchySpan.Start + i);
        uint32_t slot = instance.TransformSpan.Start + i;

        auto mat = sampledTRS[i].ToMatrix();

        if (node.ParentIndex == INVALID_ID) {
            scene.InstanceTransforms[slot] = mat;
        }
        else
        {
            uint32_t parentLocal = node.ParentIndex - asset.HierarchySpan.Start;
            uint32_t parentSlot  = instance.TransformSpan.Start + parentLocal;
            scene.InstanceTransforms[slot] = scene.InstanceTransforms[parentSlot] * mat;
        }

        //Scene::MarkTransformDirty(scene, slot, entityTransformID, node.SkinJointIndex);

    }
}



void UpdateAnimations(SceneContext& scene, float deltaTime)
{    
    auto t0 = Timer::GetGlobalTicksNS();  
    
    auto view = scene.Entities.view<ModelInstanceComponent, AnimationComponent>();
    for (auto entityID : view)
    {
        auto& model = view.get<ModelInstanceComponent>(entityID);
        auto& state = view.get<AnimationComponent>(entityID);
        if (!model.Asset || !state.Playing) continue;
        const Asset& asset = *model.Asset;
        if (asset.Animations.empty() || state.ClipIndex >= asset.Animations.size()) continue; 

        uint32_t entityTransformID = INVALID_ID;
        if (auto* tc = scene.Entities.try_get<TransformComponent>(entityID))
            entityTransformID = tc->TransformID;



        const AnimationClip& clip = asset.Animations[state.ClipIndex];
        // handle clip change
        if (state.ClipIndex != state.PreviousClipIndex)
        {
            state.PreviousClipIndex = state.ClipIndex;
            state.Time              = 0.f;
            state.ChannelCursors.assign(clip.Channels.size(), 0);
        }

        state.Time += deltaTime * state.Speed;  


        if (state.Loop) { 
            if (state.Time >= clip.Duration) {state.ChannelCursors.assign(clip.Channels.size(), 0); }
            state.Time = fmod(state.Time, clip.Duration);
        }
        else {
            state.Time = Maths::Min(state.Time, clip.Duration);  
        }


        auto* flags = scene.Entities.try_get<EntityFlagsComponent>(entityID);
        if (flags && flags->IsVisible) {
            SampleAnimation(scene, clip, state.Time, model,state.ChannelCursors, entityTransformID);
            scene.Entities.patch<TransformComponent>(entityID); 
        }
    }  
    auto t1 = Timer::GetGlobalTicksNS(); 
    PerformanceViewer::Get()->SceneAnimationMs.Store((t1-t0)/1e6);
}


} // namespace Animation