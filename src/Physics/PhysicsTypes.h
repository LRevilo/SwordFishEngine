#pragma once
#include "Maths.h"
#include "PoolSpan.h"
#include <cstdint>


enum class PhysicsMotionType : uint8_t { Static, Kinematic, Dynamic };
enum class PhysicsShapeType  : uint8_t { Plane, Sphere };

struct PlaneShape  { Maths::Vec3 Normal; float Distance; };
struct SphereShape { float Radius; };

struct PhysicsBody {
    uint32_t          BodyID          { INVALID_ID };
    PhysicsMotionType MotionType      { PhysicsMotionType::Static };
    PhysicsShapeType  ShapeType       { PhysicsShapeType::Sphere };
    Maths::Vec3       Position        {};
    Maths::Quat       Rotation        {};
    Maths::Vec3       Velocity        {};
    Maths::Vec3       AngularVelocity {};
    float             Mass            { 1.0f };
    float             Restitution     { 0.5f };

    union {
        PlaneShape  Plane;
        SphereShape Sphere;
    };

    PhysicsBody() : Sphere{} {}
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