#pragma once
#include "Maths.h"
#include "PoolSpan.h"
#include <cstdint>


enum class PhysicsMotionType : uint8_t { 
    Static, 
    Kinematic, 
    Dynamic 
};    

enum class PhysicsShapeType : uint8_t { 
    Plane, 
    Sphere, 
    Box, 
    Quad, 
    Cylinder, 
    Capsule, 
    UnevenCapsule, 
    ConvexHull 
};

// max 3 byts
struct PlaneShape        {};
struct SphereShape       { float Radius; };
struct BoxShape          { float HalfX, HalfY, HalfZ; };
struct QuadShape         { float HalfX, HalfY; };
struct CylinderShape     { float Radius, HalfHeight; };
struct CapsuleShape      { float Radius, HalfHeight; };
struct UnevenCapsuleShape{ float RadiusTop, RadiusBottom, HalfHeight; };
struct ConvexHullShape   { uint32_t Count; uint64_t Address; }; 

// max 4x4 bytes
struct PhysicsShape {
    PhysicsShapeType Type;
    uint8_t          _pad0;
    uint8_t          _pad1;
    uint8_t          _pad2;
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
    PhysicsMotionType MotionType      { PhysicsMotionType::Static };
    uint8_t          _pad0;
    uint8_t          _pad1;
    uint8_t          _pad2;
    Maths::Vec3       Velocity        {};
    float             Mass            { 1.0f };
    Maths::Quat       Rotation        {}; 
    Maths::Vec3       AngularVelocity {};
    float             Restitution     { 0.5f };

};





enum class PhysicsComponentType : uint8_t { Rigid, Skinned };
struct PhysicsComponentData {
    PhysicsMotionType MotionType  { PhysicsMotionType::Dynamic };
    PhysicsShapeType  ShapeType   { PhysicsShapeType::Sphere };
    float             Mass        { 1.0f };
    float             Restitution { 0.5f };
    union {
        PlaneShape  Plane;
        SphereShape Sphere;
    };
    PhysicsComponentData() : Sphere{} {}
};