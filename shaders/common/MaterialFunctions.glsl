

// common/MaterialFunctions.glsl
layout(buffer_reference, std430) readonly buffer MaterialBuffer { MaterialData materials[]; };

MaterialData FetchMaterial(uint byteOffset)
{
    MaterialBuffer mb = MaterialBuffer(addressTable.MaterialAddresses[frameData.FrameContextIndex] + byteOffset);
    return mb.materials[0];
}

vec4 FetchAlbedo(MaterialData mat, vec2 uv)
{
#if defined(MATERIAL_PBR) || defined(MATERIAL_TEXTURE)
    return texture(sampler2D(Textures[mat.AlbedoTextureID], Samplers[mat.SamplerID]), uv);
#else
    return mat.BaseColor;
#endif
}

#if defined(MATERIAL_PBR)
float FetchRoughness(MaterialData mat, vec2 uv)
{
    return texture(sampler2D(Textures[mat.RoughnessTextureID], Samplers[mat.SamplerID]), uv).r;
}

float FetchMetallic(MaterialData mat, vec2 uv)
{
    return texture(sampler2D(Textures[mat.MetallicTextureID], Samplers[mat.SamplerID]), uv).r;
}
#endif