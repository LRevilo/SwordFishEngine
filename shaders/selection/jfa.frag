// jfa.frag
#version 450

layout(location = 0) out vec2 outNearest;

layout(set = 0, binding = 0) uniform sampler2D srcTexture;

layout(push_constant) uniform PushConstants {
    int   stepSize;
    float texelWidth;
    float texelHeight;
} pc;

void main()
{
    vec2 uv = gl_FragCoord.xy * vec2(pc.texelWidth, pc.texelHeight);

    vec2  nearest     = vec2(-1.0);
    float nearestDist = 1e9;

    for (int x = -1; x <= 1; x++)
    for (int y = -1; y <= 1; y++)
    {
        vec2 offset   = vec2(x, y) * vec2(pc.texelWidth, pc.texelHeight) * float(pc.stepSize);
        vec2 sampleUV = uv + offset;
        if (sampleUV.x < 0.0 || sampleUV.x > 1.0 ||
            sampleUV.y < 0.0 || sampleUV.y > 1.0) continue;

        vec2 seed = texture(srcTexture, sampleUV).rg;
        if (seed.x < 0.0) continue;

        float dist = length(seed - uv);
        if (dist < nearestDist)
        {
            nearestDist = dist;
            nearest     = seed;
        }
    }

    outNearest = nearest;
}