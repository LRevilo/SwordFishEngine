// skybox.frag
#version 450
#extension GL_GOOGLE_include_directive : enable
#extension GL_EXT_nonuniform_qualifier : enable
#extension GL_ARB_gpu_shader_int64     : enable

#include "common/Bindless.glsl"
#include "common/FrameData.glsl"

layout(location = 0) in vec3 inViewDir;

layout(location = 0) out vec4 outColor;

const float PI = 3.14159265359;

vec2 SampleEquirect(vec3 dir)
{
    vec3 d = normalize(dir);
    float u = atan(-d.y, d.x) / (2.0 * PI) + 0.5;
    float v = 1.0 - (asin(clamp(d.z, -1.0, 1.0)) / PI + 0.5);
    return vec2(u, v);
}

vec3 Uncharted2Tonemap(vec3 x)
{
    float A = 0.15, B = 0.50, C = 0.10;
    float D = 0.20, E = 0.02, F = 0.30;
    return ((x*(A*x+C*B)+D*E)/(x*(A*x+B)+D*F))-E/F;
}

void main()
{
    vec2 uv    = SampleEquirect(inViewDir);
    vec3 color = texture(sampler2D(Textures[frameData.SkyboxTextureID], Samplers[0]), uv).rgb;

    
    color = color * 0.5;
    color = max(vec3(0.0), color - 0.004);
    color = (color*(6.2*color+0.5))/(color*(6.2*color+1.7)+0.06);

    float luma = dot(color, vec3(0.2126, 0.7152, 0.0722));
    color = mix(vec3(luma), color, 1.6);

    outColor = vec4(color, 1.0);    
}
