// common/Bindless.glsl
#extension GL_GOOGLE_include_directive  : enable
#extension GL_EXT_buffer_reference      : enable
#extension GL_ARB_gpu_shader_int64      : enable

struct RenderableObject
{
    uint     VertexByteOffset;
    uint     MaterialByteOffset;
    uint     TransformID;
    uint     SkinID;

};

layout(buffer_reference, std430) readonly buffer TransformBuffer        { mat4            transforms[]; };
layout(buffer_reference, std430) readonly buffer RenderableObjectBuffer { RenderableObject objects[];   };

layout(set = 0, binding = 0) uniform AddressTable
{   

    uint64_t TransformAddresses[3];
    uint64_t MaterialAddresses[3]; 
    uint64_t RenderableObjectAddresses[3];
    
    uint64_t MainInstanceIDListAddresses[3]; 
    uint64_t PrePassInstanceIDListAddresses[3];
    uint64_t SelectionInstanceIDListAddresses[3];
    uint64_t ShadowInstanceIDListAddresses[3];
    uint64_t TransparentInstanceIDListAddresses[3];   

    uint64_t GeometryVertexBufferAddress;
    uint64_t _pad0;
    uint64_t GeometryIndexBufferAddress;
    uint64_t _pad1;
    uint64_t SkinBufferAddress;
    uint64_t _pad2;

} addressTable;

layout(set = 0, binding = 1) uniform sampler   Samplers[];
layout(set = 0, binding = 2) uniform texture2D Textures[];

