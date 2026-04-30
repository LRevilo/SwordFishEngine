#pragma once
#include "SF/Maths/Maths.h"
#include "SF/Core/PoolSpan.h"
#include <cstdint>

namespace SF {


enum class PhysicsMotionType : uint8_t { 
    None,
    Static, 
    Kinematic, 
    Dynamic 
};      

enum class PhysicsShapeType : uint8_t { 
    None,
    Plane, 
    Sphere, 
    Box, 
    Quad, 
    Cylinder, 
    Capsule, 
    UnevenCapsule, 
    ConvexHull 
};

// max 3 bytes
struct PlaneShape        {};
struct SphereShape       { float Radius; };
struct BoxShape          { float HalfX, HalfY, HalfZ; };
struct QuadShape         { float HalfX, HalfY; };
struct CylinderShape     { float Radius, HalfHeight; };
struct CapsuleShape      { float Radius, HalfHeight; };
struct UnevenCapsuleShape{ float RadiusTop, RadiusBottom, HalfHeight; };
struct ConvexHullShape   { uint32_t Count; uint32_t AddressLo; uint32_t AddressHi;};  

// Pack a pointer into the shape
inline void SetAddress(ConvexHullShape& shape, uint64_t address) {
    shape.AddressLo = (uint32_t)(address & 0xFFFFFFFF);
    shape.AddressHi = (uint32_t)(address >> 32);
}

// Reconstruct the pointer
inline uint64_t GetAddress(const ConvexHullShape& shape) {
    return (uint64_t)shape.AddressHi << 32 | shape.AddressLo;
}

// max 4x4 bytes
struct PhysicsShape {
    PhysicsShapeType Type = PhysicsShapeType::None;
    uint8_t          _pad0;      // restitution  ?
    uint8_t          _pad1;      // friction      ?
    uint8_t          _pad2;      // static friction?
    union {
        PlaneShape         Plane;
        SphereShape        Sphere;
        BoxShape           Box;
        QuadShape          Quad;
        CylinderShape      Cylinder;
        CapsuleShape       Capsule;
        UnevenCapsuleShape UnevenCapsule;
        ConvexHullShape    ConvexHull;
    };
};

struct PhysicsBody {
    Maths::Vec3       Position        {};  
    PhysicsMotionType MotionType      { PhysicsMotionType::None };
    uint8_t          _pad0;            // linear damping  ?
    uint8_t          _pad1;            // angular damping ?
    uint8_t          _pad2;
    Maths::Vec3       Velocity        {};
    float             Mass            { 1.0f };
    Maths::Quat       Rotation        {}; 
    Maths::Vec3       AngularVelocity {};
    float             Restitution     { 0.5f };     // whats this now?

};



struct PhysicsProxy {
    bool IsReady = false;
};

struct PhysicsPushConstants {
    Maths::Vec3  gridOrigin;
    float        cellSize;
    Maths::IVec3 gridDimensions;
    uint32_t     totalBodies;
    float        deltaTime;
    float        gravity;  
    float        _pad0;
    float        _pad1;
};




} // namespace SF
