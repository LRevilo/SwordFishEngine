// GltfUtils.h
#pragma once
#include <fastgltf/core.hpp> 
#include <fastgltf/glm_element_traits.hpp>
#include "SF/Maths/Maths.h"
#include <vector>





template<> struct fastgltf::ElementTraits<SF::Maths::Vec2> : fastgltf::ElementTraitsBase<SF::Maths::Vec2, fastgltf::AccessorType::Vec2, float> {};
template<> struct fastgltf::ElementTraits<SF::Maths::Vec3> : fastgltf::ElementTraitsBase<SF::Maths::Vec3, fastgltf::AccessorType::Vec3, float> {};
template<> struct fastgltf::ElementTraits<SF::Maths::Vec4> : fastgltf::ElementTraitsBase<SF::Maths::Vec4, fastgltf::AccessorType::Vec4, float> {};
template<> struct fastgltf::ElementTraits<SF::Maths::IVec2> : fastgltf::ElementTraitsBase<SF::Maths::IVec2, fastgltf::AccessorType::Vec2, int32_t> {};
template<> struct fastgltf::ElementTraits<SF::Maths::IVec3> : fastgltf::ElementTraitsBase<SF::Maths::IVec3, fastgltf::AccessorType::Vec3, int32_t> {};
template<> struct fastgltf::ElementTraits<SF::Maths::IVec4> : fastgltf::ElementTraitsBase<SF::Maths::IVec4, fastgltf::AccessorType::Vec4, int32_t> {};
template<> struct fastgltf::ElementTraits<SF::Maths::UVec2> : fastgltf::ElementTraitsBase<SF::Maths::UVec2, fastgltf::AccessorType::Vec2, uint32_t> {};
template<> struct fastgltf::ElementTraits<SF::Maths::UVec3> : fastgltf::ElementTraitsBase<SF::Maths::UVec3, fastgltf::AccessorType::Vec3, uint32_t> {};
template<> struct fastgltf::ElementTraits<SF::Maths::UVec4> : fastgltf::ElementTraitsBase<SF::Maths::UVec4, fastgltf::AccessorType::Vec4, uint32_t> {};
template<> struct fastgltf::ElementTraits<SF::Maths::Quat>  : fastgltf::ElementTraitsBase<SF::Maths::Quat,  fastgltf::AccessorType::Vec4, float> {};
template<> struct fastgltf::ElementTraits<SF::Maths::Mat2>  : fastgltf::ElementTraitsBase<SF::Maths::Mat2,  fastgltf::AccessorType::Mat2, float> {};
template<> struct fastgltf::ElementTraits<SF::Maths::Mat3>  : fastgltf::ElementTraitsBase<SF::Maths::Mat3,  fastgltf::AccessorType::Mat3, float> {};
template<> struct fastgltf::ElementTraits<SF::Maths::Mat4>  : fastgltf::ElementTraitsBase<SF::Maths::Mat4,  fastgltf::AccessorType::Mat4, float> {};

namespace SF {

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
    fastgltf::iterateAccessorWithIndex<Maths::Vec2>(asset, accessor,
        [&](Maths::Vec2 v, size_t i){ verts[i].*member = v[componentIndex]; });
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

} // namespace SF
