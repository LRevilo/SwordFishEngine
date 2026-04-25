#include "PerformanceViewerModel.h"
#include "UIContext.h"

namespace PerformanceViewer
{   

    static PerformanceViewerModel* g_Model = nullptr;

    PerformanceViewerModel* Get() {return g_Model;} 
    
    void InitModel(UIContext& ctx, PerformanceViewerModel& model)
    {
    auto constructor = ctx.RmlContext->CreateDataModel("perf");
    #define X(name) constructor.Bind(#name, &model.name.Local);
    #define G(label)
    PERF_METRICS(X, G)
    #undef X
    #undef G
    model.Handle = constructor.GetModelHandle();

    // generate RML from macro list
    std::string rml = R"(
        <rml>
        <head>
            <link type="text/rcss" href="ui/perf_overlay.rcss"/>
        </head>
        <body data-model="perf">
            <div id="perf-overlay">
    )";

#define X(name) rml += "<p>" #name ": {{" #name "}}</p>\n";
#define G(label) rml += "<p class='group-header'>" label "</p>\n";
PERF_METRICS(X, G)
#undef X
#undef G

    rml += "</div></body></rml>";

    ctx.Documents.RegisterFromMemory(ctx.RmlContext, rml, "perf");
     g_Model = &model;
}

void Update(PerformanceViewerModel& model)
    {
    #define X(name) model.name.Flush();
    #define G(label)
    PERF_METRICS(X,G)
    #undef X
    #undef G
        model.Handle.DirtyAllVariables();
    }
}