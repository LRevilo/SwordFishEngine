#version 450
#extension GL_EXT_buffer_reference : enable
#extension GL_EXT_buffer_reference2 : enable
#extension GL_ARB_gpu_shader_int64 : enable

struct Vertex
{
    vec3  Position;
    float _pad0;
    vec3  Normal;
    float _pad1;
    vec2  UV0;
    vec2  _pad2;
};

struct RenderableObject
{
    uint     VertexByteOffset;
    uint     MaterialID;
    uint     TransformID;
    uint     BoneCount;
    uint64_t SkinAddress;
};

layout(buffer_reference, std430) readonly buffer VertexBuffer           { Vertex           vertices[];  };
layout(buffer_reference, std430) readonly buffer TransformBuffer        { mat4             transforms[]; };
layout(buffer_reference, std430) readonly buffer RenderableObjectBuffer { RenderableObject objects[];   };

layout(set = 0, binding = 0) uniform AddressTable
{
    uint64_t TransformAddresses[3];
    uint64_t MaterialAddresses[3];
    uint64_t RenderableObjectAddresses[3];
    uint64_t GeometryVertexBufferAddress;
    uint64_t GeometryIndexBufferAddress;
} addressTable;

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

layout(location = 0) out vec3 outNormal;
layout(location = 1) out vec2 outUV;
layout(location = 2) out flat uint outMaterialIndex;

void main()
{
    RenderableObjectBuffer rob = RenderableObjectBuffer(addressTable.RenderableObjectAddresses[frameData.FrameContextIndex]);
    RenderableObject       obj = rob.objects[gl_InstanceIndex];
    VertexBuffer           vb  = VertexBuffer(addressTable.GeometryVertexBufferAddress + obj.VertexByteOffset);
    TransformBuffer        tb  = TransformBuffer(addressTable.TransformAddresses[frameData.FrameContextIndex]);

    Vertex v         = vb.vertices[gl_VertexIndex];
    mat4   transform = tb.transforms[obj.TransformID];

    gl_Position      = frameData.ViewProjectionMatrix * transform * vec4(v.Position, 1.0);
    outNormal        = mat3(transform) * v.Normal;
    outUV            = v.UV0;
    outMaterialIndex = obj.MaterialID;
}