// GltfUtils.h
#pragma once
#include <fastgltf/core.hpp> 
#include <fastgltf/glm_element_traits.hpp>
#include "SF/Maths/Maths.h"
#include <vector>



template<> struct fastgltf::ElementTraits<Maths::Vec2> : fastgltf::ElementTraitsBase<Maths::Vec2, fastgltf::AccessorType::Vec2, float> {};
template<> struct fastgltf::ElementTraits<Maths::Vec3> : fastgltf::ElementTraitsBase<Maths::Vec3, fastgltf::AccessorType::Vec3, float> {};
template<> struct fastgltf::ElementTraits<Maths::Vec4> : fastgltf::ElementTraitsBase<Maths::Vec4, fastgltf::AccessorType::Vec4, float> {};
template<> struct fastgltf::ElementTraits<Maths::IVec2> : fastgltf::ElementTraitsBase<Maths::IVec2, fastgltf::AccessorType::Vec2, int32_t> {};
template<> struct fastgltf::ElementTraits<Maths::IVec3> : fastgltf::ElementTraitsBase<Maths::IVec3, fastgltf::AccessorType::Vec3, int32_t> {};
template<> struct fastgltf::ElementTraits<Maths::IVec4> : fastgltf::ElementTraitsBase<Maths::IVec4, fastgltf::AccessorType::Vec4, int32_t> {};
template<> struct fastgltf::ElementTraits<Maths::UVec2> : fastgltf::ElementTraitsBase<Maths::UVec2, fastgltf::AccessorType::Vec2, uint32_t> {};
template<> struct fastgltf::ElementTraits<Maths::UVec3> : fastgltf::ElementTraitsBase<Maths::UVec3, fastgltf::AccessorType::Vec3, uint32_t> {};
template<> struct fastgltf::ElementTraits<Maths::UVec4> : fastgltf::ElementTraitsBase<Maths::UVec4, fastgltf::AccessorType::Vec4, uint32_t> {};
template<> struct fastgltf::ElementTraits<Maths::Quat>  : fastgltf::ElementTraitsBase<Maths::Quat,  fastgltf::AccessorType::Vec4, float> {};
template<> struct fastgltf::ElementTraits<Maths::Mat2>  : fastgltf::ElementTraitsBase<Maths::Mat2,  fastgltf::AccessorType::Mat2, float> {};
template<> struct fastgltf::ElementTraits<Maths::Mat3>  : fastgltf::ElementTraitsBase<Maths::Mat3,  fastgltf::AccessorType::Mat3, float> {};
template<> struct fastgltf::ElementTraits<Maths::Mat4>  : fastgltf::ElementTraitsBase<Maths::Mat4,  fastgltf::AccessorType::Mat4, float> {};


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