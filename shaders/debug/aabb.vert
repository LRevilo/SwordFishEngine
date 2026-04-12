// debug/aabb.vert
#version 450
#extension GL_GOOGLE_include_directive : enable
#extension GL_EXT_buffer_reference     : enable
#extension GL_ARB_gpu_shader_int64     : enable

#include "common/FrameData.glsl"

struct AABBData
{
    vec3     Min;
    float    _pad0;
    vec3     Max;
    uint     Color;
};

layout(buffer_reference, std430) readonly buffer AABBBuffer { AABBData aabbs[]; };

layout(push_constant) uniform PushConstants
{
    uint64_t AABBBufferAddress;
} pc;

layout(location = 0) out flat uint outColor;

void main()
{
    AABBBuffer aabbBuffer = AABBBuffer(pc.AABBBufferAddress);
    AABBData aabb = aabbBuffer.aabbs[gl_InstanceIndex];

    vec3 mn = aabb.Min;
    vec3 mx = aabb.Max;

    vec3 corners[8] = vec3[8](
        vec3(mn.x, mn.y, mn.z),
        vec3(mx.x, mn.y, mn.z),
        vec3(mx.x, mx.y, mn.z),
        vec3(mn.x, mx.y, mn.z),
        vec3(mn.x, mn.y, mx.z),
        vec3(mx.x, mn.y, mx.z),
        vec3(mx.x, mx.y, mx.z),
        vec3(mn.x, mx.y, mx.z)
    );

    int indices[24] = int[24](
        0,1, 1,2, 2,3, 3,0,
        4,5, 5,6, 6,7, 7,4,
        0,4, 1,5, 2,6, 3,7
    );

    gl_Position = frameData.ViewProjectionMatrix * vec4(corners[indices[gl_VertexIndex]], 1.0);
    outColor    = aabb.Color;
}