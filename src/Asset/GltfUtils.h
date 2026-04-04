// GltfUtils.h
#pragma once
#include <fastgltf/core.hpp> 
#include <fastgltf/glm_element_traits.hpp>
#include <glm/glm.hpp>
#include <vector>

namespace GltfUtils {


template<typename TVertex, typename TMember>
inline void LoadAttribute(const fastgltf::Asset& asset, const fastgltf::Primitive& primitive,
                          const char* name, std::vector<TVertex>& verts, TMember TVertex::* member)
{
    auto it = primitive.findAttribute(name);
    if (it == primitive.attributes.end()) return;
    auto& accessor = asset.accessors[it->accessorIndex];
    fastgltf::iterateAccessorWithIndex<TMember>(asset, accessor,
        [&](TMember v, size_t i){ verts[i].*member = v; });
} 


template<typename TVertex>
inline void LoadVecComponent(const fastgltf::Asset& asset, const fastgltf::Primitive& primitive,
                             const char* name, std::vector<TVertex>& verts, float TVertex::* member, 
                             uint32_t componentIndex)
{
    auto it = primitive.findAttribute(name);
    if (it == primitive.attributes.end()) return;
    auto& accessor = asset.accessors[it->accessorIndex];
    fastgltf::iterateAccessorWithIndex<glm::vec2>(asset, accessor,
        [&](glm::vec2 v, size_t i){ verts[i].*member = v[componentIndex]; });
}


inline void LoadIndices(const fastgltf::Asset& asset, const fastgltf::Primitive& primitive,
                        std::vector<uint32_t>& out)
{
    if (!primitive.indicesAccessor.has_value()) return;
    auto& accessor = asset.accessors[primitive.indicesAccessor.value()];
    out.resize(accessor.count);
    fastgltf::iterateAccessorWithIndex<uint32_t>(asset, accessor,
        [&](uint32_t index, size_t i){ out[i] = index; });
}

inline size_t GetVertexCount(const fastgltf::Asset& asset, const fastgltf::Primitive& primitive)
{
    auto it = primitive.findAttribute("POSITION");
    if (it == primitive.attributes.end()) return 0;
    return asset.accessors[it->accessorIndex].count;
}

} // namespace GltfUtils