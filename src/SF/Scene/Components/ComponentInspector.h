#pragma once
#include "SF/UI/EntityViewer/EntityViewerTypes.h"
#include "SF/Scene/Entity.h" 
#include "SF/Contexts/SceneContext.h"
#include "SF/Scene/Components/ComponentRegistry.h"
//
// #include <glm/gtx/quaternion.hpp>
#include <unordered_map>
#include <functional>
#include <format>

namespace SF {

namespace ComponentInspectors {

inline void InspectName(Entity& entity, std::vector<FieldGroup>& groups) {
    FieldGroup g;
    g.label = "name";
    g.fields.push_back({ "name", "readonly", entity.Get<NameComponent>().Name });
    groups.push_back(std::move(g));
}

inline void InspectTransform(Entity& entity, std::vector<FieldGroup>& groups) {
    auto& tc = entity.Get<TransformComponent>();
    if (tc.TransformID == UINT32_MAX) return;
    TRSNode& trs = GetScene().EntityTransforms[tc.TransformID]; 

    Maths::Vec3 scale = trs.Scale;
    Maths::Vec3 translation = trs.Translation; 
    Maths::Quat rotation = trs.Rotation; 

    Maths::Vec3 euler = Maths::Degrees(Maths::QuatToEulerAngles(rotation));
    FieldGroup transform_group;
    transform_group.label = "transform";
    Field pos; pos.key = "position"; pos.type = "vec3";
    pos.x = translation.x; pos.y = translation.y; pos.z = translation.z;
    transform_group.fields.push_back(pos);
    Field rot; rot.key = "rotation (euler)"; rot.type = "vec3";
    rot.x = euler.x; rot.y = euler.y; rot.z = euler.z;
    transform_group.fields.push_back(rot);
    Field scl; scl.key = "scale"; scl.type = "vec3";
    scl.x = scale.x; scl.y = scale.y; scl.z = scale.z;
    transform_group.fields.push_back(scl);
    FieldGroup ids_group;
    ids_group.label = "ids";
    ids_group.fields.push_back({ "transform_id", "readonly", std::format("0x{:04X}", tc.TransformID) });
    groups.push_back(std::move(transform_group));
    groups.push_back(std::move(ids_group));
}

inline void InspectModelInstance(Entity& entity, std::vector<FieldGroup>& groups) {
    auto& mic = entity.Get<ModelInstanceComponent>();
    FieldGroup g;
    g.label = "asset";
    g.fields.push_back({ "asset_handle",    "readonly", std::format("{}", mic.Asset.Name()) });
    g.fields.push_back({ "transform_count", "readonly", std::format("{}", mic.TransformSpan.Count) });
    g.fields.push_back({ "material_count",  "readonly", std::format("{}", mic.MaterialSpan.Count) });
    groups.push_back(std::move(g));
}

inline std::unordered_map<std::string, std::function<void(Entity&, std::vector<FieldGroup>&)>>& Get() {
    static std::unordered_map<std::string, std::function<void(Entity&, std::vector<FieldGroup>&)>> inspectors = {
        { "Name",          InspectName          },
        { "Transform",     InspectTransform      },
        { "ModelInstance", InspectModelInstance  },
    };
    return inspectors;
}

}

} // namespace SF
