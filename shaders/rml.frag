#version 450
#extension GL_EXT_nonuniform_qualifier : enable
#extension GL_ARB_gpu_shader_int64 : enable
//#extension GL_EXT_descriptor_indexing : enable

layout(set = 0, binding = 0) uniform sampler2D Textures[];

layout(push_constant) uniform constants {
    mat4     transform;
    uint64_t vertexBufferAddress;
    uint     textureIndex;
    uint     _pad;
} Push;

layout(location = 0) in vec4 inColor;
layout(location = 1) in vec2 inUV;
layout(location = 0) out vec4 outColor;

void main() {
    vec4 texColor = texture(Textures[Push.textureIndex], inUV);
    outColor = inColor * texColor;
}