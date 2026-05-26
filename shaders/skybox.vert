// skybox.vert
#version 450
#extension GL_GOOGLE_include_directive : enable
#extension GL_ARB_gpu_shader_int64     : enable

#include "common/Bindless.glsl"
#include "common/FrameData.glsl"

layout(location = 0) out vec3 outViewDir;

void main()
{
    vec2 uv = vec2((gl_VertexIndex << 1) & 2, gl_VertexIndex & 2);
    gl_Position = vec4(uv * 2.0 - 1.0, 1.0, 1.0);

    vec4 clipPos = vec4(uv * 2.0 - 1.0, 1.0, 1.0);
    vec4 viewPos = inverse(frameData.ProjectionMatrix) * clipPos;
    viewPos.w    = 0.0;
    outViewDir   = (inverse(frameData.ViewMatrix) * viewPos).xyz;
}