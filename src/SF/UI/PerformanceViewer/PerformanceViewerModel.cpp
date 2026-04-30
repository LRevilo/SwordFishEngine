#include "SF/UI/PerformanceViewer/PerformanceViewerModel.h"
#include "SF/Contexts/UIContext.h"

namespace SF {

namespace PerformanceViewer
{   

    static PerformanceViewerModel* g_Model = nullptr;

    PerformanceViewerModel* Get() {return g_Model;} 
    
    void InitModel(UIContext& ctx, PerformanceViewerModel& model)
    { 
        
    auto constructor = ctx.RmlContext->CreateDataModel("perf");
    for (ThreadedValue<float>* v : model.Values)
    {
        constructor.Bind(v->RMLName + "Avg",  &v->LocalAvg);
        constructor.Bind(v->RMLName + "Peak", &v->LocalPeak);
    }
    model.Handle = constructor.GetModelHandle();

    // generate RML from macro list
    std::string rml = R"(
        <rml>
        <head>
            <link type="text/rcss" href="Engine/ui/perf_overlay.rcss"/>
        </head>
        <body data-model="perf">
            <div id="perf-overlay">
    )";

    // preserve first-seen section order, group values under their section
    std::vector<std::string>                                        sectionOrder;
    std::unordered_map<std::string, std::vector<ThreadedValue<float>*>> sections;

    for (ThreadedValue<float>* v : model.Values)
    {
        if (sections.find(v->Section) == sections.end())
            sectionOrder.push_back(v->Section);
        sections[v->Section].push_back(v);
    }

    for (int i = 0; i < sectionOrder.size(); i++)
    {
        std::string idx     = std::to_string(i);
        std::string section = sectionOrder[i];
    
        rml += "        <div class='section'>\n";
        rml += "            <input type='checkbox' id='section" + idx + "'/>\n";
        rml += "            <label for='section" + idx + "' class='group-header'><span class='arrow-collapsed'>+</span><span class='arrow-expanded'>-</span> " + section + "</label>\n";
        rml += "            <div class='section-content'>\n";
        for (ThreadedValue<float>* v : sections[section])
            rml += "                <p>" + v->DisplayName + " : <span class='value'>{{" + v->RMLName + "Avg}} / {{" + v->RMLName + "Peak}}</span></p>\n";
        rml += "            </div>\n";
        rml += "        </div>\n";
    }
    
    rml += "    </div>\n</body>\n</rml>\n";

    
    model.DocHandle = ctx.Documents.RegisterFromMemory(ctx.RmlContext, rml, "perf");
    g_Model = &model;
}

void Update(PerformanceViewerModel& model)
    {
    for (ThreadedValue<float>* v : model.Values){
        v->Flush();
    }
    model.Handle.DirtyAllVariables();
    }
}

} // namespace SF
