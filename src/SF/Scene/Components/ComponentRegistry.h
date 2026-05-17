#pragma once
#include <vector>
#include <functional>
#include <string>
#include <entt.hpp>  

#include "SF/Scene/Components/NameComponent.h"
#include "SF/Scene/Components/TransformComponent.h"
#include "SF/Scene/Components/ModelInstanceComponent.h"
#include "SF/Scene/Components/AABBComponent.h"
#include "SF/Scene/Components/EntityFlagsComponent.h"
#include "SF/Scene/Components/AnimationComponent.h"
#include "SF/Scene/Components/PhysicsComponent.h"
namespace SF {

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

RegisterComponent(NameComponent,          "Name",           "background-color:rgb(219, 187, 60);");
RegisterComponent(TransformComponent,     "Transform",      "background-color:rgb(74, 144, 217);");
RegisterComponent(ModelInstanceComponent, "Model Instance", "background-color:rgb(42, 157, 124);");
RegisterComponent(AABBComponent,          "AABB",           "background-color:rgb(157, 59, 42);");
RegisterComponent(EntityFlagsComponent,   "Entity Flags",   "background-color:rgb(255, 255, 255);");
RegisterComponent(AnimationComponent,     "Animation",      "background-color:rgb(0, 26, 255);"); 
RegisterComponent(PhysicsRigidBodyComponent,     "PhysicsRigidBody",      "background-color:rgb(255, 94, 0);");

} // namespace SF