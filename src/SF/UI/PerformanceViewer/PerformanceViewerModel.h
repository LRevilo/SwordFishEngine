#pragma once
#include <atomic>
#include <RmlUi/Core.h>
#include "SF/UI/DocumentManager.h"

namespace SF {
struct UIContext;
struct PerformanceViewerModel;

template<typename T>
struct ThreadedValue
{
    //std::atomic<T> Shared  {};
    //T              Local   {};
    // void Store(T value) { Shared.store(value, std::memory_order_relaxed); }
    // void Flush()        { Local = Shared.load(std::memory_order_relaxed); }

    ThreadedValue(std::vector<ThreadedValue*>& registry, std::string rmlName,  std::string name, std::string section = "", bool accumulate = false)
    {   
        RMLName = std::move(rmlName);
        DisplayName = std::move(name); 
        Section = std::move(section); 
        Accumulate = accumulate; 
        registry.push_back(this);
    }

    std::string RMLName;
    std::string DisplayName;
    std::string Section;
    bool Accumulate = false;


    std::atomic<T>        Sum   {};
    std::atomic<uint32_t> Count {};
    std::atomic<T>        Peak  {};

    T LocalAvg  {};
    T LocalPeak {};


    void Store(T value) {
        Sum.fetch_add(value, std::memory_order_relaxed);
        Count.fetch_add(1,   std::memory_order_relaxed);

        T current = Peak.load(std::memory_order_relaxed);
        while (value > current && !Peak.compare_exchange_weak(current, value, std::memory_order_relaxed));
    } 
    
    void Flush() {
        uint32_t count = Count.exchange(0, std::memory_order_relaxed);
        T        sum   = Sum.exchange(T{}, std::memory_order_relaxed);
        T        peak  = Peak.exchange(T{}, std::memory_order_relaxed);
        if (count > 0) {
            LocalAvg  = (Accumulate) ? sum : sum / (T)count;
            LocalPeak = peak;
        }
    }

};  

namespace PerformanceViewer
{
    void InitModel  (UIContext& ctx, PerformanceViewerModel& model);
    void Update     (PerformanceViewerModel& model);  

    PerformanceViewerModel* Get();
}


#define PerfValue(MemberName, DisplayName, Section) \
    ThreadedValue<float> MemberName { Values, #MemberName, DisplayName, Section }

#define PerfAccumulator(MemberName, DisplayName, Section) \
    ThreadedValue<float> MemberName { Values, #MemberName, DisplayName, Section, true }

struct PerformanceViewerModel
{    
    friend void PerformanceViewer::InitModel(UIContext&, PerformanceViewerModel&);
    friend void PerformanceViewer::Update(PerformanceViewerModel&);
    private:
    std::vector<ThreadedValue<float>*> Values;
    public:

    PerfValue(AppFrameMs,           "Frame Ms",             "Scene");
    PerfValue(ApplyPhysicsMs,       "Apply Physics Ms",     "Scene");
    PerfValue(SceneAnimationMs,     "Animation Ms",         "Scene");
    PerfValue(SceneFlushTransformMs,"Transforms Ms",        "Scene");
    PerfValue(SceneBuildMs,         "Build Ms",             "Scene"); 
    PerfValue(SceneBeginMs,         "Begin Ms",             "Scene"); 
    PerfValue(SceneUpdateMs,        "Update Ms",            "Scene"); 
    PerfValue(SceneEndMs,           "End Ms",               "Scene"); 

    PerfValue(SceneEntityTransformMs, "Transform Entity Ms",    "Scene");
    PerfValue(SceneSkinJointMs,       "SkinJoin Multiply Ms",     "Scene");


    PerfValue(SubmittedObjects,  "Submitted Objects",    "Scene");
    PerfValue(CulledObjects,     "Culled Objects",       "Scene");

    PerfValue(RenderFrameMs,     "Frame Ms",      "Render");
    PerfValue(RenderFenceWaitMs, "Fence Wait Ms", "Render");
    PerfValue(RenderPrePassMs,   "Pre Pass Ms",   "Render");
    PerfValue(RenderShadowPassMs,"Shadow Pass Ms","Render");
    PerfValue(RenderMainPassMs,  "Main Pass Ms",  "Render");
    PerfValue(RenderCommandsMs,  "Commands Ms",   "Render");
    PerfValue(RenderBeginMs,     "Begin Ms",      "Render");
    PerfValue(RenderBatchesMs,   "Batches Ms",    "Render");
    PerfValue(RenderSubmitMs,    "Submit Ms",     "Render");


    PerfValue(UIRenderFrameMs,   "Frame Ms",          "UI");
    PerfValue(PresentFrameMs,    "Frame Ms",     "Present"); 



    Rml::DataModelHandle Handle;
    DocumentHandle DocHandle;
};



} // namespace SF
