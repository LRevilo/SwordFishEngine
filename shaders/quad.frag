#version 450

layout(location = 0) in vec2 fragUV;     // Matches Vertex Output 0
layout(location = 1) in vec3 fragNormal; // Matches Vertex Output 1

layout(location = 0) out vec4 outColor;

void main() {
    outColor = vec4(fragUV, 0.0, 1.0);
}