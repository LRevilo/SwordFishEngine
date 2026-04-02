#version 450

layout (binding = 0) uniform sampler2D displayTexture;
layout (location = 0) in vec2 inUV;
layout (location = 0) out vec4 outColor;

void main() {
    // 3. Sample the offscreen buffer (Scene or UI)
    // Technical Requirement: UVs are 0.0 to 1.0 from the vertex stage.
    outColor = texture(displayTexture, inUV);
}