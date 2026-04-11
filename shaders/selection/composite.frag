#version 450

layout(location = 0) in vec2 inUV;
layout(location = 0) out vec4 outColor;

layout(set = 0, binding = 0) uniform sampler2D jfaTexture;
layout(set = 0, binding = 1) uniform sampler2D maskTexture;

layout(push_constant) uniform PushConstants {
    float outlineThickness;
    float texelWidth;
    float texelHeight;
    float _pad;
    vec4  outlineColor;
} pc;

void main()
{
    vec2 seed = texture(jfaTexture,  inUV).rg;
    vec2 mask = texture(maskTexture, inUV).rg;

    bool isMesh = mask.r > 0.0 || mask.g > 0.0;

    vec2  diff = (seed - inUV) / vec2(pc.texelWidth, pc.texelHeight);
    float dist = length(diff);
    

    if (!isMesh && seed.x >= 0.0 && dist < pc.outlineThickness)
        outColor = pc.outlineColor;
    else
        discard;
}