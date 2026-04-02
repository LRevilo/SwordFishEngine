struct MaterialData
{
    uint  AlbedoIndex;
    uint  NormalIndex;
    uint  RoughnessIndex;
    uint  MetallicIndex;
    uint  SamplerID;
    float Roughness;
    float Metallic;
    float _pad;
    vec4  BaseColor;
};
