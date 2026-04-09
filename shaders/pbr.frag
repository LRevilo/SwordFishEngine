// materials/pbr.frag
#version 450
#extension GL_GOOGLE_include_directive : enable
#extension GL_EXT_nonuniform_qualifier : enable
#extension GL_EXT_buffer_reference     : enable
#extension GL_ARB_gpu_shader_int64     : enable

#include "common/material/MaterialPBR.glsl"
#include "common/Bindless.glsl"
#include "common/FrameData.glsl"
#include "common/NormalFunctions.glsl"
#include "common/LightingFunctions.glsl"

layout(buffer_reference, std430) readonly buffer MaterialBuffer { MaterialData materials[]; };

layout(location = 0) in vec3 inNormal;
layout(location = 1) in vec2 inUV;
layout(location = 2) in flat uint inMaterialByteOffset;
layout(location = 3) in vec3 inWorldPos;
#if defined(VERTEX_FULL) || defined(VERTEX_TANGENTS)
layout(location = 4) in vec4 inTangent;
#endif

layout(location = 0) out vec4 outColor;

void main()
{   

    MaterialBuffer mb  = MaterialBuffer(addressTable.MaterialAddresses[frameData.FrameContextIndex] + inMaterialByteOffset);
    MaterialData   mat = mb.materials[0];

    vec4  albedo    = texture(sampler2D(Textures[mat.AlbedoTextureID], Samplers[mat.SamplerID]), inUV);   
    
#ifdef BLEND_MODE_MASKED
    if (albedo.a < 0.5) discard;
#endif


    vec4  mr        = texture(sampler2D(Textures[mat.ORMTextureID], Samplers[mat.SamplerID]), inUV);
    float roughness = mr.g * mat.Roughness;
    float metallic  = mr.b * mat.Metallic;



#if defined(VERTEX_FULL) || defined(VERTEX_TANGENTS)
    vec3 normal = CalculateNormal(inNormal, inTangent, inUV, mat.NormalTextureID, mat.SamplerID);
#else
    vec3 normal = CalculateNormal(inNormal);
#endif

    outColor = CalculatePBRLighting(normal, inWorldPos, albedo, roughness, metallic,
                                    frameData.CameraPosition.xyz,
                                    frameData.LightPosition.xyz,
                                    frameData.LightColor.rgb); 

    //outColor = vec4(1.f,0,0,1.f);

    //MaterialBuffer mb  = MaterialBuffer(addressTable.MaterialAddresses[frameData.FrameContextIndex] + inMaterialByteOffset);
    //MaterialData   mat = mb.materials[0];
    //
    //// Guard against invalid texture IDs
    //vec4 albedo = vec4(1.0);
    //if (mat.AlbedoTextureID < 1) // MAX_TEXTURES
    //    albedo = texture(sampler2D(Textures[mat.AlbedoTextureID], Samplers[mat.SamplerID]), inUV);

                  
}