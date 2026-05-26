// common/FrameData.glsl
layout(set = 1, binding = 0) uniform FrameDataUBO
{
    mat4  ViewMatrix;
    mat4  ProjectionMatrix;
    mat4  ViewProjectionMatrix;
    vec4  CameraPosition;
    vec4  LightPosition;
    vec4  LightColor;
    uint  FrameContextIndex;
    float DeltaTime;
    float TotalTime;
    uint  SkyboxTextureID;
} frameData;