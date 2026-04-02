#version 450

layout(push_constant) uniform Push {
    mat4 ModelMatrix;
} pc;

layout(location = 0) in vec3 inPosition;
layout(location = 1) in vec2 inUV;
layout(location = 2) in vec3 inNormal;

layout(location = 0) out vec2 fragUV;     // Passed to Fragment Location 0
layout(location = 1) out vec3 fragNormal; // Passed to Fragment Location 1

void main() {
    gl_Position = pc.ModelMatrix * vec4(inPosition, 1.0);
    fragUV = inUV;
    fragNormal = inNormal;
}     

// &&&&&&&&&&&&&&&&&&&&&&&&&