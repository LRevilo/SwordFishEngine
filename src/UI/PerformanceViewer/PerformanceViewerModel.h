#pragma once
#include <atomic>
#include <RmlUi/Core.h>
struct UIContext;

template<typename T>
struct ThreadedValue
{
    std::atomic<T> Shared  {};
    T              Local   {};

    void Store(T value) { Shared.store(value, std::memory_order_relaxed); }
    void Flush()        { Local = Shared.load(std::memory_order_relaxed); }
};


#define PERF_METRICS(X, G) \
    G("App") \
    X(AppFrameMs) \
    X(ApplyPhysicsMs) \
    X(UpdateSceneMs) \
    X(BuildSceneObjectsMs) \
    X(FlushTransformsMs) \
    G("Render") \
    X(RenderFrameMs) \
    X(RenderFenceWaitMs) \
    X(RenderPrePassMs) \
    X(RenderShadowPassMs) \
    X(RenderMainPassMs) \
    X(RenderCommandsMs) \
    X(RenderBeginMs) \
    X(RenderBatchesMs) \
    X(RenderSubmitMs) \
    X(UIRenderFrameMs) \
    X(PresentFrameMs) \
    G("Scene") \
    X(SubmittedObjects) \
    X(CulledObjects)

struct PerformanceViewerModel
{
#define X(name) ThreadedValue<float> name;
#define G(label)
    PERF_METRICS(X, G)
#undef X
#undef G
    Rml::DataModelHandle Handle;
};

namespace PerformanceViewer
{
    void InitModel  (UIContext& ctx, PerformanceViewerModel& model);
    void Update     (PerformanceViewerModel& model);  

    PerformanceViewerModel* Get();
}