#pragma once
#include <string>
#include <vector>
#include <entt.hpp>
#include <RmlUi/Core.h>
#include "SF/UI/EntityViewer/EntityViewerTypes.h"
#include "SF/UI/DocumentManager.h"

namespace SF {

struct SceneContext;
struct Entity;  
struct UIContext;


struct EntityViewerModel {
    // source data
    SceneContext*  scene            = nullptr; 
    
    std::vector<EntityEntry> all_entities; // full unsliced list

    entt::entity   selected_entity  = entt::null;
    std::string    selected_component;

    // flat display vectors for RmlUi data-for binding
    std::vector<EntityEntry>    entities;
    std::vector<ComponentEntry> components;
    std::vector<FieldGroup>     field_groups;

    // scalar state
    int         entity_count           = 0;
    std::string entity_filter;
    bool        has_selected_entity    = false;
    bool        has_selected_component = false;
    bool        has_dirty_fields       = false;
    std::string breadcrumb_entity;
    std::string breadcrumb_component;

    // virtual scrolling for clipping/culling
    int virtual_first  = 0;
    int virtual_count  = 0;
    int total_entities = 0;
    int item_height    = 22; 


    int spacer_top    = 0;
    int spacer_bottom = 0; 
    
    Rml::DataModelHandle handle;
    DocumentHandle DocHandle;

};

namespace EntityViewer {   
void InitModel  (UIContext& ctx, EntityViewerModel& model, SceneContext* scene);     

void RefreshEntityList      (EntityViewerModel& model); 
void ApplyEntitySlice       (EntityViewerModel& model);
void RefreshComponentList   (EntityViewerModel& model);
void RefreshInspector       (EntityViewerModel& model);

void UpdateVirtualScroll(EntityViewerModel& model);

}

} // namespace SF
