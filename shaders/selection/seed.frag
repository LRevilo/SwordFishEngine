// seed.frag
#version 450

layout(push_constant) uniform PushConstants {
    float texelWidth;
    float texelHeight;
} pc;

layout(location = 0) out vec2 outSeed;

void main()
{
    outSeed = gl_FragCoord.xy * vec2(pc.texelWidth, pc.texelHeight);
}