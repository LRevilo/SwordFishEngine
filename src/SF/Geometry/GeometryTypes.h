#pragma once

#include <vector>
#include <string>
#include "SF/Maths/Maths.h"

#include <variant>

#include "SF/Geometry/VertexSimple.h"
#include "SF/Geometry/VertexTangents.h"
#include "SF/Geometry/VertexFull.h"

namespace SF {

enum class VertexLayout : uint32_t
{
    Position  = 1 << 0,
    Normal    = 1 << 1,
    Tangent   = 1 << 2,
    UV0       = 1 << 3,
    UV1       = 1 << 4,
    Joints    = 1 << 5,
    Weights   = 1 << 6,

    None     = 0,
    Simple   = Position | Normal | UV0, 
    Tangents = Position | Normal | Tangent | UV0,
    Full     = Position | Normal | Tangent | UV0 | UV1 | Joints | Weights,
};


enum class VertexType : uint8_t {   
    Simple,
    Tangents,    
    Full,     
    Count  
}; 

inline uint32_t GetVertexStride(VertexType type)
{
    switch (type)
    {
        case VertexType::Simple:     return sizeof(VertexSimple);
        case VertexType::Tangents:   return sizeof(VertexTangents);
        case VertexType::Full:       return sizeof(VertexFull);
        default:                     return 0;
    }
} 


struct VertexData
{
    std::variant<
        std::vector<VertexSimple>,
        std::vector<VertexTangents>, 
        std::vector<VertexFull>
    > Data;

    VertexType VertexID = VertexType::Simple;
    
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

template<typename T>
void ApplyAxisCorrection(T& v, const Maths::Mat3& m)
{
    if constexpr (requires { v.position; })
        v.position = m * v.position;
    if constexpr (requires { v.normal; })
        v.normal = Maths::Normalise(m * v.normal);
    if constexpr (requires { v.tangent; })
        v.tangent = Maths::Vec4(m * Maths::Vec3(v.tangent), v.tangent.w);
}

struct Frustum
{
    Maths::Vec4 Planes[6]; // left, right, bottom, top, near, far
};

using BoundingSphere = Maths::Vec4; // xyz = center, w = radius     


inline Frustum BuildFrustum(const Maths::Mat4& m)
{
    Frustum f;
    // left, right, bottom, top, near, far
    f.Planes[0] = Maths::Vec4(m[0][3] + m[0][0], m[1][3] + m[1][0], m[2][3] + m[2][0], m[3][3] + m[3][0]);
    f.Planes[1] = Maths::Vec4(m[0][3] - m[0][0], m[1][3] - m[1][0], m[2][3] - m[2][0], m[3][3] - m[3][0]);
    f.Planes[2] = Maths::Vec4(m[0][3] + m[0][1], m[1][3] + m[1][1], m[2][3] + m[2][1], m[3][3] + m[3][1]);
    f.Planes[3] = Maths::Vec4(m[0][3] - m[0][1], m[1][3] - m[1][1], m[2][3] - m[2][1], m[3][3] - m[3][1]);
    f.Planes[4] = Maths::Vec4(m[0][3] + m[0][2], m[1][3] + m[1][2], m[2][3] + m[2][2], m[3][3] + m[3][2]);
    f.Planes[5] = Maths::Vec4(m[0][3] - m[0][2], m[1][3] - m[1][2], m[2][3] - m[2][2], m[3][3] - m[3][2]);

    for (auto& p : f.Planes)
        p /= Maths::Length(Maths::Vec3(p));

    return f;
}

inline bool SphereInFrustum(const Frustum& frustum, const BoundingSphere& sphere)
{
    Maths::Vec3 center = Maths::Vec3(sphere);
    float     radius = sphere.w;

    for (auto& plane : frustum.Planes)
        if (Maths::Dot(Maths::Vec3(plane), center) + plane.w < -radius)
            return false;

    return true;
} 

inline bool SphereInFrustum(const Frustum& frustum, const Maths::Vec3& center, float radiusSq)
{
    for (auto& plane : frustum.Planes)
    {
        float dist = Maths::Dot(Maths::Vec3(plane), center) + plane.w;
        if (dist < 0.0f && dist * dist > radiusSq)
            return false;
    }
    return true;
}

inline BoundingSphere ComputeBoundingSphere(const Mesh& mesh)
{
    Maths::Vec4 result = Maths::Vec4(0);

    std::visit([&](auto& verts)
    {
        using VertType = typename std::decay_t<decltype(verts)>::value_type;

        if constexpr (!requires { VertType::position; })
            return;

       //    Maths::Vec3 minBounds = Maths::Vec3( FLT_MAX);
       //    Maths::Vec3 maxBounds = Maths::Vec3(-FLT_MAX);
       //    
       //    for (auto& v : verts)
       //    {
       //        minBounds = Maths::Min(minBounds, v.position);
       //        maxBounds = Maths::Max(maxBounds, v.position);
       //    }
       //    
       //    Maths::Vec3 center = (minBounds + maxBounds) * 0.5f;
       //    float     radius = Maths::Distance(center, maxBounds); 

        //for (auto& v : verts)
        //    radius = Maths::Max(radius, Maths::Distance(center, v.position));  

        // Ritter's algorithm
        Maths::Vec3 center = verts[0].position;
        float radius = 0.0f;

        // find farthest point from first point
        Maths::Vec3 A = verts[0].position;
        for (auto& v : verts)
            if (Maths::Distance(v.position, center) > Maths::Distance(A, center))
                A = v.position;

        // find farthest point from A
        Maths::Vec3 B = A;
        for (auto& v : verts)
            if (Maths::Distance(v.position, A) > Maths::Distance(B, A))
                B = v.position;

        // initial sphere
        center = (A + B) * 0.5f;
        radius = Maths::Distance(A, B) * 0.5f;

        // expand to include all points
        for (auto& v : verts)
        {
            float dist = Maths::Distance(v.position, center);
            if (dist > radius)
            {
                float diff = (dist - radius) * 0.5f;
                center += Maths::Normalise(v.position - center) * diff;
                radius += diff;
            }
        }


        result = Maths::Vec4(center, radius);

    }, mesh.Vertices.Data);

    return result;
}


} // namespace SF
