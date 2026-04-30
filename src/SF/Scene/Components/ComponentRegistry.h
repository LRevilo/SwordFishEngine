#pragma once
#include <vector>
#include <functional>
#include <string>
#include <entt.hpp>

struct ComponentViewerEntry {
    std::string   name;
    std::string   colour;
    entt::id_type type_id; 
};

#define RegisterComponent(ComponentType, DisplayName, Colour) \
    inline bool ComponentType##_viewer_registered = \
        (ComponentRegistry::Get().emplace( \
            entt::type_hash<ComponentType>::value(), \
            ComponentViewerEntry{ DisplayName, Colour, entt::type_hash<ComponentType>::value() } \
        ), true);

namespace ComponentRegistry {
    inline std::unordered_map<entt::id_type, ComponentViewerEntry>& Get() {
        static std::unordered_map<entt::id_type, ComponentViewerEntry> entries;
        return entries;
    }
}


#include "NameComponent.h"
RegisterComponent(NameComponent,          "Name",           "background-color:rgb(219, 187, 60);");

#include "SF/Scene/Components/TransformComponent.h"
RegisterComponent(TransformComponent,     "Transform",      "background-color:rgb(74, 144, 217);");

#include "SF/Scene/Components/ModelInstanceComponent.h"
RegisterComponent(ModelInstanceComponent, "Model Instance",  "background-color:rgb(42, 157, 124);");


#include "AABBComponent.h"
RegisterComponent(AABBComponent,          "AABB",           "background-color:rgb(157, 59, 42);");

#include "EntityFlagsComponent.h"
RegisterComponent(EntityFlagsComponent,   "Entity Flags",    "background-color:rgb(255, 255, 255);");

#include "AnimationComponent.h"
RegisterComponent(AnimationComponent,   "Animation",        "background-color:rgb(0, 26, 255);");