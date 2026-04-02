#version 450

layout (push_constant) uniform constants {
    mat4 WarpMatrix;
    vec2 UVScale;
} PushConstants;

layout (location = 0) out vec2 outUV;

void main() {
    vec2 uv = vec2((gl_VertexIndex << 1) & 2, gl_VertexIndex & 2);
    outUV = uv * PushConstants.UVScale;
    vec4 pos = vec4(uv * 2.0f - 1.0f, 0.0f, 1.0f);
    gl_Position = PushConstants.WarpMatrix * pos;
}