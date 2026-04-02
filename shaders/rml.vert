#version 450
#extension GL_EXT_buffer_reference : enable
#extension GL_ARB_gpu_shader_int64 : enable   


//layout(location = 0) in vec2 inPos;
//layout(location = 1) in vec4 inColor;
//layout(location = 2) in vec2 inUV;


struct UIVertex {
    vec2 position;   // offset 0,  8 bytes
    uint colour;     // offset 8,  4 bytes
    uint _pad;       // offset 12, 4 bytes padding
    vec2 tex_coord;  // offset 16, 8 bytes
};                   // total 24 bytes


// layout(push_constant) uniform constants { 
//     mat4 transform;
// } Push;

layout(buffer_reference, std430) readonly buffer VertexBuffer {
    UIVertex vertices[];
};

layout(push_constant) uniform constants { 
    mat4     transform;
    uint64_t vertexBufferAddress;
} Push;


layout(location = 0) out vec4 outColor;
layout(location = 1) out vec2 outUV;

void main() {
  // outColor = inColor;
  // outUV = inUV;
  // 
  // // Transform pixel coordinates to Vulkan clip space (-1 to 1)
  // // Push.scale must be (2.0/width, 2.0/height)
  // // Push.translation must be (-1.0, -1.0)
  // gl_Position = Push.transform * vec4(inPos, 0.0, 1.0);  


    VertexBuffer vb = VertexBuffer(Push.vertexBufferAddress);
    UIVertex v = vb.vertices[gl_VertexIndex];
    outColor = vec4(float((v.colour      ) & 0xFF) / 255.0,  // R
                           float((v.colour >>  8) & 0xFF) / 255.0,  // G
                           float((v.colour >> 16) & 0xFF) / 255.0,  // B
                           float((v.colour >> 24) & 0xFF) / 255.0   // A
    );
    outUV = v.tex_coord;
    gl_Position = Push.transform * vec4(v.position, 0.0, 1.0);

}