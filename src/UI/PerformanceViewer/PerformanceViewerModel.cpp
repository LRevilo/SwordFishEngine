#include "PerformanceViewerModel.h"
#include "UIContext.h"

namespace PerformanceViewer
{
    void InitModel(UIContext& ctx, PerformanceViewerModel& model)
    {
    auto constructor = ctx.RmlContext->CreateDataModel("perf");
#define X(name) constructor.Bind(#name, &model.name.Local);
    PERF_METRICS(X)
#undef X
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
    PERF_METRICS(X)
#undef X

    rml += "</div></body></rml>";

    ctx.Documents.RegisterFromMemory(ctx.RmlContext, rml, "perf");
}

void Update(PerformanceViewerModel& model)
    {
    #define X(name) model.name.Flush();
        PERF_METRICS(X)
    #undef X
        model.Handle.DirtyAllVariables();
    }
}