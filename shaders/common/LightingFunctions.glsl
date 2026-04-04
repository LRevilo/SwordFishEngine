// common/LightingFunctions.glsl
const float PI = 3.14159265359;

float DistributionGGX(vec3 N, vec3 H, float roughness)
{
    float a      = roughness * roughness;
    float a2     = a * a;
    float NdotH  = max(dot(N, H), 0.0);
    float NdotH2 = NdotH * NdotH;
    float denom  = (NdotH2 * (a2 - 1.0) + 1.0);
    return a2 / (PI * denom * denom);
}

float GeometrySchlickGGX(float NdotV, float roughness)
{
    float r = roughness + 1.0;
    float k = (r * r) / 8.0;
    return NdotV / (NdotV * (1.0 - k) + k);
}

float GeometrySmith(vec3 N, vec3 V, vec3 L, float roughness)
{
    float NdotV = max(dot(N, V), 0.0);
    float NdotL = max(dot(N, L), 0.0);
    return GeometrySchlickGGX(NdotV, roughness) * GeometrySchlickGGX(NdotL, roughness);
}

vec3 FresnelSchlick(float cosTheta, vec3 F0)
{
    return F0 + (1.0 - F0) * pow(clamp(1.0 - cosTheta, 0.0, 1.0), 5.0);
}

vec4 CalculatePBRLighting(vec3 normal, vec3 worldPos, vec4 albedo, float roughness, float metallic,
                           vec3 cameraPos, vec3 lightPos, vec3 lightColor)
{
    vec3 N  = normalize(normal);
    vec3 V  = normalize(cameraPos - worldPos);
    vec3 L  = normalize(lightPos  - worldPos);
    vec3 H  = normalize(V + L);

    vec3  F0       = mix(vec3(0.04), albedo.rgb, metallic);
    float NDF      = DistributionGGX(N, H, roughness);
    float G        = GeometrySmith(N, V, L, roughness);
    vec3  F        = FresnelSchlick(max(dot(H, V), 0.0), F0);
    vec3  num      = NDF * G * F;
    float denom    = 4.0 * max(dot(N, V), 0.0) * max(dot(N, L), 0.0) + 0.0001;
    vec3  specular = num / denom;
    vec3  kD       = (vec3(1.0) - F) * (1.0 - metallic);
    float NdotL    = max(dot(N, L), 0.0);
    vec3  Lo       = (kD * albedo.rgb / PI + specular) * lightColor * NdotL;
    vec3  ambient  = vec3(0.03) * albedo.rgb;

    return vec4(ambient + Lo, albedo.a);
}

vec4 CalculateDiffuseLighting(vec3 normal, vec3 worldPos, vec4 albedo, vec3 lightPos, vec3 lightColor)
{
    vec3  N        = normalize(normal);
    vec3  lightDir = normalize(lightPos - worldPos);
    float diff     = max(dot(N, lightDir), 0.0);
    vec3  ambient  = 0.1 * albedo.rgb;
    return vec4(ambient + albedo.rgb * diff * lightColor, albedo.a);
}