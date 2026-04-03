struct MaterialData
{
    uint  AlbedoTextureID;
    uint  NormalTextureID;
    uint  RoughnessTextureID;
    uint  MetallicTextureID;
    uint  SamplerID;
    float Roughness;
    float Metallic;
    float _pad;
    vec4  BaseColor;
};
