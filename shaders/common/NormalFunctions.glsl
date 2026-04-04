 
#if defined(VERTEX_FULL) || defined(VERTEX_TANGENTS)
vec3 CalculateNormal(vec3 inNormal, vec4 inTangent, vec2 uv, uint normalTexID, uint samplerID)
{
    vec3 N = normalize(inNormal);
    vec3 T = normalize(inTangent.xyz);
    vec3 B = cross(N, T) * inTangent.w;
    mat3 TBN          = mat3(T, B, N);
    vec3 sampledNormal = texture(sampler2D(Textures[normalTexID], Samplers[samplerID]), uv).xyz;
    sampledNormal      = sampledNormal * 2.0 - 1.0;
    return normalize(TBN * sampledNormal);
}
#else
vec3 CalculateNormal(vec3 inNormal)
{
    return normalize(inNormal);
}
#endif