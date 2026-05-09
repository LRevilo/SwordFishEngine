#include "SF/Animation/Animation.h"
#include "SF/Managers/HierarchyManager.h"
//#include "SF/Managers/TRSManager.h" 
#include "SF/Maths/TRS.h"
#include "SF/Contexts/SceneContext.h"
#include "SF/Scene/Scene.h"
#include "SF/Maths/Maths.h"
#include "SF/Core/Log.h" 
#include "SF/Core/Timer.h"
#include "SF/UI/PerformanceViewer/PerformanceViewerModel.h"
#include "SF/Scene/Components/AnimationComponent.h"
#include "SF/Scene/Components/TransformComponent.h" 
#include "SF/Scene/Components/EntityFlagsComponent.h"
#include "SF/Scene/Components/ModelInstanceComponent.h"

namespace SF {
namespace Animation
{
// void SampleAnimation(
//     SceneContext& scene,
//     const AnimationClip& clip,
//     float time,
//     ModelInstanceComponent& instance,
//     std::vector<uint32_t>& cursors)
// {
//     const Asset& asset = *instance.Asset;
// 
//     auto SampleChannel = [&](uint32_t channelIdx, TRSNode& trs)
//     {
//         const AnimationChannel& channel = clip.Channels[channelIdx];
//         if (channel.Times.empty()) return;
// 
//         float t = Maths::Clamp(time, channel.Times.front(), channel.Times.back());
// 
//         uint32_t& cursor = cursors[channelIdx];
//         while (cursor + 1 < channel.Times.size() - 1 && channel.Times[cursor + 1] <= t)
//             cursor++;
// 
//         uint32_t prevIdx = cursor;
//         uint32_t nextIdx = cursor + 1;
// 
//         float alpha = 0.0f;
//         if (nextIdx != prevIdx)
//             alpha = (t - channel.Times[prevIdx]) / (channel.Times[nextIdx] - channel.Times[prevIdx]);
// 
//         switch (channel.Property)
//         {
//             case AnimationTargetProperty::Translation:
//                 trs.Translation = Maths::Lerp(Maths::Vec3(channel.Values[prevIdx]), Maths::Vec3(channel.Values[nextIdx]), alpha);
//                 break;
//             case AnimationTargetProperty::Rotation:
//             {
//                 Maths::Quat prev = Maths::Quat(channel.Values[prevIdx].x, channel.Values[prevIdx].y, channel.Values[prevIdx].z, channel.Values[prevIdx].w);
//                 Maths::Quat next = Maths::Quat(channel.Values[nextIdx].x, channel.Values[nextIdx].y, channel.Values[nextIdx].z, channel.Values[nextIdx].w);
//                 trs.Rotation     = Maths::Slerp_Fast(prev, next, alpha);
//                 break;
//             }
//             case AnimationTargetProperty::Scale:
//                 trs.Scale = Maths::Lerp(Maths::Vec3(channel.Values[prevIdx]), Maths::Vec3(channel.Values[nextIdx]), alpha);
//                 break;
//         }
//     };
// 
//     for (uint32_t i = 0; i < asset.HierarchySpan.Count; i++)
//     {
//         const HierarchyNode& node = scene.AssetHierarchy.Get(asset.HierarchySpan.Start + i);
//         TRSNode trs = scene.AssetTransforms.Get(asset.TRSSpan.Start + i);
// 
//         if (i < clip.NodeChannels.size())
//         {
//             auto& nch = clip.NodeChannels[i];
//             if (nch.TranslationChannel != INVALID_ID) SampleChannel(nch.TranslationChannel, trs);
//             if (nch.RotationChannel    != INVALID_ID) SampleChannel(nch.RotationChannel,    trs);
//             if (nch.ScaleChannel       != INVALID_ID) SampleChannel(nch.ScaleChannel,       trs);
//         }
// 
//         uint32_t slot = instance.TransformSpan.Start + i;
//         Maths::Mat4 mat = trs.ToMatrix();
// 
//         if (node.ParentIndex == INVALID_ID)
//             scene.InstanceTransforms[slot] = mat;
//         else
//         {
//             uint32_t parentLocal = node.ParentIndex - asset.HierarchySpan.Start;
//             uint32_t parentSlot  = instance.TransformSpan.Start + parentLocal;
//             scene.InstanceTransforms[slot] = scene.InstanceTransforms[parentSlot] * mat;
//         }
//     }
// }













void SampleAnimation(
    SceneContext& scene,
    const AnimationClip& clip,
    float time,
    ModelInstanceComponent& instance,
    std::vector<uint32_t>& cursors)
{
    const Asset& asset = *instance.Asset;

    thread_local std::vector<TRS> sampledTRS;
    //static std::vector<bool>    animated;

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

        // advance cursor
        uint32_t& cursor = cursors[channelIdx];
        while (cursor + 1 < channel.Times.size() - 1 && channel.Times[cursor + 1] <= t)
            cursor++;

        uint32_t prevIdx = cursor;
        uint32_t nextIdx = cursor + 1;

        float alpha = 0.0f;
        if (nextIdx != prevIdx)
            alpha = (t - channel.Times[prevIdx]) / (channel.Times[nextIdx] - channel.Times[prevIdx]);

        TRS& trs = sampledTRS[channel.NodeLocalIndex];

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


// void SampleAnimation(
//     SceneContext& scene,
//     const AnimationClip& clip,
//     float time,
//     ModelInstanceComponent& instance,
//     std::vector<uint32_t>& cursors)
// {
//     const Asset& asset = *instance.Asset;
// 
//     for (uint32_t i = 0; i < asset.HierarchySpan.Count; i++)
//     {
//         const HierarchyNode& node = scene.AssetHierarchy.Get(asset.HierarchySpan.Start + i);
// 
//         // start with asset default TRS
//         TRSNode trs = scene.AssetTransforms.Get(asset.TRSSpan.Start + i);
// 
//         // sample all channels targeting this node
//         if (i < clip.NodeChannels.size())
//         {
//             for (uint32_t channelIdx : clip.NodeChannels[i])
//             {
//                 const AnimationChannel& channel = clip.Channels[channelIdx];
//                 if (channel.Times.empty()) continue;
// 
//                 float t = Maths::Clamp(time, channel.Times.front(), channel.Times.back());
// 
//                 uint32_t& cursor = cursors[channelIdx];
//                 while (cursor + 1 < channel.Times.size() - 1 && channel.Times[cursor + 1] <= t)
//                     cursor++;
// 
//                 uint32_t prevIdx = cursor;
//                 uint32_t nextIdx = cursor + 1;
// 
//                 float alpha = 0.0f;
//                 if (nextIdx != prevIdx)
//                     alpha = (t - channel.Times[prevIdx]) / (channel.Times[nextIdx] - channel.Times[prevIdx]);
// 
//                 switch (channel.Property)
//                 {
//                     case AnimationTargetProperty::Translation:
//                         trs.Translation = Maths::Lerp(Maths::Vec3(channel.Values[prevIdx]), Maths::Vec3(channel.Values[nextIdx]), alpha);
//                         break;
//                     case AnimationTargetProperty::Rotation:
//                     {
//                         Maths::Quat prev = Maths::Quat(channel.Values[prevIdx].x, channel.Values[prevIdx].y, channel.Values[prevIdx].z, channel.Values[prevIdx].w);
//                         Maths::Quat next = Maths::Quat(channel.Values[nextIdx].x, channel.Values[nextIdx].y, channel.Values[nextIdx].z, channel.Values[nextIdx].w);
//                         trs.Rotation     = Maths::Slerp_Fast(prev, next, alpha);
//                         break;
//                     }
//                     case AnimationTargetProperty::Scale:
//                         trs.Scale = Maths::Lerp(Maths::Vec3(channel.Values[prevIdx]), Maths::Vec3(channel.Values[nextIdx]), alpha);
//                         break;
//                 }
//             }
//         }
// 
//         // build matrix and multiply by parent
//         uint32_t slot = instance.TransformSpan.Start + i;
//         Maths::Mat4 mat = trs.ToMatrix();
// 
//         if (node.ParentIndex == INVALID_ID)
//             scene.InstanceTransforms[slot] = mat;
//         else
//         {
//             uint32_t parentLocal = node.ParentIndex - asset.HierarchySpan.Start;
//             uint32_t parentSlot  = instance.TransformSpan.Start + parentLocal;
//             scene.InstanceTransforms[slot] = scene.InstanceTransforms[parentSlot] * mat;
//         }
//     }
// }












// void UpdateAnimations(SceneContext& scene, float deltaTime)
// {    
//     auto t0 = Timer::GetGlobalTicksNS();  
//     
//     auto view = scene.Entities.view<ModelInstanceComponent, AnimationComponent>(); 
// 
//     // collect animated visible entities
//     scene.EntityScratchBuffer.clear();
// 
//     for (auto entityID : view)
//     {
//         auto& model = view.get<ModelInstanceComponent>(entityID);
//         auto& state = view.get<AnimationComponent>(entityID);
//         if (!model.Asset || !state.Playing) continue;
//         const Asset& asset = *model.Asset;
//         if (asset.Animations.empty() || state.ClipIndex >= asset.Animations.size()) continue; 
// 
//         const AnimationClip& clip = asset.Animations[state.ClipIndex];
//         // handle clip change
//         if (state.ClipIndex != state.PreviousClipIndex)
//         {
//             state.PreviousClipIndex = state.ClipIndex;
//             state.Time              = 0.f;
//             state.ChannelCursors.assign(clip.Channels.size(), 0);
//         }
// 
//         state.Time += deltaTime * state.Speed;  
// 
// 
//         if (state.Loop) { 
//             if (state.Time >= clip.Duration) {state.ChannelCursors.assign(clip.Channels.size(), 0); }
//             state.Time = fmod(state.Time, clip.Duration);
//         }
//         else {
//             state.Time = Maths::Min(state.Time, clip.Duration);  
//         }
// 
// 
//         auto* flags = scene.Entities.try_get<EntityFlagsComponent>(entityID);
//         if (flags && flags->IsVisible) {
//             SampleAnimation(scene, clip, state.Time, model,state.ChannelCursors);
//             scene.Entities.patch<TransformComponent>(entityID); 
//         }
//     }  
//     auto t1 = Timer::GetGlobalTicksNS(); 
//     PerformanceViewer::Get()->SceneAnimationMs.Store((t1-t0)/1e6);
// }  


void UpdateAnimations(SceneContext& scene, float deltaTime)
{    
    auto t0 = Timer::GetGlobalTicksNS();  
    
    auto view = scene.Entities.view<ModelInstanceComponent, AnimationComponent>();
    
    scene.EntityScratchBuffer.clear();
    for (auto entityID : view)
    {
        auto& model = view.get<ModelInstanceComponent>(entityID);
        auto& state = view.get<AnimationComponent>(entityID);
        if (!model.Asset || !state.Playing) continue;
        const Asset& asset = *model.Asset;
        if (asset.Animations.empty() || state.ClipIndex >= asset.Animations.size()) continue;
        
        const AnimationClip& clip = asset.Animations[state.ClipIndex];
        if (state.ClipIndex != state.PreviousClipIndex)
        {
            state.PreviousClipIndex = state.ClipIndex;
            state.Time              = 0.f;
            state.ChannelCursors.assign(clip.Channels.size(), 0);
        }
        state.Time += deltaTime * state.Speed;
        if (state.Loop) {
            if (state.Time >= clip.Duration) state.ChannelCursors.assign(clip.Channels.size(), 0);
            state.Time = fmod(state.Time, clip.Duration);
        }
        else
            state.Time = Maths::Min(state.Time, clip.Duration);

        auto* flags = scene.Entities.try_get<EntityFlagsComponent>(entityID);
        if (flags && flags->IsVisible)
        {
            scene.EntityScratchBuffer.push_back((uint32_t)entityID);
            scene.Entities.patch<TransformComponent>(entityID);
        }
    }

    uint32_t entityCount = (uint32_t)scene.EntityScratchBuffer.size();
    uint32_t threadCount = scene.WorkerThreadPool.ThreadCount();
    uint32_t chunkSize   = (entityCount + threadCount - 1) / threadCount;

    for (uint32_t t = 0; t < threadCount; t++)
    {
        uint32_t begin = t * chunkSize;
        uint32_t end   = Maths::Min(begin + chunkSize, entityCount);
        if (begin >= entityCount) break;

        scene.WorkerThreadPool.Submit(t, [&scene, begin, end]() {
            for (uint32_t e = begin; e < end; e++)
            {
                entt::entity entityID     = (entt::entity)scene.EntityScratchBuffer[e];
                auto& model               = scene.Entities.get<ModelInstanceComponent>(entityID);
                auto& state               = scene.Entities.get<AnimationComponent>(entityID);
                const Asset& asset        = *model.Asset;
                const AnimationClip& clip = asset.Animations[state.ClipIndex];
                SampleAnimation(scene, clip, state.Time, model, state.ChannelCursors);
            }
        });
    }
    scene.WorkerThreadPool.WaitAll();

    auto t1 = Timer::GetGlobalTicksNS(); 
    PerformanceViewer::Get()->SceneAnimationMs.Store((t1-t0)/1e6);
}

} // namespace Animation

} // namespace SF
