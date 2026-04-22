#ifndef PHYSICS_COMMON_GLSL
#define PHYSICS_COMMON_GLSL

layout(push_constant) uniform PushConstants {
    vec3  gridOrigin;
    float cellSize;
    ivec3 gridDimensions;
    uint  totalBodies;
    float deltaTime;
    float gravity;
};

#endif