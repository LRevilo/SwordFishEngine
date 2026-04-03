struct Vertex
{
    vec3  position;
    float _pad0;
    vec3  normal;
    float _pad1;
    vec4  tangent;
    vec2  uv0;
    vec2  uv1;
    uvec4 joints;
    vec4  weights;
};