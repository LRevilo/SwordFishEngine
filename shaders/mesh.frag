#version 450   
#extension GL_GOOGLE_include_directive : enable
#extension GL_EXT_nonuniform_qualifier : enable
#extension GL_EXT_buffer_reference : enable
#extension GL_ARB_gpu_shader_int64 : enable

#include "common/material/MaterialPBR.glsl"

layout(buffer_reference, std430) readonly buffer MaterialBuffer { MaterialData materials[]; };

layout(set = 0, binding = 0) uniform AddressTable
{
    uint64_t TransformAddresses[3];
    uint64_t MaterialAddresses[3];
    uint64_t RenderableObjectAddresses[3];
    uint64_t GeometryVertexBufferAddress;
    uint64_t GeometryIndexBufferAddress;
} addressTable;

layout(set = 0, binding = 1) uniform sampler   Samplers[];
layout(set = 0, binding = 2) uniform texture2D Textures[];

layout(set = 1, binding = 0) uniform FrameDataUBO
{
    mat4     ViewMatrix;
    mat4     ProjectionMatrix;
    mat4     ViewProjectionMatrix;
    vec4     CameraPosition;
    vec4     LightPosition;
    vec4     LightColor;
    uint     FrameContextIndex;
    float    DeltaTime;
    float    TotalTime;
    uint     _pad;
} frameData;

layout(location = 0) in vec3 inNormal;
layout(location = 1) in vec2 inUV;
layout(location = 2) in flat uint inMaterialByteOffset;
layout(location = 0) out vec4 outColor;

void main()
{   
    
    //outColor       = vec4(1.0,0,0,1.f);
    MaterialBuffer mb  = MaterialBuffer(addressTable.MaterialAddresses[frameData.FrameContextIndex] + inMaterialByteOffset);
    MaterialData   mat = mb.materials[0];
    
    
    vec4  albedo   = texture(sampler2D(Textures[mat.AlbedoTextureID], Samplers[mat.SamplerID]), inUV);      
    
    
    vec3  lightDir = normalize(vec3(1.0, 2.0, 3.0));
    float diff     = max(dot(normalize(inNormal), lightDir), 0.1);   
    
    outColor       = vec4(albedo.rgb * diff, albedo.a);
}