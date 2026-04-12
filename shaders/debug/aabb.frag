// debug/aabb.frag
#version 450

layout(location = 0) in flat uint inColor;
layout(location = 0) out vec4 outColor;

void main()
{
    outColor = vec4(
        float((inColor >> 16) & 0xFF) / 255.0,
        float((inColor >>  8) & 0xFF) / 255.0,
        float((inColor      ) & 0xFF) / 255.0,
        1.0
    );
}