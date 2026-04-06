
#extension GL_GOOGLE_include_directive : enable
#include "common/MaterialFlags.glsl"

struct MaterialData
{
    uint  AlbedoTextureID;
    uint  NormalTextureID;
    uint  ORMTextureID;
    uint  EmissiveTextureID;
    uint  SamplerID;
    float Roughness;
    float Metallic;
    uint  Flags;
    vec4  BaseColor;
    vec4  EmissiveFactor;
};

