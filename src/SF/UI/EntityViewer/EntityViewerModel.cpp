// EntityViewerModel.cpp
#include "SF/UI/EntityViewer/EntityViewerModel.h"
#include "SF/Scene/Entity.h"  
#include "SF/Scene/Components/ComponentInspector.h"
#include "SF/Scene/Components/ComponentRegistry.h"

#include <format>  


#include "SF/Contexts/UIContext.h"

namespace SF {

// Refresh      
namespace EntityViewer {  
void RefreshEntityList(EntityViewerModel& model) {
    model.all_entities.clear();

    auto view = model.scene->Entities.view<entt::entity>();
    for (auto e : view) {
        Entity entity = { e, &model.scene->Entities };
        EntityEntry entry;
        entry.id       = (uint32_t)e;
        entry.selected = (e == model.selected_entity);
        if (entity.Has<NameComponent>())
            entry.name = entity.Get<NameComponent>().Name;
        else
            entry.name = std::format("Entity {}", (uint32_t)e);
        entry.tag = "entity";
        model.all_entities.push_back(std::move(entry));
    }

    model.total_entities = (int)model.all_entities.size();
    model.entity_count   = model.total_entities;
    model.handle.DirtyVariable("entity_count");

    ApplyEntitySlice(model);
}

void ApplyEntitySlice(EntityViewerModel& model) {
    int first = std::max(0, model.virtual_first);
    int count = std::min(model.virtual_count, model.total_entities - first);
    count     = std::max(0, count);

    model.entities.clear();
    for (int i = first; i < first + count; i++)
        model.entities.push_back(model.all_entities[i]);

    model.spacer_top    = first * model.item_height;
    model.spacer_bottom = std::max(0, (model.total_entities - first - count) * model.item_height);

    model.handle.DirtyVariable("entities");
    model.handle.DirtyVariable("spacer_top");
    model.handle.DirtyVariable("spacer_bottom");
}

void RefreshComponentList(EntityViewerModel& model) {
    model.components.clear();
    model.has_selected_entity = (model.selected_entity != entt::null);
    
    for (auto [id, storage] : model.scene->Entities.storage()) {
        if (storage.contains(model.selected_entity)) {
            auto it = ComponentRegistry::Get().find(id);
            if (it != ComponentRegistry::Get().end())
                model.components.push_back({ it->second.name, it->second.colour, model.selected_component == it->second.name });
        }
    }

    model.has_selected_component = !model.selected_component.empty() && model.has_selected_entity;
    model.handle.DirtyVariable("components");
    model.handle.DirtyVariable("has_selected_entity");
    model.handle.DirtyVariable("has_selected_component");
}

void RefreshInspector(EntityViewerModel& model) {
    model.field_groups.clear();
    model.has_selected_component = false;

    if (model.selected_entity == entt::null || model.selected_component.empty()) {
        model.handle.DirtyVariable("field_groups");
        model.handle.DirtyVariable("has_selected_component");
        return;
    }

    Entity entity = { model.selected_entity, &model.scene->Entities};

    auto it = ComponentInspectors::Get().find(model.selected_component);
    if (it != ComponentInspectors::Get().end()) {
           it->second(entity, model.field_groups);
    }

    model.has_selected_component = true;
    model.breadcrumb_component   = model.selected_component;

    if (entity.Has<NameComponent>()) {
        model.breadcrumb_entity = entity.Get<NameComponent>().Name; 
    }
    else {
        model.breadcrumb_entity = std::format("Entity {}", (uint32_t)model.selected_entity);   
    }

    model.handle.DirtyVariable("field_groups");
    model.handle.DirtyVariable("has_selected_component");
    model.handle.DirtyVariable("breadcrumb_entity");
    model.handle.DirtyVariable("breadcrumb_component");
}


void UpdateVirtualScroll(EntityViewerModel& model) {
    if (model.total_entities <= 0) return;
    Rml::ElementDocument* doc = model.DocHandle.Get();
    if (!doc) return;   



    auto* list = doc->GetElementById("ev-entity-list-body");
    if (!list) return;

    Rml::ElementList items;
    list->GetElementsByClassName(items, "ev-entity-item");
    if (!items.empty())
        model.item_height = (int)items[0]->GetOffsetHeight();

    if (model.item_height <= 0) model.item_height = 26;

    auto* spacer_top    = doc->GetElementById("ev-spacer-top");
    auto* spacer_bottom = doc->GetElementById("ev-spacer-bottom");

    float scroll_top     = list->GetScrollTop();
    float visible_height = list->GetClientHeight();

    int first = (int)(scroll_top / model.item_height);
    int count = (int)(visible_height / model.item_height) + 2;

    first = std::max(0, first);
    count = std::min(count, model.total_entities - first);
    count = std::max(0, count);

    model.virtual_first = first;
    model.virtual_count = count;

    int top    = first * model.item_height;
    int bottom = std::max(0, (model.total_entities - first - count) * model.item_height);

    if (spacer_top)    spacer_top->SetAttribute("style",    "height: " + std::to_string(top)    + "px;");
    if (spacer_bottom) spacer_bottom->SetAttribute("style", "height: " + std::to_string(bottom) + "px;");  

    // Rml::Log::Message(Rml::Log::LT_DEBUG, "scroll_height: %f, expected: %d, top: %d, bottom: %d",
    // list->GetScrollHeight(), model.total_entities * model.item_height, top, bottom);     

    ApplyEntitySlice(model);
}
//  Init

void InitModel(UIContext& ctx, EntityViewerModel& model, SceneContext* scene) {
    model.scene = scene;

    Rml::DataModelConstructor constructor = ctx.RmlContext->CreateDataModel("entity_viewer");
    if (!constructor) {
        Rml::Log::Message(Rml::Log::LT_ERROR, "Failed to create data model entity_viewer");
        return;
    }

    // register struct types
    if (auto handle = constructor.RegisterStruct<EntityEntry>()) {
        handle.RegisterMember("id",       &EntityEntry::id);
        handle.RegisterMember("name",     &EntityEntry::name);
        handle.RegisterMember("tag",      &EntityEntry::tag);
        handle.RegisterMember("selected", &EntityEntry::selected);
    }

    if (auto handle = constructor.RegisterStruct<ComponentEntry>()) {
        handle.RegisterMember("name",      &ComponentEntry::name);
        handle.RegisterMember("dot_style", &ComponentEntry::dot_style);
        handle.RegisterMember("selected",  &ComponentEntry::selected);
    }  

    constructor.RegisterArray<std::vector<std::string>>();  
    if (auto handle = constructor.RegisterStruct<Field>()) {
        handle.RegisterMember("key",        &Field::key);
        handle.RegisterMember("value",      &Field::value);
        handle.RegisterMember("type",       &Field::type);
        handle.RegisterMember("x",          &Field::x);
        handle.RegisterMember("y",          &Field::y);
        handle.RegisterMember("z",          &Field::z);
        handle.RegisterMember("bool_value", &Field::bool_value);
        handle.RegisterMember("dirty",      &Field::dirty);
        handle.RegisterMember("options",    &Field::options);
    }     

        
        constructor.RegisterArray<std::vector<Field>>(); 

    if (auto handle = constructor.RegisterStruct<FieldGroup>()) {
        handle.RegisterMember("label",     &FieldGroup::label);
        handle.RegisterMember("collapsed", &FieldGroup::collapsed);
        handle.RegisterMember("fields",    &FieldGroup::fields);
    }



    // register array types
    constructor.RegisterArray<std::vector<EntityEntry>>();
    constructor.RegisterArray<std::vector<ComponentEntry>>();

    constructor.RegisterArray<std::vector<FieldGroup>>();

    // bind variables
    constructor.Bind("entities",               &model.entities);
    constructor.Bind("entity_count",           &model.entity_count);
    constructor.Bind("entity_filter",          &model.entity_filter);
    constructor.Bind("components",             &model.components);
    constructor.Bind("field_groups",           &model.field_groups);
    constructor.Bind("has_selected_entity",    &model.has_selected_entity);
    constructor.Bind("has_selected_component", &model.has_selected_component);
    constructor.Bind("has_dirty_fields",       &model.has_dirty_fields);
    constructor.Bind("breadcrumb_entity",      &model.breadcrumb_entity);
    constructor.Bind("breadcrumb_component",   &model.breadcrumb_component);

    constructor.Bind("spacer_top",    &model.spacer_top);
    constructor.Bind("spacer_bottom", &model.spacer_bottom);

    // bind events
    constructor.BindEventCallback("on_select_entity",
        [&model, &scene](Rml::DataModelHandle handle, Rml::Event& event, const Rml::VariantList& args) {
            if (args.size() < 1) return;
            uint32_t id = args[0].Get<uint32_t>();
            model.selected_entity = (entt::entity)id;

            for (auto& entry : model.all_entities) {
                entry.selected = ((entt::entity)entry.id == model.selected_entity);  

               Entity e { (entt::entity)entry.id , &model.scene->Entities};
               EntityFlagsComponent* flags = e.TryAdd<EntityFlagsComponent>(); 
               if (flags) {flags->IsSelected = entry.selected;}
    
            }

            std::string previous_component = model.selected_component;
            model.selected_component.clear();
  

            bool found = false;
            for (auto& c : model.components) {
                if (c.name == previous_component) {
                    model.selected_component = previous_component;
                    found = true;
                    break;
                }   
            }
              
            RefreshComponentList(model);
            RefreshInspector(model);
            ApplyEntitySlice(model);
        } 
    );

    constructor.BindEventCallback("on_select_component",
        [&model](Rml::DataModelHandle handle, Rml::Event& event, const Rml::VariantList& args) {
            if (args.size() < 1) return;
            model.selected_component = args[0].Get<std::string>();
            RefreshComponentList(model);
            RefreshInspector(model);
        }
    );  

    constructor.BindEventCallback("on_field_change", [](Rml::DataModelHandle handle, Rml::Event& event, const Rml::VariantList& args) {
    // TODO
    });    

    constructor.BindEventCallback("on_toggle_group", [](Rml::DataModelHandle handle, Rml::Event& event, const Rml::VariantList& args) {
        // TODO
    });

    constructor.BindEventCallback("on_flush_dirty", [](Rml::DataModelHandle handle, Rml::Event& event, const Rml::VariantList& args) {
        // TODO
    });

    constructor.BindEventCallback("on_revert_component", [](Rml::DataModelHandle handle, Rml::Event& event, const Rml::VariantList& args) {
        // TODO
    });

    constructor.BindEventCallback("on_remove_component", [](Rml::DataModelHandle handle, Rml::Event& event, const Rml::VariantList& args) {
        // TODO
    });


    constructor.BindEventCallback("on_scroll",
        [&model](Rml::DataModelHandle handle, Rml::Event& event, const Rml::VariantList& args) {
            UpdateVirtualScroll(model);
        }
    );     
    
    model.handle = constructor.GetModelHandle();

    // initial population
    RefreshEntityList(model);


    UIWindowData windowData;
    windowData.title = "Entity Viewer";
    windowData.x     = 0;
    windowData.y     = 573;
    windowData.w     = 400;
    windowData.h     = 600;
    windowData.z     = 1;     
    
    model.DocHandle = ctx.Documents.CreateWindowDocument(ctx.RmlContext, "Engine/ui/entity_viewer.rml", windowData);

    return; 

}  

}// end namespace

} // namespace SF
