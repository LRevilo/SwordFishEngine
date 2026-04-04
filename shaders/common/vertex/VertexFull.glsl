struct Vertex
{
    vec3  position;
    float uv0x;
    vec3  normal;
    float uv0y;
    vec4  tangent;
    vec2  uv1;
    vec2  _pad;
    uvec4 joints;
    vec4  weights;
};