#pragma once

#include <vector>
#include <string>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_access.hpp>
#include <variant>


enum class VertexLayout : uint32_t
{
    Position  = 1 << 0,
    Normal    = 1 << 1,
    Tangent   = 1 << 2,
    UV0       = 1 << 3,
    UV1       = 1 << 4,
    Joints    = 1 << 5,
    Weights   = 1 << 6,

    Simple = Position | Normal | UV0,
    Full   = Position | Normal | Tangent | UV0 | UV1 | Joints | Weights,
};

struct VertexSimple
{
    glm::vec3 position;
    float     _pad0;
    glm::vec3 normal;
    float     _pad1;
    glm::vec2 uv0;
    glm::vec2 _pad2;
};

struct VertexFull
{
    glm::vec3 position;
    float     _pad0;    // padding to match vec4 alignment
    glm::vec3 normal;
    float     _pad1;
    glm::vec4 tangent;
    glm::vec2 uv0;
    glm::vec2 uv1;
    glm::uvec4 joints;
    glm::vec4  weights;
};
 

inline uint32_t GetVertexStride(VertexLayout layout)
{
    switch (layout)
    {
        case VertexLayout::Simple: return sizeof(VertexSimple);
        case VertexLayout::Full:   return sizeof(VertexFull);
        default:                   return 0;
    }
} 


struct VertexData
{
    std::variant<
        std::vector<VertexSimple>, 
        std::vector<VertexFull>
    > Data;

    VertexLayout Layout = VertexLayout::Simple;
    
    size_t Size()   const { return std::visit([](auto& v) { return v.size(); }, Data); }
    size_t Stride() const { return std::visit([](auto& v) -> size_t { return sizeof(v[0]); }, Data); }
    const void* RawData() const { return std::visit([](auto& v) -> const void* { return v.data(); }, Data); }
};


struct Mesh
{
    std::string name; 
    VertexData Vertices;
    std::vector<uint32_t> Indices;

}; 

struct Frustum
{
    glm::vec4 Planes[6]; // left, right, bottom, top, near, far
};

using BoundingSphere = glm::vec4; // xyz = center, w = radius
inline Frustum BuildFrustum(const glm::mat4& m)
{
    Frustum f;
    // left, right, bottom, top, near, far
    f.Planes[0] = glm::vec4(m[0][3] + m[0][0], m[1][3] + m[1][0], m[2][3] + m[2][0], m[3][3] + m[3][0]);
    f.Planes[1] = glm::vec4(m[0][3] - m[0][0], m[1][3] - m[1][0], m[2][3] - m[2][0], m[3][3] - m[3][0]);
    f.Planes[2] = glm::vec4(m[0][3] + m[0][1], m[1][3] + m[1][1], m[2][3] + m[2][1], m[3][3] + m[3][1]);
    f.Planes[3] = glm::vec4(m[0][3] - m[0][1], m[1][3] - m[1][1], m[2][3] - m[2][1], m[3][3] - m[3][1]);
    f.Planes[4] = glm::vec4(m[0][3] + m[0][2], m[1][3] + m[1][2], m[2][3] + m[2][2], m[3][3] + m[3][2]);
    f.Planes[5] = glm::vec4(m[0][3] - m[0][2], m[1][3] - m[1][2], m[2][3] - m[2][2], m[3][3] - m[3][2]);

    for (auto& p : f.Planes)
        p /= glm::length(glm::vec3(p));

    return f;
}

inline bool SphereInFrustum(const Frustum& frustum, const BoundingSphere& sphere)
{
    glm::vec3 center = glm::vec3(sphere);
    float     radius = sphere.w;

    for (auto& plane : frustum.Planes)
        if (glm::dot(glm::vec3(plane), center) + plane.w < -radius)
            return false;

    return true;
} 

inline bool SphereInFrustum(const Frustum& frustum, const glm::vec3& center, float radiusSq)
{
    for (auto& plane : frustum.Planes)
    {
        float dist = glm::dot(glm::vec3(plane), center) + plane.w;
        if (dist < 0.0f && dist * dist > radiusSq)
            return false;
    }
    return true;
}

inline BoundingSphere ComputeBoundingSphere(const Mesh& mesh)
{
    glm::vec4 result = glm::vec4(0);

    std::visit([&](auto& verts)
    {
        using VertType = typename std::decay_t<decltype(verts)>::value_type;

        if constexpr (!requires { VertType::position; })
            return;

        glm::vec3 minBounds = glm::vec3( FLT_MAX);
        glm::vec3 maxBounds = glm::vec3(-FLT_MAX);

        for (auto& v : verts)
        {
            minBounds = glm::min(minBounds, v.position);
            maxBounds = glm::max(maxBounds, v.position);
        }

        glm::vec3 center = (minBounds + maxBounds) * 0.5f;
        float     radius = glm::distance(center, maxBounds);

        result = glm::vec4(center, radius);

    }, mesh.Vertices.Data);

    return result;
}
