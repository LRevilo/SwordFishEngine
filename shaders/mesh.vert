// mesh.vert
#version 450
#extension GL_GOOGLE_include_directive : enable
#extension GL_EXT_buffer_reference     : enable
#extension GL_ARB_gpu_shader_int64     : enable

#if defined(VERTEX_FULL)
    #include "common/vertex/VertexFull.glsl"
#elif defined(VERTEX_TANGENTS)
    #include "common/vertex/VertexTangents.glsl"
#else
    #include "common/vertex/VertexSimple.glsl"
#endif

#include "common/Bindless.glsl"
#include "common/FrameData.glsl"

layout(buffer_reference, std430) readonly buffer VertexBuffer { Vertex vertices[]; };
layout(buffer_reference, std430) readonly buffer InstanceIDListBuffer { uint ids[]; }; 
#if defined(VERTEX_FULL)
layout(buffer_reference, std430) readonly buffer SkinBuffer { uint joints[]; };
#endif


layout(location = 0) out vec3 outNormal;
layout(location = 1) out vec2 outUV;
layout(location = 2) out flat uint outMaterialByteOffset;
layout(location = 3) out vec3 outWorldPos;
#if defined(VERTEX_FULL) || defined(VERTEX_TANGENTS)
layout(location = 4) out vec4 outTangent;
#endif


void main()
{   
    InstanceIDListBuffer idList = InstanceIDListBuffer(addressTable.MainInstanceIDListAddresses[frameData.FrameContextIndex]);
    uint objectIndex = idList.ids[gl_InstanceIndex];

    //uint objectIndex = 0; // hardcoded for testing
    RenderableObjectBuffer rob = RenderableObjectBuffer(addressTable.RenderableObjectAddresses[frameData.FrameContextIndex]);
    RenderableObject       obj = rob.objects[objectIndex];
    VertexBuffer           vb  = VertexBuffer(addressTable.GeometryVertexBufferAddress + obj.VertexByteOffset);
    TransformBuffer        tb  = TransformBuffer(addressTable.TransformAddresses[frameData.FrameContextIndex]);

    Vertex v         = vb.vertices[gl_VertexIndex];


    mat4 transform;
    #if defined(VERTEX_FULL)
    if (obj.SkinID != 0xFFFFFFFF)
    {
        SkinBuffer sb = SkinBuffer(addressTable.SkinBufferAddress);
        transform =
            tb.transforms[obj.TransformID + sb.joints[obj.SkinID + v.joints.x]] * v.weights.x +
            tb.transforms[obj.TransformID + sb.joints[obj.SkinID + v.joints.y]] * v.weights.y +
            tb.transforms[obj.TransformID + sb.joints[obj.SkinID + v.joints.z]] * v.weights.z +
            tb.transforms[obj.TransformID + sb.joints[obj.SkinID + v.joints.w]] * v.weights.w;
    }
    else
        transform = tb.transforms[obj.TransformID];
    #else
        transform = tb.transforms[obj.TransformID];
    #endif




    mat3   normalMat = transpose(inverse(mat3(transform)));
    vec4   worldPos  = transform * vec4(v.position, 1.0);

    gl_Position           = frameData.ViewProjectionMatrix * worldPos;
    outWorldPos           = worldPos.xyz;
    outNormal             = normalMat * v.normal;
    outUV                 = vec2(v.uv0x, v.uv0y);
    outMaterialByteOffset = obj.MaterialByteOffset;

#if defined(VERTEX_FULL) || defined(VERTEX_TANGENTS)
    outTangent = vec4(normalMat * v.tangent.xyz, v.tangent.w);
#endif  
}