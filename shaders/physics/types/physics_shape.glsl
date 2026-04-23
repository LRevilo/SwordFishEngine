#ifndef PHYSICS_SHAPE_GLSL
#define PHYSICS_SHAPE_GLSL

struct PhysicsShape {
    uint  type;
    float data0;
    float data1;
    float data2;
};

#define SHAPE_NONE           0u
#define SHAPE_PLANE          1u
#define SHAPE_SPHERE         2u
#define SHAPE_BOX            3u
#define SHAPE_QUAD           4u
#define SHAPE_CYLINDER       5u
#define SHAPE_CAPSULE        6u
#define SHAPE_UNEVEN_CAPSULE 7u
#define SHAPE_CONVEX_HULL    8u

uint GetShapeType(PhysicsShape shape) { return shape.type & 0xFFu; }

#endif